#pragma once

#include <filesystem>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace test_support {

struct PngImage {
    int width {0};
    int height {0};
    std::vector<unsigned char> rgb;
};

[[noreturn]] inline void fail(const std::string& message) {
    throw std::runtime_error(message);
}

inline void check(bool condition, const std::string& message) {
    if (!condition) {
        fail(message);
    }
}

inline void checkNear(double lhs, double rhs, double eps, const std::string& message) {
    if (std::fabs(lhs - rhs) > eps) {
        fail(message);
    }
}

PngImage readPngRgb8(const std::filesystem::path& path);
std::vector<double> readPngLuminance(const std::filesystem::path& path, int& width, int& height);
std::filesystem::path benchmarkRecord(const std::string& benchmarkId);
std::string readText(const std::filesystem::path& path);
std::string extractJsonString(const std::filesystem::path& path, const std::string& key);
double extractJsonNumber(const std::filesystem::path& path, const std::string& key);
bool extractJsonBool(const std::filesystem::path& path, const std::string& key);
bool containsText(const std::filesystem::path& path, const std::string& needle);
double meanAbsoluteDifference(const std::vector<double>& lhs, const std::vector<double>& rhs);
double litPixelRatio(const std::vector<double>& luminance);
double brightOutlierRatio(const std::vector<double>& luminance);

}  // namespace test_support

#define TEST_CHECK(expr) ::test_support::check((expr), #expr)
#define TEST_CHECK_MSG(expr, msg) ::test_support::check((expr), (msg))
#define TEST_NEAR(lhs, rhs, eps) ::test_support::checkNear((lhs), (rhs), (eps), #lhs " ~= " #rhs)
