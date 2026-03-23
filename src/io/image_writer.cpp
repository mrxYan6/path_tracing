#include "path_tracer/io/image_writer.h"

#include "path_tracer/math/vec3.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pt {

namespace {

template <typename T>
constexpr auto byteCount(T value) {
    return std::streamsize(value);
}

template <typename T>
constexpr auto i32(T value) {
    return std::int32_t(value);
}

template <typename T>
constexpr auto u16(T value) {
    return std::uint16_t(value);
}

template <typename T>
constexpr auto u32(T value) {
    return std::uint32_t(value);
}

template <typename T>
constexpr auto u64(T value) {
    return std::uint64_t(value);
}

constexpr auto f32(double value) {
    return float(value);
}

constexpr unsigned char byte(std::uint32_t value) {
    return static_cast<unsigned char>(value);
}

void writeCString(std::ofstream& out, const std::string& value) {
    out.write(value.c_str(), byteCount(value.size()));
    out.put('\0');
}

template <typename T>
void writeRaw(std::ofstream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), byteCount(sizeof(T)));
}

void writeAttribute(std::ofstream& out, const std::string& name, const std::string& type, const std::vector<char>& payload) {
    writeCString(out, name);
    writeCString(out, type);
    const auto size = i32(payload.size());
    writeRaw(out, size);
    out.write(payload.data(), byteCount(payload.size()));
}

std::vector<char> makeCompressionPayload() {
    return std::vector<char> {0};
}

std::vector<char> makeLineOrderPayload() {
    return std::vector<char> {0};
}

std::vector<char> makeBox2IPayload(int width, int height) {
    std::vector<char> payload(sizeof(std::int32_t) * 4);
    std::int32_t values[4] = {0, 0, width - 1, height - 1};
    std::memcpy(payload.data(), values, sizeof(values));
    return payload;
}

std::vector<char> makeFloatPayload(float value) {
    std::vector<char> payload(sizeof(float));
    std::memcpy(payload.data(), &value, sizeof(float));
    return payload;
}

std::vector<char> makeV2FPayload(float x, float y) {
    std::vector<char> payload(sizeof(float) * 2);
    float values[2] = {x, y};
    std::memcpy(payload.data(), values, sizeof(values));
    return payload;
}

std::vector<char> makeChannelsPayload() {
    std::vector<char> payload;
    const char channelNames[] = {'B', 'G', 'R'};
    for (char channel : channelNames) {
        payload.push_back(channel);
        payload.push_back('\0');
        std::int32_t pixelType = 2;
        char pLinear = 0;
        char reserved[3] = {0, 0, 0};
        std::int32_t sampling = 1;
        const auto oldSize = payload.size();
        payload.resize(oldSize + sizeof(pixelType) + sizeof(pLinear) + sizeof(reserved) + sizeof(sampling) * 2);
        char* cursor = payload.data() + oldSize;
        std::memcpy(cursor, &pixelType, sizeof(pixelType));
        cursor += sizeof(pixelType);
        std::memcpy(cursor, &pLinear, sizeof(pLinear));
        cursor += sizeof(pLinear);
        std::memcpy(cursor, reserved, sizeof(reserved));
        cursor += sizeof(reserved);
        std::memcpy(cursor, &sampling, sizeof(sampling));
        cursor += sizeof(sampling);
        std::memcpy(cursor, &sampling, sizeof(sampling));
    }
    payload.push_back('\0');
    return payload;
}

Color normalizedPixel(const Film& film, int x, int y, int spp) {
    const double scale = 1.0 / spp;
    return film.pixel(x, y) * scale;
}

double tonemapChannel(double channel) {
    const double mapped = channel / (1.0 + channel);
    return std::pow(std::clamp(mapped, 0.0, 1.0), 1.0 / 2.2);
}

unsigned char toByte(double channel) {
    return byte(u32(std::clamp(channel, 0.0, 1.0) * 255.0));
}

std::uint32_t crc32(const unsigned char* data, std::size_t size) {
    std::uint32_t crc = 0xFFFFFFFFU;
    for (auto it = data; it != data + size; ++it) {
        crc ^= u32(*it);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) != 0U ? ((crc >> 1U) ^ 0xEDB88320U) : (crc >> 1U);
        }
    }
    return ~crc;
}

std::uint32_t adler32(const std::vector<unsigned char>& data) {
    constexpr std::uint32_t modulus = 65521U;
    std::uint32_t a = 1U;
    std::uint32_t b = 0U;
    for (unsigned char byte : data) {
        a = (a + byte) % modulus;
        b = (b + a) % modulus;
    }
    return (b << 16U) | a;
}

void appendBigEndian32(std::vector<unsigned char>& buffer, std::uint32_t value) {
    buffer.push_back(byte((value >> 24U) & 0xFFU));
    buffer.push_back(byte((value >> 16U) & 0xFFU));
    buffer.push_back(byte((value >> 8U) & 0xFFU));
    buffer.push_back(byte(value & 0xFFU));
}

void writeBigEndian32(std::ofstream& out, std::uint32_t value) {
    const unsigned char bytes[4] = {
        byte((value >> 24U) & 0xFFU),
        byte((value >> 16U) & 0xFFU),
        byte((value >> 8U) & 0xFFU),
        byte(value & 0xFFU),
    };
    out.write(reinterpret_cast<const char*>(bytes), sizeof(bytes));
}

