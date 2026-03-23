#include "path_tracer/core/film.h"
#include "path_tracer/io/image_writer.h"

#include "../test_support.h"

#include <filesystem>
#include <fstream>
#include <vector>

int main() {
    const std::filesystem::path exrPath = std::filesystem::temp_directory_path() / "path_tracer_exr_writer_test.exr";
    const std::filesystem::path pngPath = std::filesystem::temp_directory_path() / "path_tracer_preview_writer_test.png";
    pt::Film film(2, 1);
    film.addSample(0, 0, pt::Color {1.0, 0.5, 0.25});
    film.addSample(1, 0, pt::Color {0.25, 0.5, 1.0});
    pt::writeHdrExr(exrPath, film, 1);
    pt::writePreviewPng(pngPath, film, 1);

    std::ifstream in(exrPath, std::ios::binary);
    std::vector<unsigned char> header(8);
    in.read(reinterpret_cast<char*>(header.data()), static_cast<std::streamsize>(header.size()));
    TEST_CHECK(in.good());
    TEST_CHECK(header[0] == 0x76);
    TEST_CHECK(header[1] == 0x2f);

    const test_support::PngImage png = test_support::readPngRgb8(pngPath);
    TEST_CHECK(png.width == 2);
    TEST_CHECK(png.height == 1);
    TEST_CHECK(png.rgb.size() == 6U);

    std::filesystem::remove(exrPath);
    std::filesystem::remove(pngPath);
    return 0;
}
