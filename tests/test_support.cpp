#include "test_support.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

namespace test_support {

namespace {

template <typename T>
constexpr auto u32(T value) {
    return std::uint32_t(value);
}

template <typename T>
constexpr auto u8(T value) {
    return std::uint8_t(value);
}

std::uint32_t readBigEndian32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    if (offset + 4U > bytes.size()) {
        fail("unexpected end of png data");
    }
    return (u32(bytes[offset]) << 24U)
        | (u32(bytes[offset + 1U]) << 16U)
        | (u32(bytes[offset + 2U]) << 8U)
        | u32(bytes[offset + 3U]);
}

std::uint32_t readLittleEndian16(const std::vector<unsigned char>& bytes, std::size_t offset) {
    if (offset + 2U > bytes.size()) {
        fail("unexpected end of deflate block");
    }
    return u32(bytes[offset]) | (u32(bytes[offset + 1U]) << 8U);
}

std::vector<unsigned char> inflateStoredBlocks(const std::vector<unsigned char>& compressed) {
    if (compressed.size() < 6U) {
        fail("png idat payload is too small");
    }

    std::size_t offset = 2U;
    std::vector<unsigned char> raw;
    while (offset + 4U <= compressed.size()) {
        const unsigned char blockHeader = compressed[offset++];
        const auto blockType = u8((blockHeader >> 1U) & 0x03U);
        if (blockType != 0U) {
            fail("png reader only supports stored deflate blocks");
        }

        const std::uint32_t len = readLittleEndian16(compressed, offset);
        const std::uint32_t nlen = readLittleEndian16(compressed, offset + 2U);
        offset += 4U;
        if ((len ^ nlen) != 0xFFFFU) {
            fail("png stored block length checksum mismatch");
        }
        if (offset + len > compressed.size()) {
            fail("png stored block overruns payload");
        }

        raw.insert(raw.end(), compressed.begin() + offset, compressed.begin() + offset + len);
        offset += len;
        if ((blockHeader & 0x01U) != 0U) {
            break;
        }
    }
    return raw;
}

std::string extractJsonValue(const std::string& text, const std::string& key) {
    const std::string pattern = "\"" + key + "\": ";
    const auto start = text.find(pattern);
    if (start == std::string::npos) {
        fail("missing json key: " + key);
    }
    const auto valueStart = start + pattern.size();
    const auto end = text.find_first_of(",\n}", valueStart);
    if (end == std::string::npos) {
        fail("unterminated json value for key: " + key);
    }
    return text.substr(valueStart, end - valueStart);
}

std::filesystem::path locateRepoRoot() {
    std::filesystem::path current = std::filesystem::current_path();
    while (!current.empty()) {
        if (std::filesystem::exists(current / "specs") && std::filesystem::exists(current / ".specify")) {
            return current;
        }
        current = current.parent_path();
    }
    fail("unable to locate repository root");
}

}  // namespace

PngImage readPngRgb8(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        fail("unable to open png");
    }

    const std::vector<unsigned char> bytes {
        std::istreambuf_iterator<char>(in),
        std::istreambuf_iterator<char>()};
    static constexpr unsigned char signature[8] = {137U, 80U, 78U, 71U, 13U, 10U, 26U, 10U};
    if (bytes.size() < sizeof(signature) || !std::equal(bytes.begin(), bytes.begin() + 8, std::begin(signature))) {
        fail("invalid png signature");
    }

    PngImage image;
    std::vector<unsigned char> idat;
    std::size_t offset = 8U;
    while (offset + 8U <= bytes.size()) {
        const std::uint32_t length = readBigEndian32(bytes, offset);
        const std::string type(bytes.begin() + offset + 4U, bytes.begin() + offset + 8U);
        offset += 8U;
        if (offset + length + 4U > bytes.size()) {
            fail("png chunk exceeds file size");
        }

        if (type == "IHDR") {
            image.width = int(readBigEndian32(bytes, offset));
            image.height = int(readBigEndian32(bytes, offset + 4U));
            if (bytes[offset + 8U] != 8U || bytes[offset + 9U] != 2U) {
                fail("png reader only supports rgb8 images");
            }
        } else if (type == "IDAT") {
            idat.insert(idat.end(), bytes.begin() + offset, bytes.begin() + offset + length);
        } else if (type == "IEND") {
            break;
        }

        offset += length + 4U;
    }

    const std::vector<unsigned char> raw = inflateStoredBlocks(idat);
    const int stride = 1 + image.width * 3;
    const auto expectedSize = std::size_t(image.height * stride);
    if (raw.size() != expectedSize) {
        fail("png scanline payload has unexpected size");
    }

    image.rgb.reserve(image.width * image.height * 3);
    for (int y = 0; y < image.height; ++y) {
        const int rowOffset = y * stride;
        if (raw[rowOffset] != 0U) {
            fail("png reader only supports filter type 0");
        }
        image.rgb.insert(image.rgb.end(), raw.begin() + rowOffset + 1, raw.begin() + rowOffset + stride);
    }
    return image;
}

std::vector<double> readPngLuminance(const std::filesystem::path& path, int& width, int& height) {
    const PngImage image = readPngRgb8(path);
    width = image.width;
    height = image.height;

    std::vector<double> luminance(image.rgb.size() / 3U);
    for (int i = 0; i < int(luminance.size()); ++i) {
        const double r = image.rgb[i * 3 + 0] / 255.0;
        const double g = image.rgb[i * 3 + 1] / 255.0;
        const double b = image.rgb[i * 3 + 2] / 255.0;
        luminance[i] = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    }
    return luminance;
}

std::filesystem::path benchmarkRecord(const std::string& benchmarkId) {
    return locateRepoRoot() / "output" / "benchmarks" / benchmarkId;
}

std::string readText(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        fail("unable to open text file");
    }
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::string extractJsonString(const std::filesystem::path& path, const std::string& key) {
    std::string value = extractJsonValue(readText(path), key);
    if (value.size() < 2U || value.front() != '"' || value.back() != '"') {
        fail("json key is not a string: " + key);
    }
    return value.substr(1, value.size() - 2U);
}

double extractJsonNumber(const std::filesystem::path& path, const std::string& key) {
    return std::stod(extractJsonValue(readText(path), key));
}

bool extractJsonBool(const std::filesystem::path& path, const std::string& key) {
    const std::string value = extractJsonValue(readText(path), key);
    if (value == "true") {
        return true;
    }
    if (value == "false") {
        return false;
    }
    fail("json key is not a boolean: " + key);
}

bool containsText(const std::filesystem::path& path, const std::string& needle) {
    return readText(path).find(needle) != std::string::npos;
}

double meanAbsoluteDifference(const std::vector<double>& lhs, const std::vector<double>& rhs) {
    if (lhs.size() != rhs.size()) {
        fail("image vectors must share the same size");
    }

    double total = 0.0;
    for (int i = 0; i < int(lhs.size()); ++i) {
        total += std::abs(lhs[i] - rhs[i]);
    }
    return lhs.empty() ? 0.0 : total / double(lhs.size());
}

double litPixelRatio(const std::vector<double>& luminance) {
    const auto litPixels = std::count_if(luminance.begin(), luminance.end(), [](double value) {
        return value >= 0.05;
    });
    return luminance.empty() ? 0.0 : double(litPixels) / double(luminance.size());
}

double brightOutlierRatio(const std::vector<double>& luminance) {
    const auto brightPixels = std::count_if(luminance.begin(), luminance.end(), [](double value) {
        return value >= 0.98;
    });
    return luminance.empty() ? 0.0 : double(brightPixels) / double(luminance.size());
}

}  // namespace test_support
