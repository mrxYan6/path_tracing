#pragma once

#include "path_tracer/core/benchmark_record.h"
#include "path_tracer/core/run_manifest.h"

#include <filesystem>

namespace pt {

void writeRunManifest(const std::filesystem::path& path, const RunManifest& manifest);
RunManifest readRunManifest(const std::filesystem::path& path);

void writeBenchmarkRecord(const std::filesystem::path& path, const BenchmarkRecord& record);

}  // namespace pt
