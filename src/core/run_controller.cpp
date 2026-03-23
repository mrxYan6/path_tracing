#include "path_tracer/core/run_controller.h"

#include "path_tracer/accel/bvh.h"
#include "path_tracer/core/benchmark_record.h"
#include "path_tracer/core/render_execution.h"
#include "path_tracer/core/progress_reporter.h"
#include "path_tracer/core/renderer.h"
#include "path_tracer/core/run_manifest_writer.h"
#include "path_tracer/io/image_writer.h"
#include "path_tracer/scene/scene_validator.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace pt {

namespace {

std::string currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm tm {};
#if defined(_WIN32)
    gmtime_s(&tm, &nowTime);
#else
    gmtime_r(&nowTime, &tm);
#endif
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

std::string resolveBdptSupportLevel(const Scene& scene, IntegratorMode integratorMode) {
    if (integratorMode != IntegratorMode::Bdpt) {
        return "path";
    }
    if (scene.activeEmitterCount() > 0) {
        return "full";
    }
    if (scene.hasEnvironmentLight) {
        return "camera_only_environment";
    }
    return "rejected";
}

std::string resolveConnectionSummary(const Scene& scene, IntegratorMode integratorMode) {
    if (integratorMode != IntegratorMode::Bdpt) {
        return "none";
    }
    if (scene.activeEmitterCount() > 0) {
        return "bdpt(balance(camera_forward_pdf,light_forward_pdf)+finite_emitter_light_subpaths)";
    }
    if (scene.hasEnvironmentLight) {
        return "bdpt(camera_subpaths_only+environment_escape_compatibility)";
    }
    return "bdpt(unavailable)";
}

std::string benchmarkIdFor(const RenderRequest& request, const Scene& scene) {
    std::string id = scene.sceneId + "__" + std::to_string(request.width) + "x" + std::to_string(request.height)
        + "__" + std::to_string(request.samplesPerPixel) + "spp__" + toString(request.integratorMode);
    if (request.integratorMode == IntegratorMode::Path) {
        id += "__" + toString(request.directLightMode);
    }
    return id;
}

}  // namespace

