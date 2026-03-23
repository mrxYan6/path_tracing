#include "path_tracer/integrator/path_integrator.h"

#include "path_tracer/core/progress_reporter.h"
#include "path_tracer/integrator/transport_common.h"
#include "path_tracer/sampling/light_sampler.h"

#include <atomic>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

namespace pt {

namespace {

std::vector<Color> renderScanline(const Scene& scene,
                                  const Intersector& intersector,
                                  const RenderRequest& request,
                                  const transport::CameraFrame& frame,
                                  const LightSampler& lightSampler,
                                  int y) {
    std::vector<Color> row(request.width);
    for (int x = 0; x < request.width; ++x) {
        const std::uint64_t pixelSeedBase = request.seed.value_or(42U)
            + (y * request.width + x) * 1469598103934665603ULL;
        Color pixelRadiance {};
        for (int sample = 0; sample < request.samplesPerPixel; ++sample) {
            Rng rng(pixelSeedBase + sample);
            const double u = (x + rng.uniform()) / request.width;
            const double v = (request.height - 1 - y + rng.uniform()) / request.height;
            const Ray ray = transport::generateRay(frame, u, v);
            pixelRadiance += transport::tracePathSample(intersector,
                                                        scene,
                                                        ray,
                                                        request.maxDepth,
                                                        request.directLightMode,
                                                        rng,
                                                        lightSampler);
        }
        row[x] = pixelRadiance;
    }
    return row;
}

void accumulateScanline(Film& film, int y, const std::vector<Color>& row) {
    for (int x = 0; x < int(row.size()); ++x) {
        film.addSample(x, y, row[x]);
    }
}

}  // namespace

Film PathIntegrator::render(const Scene& scene,
                            const Intersector& intersector,
                            const RenderRequest& request,
                            const RenderExecutionPlan& executionPlan,
                            ProgressReporter* progress) const {
    Camera camera = scene.camera;
    camera.width = request.width;
    camera.height = request.height;
    const transport::CameraFrame frame = transport::buildCameraFrame(camera);
    const LightSampler lightSampler(scene);
    Film film(request.width, request.height);
    if (progress != nullptr) {
        progress->begin(request.height);
    }

    if (!executionPlan.parallel()) {
        for (int y = 0; y < request.height; ++y) {
            accumulateScanline(film, y, renderScanline(scene, intersector, request, frame, lightSampler, y));
            if (progress != nullptr) {
                progress->report(y + 1, request.height);
            }
        }
        return film;
    }

    std::atomic<int> nextRow {0};
    std::atomic<int> completedRows {0};
    std::atomic<bool> cancel {false};
    std::mutex filmMutex;
    std::mutex errorMutex;
    std::exception_ptr workerError;

    auto worker = [&]() {
        while (!cancel.load()) {
            const int y = nextRow.fetch_add(1);
            if (y >= request.height) {
                return;
            }

            try {
                const auto row = renderScanline(scene, intersector, request, frame, lightSampler, y);
                {
                    const std::lock_guard<std::mutex> filmLock(filmMutex);
                    accumulateScanline(film, y, row);
                }
                const int done = completedRows.fetch_add(1) + 1;
                if (progress != nullptr) {
                    progress->report(done, request.height);
                }
            } catch (...) {
                cancel.store(true);
                const std::lock_guard<std::mutex> errorLock(errorMutex);
                if (!workerError) {
                    workerError = std::current_exception();
                }
                return;
            }
        }
    };

    std::vector<std::thread> workers;
    workers.reserve(executionPlan.effectiveThreads);
    for (int workerIndex = 0; workerIndex < executionPlan.effectiveThreads; ++workerIndex) {
        workers.emplace_back(worker);
    }
    for (std::thread& workerThread : workers) {
        workerThread.join();
    }
    if (workerError) {
        std::rethrow_exception(workerError);
    }

    return film;
}

}  // namespace pt
