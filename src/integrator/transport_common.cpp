#include "path_tracer/integrator/transport_common.h"

#include "path_tracer/materials/specular_bsdf.h"
#include "path_tracer/sampling/environment_sampler.h"
#include "path_tracer/sampling/mis.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace pt::transport {

namespace {

Vec3 samplePhongLobe(const Vec3& axis, double exponent, Rng& rng) {
    const double u1 = rng.uniform();
    const double u2 = rng.uniform();
    const double cosTheta = std::pow(u1, 1.0 / (exponent + 1.0));
    const double sinTheta = std::sqrt(std::max(0.0, 1.0 - cosTheta * cosTheta));
    const double phi = 2.0 * std::numbers::pi * u2;
    return toWorld({
        sinTheta * std::cos(phi),
        sinTheta * std::sin(phi),
        cosTheta,
    }, axis);
}

double diffusePdf(double cosTheta) {
    return cosTheta <= 0.0 ? 0.0 : cosTheta / std::numbers::pi;
}

double phongPdf(double cosAlpha, double exponent) {
    if (cosAlpha <= 0.0) {
        return 0.0;
    }
    return (exponent + 1.0) * std::pow(cosAlpha, exponent) / (2.0 * std::numbers::pi);
}

double specularSelectionProbability(const SurfaceSample& surface) {
    const double diffuseWeight = luminance(surface.kd);
    const double specularWeight = luminance(surface.ks);
    const double totalWeight = diffuseWeight + specularWeight;
    if (totalWeight <= 1.0e-6) {
        return 0.0;
    }
    return std::clamp(specularWeight / totalWeight, 0.0, 1.0);
}

Color estimateDirectLighting(const Intersector& intersector,
                             const HitRecord& hit,
                             const Ray& incomingRay,
                             const Color& throughput,
                             const SurfaceSample& surface,
                             Rng& rng,
                             const LightSampler& lightSampler) {
    if (lightSampler.empty()) {
        return {};
    }

    const LightSample light = lightSampler.sample(hit.point, rng);
    if (!light.valid || light.solidAnglePdf <= 0.0 || light.triangle == nullptr) {
        return {};
    }

    const Vec3 toLight = light.position - hit.point;
    const double distanceSquared = lengthSquared(toLight);
    if (distanceSquared <= kRayEpsilon) {
        return {};
    }

    const double distance = std::sqrt(distanceSquared);
    const Vec3 directionToLight = toLight / distance;
    const double cosSurface = dot(hit.normal, directionToLight);
    const double cosLight = std::abs(dot(light.normal, -directionToLight));
    if (cosSurface <= 0.0 || cosLight <= 0.0) {
        return {};
    }

    HitRecord occluder;
    Ray shadowRay;
    shadowRay.origin = hit.point + hit.geometricNormal * kRayEpsilon;
    shadowRay.direction = directionToLight;
    if (intersector.intersect(shadowRay, Interval {kRayEpsilon, distance - kRayEpsilon}, occluder)) {
        return {};
    }

    const Vec3 wo = normalized(-incomingRay.direction);
    const Color brdf = surfaceBrdf(surface, hit.normal, directionToLight, wo);
    const double bsdfPdf = surfacePdf(surface, hit.normal, directionToLight, wo);
    const double misWeight = balanceHeuristic(light.solidAnglePdf, bsdfPdf);
    return hadamard(throughput, hadamard(brdf, light.radiance)) * (cosSurface * misWeight / light.solidAnglePdf);
}

Color estimateEnvironmentLighting(const Intersector& intersector,
                                  const Scene& scene,
                                  const HitRecord& hit,
                                  const Ray& incomingRay,
                                  const Color& throughput,
                                  const SurfaceSample& surface,
                                  Rng& rng) {
    if (!scene.hasEnvironmentLight) {
        return {};
    }

    const BsdfSample envSample = sampleSurface(incomingRay, hit, surface, rng);
    if (!envSample.valid || envSample.delta) {
        return {};
    }

    HitRecord occluder;
    if (intersector.intersect(envSample.ray, Interval {}, occluder)) {
        return {};
    }

    return hadamard(throughput, hadamard(envSample.attenuation, scene.environmentRadiance));
}

Color estimateEnvironmentLightingFullMis(const Intersector& intersector,
                                         const Scene& scene,
                                         const HitRecord& hit,
                                         const Ray& incomingRay,
                                         const Color& throughput,
                                         const SurfaceSample& surface,
                                         Rng& rng,
                                         const EnvironmentSampler& environmentSampler) {
    if (!scene.hasEnvironmentLight) {
        return {};
    }

    const EnvironmentSample envSample = environmentSampler.sample(hit.normal, rng);
    if (!envSample.valid || envSample.solidAnglePdf <= 0.0) {
        return {};
    }

    Ray shadowRay;
    shadowRay.origin = hit.point + hit.geometricNormal * kRayEpsilon;
    shadowRay.direction = envSample.direction;

    HitRecord occluder;
    if (intersector.intersect(shadowRay, Interval {kRayEpsilon, std::numeric_limits<double>::max()}, occluder)) {
        return {};
    }

    const Vec3 wo = normalized(-incomingRay.direction);
    const double cosSurface = std::max(0.0, dot(hit.normal, envSample.direction));
    if (cosSurface <= 0.0) {
        return {};
    }

    const Color brdf = surfaceBrdf(surface, hit.normal, envSample.direction, wo);
    const double bsdfPdf = surfacePdf(surface, hit.normal, envSample.direction, wo);
    const double misWeight = balanceHeuristic(envSample.solidAnglePdf, bsdfPdf);
    return hadamard(throughput, hadamard(brdf, scene.environmentRadiance))
        * (cosSurface * misWeight / envSample.solidAnglePdf);
}

bool finiteColor(const Color& color) {
    return std::isfinite(color.x) && std::isfinite(color.y) && std::isfinite(color.z);
}

}  // namespace

