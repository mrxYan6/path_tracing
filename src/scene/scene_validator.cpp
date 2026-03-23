#include "path_tracer/scene/scene_validator.h"

#include "path_tracer/io/texture_loader.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace pt {

namespace {

std::filesystem::path resolveSceneXml(const CommandContext& context, RenderRequest& request) {
    if (!request.scenePath.empty()) {
        return request.scenePath;
    }
    request.scenePath = context.repoRoot / "example-scenes-cg25" / "example-scenes-cg25" / request.sceneId / "scene.xml";
    return request.scenePath;
}

struct Bounds3 {
    Point3 min {
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
    };
    Point3 max {
        -std::numeric_limits<double>::max(),
        -std::numeric_limits<double>::max(),
        -std::numeric_limits<double>::max(),
    };
    bool valid {false};
};

void expandBounds(Bounds3& bounds, const Point3& point) {
    bounds.min.x = std::min(bounds.min.x, point.x);
    bounds.min.y = std::min(bounds.min.y, point.y);
    bounds.min.z = std::min(bounds.min.z, point.z);
    bounds.max.x = std::max(bounds.max.x, point.x);
    bounds.max.y = std::max(bounds.max.y, point.y);
    bounds.max.z = std::max(bounds.max.z, point.z);
    bounds.valid = true;
}

void expandBounds(Bounds3& bounds, const Triangle& triangle) {
    expandBounds(bounds, triangle.a);
    expandBounds(bounds, triangle.b);
    expandBounds(bounds, triangle.c);
}

Vec3 boundsExtent(const Bounds3& bounds) {
    if (!bounds.valid) {
        return {};
    }
    return bounds.max - bounds.min;
}

bool isAxisAligned(const Vec3& normal) {
    const Vec3 unit = normalized(normal);
    const double absX = std::abs(unit.x);
    const double absY = std::abs(unit.y);
    const double absZ = std::abs(unit.z);
    const int majorAxes = int(absX > 0.999) + int(absY > 0.999) + int(absZ > 0.999);
    return majorAxes == 1;
}

bool isEnvironmentProxyMaterial(const Scene& scene, const std::string& materialName) {
    std::vector<const Triangle*> emissiveTriangles;
    emissiveTriangles.reserve(scene.triangles.size());
    Bounds3 emissiveBounds;
    Bounds3 sceneBounds;
    for (const Triangle& triangle : scene.triangles) {
        if (triangle.materialName == materialName) {
            emissiveTriangles.push_back(&triangle);
            expandBounds(emissiveBounds, triangle);
        } else {
            expandBounds(sceneBounds, triangle);
        }
    }

    if (emissiveTriangles.size() != 12 || !sceneBounds.valid || !emissiveBounds.valid) {
        return false;
    }

    for (const Triangle* triangle : emissiveTriangles) {
        if (!isAxisAligned(triangle->normal)) {
            return false;
        }
    }

    const Vec3 emissiveExtent = boundsExtent(emissiveBounds);
    const Vec3 sceneExtent = boundsExtent(sceneBounds);
    const double emissiveMax = std::max({emissiveExtent.x, emissiveExtent.y, emissiveExtent.z});
    const double sceneMax = std::max({sceneExtent.x, sceneExtent.y, sceneExtent.z});
    return sceneMax > 0.0 && emissiveMax > sceneMax * 10.0;
}

double triangleArea(const Triangle& triangle) {
    return 0.5 * length(cross(triangle.b - triangle.a, triangle.c - triangle.a));
}

}  // namespace

SamplingStrategyState classifyEmitterStrategy(const Scene& scene) {
    SamplingStrategyState strategy {"area_emitter", StrategyAvailability::Disabled, ""};
    if (scene.activeEmitterCount() > 0) {
        strategy.availability = StrategyAvailability::Enabled;
        strategy.diagnosticReason = std::to_string(scene.activeEmitterCount()) + " active emitters";
        return strategy;
    }

    strategy.availability = scene.hasEnvironmentLight ? StrategyAvailability::Fallback : StrategyAvailability::Disabled;
    strategy.diagnosticReason = scene.hasEnvironmentLight
        ? "no active emitters; falling back to environment sampling"
        : "no active emitters after scene validation";
    return strategy;
}

SamplingStrategyState classifyEnvironmentStrategy(const Scene& scene) {
    SamplingStrategyState strategy {"environment", StrategyAvailability::Disabled, ""};
    if (scene.hasEnvironmentLight) {
        strategy.availability = StrategyAvailability::Enabled;
        strategy.diagnosticReason = "environment radiance available";
        return strategy;
    }

    strategy.availability = StrategyAvailability::Disabled;
    strategy.diagnosticReason = "scene has no environment light";
    return strategy;
}

SamplingStrategyState classifyEmissiveHitStrategy(const Scene& scene) {
    SamplingStrategyState strategy {"emissive_hit", StrategyAvailability::Disabled, ""};
    if (scene.activeEmitterCount() > 0) {
        strategy.availability = StrategyAvailability::Enabled;
        strategy.diagnosticReason = "explicit emitter hits can be MIS-weighted";
        return strategy;
    }
    if (scene.hasEnvironmentLight) {
        strategy.availability = StrategyAvailability::Fallback;
        strategy.diagnosticReason = "environment misses remain MIS-weighted";
        return strategy;
    }

    strategy.availability = StrategyAvailability::Disabled;
    strategy.diagnosticReason = "scene exposes no emissive or environment hit path";
    return strategy;
}

