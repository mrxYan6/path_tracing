#include "path_tracer/cli/compare_command.h"

#include "path_tracer/cli/command_context.h"
#include "path_tracer/core/comparison_manifest.h"
#include "path_tracer/core/run_manifest_writer.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace pt {

namespace {

std::string escapeJson(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (char ch : value) {
        switch (ch) {
        case '\\': escaped += "\\\\"; break;
        case '"': escaped += "\\\""; break;
        case '\n': escaped += "\\n"; break;
        default: escaped += ch; break;
        }
    }
    return escaped;
}

struct PreviewImage {
    int width {0};
    int height {0};
    std::vector<double> luminance;
};

struct PreviewStats {
    double meanLuminance {0.0};
    double litPixelRatio {0.0};
    double brightOutlierRatio {0.0};
};

std::uint32_t readBigEndian32(const std::vector<unsigned char>& bytes, int offset) {
    return (std::uint32_t(bytes[offset]) << 24U)
        | (std::uint32_t(bytes[offset + 1]) << 16U)
        | (std::uint32_t(bytes[offset + 2]) << 8U)
        | std::uint32_t(bytes[offset + 3]);
}

std::uint32_t readLittleEndian16(const std::vector<unsigned char>& bytes, int offset) {
    return std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset + 1]) << 8U);
}

std::vector<unsigned char> inflateStoredBlocks(const std::vector<unsigned char>& compressed) {
    if (compressed.size() < 6) {
        throw std::runtime_error("png payload too small");
    }

    int offset = 2;
    std::vector<unsigned char> raw;
    while (offset + 4 <= int(compressed.size())) {
        const unsigned char blockHeader = compressed[offset++];
        if (((blockHeader >> 1U) & 0x03U) != 0U) {
            throw std::runtime_error("png reader only supports stored deflate blocks");
        }

        const std::uint32_t len = readLittleEndian16(compressed, offset);
        const std::uint32_t nlen = readLittleEndian16(compressed, offset + 2);
        offset += 4;
        if ((len ^ nlen) != 0xFFFFU || offset + int(len) > int(compressed.size())) {
            throw std::runtime_error("png stored block is malformed");
        }
        raw.insert(raw.end(), compressed.begin() + offset, compressed.begin() + offset + int(len));
        offset += int(len);
        if ((blockHeader & 0x01U) != 0U) {
            break;
        }
    }
    return raw;
}

PreviewImage readPreviewImage(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("unable to open preview image: " + path.string());
    }

    const std::vector<unsigned char> bytes {
        std::istreambuf_iterator<char>(in),
        std::istreambuf_iterator<char>()};
    static constexpr unsigned char signature[8] = {137U, 80U, 78U, 71U, 13U, 10U, 26U, 10U};
    if (bytes.size() < sizeof(signature) || !std::equal(bytes.begin(), bytes.begin() + 8, std::begin(signature))) {
        throw std::runtime_error("invalid preview png signature");
    }

    PreviewImage image;
    std::vector<unsigned char> idat;
    int offset = 8;
    while (offset + 8 <= int(bytes.size())) {
        const std::uint32_t length = readBigEndian32(bytes, offset);
        const std::string type(bytes.begin() + offset + 4, bytes.begin() + offset + 8);
        offset += 8;
        if (offset + int(length) + 4 > int(bytes.size())) {
            throw std::runtime_error("png chunk exceeds file size");
        }

        if (type == "IHDR") {
            image.width = int(readBigEndian32(bytes, offset));
            image.height = int(readBigEndian32(bytes, offset + 4));
        } else if (type == "IDAT") {
            idat.insert(idat.end(), bytes.begin() + offset, bytes.begin() + offset + int(length));
        } else if (type == "IEND") {
            break;
        }
        offset += int(length) + 4;
    }

    const std::vector<unsigned char> raw = inflateStoredBlocks(idat);
    const int stride = 1 + image.width * 3;
    image.luminance.reserve(image.width * image.height);
    for (int y = 0; y < image.height; ++y) {
        const int rowOffset = y * stride;
        if (raw[rowOffset] != 0U) {
            throw std::runtime_error("png reader only supports filter type 0");
        }
        for (int x = 0; x < image.width; ++x) {
            const int pixelOffset = rowOffset + 1 + x * 3;
            const double r = raw[pixelOffset] / 255.0;
            const double g = raw[pixelOffset + 1] / 255.0;
            const double b = raw[pixelOffset + 2] / 255.0;
            image.luminance.push_back(0.2126 * r + 0.7152 * g + 0.0722 * b);
        }
    }
    return image;
}