CameraFrame buildCameraFrame(const Camera& camera) {
    const double aspect = double(camera.width) / camera.height;
    const double theta = camera.fovXDegrees * std::numbers::pi / 180.0;
    const double viewportWidth = 2.0 * std::tan(theta * 0.5);
    const double viewportHeight = viewportWidth / aspect;

    const Vec3 forward = normalized(camera.lookAt - camera.eye);
    const Vec3 right = normalized(cross(forward, camera.up));
    const Vec3 up = normalized(cross(right, forward));

    CameraFrame frame;
    frame.origin = camera.eye;
    frame.horizontal = viewportWidth * right;
    frame.vertical = viewportHeight * up;
    frame.lowerLeft = frame.origin + forward - frame.horizontal * 0.5 - frame.vertical * 0.5;
    return frame;
}

Ray generateRay(const CameraFrame& frame, double u, double v) {
    Ray ray;
    ray.origin = frame.origin;
    ray.direction = normalized(frame.lowerLeft + u * frame.horizontal + v * frame.vertical - frame.origin);
    return ray;
}

Vec3 buildTangent(const Vec3& normal) {
    const Vec3 helper = std::abs(normal.z) < 0.999 ? Vec3 {0.0, 0.0, 1.0} : Vec3 {1.0, 0.0, 0.0};
    return normalized(cross(helper, normal));
}

Vec3 toWorld(const Vec3& local, const Vec3& normal) {
    const Vec3 tangent = buildTangent(normal);
    const Vec3 bitangent = cross(normal, tangent);
    return normalized(local.x * tangent + local.y * bitangent + local.z * normal);
}

Vec3 sampleCosineHemisphere(Rng& rng) {
    const double u1 = rng.uniform();
    const double u2 = rng.uniform();
    const double radius = std::sqrt(u1);
    const double phi = 2.0 * std::numbers::pi * u2;
    return {
        radius * std::cos(phi),
        radius * std::sin(phi),
        std::sqrt(std::max(0.0, 1.0 - u1)),
    };
}

SurfaceSample evaluateSurface(const HitRecord& hit) {
    const Material& material = *hit.material;
    SurfaceSample sample;
    sample.kd = material.kd;
    sample.ks = material.ks;
    sample.ns = material.ns;
    sample.opacity = material.opacity;
    sample.tr = material.tr;
    sample.ni = material.ni;
    sample.emissive = material.emissive;
    sample.emission = material.emission;
    if (!material.mapKd.empty() && !material.mapKdImage.empty()) {
        sample.kd = material.mapKdImage.sampleColor(hit.texCoord);
    }
    if (!material.mapD.empty() && !material.mapDImage.empty()) {
        sample.opacity *= material.mapDImage.sampleScalar(hit.texCoord);
    }
    return sample;
}