SceneValidationReport validateSceneRequest(const CommandContext& context, RenderRequest& request) {
    SceneValidationReport report;
    report.xmlPath = resolveSceneXml(context, request);
    report.sceneRoot = report.xmlPath.parent_path();
    report.objPath = report.sceneRoot / "scene.obj";
    report.mtlPath = report.sceneRoot / "scene.mtl";
    report.sceneId = request.sceneId.empty() ? report.sceneRoot.filename().string() : request.sceneId;

    if (!std::filesystem::exists(report.xmlPath)) {
        throw std::runtime_error("scene xml not found: " + report.xmlPath.string());
    }
    if (!std::filesystem::exists(report.objPath)) {
        throw std::runtime_error("scene obj not found: " + report.objPath.string());
    }
    if (!std::filesystem::exists(report.mtlPath)) {
        throw std::runtime_error("scene mtl not found: " + report.mtlPath.string());
    }

    report.description = parseSceneDescription(report.xmlPath);
    report.geometry = loadSceneGeometry(report.objPath, report.mtlPath);

    for (const auto& [name, material] : report.geometry.materials) {
        (void)name;
        if (!material.mapKd.empty()) {
            if (!std::filesystem::exists(material.mapKd)) {
                report.warnings.push_back("missing texture asset: " + material.mapKd.string());
            } else if (resolveTextureAssetPath(material.mapKd, TextureUsage::color).empty()) {
                report.warnings.push_back("no portable color texture sidecar found for: " + material.mapKd.string());
            }
        }
        if (!material.mapD.empty()) {
            if (!std::filesystem::exists(material.mapD)) {
                report.warnings.push_back("missing texture asset: " + material.mapD.string());
            } else if (resolveTextureAssetPath(material.mapD, TextureUsage::scalar).empty()) {
                report.warnings.push_back("no portable opacity texture sidecar found for: " + material.mapD.string());
            }
        }
    }
    return report;
}

Scene buildScene(const SceneValidationReport& report) {
    Scene scene;
    scene.sceneId = report.sceneId;
    scene.sceneRoot = report.sceneRoot;
    scene.camera = report.description.camera;
    scene.materials = report.geometry.materials;
    scene.triangles = report.geometry.triangles;
    scene.textures = report.geometry.textures;
    scene.lights = report.description.lights;
    for (auto& [name, material] : scene.materials) {
        (void)name;
        if (!material.mapKd.empty()) {
            const auto resolved = resolveTextureAssetPath(material.mapKd, TextureUsage::color);
            if (!resolved.empty()) {
                material.mapKdImage = loadTextureImage(resolved, TextureUsage::color);
            }
        }
        if (!material.mapD.empty()) {
            const auto resolved = resolveTextureAssetPath(material.mapD, TextureUsage::scalar);
            if (!resolved.empty()) {
                material.mapDImage = loadTextureImage(resolved, TextureUsage::scalar);
            }
        }
    }
    for (const LightBinding& light : scene.lights) {
        auto it = scene.materials.find(light.materialName);
        if (it != scene.materials.end()) {
            it->second.emissive = true;
            it->second.emission = light.radiance;
        }
    }
    std::unordered_set<std::string> proxyMaterials;
    for (const LightBinding& light : scene.lights) {
        if (!isEnvironmentProxyMaterial(scene, light.materialName)) {
            continue;
        }
        proxyMaterials.insert(light.materialName);
        scene.hasEnvironmentLight = true;
        scene.environmentRadiance = light.radiance;
        int triangleCount = 0;
        double totalArea = 0.0;
        for (const Triangle& triangle : scene.triangles) {
            if (triangle.materialName == light.materialName) {
                ++triangleCount;
                totalArea += triangleArea(triangle);
            }
        }
        scene.rejectedEmitters.push_back({
            light.materialName,
            EmitterEligibility::RejectedProxy,
            "environment proxy excluded from explicit area sampling",
            triangleCount,
            totalArea,
        });
        scene.triangles.erase(std::remove_if(scene.triangles.begin(),
                                             scene.triangles.end(),
                                             [&](const Triangle& triangle) {
                                                 return triangle.materialName == light.materialName;
                                             }),
                              scene.triangles.end());
        auto materialIt = scene.materials.find(light.materialName);
        if (materialIt != scene.materials.end()) {
            materialIt->second.emissive = false;
            materialIt->second.emission = {};
        }
    }

    int nextEmitterId = 0;
    for (const LightBinding& light : scene.lights) {
        if (proxyMaterials.contains(light.materialName)) {
            continue;
        }

        SamplableEmitter emitter;
        emitter.emitterId = nextEmitterId++;
        emitter.materialName = light.materialName;
        emitter.radiance = light.radiance;

        for (int triangleIndex = 0; triangleIndex < int(scene.triangles.size()); ++triangleIndex) {
            const Triangle& triangle = scene.triangles[triangleIndex];
            if (triangle.materialName != light.materialName) {
                continue;
            }
            const double area = triangleArea(triangle);
            if (area > 1.0e-12) {
                emitter.triangleIndices.push_back(triangleIndex);
                emitter.totalArea += area;
            }
        }

        if (emitter.totalArea <= 1.0e-12 || emitter.triangleIndices.empty()) {
            scene.rejectedEmitters.push_back({
                light.materialName,
                EmitterEligibility::RejectedZeroArea,
                "emissive geometry has zero effective area",
                int(emitter.triangleIndices.size()),
                emitter.totalArea,
            });
            continue;
        }

        emitter.importanceWeight = emitter.totalArea * std::max(1.0e-6, luminance(light.radiance));
        scene.emitters.push_back(emitter);
    }
    scene.emitterStrategy = classifyEmitterStrategy(scene);
    scene.environmentStrategy = classifyEnvironmentStrategy(scene);
    scene.emissiveHitStrategy = classifyEmissiveHitStrategy(scene);
    return scene;
}

}  // namespace pt
