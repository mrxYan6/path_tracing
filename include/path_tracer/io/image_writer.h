#pragma once

#include "path_tracer/core/film.h"

#include <filesystem>

namespace pt {

void writePreviewPng(const std::filesystem::path& path, const Film& film, int samplesPerPixel);
void writeHdrExr(const std::filesystem::path& path, const Film& film, int samplesPerPixel);

}  // namespace pt