bool surfacePassesOpacity(const SurfaceSample& surface, Rng& rng) {
    return surface.opacity >= 1.0 || rng.uniform() <= std::clamp(surface.opacity, 0.0, 1.0);
}

bool isDielectric(const SurfaceSample& surface) {
    return surface.tr > 0.0;
}

bool isDeltaMirror(const SurfaceSample& surface) {
    return !isDielectric(surface)
        && luminance(surface.ks) > 1.0e-6
        && surface.ns >= 5000.0
        && luminance(surface.kd) < 1.0e-4;
}

bool isDeltaSurface(const SurfaceSample& surface) {
    return isDielectric(surface) || isDeltaMirror(surface);
}

Color surfaceBrdf(const SurfaceSample& surface, const Vec3& normal, const Vec3& wi, const Vec3& wo) {
    const double cosTheta = std::max(0.0, dot(normal, wi));
    if (cosTheta <= 0.0) {
        return {};
    }

    Color brdf = surface.kd / std::numbers::pi;
    if (luminance(surface.ks) <= 1.0e-6) {
        return brdf;
    }

    const Vec3 reflection = normalized(2.0 * dot(normal, wo) * normal - wo);
    const double cosAlpha = std::max(0.0, dot(reflection, wi));
    if (cosAlpha > 0.0) {
        const double normalization = (surface.ns + 2.0) / (2.0 * std::numbers::pi);
        brdf += surface.ks * (normalization * std::pow(cosAlpha, std::max(1.0, surface.ns)));
    }
    return brdf;
}

double surfacePdf(const SurfaceSample& surface, const Vec3& normal, const Vec3& wi, const Vec3& wo) {
    if (isDeltaSurface(surface)) {
        return 0.0;
    }

    const double diffuseProbability = 1.0 - specularSelectionProbability(surface);
    const double specularProbability = 1.0 - diffuseProbability;
    double pdf = 0.0;
    if (diffuseProbability > 0.0) {
        pdf += diffuseProbability * diffusePdf(std::max(0.0, dot(normal, wi)));
    }
    if (specularProbability > 0.0) {
        const Vec3 reflection = normalized(2.0 * dot(normal, wo) * normal - wo);
        pdf += specularProbability * phongPdf(std::max(0.0, dot(reflection, wi)), std::max(1.0, surface.ns));
    }
    return pdf;
}

BsdfSample sampleSurface(const Ray& incoming, const HitRecord& hit, const SurfaceSample& surface, Rng& rng) {
    BsdfSample sample;
    sample.delta = isDeltaSurface(surface);

    if (sample.delta) {
        SpecularBsdf specular;
        const auto specularScatter = specular.scatter(incoming, hit, rng);
        sample.ray = specularScatter.ray;
        sample.attenuation = specularScatter.attenuation;
        sample.pdf = 1.0;
        sample.valid = specularScatter.valid;
        return sample;
    }

    const Vec3 wo = normalized(-incoming.direction);
    const double diffuseProbability = 1.0 - specularSelectionProbability(surface);
    const bool sampleSpecular = diffuseProbability < 1.0 && rng.uniform() > diffuseProbability;

    Vec3 wi;
    double pdf = 0.0;
    const double specularProbability = 1.0 - diffuseProbability;
    if (sampleSpecular) {
        const Vec3 reflection = normalized(2.0 * dot(hit.normal, wo) * hit.normal - wo);
        wi = samplePhongLobe(reflection, std::max(1.0, surface.ns), rng);
        if (dot(hit.normal, wi) <= 0.0) {
            return sample;
        }
        pdf += specularProbability * phongPdf(std::max(0.0, dot(reflection, wi)), std::max(1.0, surface.ns));
        if (diffuseProbability > 0.0) {
            pdf += diffuseProbability * diffusePdf(std::max(0.0, dot(hit.normal, wi)));
        }
    } else {
        wi = toWorld(sampleCosineHemisphere(rng), hit.normal);
        pdf += diffuseProbability * diffusePdf(std::max(0.0, dot(hit.normal, wi)));
        if (specularProbability > 0.0) {
            const Vec3 reflection = normalized(2.0 * dot(hit.normal, wo) * hit.normal - wo);
            pdf += specularProbability * phongPdf(std::max(0.0, dot(reflection, wi)), std::max(1.0, surface.ns));
        }
    }

    if (pdf <= 1.0e-9) {
        return sample;
    }

    const double cosTheta = std::max(0.0, dot(hit.normal, wi));
    if (cosTheta <= 0.0) {
        return sample;
    }

    sample.ray.origin = hit.point + hit.geometricNormal * kRayEpsilon;
    sample.ray.direction = wi;
    sample.attenuation = surfaceBrdf(surface, hit.normal, wi, wo) * (cosTheta / pdf);
    sample.pdf = pdf;
    sample.valid = true;
    return sample;
}