std::vector<unsigned char> makePreviewScanlines(const Film& film, int samplesPerPixel) {
    std::vector<unsigned char> scanlines;
    scanlines.reserve(film.height() * (1 + film.width() * 3));

    for (int y = 0; y < film.height(); ++y) {
        scanlines.push_back(0U);
        for (int x = 0; x < film.width(); ++x) {
            const Color color = normalizedPixel(film, x, y, samplesPerPixel);
            scanlines.push_back(toByte(tonemapChannel(color.x)));
            scanlines.push_back(toByte(tonemapChannel(color.y)));
            scanlines.push_back(toByte(tonemapChannel(color.z)));
        }
    }
    return scanlines;
}

std::vector<unsigned char> makeStoredZlibStream(const std::vector<unsigned char>& raw) {
    std::vector<unsigned char> stream;
    stream.reserve(raw.size() + 6U + (raw.size() / 65535U + 1U) * 5U);
    stream.push_back(0x78U);
    stream.push_back(0x01U);

    std::size_t offset = 0;
    while (offset < raw.size()) {
        const std::size_t remaining = raw.size() - offset;
        const auto chunkSize = u16(std::min(remaining, std::size_t {65535}));
        const bool isFinal = offset + chunkSize == raw.size();
        stream.push_back(isFinal ? 0x01U : 0x00U);
        stream.push_back(byte(chunkSize & 0xFFU));
        stream.push_back(byte((chunkSize >> 8U) & 0xFFU));
        const auto inverted = u16(~chunkSize);
        stream.push_back(byte(inverted & 0xFFU));
        stream.push_back(byte((inverted >> 8U) & 0xFFU));
        stream.insert(stream.end(), raw.begin() + offset, raw.begin() + offset + chunkSize);
        offset += chunkSize;
    }

    appendBigEndian32(stream, adler32(raw));
    return stream;
}

void writePngChunk(std::ofstream& out, const char type[4], const std::vector<unsigned char>& payload) {
    writeBigEndian32(out, u32(payload.size()));
    out.write(type, 4);
    if (!payload.empty()) {
        out.write(reinterpret_cast<const char*>(payload.data()), byteCount(payload.size()));
    }

    std::vector<unsigned char> crcData;
    crcData.reserve(4U + payload.size());
    crcData.insert(crcData.end(), type, type + 4);
    crcData.insert(crcData.end(), payload.begin(), payload.end());
    writeBigEndian32(out, crc32(crcData.data(), crcData.size()));
}

}  // namespace

void writePreviewPng(const std::filesystem::path& path, const Film& film, int samplesPerPixel) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("unable to open preview output");
    }

    static constexpr unsigned char signature[8] = {137U, 80U, 78U, 71U, 13U, 10U, 26U, 10U};
    out.write(reinterpret_cast<const char*>(signature), sizeof(signature));

    std::vector<unsigned char> ihdr;
    ihdr.reserve(13U);
    appendBigEndian32(ihdr, u32(film.width()));
    appendBigEndian32(ihdr, u32(film.height()));
    ihdr.push_back(8U);
    ihdr.push_back(2U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    ihdr.push_back(0U);
    writePngChunk(out, "IHDR", ihdr);

    const std::vector<unsigned char> scanlines = makePreviewScanlines(film, samplesPerPixel);
    writePngChunk(out, "IDAT", makeStoredZlibStream(scanlines));
    writePngChunk(out, "IEND", {});
}

void writeHdrExr(const std::filesystem::path& path, const Film& film, int samplesPerPixel) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("unable to open hdr output");
    }

    const std::uint32_t magic = 20000630U;
    const std::uint32_t version = 2U;
    writeRaw(out, magic);
    writeRaw(out, version);

    writeAttribute(out, "channels", "chlist", makeChannelsPayload());
    writeAttribute(out, "compression", "compression", makeCompressionPayload());
    writeAttribute(out, "dataWindow", "box2i", makeBox2IPayload(film.width(), film.height()));
    writeAttribute(out, "displayWindow", "box2i", makeBox2IPayload(film.width(), film.height()));
    writeAttribute(out, "lineOrder", "lineOrder", makeLineOrderPayload());
    writeAttribute(out, "pixelAspectRatio", "float", makeFloatPayload(1.0F));
    writeAttribute(out, "screenWindowCenter", "v2f", makeV2FPayload(0.0F, 0.0F));
    writeAttribute(out, "screenWindowWidth", "float", makeFloatPayload(1.0F));
    out.put('\0');

    const auto offsetTableStart = u64(out.tellp());
    const auto lineOffsetTableSize = u64(film.height()) * sizeof(std::uint64_t);
    const std::uint64_t firstLineOffset = offsetTableStart + lineOffsetTableSize;
    const auto lineDataSize = i32(film.width() * 3 * sizeof(float));

    std::uint64_t nextLineOffset = firstLineOffset;
    for (int y = 0; y < film.height(); ++y) {
        writeRaw(out, nextLineOffset);
        nextLineOffset += sizeof(std::int32_t) * 2 + u64(lineDataSize);
    }

    for (int y = 0; y < film.height(); ++y) {
        writeRaw(out, y);
        writeRaw(out, lineDataSize);
        for (int channelIndex = 2; channelIndex >= 0; --channelIndex) {
            for (int x = 0; x < film.width(); ++x) {
                const Color color = normalizedPixel(film, x, y, samplesPerPixel);
                const auto channel = f32(channelIndex == 0 ? color.x : (channelIndex == 1 ? color.y : color.z));
                writeRaw(out, channel);
            }
        }
    }
}

}  // namespace pt