PreviewStats analyzePreview(const std::filesystem::path& path) {
    const PreviewImage image = readPreviewImage(path);
    PreviewStats stats;
    if (image.luminance.empty()) {
        return stats;
    }

    int litPixels = 0;
    int brightPixels = 0;
    for (double value : image.luminance) {
        stats.meanLuminance += value;
        if (value >= 0.05) {
            ++litPixels;
        }
        if (value >= 0.98) {
            ++brightPixels;
        }
    }
    stats.meanLuminance /= double(image.luminance.size());
    stats.litPixelRatio = double(litPixels) / double(image.luminance.size());
    stats.brightOutlierRatio = double(brightPixels) / double(image.luminance.size());
    return stats;
}

double meanAbsoluteDifference(const PreviewImage& lhs, const PreviewImage& rhs) {
    if (lhs.width != rhs.width || lhs.height != rhs.height || lhs.luminance.size() != rhs.luminance.size()) {
        throw std::runtime_error("reference preview dimensions do not match");
    }
    double total = 0.0;
    for (int i = 0; i < std::ssize(lhs.luminance); ++i) {
        total += std::abs(lhs.luminance[i] - rhs.luminance[i]);
    }
    return total / double(lhs.luminance.size());
}

bool sameBudget(const RunManifest& left, const RunManifest& right) {
    return left.sceneId == right.sceneId
        && left.width == right.width
        && left.height == right.height
        && left.samplesPerPixel == right.samplesPerPixel
        && left.maxDepth == right.maxDepth
        && left.seed == right.seed;
}

bool isSupportedComparisonPair(const RunManifest& left, const RunManifest& right) {
    if (left.integratorMode != right.integratorMode) {
        return true;
    }
    if (left.integratorMode != IntegratorMode::Path) {
        return true;
    }
    const bool leftFull = left.directLightMode == DirectLightMode::FullMis;
    const bool rightFull = right.directLightMode == DirectLightMode::FullMis;
    if (!leftFull && !rightFull) {
        return true;
    }
    return left.directLightMode == DirectLightMode::AreaMis && right.directLightMode == DirectLightMode::FullMis;
}

std::string strategySummaryOrFallback(const RunManifest& manifest) {
    if (!manifest.strategySummary.empty()) {
        return manifest.strategySummary;
    }
    return "legacy_" + toString(manifest.directLightMode) + "_manifest";
}

}  // namespace

