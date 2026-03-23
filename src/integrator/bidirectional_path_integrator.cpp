#include "path_tracer/integrator/bidirectional_path_integrator.h"

#include "path_tracer/core/progress_reporter.h"
#include "path_tracer/integrator/transport_common.h"
#include "path_tracer/sampling/light_sampler.h"
#include "path_tracer/sampling/mis.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

namespace pt {

namespace {

using transport::BsdfSample;
using transport::CameraFrame;
using transport::SurfaceSample;

struct BdptVertex {
    HitRecord hit;
    SurfaceSample surface;
    Ray incomingRay;
    Color beta;
    double forwardPdf {1.0};
    bool delta {false};
};

bool finiteColor(const Color& color) {
    return std::isfinite(color.x) && std::isfinite(color.y) && std::isfinite(color.z);
}

double connectionWeight(const BdptVertex& cameraVertex, const BdptVertex& lightVertex) {
    const double cameraPdf = cameraVertex.forwardPdf > 0.0 ? cameraVertex.forwardPdf : 1.0;
    const double lightPdf = lightVertex.forwardPdf > 0.0 ? lightVertex.forwardPdf : 1.0;
    return balanceHeuristic(cameraPdf, lightPdf);
}

std::vector<BdptVertex> buildCameraSubpath(const Intersector& intersector,
                                           const Ray& startRay,
                                           int maxDepth,
                                           Rng& rng) {
    std::vector<BdptVertex> vertices;
    Color beta {1.0, 1.0, 1.0};
    Ray ray = startRay;
    double forwardPdf = 1.0;

    for (int depth = 0; depth < maxDepth; ++depth) {
        HitRecord hit;
        if (!intersector.intersect(ray, Interval {}, hit)) {
            break;
        }

        const SurfaceSample surface = transport::evaluateSurface(hit);
        if (!transport::surfacePassesOpacity(surface, rng)) {
            ray.origin = hit.point + ray.direction * transport::kRayEpsilon;
            --depth;
            continue;
        }

        vertices.push_back({hit, surface, ray, beta, forwardPdf, transport::isDeltaSurface(surface)});

        const BsdfSample scatter = transport::sampleSurface(ray, hit, surface, rng);
        if (!scatter.valid) {
            break;
        }

        beta = hadamard(beta, scatter.attenuation);
        if (!finiteColor(beta)) {
            break;
        }
        if (!transport::continuePath(beta, depth, rng)) {
            break;
        }

        ray = scatter.ray;
        forwardPdf = scatter.pdf;
    }

    return vertices;
}

std::vector<BdptVertex> buildLightSubpath(const Intersector& intersector,
                                          const LightSampler& lightSampler,
                                          int maxDepth,
                                          Rng& rng) {
    std::vector<BdptVertex> vertices;
    if (lightSampler.empty()) {
        return vertices;
    }

    const EmitterRaySample lightRay = lightSampler.sampleRay(rng);
    if (!lightRay.valid) {
        return vertices;
    }

    const double cosEmit = std::abs(dot(lightRay.normal, lightRay.direction));
    if (cosEmit <= 0.0 || lightRay.areaPdf <= 0.0 || lightRay.directionPdf <= 0.0) {
        return vertices;
    }

    Color beta = lightRay.radiance * (cosEmit / (lightRay.areaPdf * lightRay.directionPdf));
    Ray ray;
    ray.origin = lightRay.position + lightRay.normal * transport::kRayEpsilon;
    ray.direction = lightRay.direction;
    double forwardPdf = lightRay.directionPdf;

    for (int depth = 0; depth < maxDepth; ++depth) {
        HitRecord hit;
        if (!intersector.intersect(ray, Interval {}, hit)) {
            break;
        }

        const SurfaceSample surface = transport::evaluateSurface(hit);
        if (!transport::surfacePassesOpacity(surface, rng)) {
            ray.origin = hit.point + ray.direction * transport::kRayEpsilon;
            --depth;
            continue;
        }

        vertices.push_back({hit, surface, ray, beta, forwardPdf, transport::isDeltaSurface(surface)});

        const BsdfSample scatter = transport::sampleSurface(ray, hit, surface, rng);
        if (!scatter.valid) {
            break;
        }

        beta = hadamard(beta, scatter.attenuation);
        if (!finiteColor(beta)) {
            break;
        }
        if (!transport::continuePath(beta, depth, rng)) {
            break;
        }

        ray = scatter.ray;
        forwardPdf = scatter.pdf;
    }

    return vertices;
}

Color connectVertices(const Intersector& intersector,
                      const BdptVertex& cameraVertex,
                      const BdptVertex& lightVertex) {
    if (cameraVertex.delta || lightVertex.delta) {
        return {};
    }

    const Vec3 toLightVertex = lightVertex.hit.point - cameraVertex.hit.point;
    const double distanceSquared = lengthSquared(toLightVertex);
    if (distanceSquared <= transport::kRayEpsilon) {
        return {};
    }

    const double distance = std::sqrt(distanceSquared);
    const Vec3 cameraToLight = toLightVertex / distance;
    const Vec3 cameraNormal = dot(cameraVertex.hit.geometricNormal, cameraToLight) >= 0.0
        ? cameraVertex.hit.geometricNormal
        : -cameraVertex.hit.geometricNormal;
    const Vec3 lightNormal = dot(lightVertex.hit.geometricNormal, -cameraToLight) >= 0.0
        ? lightVertex.hit.geometricNormal
        : -lightVertex.hit.geometricNormal;
    const double cosCamera = std::max(0.0, dot(cameraNormal, cameraToLight));
    const double cosLight = std::max(0.0, dot(lightNormal, -cameraToLight));
    if (cosCamera <= 0.0 || cosLight <= 0.0) {
        return {};
    }

    Ray shadowRay;
    shadowRay.origin = cameraVertex.hit.point + cameraVertex.hit.geometricNormal * transport::kRayEpsilon;
    shadowRay.direction = cameraToLight;
    HitRecord occluder;
    if (intersector.intersect(shadowRay, Interval {transport::kRayEpsilon, distance - transport::kRayEpsilon}, occluder)) {
        return {};
    }

    const Vec3 cameraWo = normalized(-cameraVertex.incomingRay.direction);
    const Vec3 lightWo = normalized(-lightVertex.incomingRay.direction);
    const Color cameraBrdf = transport::surfaceBrdf(cameraVertex.surface, cameraNormal, cameraToLight, cameraWo);
    const Color lightBrdf = transport::surfaceBrdf(lightVertex.surface, lightNormal, -cameraToLight, lightWo);
    const double geometry = (cosCamera * cosLight) / distanceSquared;
    const double misWeight = connectionWeight(cameraVertex, lightVertex);
    const Color contribution = hadamard(cameraVertex.beta,
                                        hadamard(cameraBrdf,
                                                 hadamard(lightVertex.beta, lightBrdf)))
        * (geometry * misWeight);
    return finiteColor(contribution) ? contribution : Color {};
}

Color traceBidirectionalContribution(const Intersector& intersector,
                                     const Ray& startRay,
                                     int maxDepth,
                                     Rng& rng,
                                     const LightSampler& lightSampler) {
    if (lightSampler.empty()) {
        return {};
    }

    std::vector<BdptVertex> cameraVertices = buildCameraSubpath(intersector, startRay, maxDepth, rng);
    std::vector<BdptVertex> lightVertices = buildLightSubpath(intersector, lightSampler, maxDepth, rng);
    if (cameraVertices.empty() || lightVertices.empty()) {
        return {};
    }

    Color radiance {};
    for (const BdptVertex& cameraVertex : cameraVertices) {
        for (const BdptVertex& lightVertex : lightVertices) {
            radiance += connectVertices(intersector, cameraVertex, lightVertex);
        }
    }
    return radiance;
}

std::vector<Color> renderScanline(const Scene& scene,
                                  const Intersector& intersector,
                                  const RenderRequest& request,
                                  const CameraFrame& frame,
                                  const LightSampler& lightSampler,
                                  int y) {
    std::vector<Color> row(request.width);
    for (int x = 0; x < request.width; ++x) {
        const std::uint64_t pixelSeedBase = request.seed.value_or(42U)
            + (y * request.width + x) * 1469598103934665603ULL;
        Color pixelRadiance {};
        for (int sample = 0; sample < request.samplesPerPixel; ++sample) {
            Rng pathRng(pixelSeedBase + sample);
            Rng bdptRng((pixelSeedBase + sample) ^ 0x9e3779b97f4a7c15ULL);
            const double u = (x + pathRng.uniform()) / request.width;
            const double v = (request.height - 1 - y + pathRng.uniform()) / request.height;
            const Ray ray = transport::generateRay(frame, u, v);
            // Keep the camera-only estimator active so environment-lit scenes
            // remain compatible even when BDPT cannot build finite light paths.
            pixelRadiance += transport::tracePathSample(intersector,
                                                        scene,
                                                        ray,
                                                        request.maxDepth,
                                                        DirectLightMode::FullMis,
                                                        pathRng,
                                                        lightSampler);
            pixelRadiance += traceBidirectionalContribution(intersector,
                                                            ray,
                                                            request.maxDepth,
                                                            bdptRng,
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

Film BidirectionalPathIntegrator::render(const Scene& scene,
                                         const Intersector& intersector,
                                         const RenderRequest& request,
                                         const RenderExecutionPlan& executionPlan,
                                         ProgressReporter* progress) const {
    Camera camera = scene.camera;
    camera.width = request.width;
    camera.height = request.height;
    const CameraFrame frame = transport::buildCameraFrame(camera);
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
