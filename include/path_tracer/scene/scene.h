#pragma once

#include "path_tracer/math/vec3.h"

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace pt {

enum class EmitterEligibility {
    Active,
    RejectedZeroArea,
    RejectedProxy,
};

std::string toString(EmitterEligibility eligibility);

enum class StrategyAvailability {
    Enabled,
    Disabled,
    Fallback,
};

std::string toString(StrategyAvailability availability);

struct Camera {
    int width {512};
    int height {512};
    double fovXDegrees {45.0};
    Point3 eye;
    Point3 lookAt;
    Vec3 up {0.0, 1.0, 0.0};
};

struct LightBinding {
    std::string materialName;
    Color radiance;
};

struct TexCoord {
    double u {0.0};
    double v {0.0};
};

struct TextureImage {
    int width {0};
    int height {0};
    int channels {0};
    bool scalar {false};
    std::vector<double> texels;

    [[nodiscard]] bool empty() const;
    [[nodiscard]] Color sampleColor(const TexCoord& uv) const;
    [[nodiscard]] double sampleScalar(const TexCoord& uv) const;
};

struct Material {
    std::string name;
    Color kd {0.8, 0.8, 0.8};
    Color ks {0.0, 0.0, 0.0};
    double ns {10.0};
    double opacity {1.0};
    double tr {0.0};
    double ni {1.5};
    std::filesystem::path mapKd;
    std::filesystem::path mapD;
    TextureImage mapKdImage;
    TextureImage mapDImage;
    bool emissive {false};
    Color emission {0.0, 0.0, 0.0};
};

struct Triangle {
    Point3 a;
    Point3 b;
    Point3 c;
    Vec3 normal;
    Vec3 na;
    Vec3 nb;
    Vec3 nc;
    TexCoord ta;
    TexCoord tb;
    TexCoord tc;
    bool hasVertexNormals {false};
    bool hasTexCoords {false};
    std::string materialName;
};

struct RejectedEmitter {
    std::string materialName;
    EmitterEligibility eligibility {EmitterEligibility::RejectedZeroArea};
    std::string reason;
    int triangleCount {0};
    double totalArea {0.0};
};

struct SamplableEmitter {
    int emitterId {0};
    std::string materialName;
    Color radiance;
    std::vector<int> triangleIndices;
    double totalArea {0.0};
    double importanceWeight {0.0};
    bool twoSided {false};
    EmitterEligibility eligibility {EmitterEligibility::Active};
    std::string rejectionReason;
};

struct SamplingStrategyState {
    std::string name;
    StrategyAvailability availability {StrategyAvailability::Disabled};
    std::string diagnosticReason;

    [[nodiscard]] bool enabled() const;
    [[nodiscard]] std::string summary() const;
};

struct Scene {
    std::string sceneId;
    std::filesystem::path sceneRoot;
    Camera camera;
    std::vector<Triangle> triangles;
    std::unordered_map<std::string, Material> materials;
    std::vector<LightBinding> lights;
    std::vector<SamplableEmitter> emitters;
    std::vector<RejectedEmitter> rejectedEmitters;
    std::vector<std::filesystem::path> textures;
    bool hasEnvironmentLight {false};
    Color environmentRadiance {0.0, 0.0, 0.0};
    SamplingStrategyState emitterStrategy {"area_emitter", StrategyAvailability::Disabled, ""};
    SamplingStrategyState environmentStrategy {"environment", StrategyAvailability::Disabled, ""};
    SamplingStrategyState emissiveHitStrategy {"emissive_hit", StrategyAvailability::Disabled, ""};

    [[nodiscard]] const Material* findMaterial(const std::string& name) const;
    [[nodiscard]] const SamplableEmitter* findEmitterByMaterial(const std::string& materialName) const;
    [[nodiscard]] int activeEmitterCount() const;
    [[nodiscard]] std::string strategySummary() const;
};

Vec3 faceNormal(const Triangle& triangle);

}  // namespace pt