int runCompareCommand(const CommandContext& context, const std::vector<std::string_view>& args) {
    std::filesystem::path left;
    std::filesystem::path right;
    std::filesystem::path reference;
    for (int i = 0; i < std::ssize(args); ++i) {
        const std::string_view key = args[i];
        if (key == "--left" && i + 1 < std::ssize(args)) {
            left = context.repoRoot / std::string(args[++i]);
        } else if (key == "--right" && i + 1 < std::ssize(args)) {
            right = context.repoRoot / std::string(args[++i]);
        } else if (key == "--reference" && i + 1 < std::ssize(args)) {
            reference = context.repoRoot / std::string(args[++i]);
        } else {
            std::cerr << "invalid compare argument: " << key << '\n';
            return 1;
        }
    }
    if (left.empty() || right.empty()) {
        std::cerr << "left and right manifests are required\n";
        return 1;
    }

    try {
        const RunManifest leftManifest = readRunManifest(left);
        const RunManifest rightManifest = readRunManifest(right);
        if (leftManifest.sceneId != rightManifest.sceneId) {
            std::cerr << "run manifests reference different scenes\n";
            return 2;
        }
        if (!sameBudget(leftManifest, rightManifest)) {
            std::cerr << "run manifests do not share a fixed render budget\n";
            return 2;
        }
        if (!isSupportedComparisonPair(leftManifest, rightManifest)) {
            std::cerr << "path-mode full-mis comparisons must use area-mis on the left and full-mis on the right\n";
            return 2;
        }

        ComparisonManifest comparison;
        comparison.leftRunId = leftManifest.runId;
        comparison.rightRunId = rightManifest.runId;
        comparison.sceneId = leftManifest.sceneId;
        comparison.width = leftManifest.width;
        comparison.height = leftManifest.height;
        comparison.leftSamplesPerPixel = leftManifest.samplesPerPixel;
        comparison.rightSamplesPerPixel = rightManifest.samplesPerPixel;
        comparison.leftMaxDepth = leftManifest.maxDepth;
        comparison.rightMaxDepth = rightManifest.maxDepth;
        comparison.seed = leftManifest.seed;
        comparison.budgetMatch = true;
        comparison.leftIntegratorMode = toString(leftManifest.integratorMode);
        comparison.rightIntegratorMode = toString(rightManifest.integratorMode);
        comparison.leftDirectLightMode = toString(leftManifest.directLightMode);
        comparison.rightDirectLightMode = toString(rightManifest.directLightMode);
        comparison.leftStrategySummary = strategySummaryOrFallback(leftManifest);
        comparison.rightStrategySummary = strategySummaryOrFallback(rightManifest);
        comparison.leftElapsedSeconds = leftManifest.elapsedSeconds;
        comparison.rightElapsedSeconds = rightManifest.elapsedSeconds;
        comparison.runtimeDeltaSeconds = rightManifest.elapsedSeconds - leftManifest.elapsedSeconds;
        comparison.leftManifestPath = std::filesystem::relative(left, context.repoRoot);
        comparison.rightManifestPath = std::filesystem::relative(right, context.repoRoot);
        comparison.leftPreviewPath = std::filesystem::relative(left.parent_path() / "preview.png", context.repoRoot);
        comparison.rightPreviewPath = std::filesystem::relative(right.parent_path() / "preview.png", context.repoRoot);

        const std::filesystem::path leftPreview = left.parent_path() / "preview.png";
        const std::filesystem::path rightPreview = right.parent_path() / "preview.png";
        const bool previewsAvailable = std::filesystem::exists(leftPreview) && std::filesystem::exists(rightPreview);

        bool qualityImproved = false;
        if (previewsAvailable) {
            const PreviewStats leftStats = analyzePreview(leftPreview);
            const PreviewStats rightStats = analyzePreview(rightPreview);

            const bool fewerBrightOutliers = rightStats.brightOutlierRatio <= leftStats.brightOutlierRatio * 1.05 + 1.0e-4;
            const bool moreLitCoverage = rightStats.litPixelRatio >= leftStats.litPixelRatio * 1.05;
            qualityImproved = moreLitCoverage && fewerBrightOutliers;

            comparison.structuredArtifactCheck = fewerBrightOutliers ? "pass" : "review-bright-outliers";
            comparison.qualityDeltaSummary = "left_lit_ratio=" + std::to_string(leftStats.litPixelRatio)
                + " right_lit_ratio=" + std::to_string(rightStats.litPixelRatio)
                + " left_bright_ratio=" + std::to_string(leftStats.brightOutlierRatio)
                + " right_bright_ratio=" + std::to_string(rightStats.brightOutlierRatio)
                + " left_strategy=" + escapeJson(comparison.leftStrategySummary)
                + " right_strategy=" + escapeJson(comparison.rightStrategySummary);

            if (!reference.empty()) {
                const RunManifest referenceManifest = readRunManifest(reference);
                if (referenceManifest.sceneId == comparison.sceneId) {
                    comparison.referenceRunId = referenceManifest.runId;
                    comparison.referenceManifestPath = std::filesystem::relative(reference, context.repoRoot);
                    const std::filesystem::path referencePreview = reference.parent_path() / "preview.png";
                    if (std::filesystem::exists(referencePreview)) {
                        const PreviewImage leftImage = readPreviewImage(leftPreview);
                        const PreviewImage rightImage = readPreviewImage(rightPreview);
                        const PreviewImage referenceImage = readPreviewImage(referencePreview);
                        const double leftMae = meanAbsoluteDifference(leftImage, referenceImage);
                        const double rightMae = meanAbsoluteDifference(rightImage, referenceImage);
                        qualityImproved = rightMae <= leftMae * 0.995 || rightMae <= leftMae + 1.0e-6;
                        comparison.qualityDeltaSummary += " left_reference_mae=" + std::to_string(leftMae)
                            + " right_reference_mae=" + std::to_string(rightMae);
                    }
                }
            }
        } else {
            comparison.structuredArtifactCheck = "preview-missing";
            comparison.qualityDeltaSummary = "preview artifact missing for one or both runs";
        }

        const bool runtimeWithinBudget = leftManifest.elapsedSeconds <= 0.0
            || rightManifest.elapsedSeconds <= leftManifest.elapsedSeconds * 1.15
            || qualityImproved;
        if (!runtimeWithinBudget) {
            comparison.qualityDeltaSummary += " runtime_regression_exceeds_threshold";
        }

        if (!previewsAvailable) {
            comparison.result = "needs_review";
        } else if (comparison.structuredArtifactCheck != "pass") {
            comparison.result = "needs_review";
        } else if (qualityImproved && runtimeWithinBudget) {
            comparison.result = "pass";
        } else if (runtimeWithinBudget) {
            comparison.result = "needs_review";
        } else {
            comparison.result = "fail";
        }

        const std::filesystem::path outputPath = context.outputRoot / "comparisons"
            / (leftManifest.runId + "__vs__" + rightManifest.runId + ".json");
        writeComparisonManifest(outputPath, comparison);
        std::cout << "scene=" << comparison.sceneId
                  << " budget_match=" << (comparison.budgetMatch ? "true" : "false")
                  << " result=" << comparison.result
                  << " runtime_delta_seconds=" << comparison.runtimeDeltaSeconds << '\n';
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 2;
    }
}

}  // namespace pt