int RunController::execute(const CommandContext& context, RenderRequest request) const {
    if (request.outputDir.empty()) {
        request.outputDir = context.outputRoot / "runs" / request.outputName;
    }
    if (request.tempDir.empty()) {
        request.tempDir = context.tempRoot / request.outputName / "scratch";
    }

    const auto validationErrors = request.validate();
    if (!validationErrors.empty()) {
        std::cerr << validationErrors.front() << '\n';
        return 1;
    }
    if (!pathResidesWithin(context.outputRoot, request.outputDir) || !pathResidesWithin(context.tempRoot, request.tempDir)) {
        std::cerr << "output or temp path escapes repository roots\n";
        return 1;
    }
    const RenderExecutionPlan executionPlan = resolveRenderExecution(request);

    std::filesystem::create_directories(request.outputDir);
    std::filesystem::create_directories(request.tempDir);
    std::ofstream debugLog(request.outputDir / "debug.log");
    debugLog << "validating render request\n";

    RunManifest manifest;
    manifest.runId = request.outputName;
    manifest.outputName = request.outputName;
    manifest.status = RunStatus::Validating;
    manifest.width = request.width;
    manifest.height = request.height;
    manifest.samplesPerPixel = request.samplesPerPixel;
    manifest.maxDepth = request.maxDepth;
    manifest.seed = request.seed;
    manifest.compareGroup = request.compareGroup;
    manifest.integratorMode = request.integratorMode;
    manifest.directLightMode = request.directLightMode;
    manifest.startedAt = currentTimestamp();
    manifest.hardwareLabel = context.hardwareLabel;
    manifest.threadConfiguration = executionPlan.threadConfigurationLabel;

    const auto started = std::chrono::steady_clock::now();
    try {
        const SceneValidationReport report = validateSceneRequest(context, request);
        manifest.sceneId = report.sceneId;
        for (const std::string& warning : report.warnings) {
            debugLog << "warning: " << warning << '\n';
        }

        const Scene scene = buildScene(report);
        manifest.supportLevel = resolveBdptSupportLevel(scene, request.integratorMode);
        manifest.eligibleEmitterCount = scene.activeEmitterCount();
        manifest.rejectedEmitterCount = int(scene.rejectedEmitters.size());
        manifest.strategySummary = scene.strategySummary();
        manifest.connectionStrategySummary = resolveConnectionSummary(scene, request.integratorMode);
        manifest.emitterStrategySummary = scene.emitterStrategy.summary();
        manifest.environmentStrategySummary = scene.environmentStrategy.summary();
        manifest.emissiveHitStrategySummary = scene.emissiveHitStrategy.summary();
        manifest.diagnostics = manifest.strategySummary + " support_level=" + manifest.supportLevel;
        for (const RejectedEmitter& emitter : scene.rejectedEmitters) {
            manifest.rejectedEmitters.push_back({
                emitter.materialName,
                emitter.reason,
                emitter.triangleCount,
                emitter.totalArea,
            });
        }
        manifest.status = RunStatus::Rendering;
        debugLog << "loaded scene with " << scene.triangles.size() << " triangles\n";
        debugLog << "integrator_mode=" << toString(request.integratorMode)
                 << " direct_light_mode=" << toString(request.directLightMode)
                 << " thread_configuration=" << manifest.threadConfiguration
                 << " support_level=" << manifest.supportLevel
                 << " eligible_emitters=" << manifest.eligibleEmitterCount
                 << " rejected_emitters=" << manifest.rejectedEmitterCount
                 << " strategy_summary=\"" << manifest.strategySummary << "\""
                 << " connection_strategy_summary=\"" << manifest.connectionStrategySummary << "\"\n";
        for (const RejectedEmitter& emitter : scene.rejectedEmitters) {
            debugLog << "rejected_emitter material=" << emitter.materialName
                     << " reason=" << emitter.reason << '\n';
        }

        if (request.integratorMode == IntegratorMode::Bdpt && manifest.supportLevel == "rejected") {
            throw std::runtime_error("bdpt requires at least one active emitter or environment light");
        }

        ProgressReporter progress(&std::cerr, &debugLog);
        Bvh bvh(scene);
        Renderer renderer;
        const Film film = renderer.render(scene, bvh, request, &progress);
        progress.finish();

        const std::filesystem::path hdrPath = request.outputDir / "final.exr";
        const std::filesystem::path previewPath = request.outputDir / "preview.png";
        writeHdrExr(hdrPath, film, request.samplesPerPixel);
        if (request.previewEnabled) {
            writePreviewPng(previewPath, film, request.samplesPerPixel);
        }

        manifest.status = RunStatus::Succeeded;
        manifest.completedAt = currentTimestamp();
        const auto finished = std::chrono::steady_clock::now();
        manifest.elapsedSeconds = std::chrono::duration<double>(finished - started).count();
        manifest.artifacts.push_back({"hdr_image", std::filesystem::relative(hdrPath, context.repoRoot)});
        if (request.previewEnabled) {
            manifest.artifacts.push_back({"preview_image", std::filesystem::relative(previewPath, context.repoRoot)});
        }
        manifest.artifacts.push_back({"debug_log", std::filesystem::relative(request.outputDir / "debug.log", context.repoRoot)});
        writeRunManifest(request.outputDir / "run.json", manifest);

        BenchmarkRecord benchmark;
        benchmark.benchmarkId = benchmarkIdFor(request, scene);
        benchmark.sceneId = scene.sceneId;
        benchmark.role = request.benchmarkRole.empty()
            ? (request.compareGroup.empty()
                   ? "standalone"
                   : (request.integratorMode == IntegratorMode::Bdpt
                          ? "upgrade"
                          : (request.directLightMode == DirectLightMode::FullMis ? "upgrade" : "baseline")))
            : request.benchmarkRole;
        benchmark.integratorMode = toString(request.integratorMode);
        benchmark.directLightMode = toString(request.directLightMode);
        benchmark.referenceRunId = request.referenceRunId;
        benchmark.hardwareLabel = context.hardwareLabel;
        benchmark.threadConfiguration = manifest.threadConfiguration;
        benchmark.supportLevel = manifest.supportLevel;
        benchmark.strategySummary = manifest.strategySummary;
        benchmark.pairedRunId = request.referenceRunId;
        benchmark.pairedRole = request.benchmarkRole;
        benchmark.elapsedSeconds = manifest.elapsedSeconds;
        benchmark.width = request.width;
        benchmark.height = request.height;
        benchmark.samplesPerPixel = request.samplesPerPixel;
        benchmark.maxDepth = request.maxDepth;
        benchmark.budgetMatch = true;
        benchmark.notes = request.compareGroup.empty()
            ? ("standalone render integrator=" + toString(request.integratorMode))
            : ("compare-group=" + request.compareGroup + " integrator=" + toString(request.integratorMode));
        if (!request.referenceRunId.empty()) {
            benchmark.notes += " reference_run_id=" + request.referenceRunId;
        }
        writeBenchmarkRecord(context.outputRoot / "benchmarks" / (benchmark.benchmarkId + ".json"), benchmark);
        debugLog << "completed render\n";
        return 0;
    } catch (const std::exception& ex) {
        manifest.status = RunStatus::Failed;
        manifest.completedAt = currentTimestamp();
        manifest.errorSummary = ex.what();
        manifest.diagnostics = ex.what();
        manifest.elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        writeRunManifest(request.outputDir / "run.json", manifest);
        debugLog << "error: " << ex.what() << '\n';
        std::cerr << ex.what() << '\n';
        return 2;
    }
}

}  // namespace pt