bool continuePath(Color& throughput, int depth, Rng& rng) {
    if (depth < 3) {
        return true;
    }
    const double continueProbability = std::clamp(luminance(throughput), 0.1, 0.95);
    if (rng.uniform() > continueProbability) {
        return false;
    }
    throughput /= continueProbability;
    return true;
}

Color tracePathSample(const Intersector& intersector,
                      const Scene& scene,
                      const Ray& startRay,
                      int maxDepth,
                      DirectLightMode directLightMode,
                      Rng& rng,
                      const LightSampler& lightSampler) {
    EnvironmentSampler environmentSampler;

    Color throughput {1.0, 1.0, 1.0};
    Color radiance {};
    Ray ray = startRay;
    bool previousScatterWasSpecular = true;
    double previousBsdfPdf = 0.0;
    double previousEnvironmentPdf = 0.0;
    bool previousEnvironmentStrategyActive = false;

    for (int depth = 0; depth < maxDepth; ++depth) {
        HitRecord hit;
        if (!intersector.intersect(ray, Interval {}, hit)) {
            if (scene.hasEnvironmentLight) {
                double misWeight = 1.0;
                if (directLightMode == DirectLightMode::FullMis
                    && previousEnvironmentStrategyActive
                    && !previousScatterWasSpecular) {
                    misWeight = balanceHeuristic(previousBsdfPdf, previousEnvironmentPdf);
                }
                radiance += hadamard(throughput, scene.environmentRadiance) * misWeight;
            }
            break;
        }

        const SurfaceSample surface = evaluateSurface(hit);
        if (!surfacePassesOpacity(surface, rng)) {
            ray.origin = hit.point + ray.direction * kRayEpsilon;
            --depth;
            previousScatterWasSpecular = true;
            previousEnvironmentStrategyActive = false;
            previousEnvironmentPdf = 0.0;
            continue;
        }

        const bool deltaSurface = isDeltaSurface(surface);
        if (surface.emissive) {
            if (directLightMode == DirectLightMode::BsdfOnly || depth == 0 || previousScatterWasSpecular) {
                radiance += hadamard(throughput, surface.emission);
            } else {
                const double lightPdf = lightSampler.canSampleTriangle(hit.triangleIndex) ? lightSampler.pdf(ray.origin, hit) : 0.0;
                const double misWeight = balanceHeuristic(previousBsdfPdf, lightPdf);
                radiance += hadamard(throughput, surface.emission) * misWeight;
            }
        }

        if (directLightMode == DirectLightMode::AreaMis && !deltaSurface) {
            radiance += estimateDirectLighting(intersector, hit, ray, throughput, surface, rng, lightSampler);
            radiance += estimateEnvironmentLighting(intersector, scene, hit, ray, throughput, surface, rng);
        } else if (directLightMode == DirectLightMode::FullMis && !deltaSurface) {
            radiance += estimateDirectLighting(intersector, hit, ray, throughput, surface, rng, lightSampler);
            radiance += estimateEnvironmentLightingFullMis(intersector,
                                                           scene,
                                                           hit,
                                                           ray,
                                                           throughput,
                                                           surface,
                                                           rng,
                                                           environmentSampler);
        }

        const BsdfSample scatter = sampleSurface(ray, hit, surface, rng);
        if (!scatter.valid) {
            break;
        }

        throughput = hadamard(throughput, scatter.attenuation);
        if (!finiteColor(throughput)) {
            break;
        }

        ray = scatter.ray;
        previousScatterWasSpecular = deltaSurface;
        previousBsdfPdf = scatter.pdf;
        previousEnvironmentStrategyActive = !deltaSurface && scene.environmentStrategy.enabled();
        previousEnvironmentPdf = previousEnvironmentStrategyActive
            ? environmentSampler.pdf(hit.normal, scatter.ray.direction)
            : 0.0;

        if (!continuePath(throughput, depth, rng)) {
            break;
        }
    }

    return radiance;
}

}  // namespace pt::transport
