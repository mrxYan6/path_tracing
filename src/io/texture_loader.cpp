#include "path_tracer/io/texture_loader.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pt {

namespace {

constexpr double kOpaque = 1.0;

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return char(std::tolower(ch));
    });
    return value;
}

double srgbToLinear(double value) {
    if (value <= 0.04045) {
        return value / 12.92;
    }
    return std::pow((value + 0.055) / 1.055, 2.4);
}

bool isPortableTextureExtension(const std::filesystem::path& path) {
    const std::string extension = lowercase(path.extension().string());
    return extension == ".ppm" || extension == ".pgm";
}

std::string readToken(std::istream& in) {
    std::string token;
    while (in >> token) {
        if (!token.empty() && token[0] == '#') {
            std::string ignored;
            std::getline(in, ignored);
            continue;
        }
        return token;
    }
    return {};
}

int readIntToken(std::istream& in, const std::string& name) {
    const std::string token = readToken(in);
    if (token.empty()) {
        throw std::runtime_error("missing texture token: " + name);
    }
    return std::stoi(token);
}

double normalizedChannel(std::uint32_t sample, int maxValue, bool gammaCorrect) {
    const double normalized = std::clamp(double(sample) / maxValue, 0.0, 1.0);
    return gammaCorrect ? srgbToLinear(normalized) : normalized;
}

std::uint32_t readBinarySample(std::istream& in, int maxValue) {
    if (maxValue <= 255) {
        const int value = in.get();
        if (value == std::char_traits<char>::eof()) {
            throw std::runtime_error("unexpected end of file while reading texture bytes");
        }
        return std::uint32_t(value);
    }

    const int high = in.get();
    const int low = in.get();
    if (high == std::char_traits<char>::eof() || low == std::char_traits<char>::eof()) {
        throw std::runtime_error("unexpected end of file while reading 16-bit texture bytes");
    }
    return (std::uint32_t(high) << 8U) | std::uint32_t(low);
}

TextureImage loadPortableTexture(const std::filesystem::path& path, TextureUsage usage) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("unable to open texture file: " + path.string());
    }

    const std::string magic = readToken(in);
    if (magic != "P2" && magic != "P3" && magic != "P5" && magic != "P6") {
        throw std::runtime_error("unsupported portable texture format: " + path.string());
    }

    const bool binary = magic == "P5" || magic == "P6";
    const bool color = magic == "P3" || magic == "P6";
    TextureImage image;
    image.width = readIntToken(in, "width");
    image.height = readIntToken(in, "height");
    const int maxValue = readIntToken(in, "maxValue");
    image.channels = color ? 3 : 1;
    image.scalar = usage == TextureUsage::scalar;
    image.texels.resize(image.width * image.height * image.channels);

    if (image.width <= 0 || image.height <= 0 || maxValue <= 0) {
        throw std::runtime_error("invalid texture header: " + path.string());
    }

    if (binary) {
        in.get();
    }

    const int sampleCount = int(image.texels.size());
    for (int i = 0; i < sampleCount; ++i) {
        const std::uint32_t sample = binary
            ? readBinarySample(in, maxValue)
            : std::uint32_t(readIntToken(in, "sample"));
        image.texels[i] = normalizedChannel(sample, maxValue, color && usage == TextureUsage::color);
    }

    return image;
}

std::filesystem::path findSidecarTexture(const std::filesystem::path& requestedPath,
                                         TextureUsage usage) {
    const std::vector<std::string> extensions = usage == TextureUsage::color
        ? std::vector<std::string> {".ppm", ".pgm"}
        : std::vector<std::string> {".pgm", ".ppm"};
    const std::vector<std::filesystem::path> baseDirectories = {
        requestedPath.parent_path(),
        requestedPath.parent_path() / "compat",
        requestedPath.parent_path() / "converted",
    };

    for (const auto& directory : baseDirectories) {
        for (const auto& extension : extensions) {
            const auto candidate = directory / (requestedPath.stem().string() + extension);
            if (std::filesystem::exists(candidate)) {
                return candidate;
            }
        }
    }

    return {};
}

}  // namespace

std::filesystem::path resolveTextureAssetPath(const std::filesystem::path& requestedPath,
                                              TextureUsage usage) {
    if (requestedPath.empty()) {
        return {};
    }
    if (isPortableTextureExtension(requestedPath) && std::filesystem::exists(requestedPath)) {
        return requestedPath;
    }
    return findSidecarTexture(requestedPath, usage);
}

TextureImage loadTextureImage(const std::filesystem::path& path, TextureUsage usage) {
    if (path.empty()) {
        return {};
    }

    if (!isPortableTextureExtension(path)) {
        throw std::runtime_error("unsupported texture format at runtime: " + path.string());
    }

    TextureImage image = loadPortableTexture(path, usage);
    if (usage == TextureUsage::scalar && image.channels == 3) {
        std::vector<double> grayscale;
        grayscale.reserve(image.width * image.height);
        const int pixelCount = image.width * image.height;
        for (int i = 0; i < pixelCount; ++i) {
            const int offset = i * image.channels;
            grayscale.push_back((image.texels[offset] + image.texels[offset + 1] + image.texels[offset + 2]) / 3.0);
        }
        image.channels = 1;
        image.texels = std::move(grayscale);
    }

    return image;
}

}  // namespace pt
