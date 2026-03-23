#include "path_tracer/core/render_request.h"

#include <algorithm>

namespace pt {

namespace {

bool isValidBenchmarkRole(const std::string& value) {
    return value.empty() || value == "baseline" || value == "upgrade" || value == "reference";
}

}  // namespace

std::string toString(IntegratorMode mode) {
    switch (mode) {
    case IntegratorMode::Path: return "path";
    case IntegratorMode::Bdpt: return "bdpt";
    }
    return "path";
}

IntegratorMode integratorModeFromString(const std::string& value) {
    if (value == "path") {
        return IntegratorMode::Path;
    }
    if (value == "bdpt") {
        return IntegratorMode::Bdpt;
    }
    throw std::invalid_argument("unknown integrator mode: " + value);
}

std::string toString(DirectLightMode mode) {
    switch (mode) {
    case DirectLightMode::BsdfOnly: return "bsdf-only";
    case DirectLightMode::AreaMis: return "area-mis";
    case DirectLightMode::FullMis: return "full-mis";
    }
    return "area-mis";
}

DirectLightMode directLightModeFromString(const std::string& value) {
    if (value == "bsdf-only") {
        return DirectLightMode::BsdfOnly;
    }
    if (value == "area-mis") {
        return DirectLightMode::AreaMis;
    }
    if (value == "full-mis") {
        return DirectLightMode::FullMis;
    }
    throw std::invalid_argument("unknown direct light mode: " + value);
}

bool pathResidesWithin(const std::filesystem::path& root, const std::filesystem::path& candidate) {
    const auto normalizedRoot = std::filesystem::absolute(root).lexically_normal();
    const auto normalizedCandidate = std::filesystem::absolute(candidate).lexically_normal();
    auto rootIt = normalizedRoot.begin();
    auto candidateIt = normalizedCandidate.begin();
    for (; rootIt != normalizedRoot.end() && candidateIt != normalizedCandidate.end(); ++rootIt, ++candidateIt) {
        if (*rootIt != *candidateIt) {
            return false;
        }
    }
    return rootIt == normalizedRoot.end();
}

std::vector<std::string> RenderRequest::validate() const {
    std::vector<std::string> errors;
    if (sceneId.empty() && scenePath.empty()) {
        errors.emplace_back("scene identifier or scene path is required");
    }
    if (outputName.empty()) {
        errors.emplace_back("output name is required");
    }
    if (width <= 0 || height <= 0) {
        errors.emplace_back("image dimensions must be positive");
    }
    if (samplesPerPixel <= 0) {
        errors.emplace_back("samples per pixel must be positive");
    }
    if (maxDepth <= 0) {
        errors.emplace_back("max depth must be positive");
    }
    if (requestedThreads.has_value() && requestedThreads.value() <= 0) {
        errors.emplace_back("thread count must be positive");
    }
    if (integratorMode == IntegratorMode::Bdpt && directLightModeExplicit) {
        errors.emplace_back("direct light mode cannot be explicitly set when integrator is bdpt");
    }
    if (!isValidBenchmarkRole(benchmarkRole)) {
        errors.emplace_back("benchmark role must be baseline, upgrade, or reference");
    }
    if (!referenceRunId.empty() && compareGroup.empty()) {
        errors.emplace_back("reference run id requires a compare group");
    }
    return errors;
}

}  // namespace pt
