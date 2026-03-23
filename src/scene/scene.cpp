#include "path_tracer/scene/scene.h"

#include <algorithm>
#include <cmath>

namespace pt {

namespace {

constexpr double kDefaultOpacity = 1.0;

double wrapUv(double value) {
    const double wrapped = value - std::floor(value);
    return wrapped < 0.0 ? wrapped + 1.0 : wrapped;
}

double sampleChannel(const TextureImage& image, int x, int y, int channel) {
    const int clampedX = std::clamp(x, 0, image.width - 1);
    const int clampedY = std::clamp(y, 0, image.height - 1);
    const int offset = (clampedY * image.width + clampedX) * image.channels;
    if (image.channels == 1) {
        return image.texels[offset];
    }
    return image.texels[offset + channel];
}

double bilerp(double c00, double c10, double c01, double c11, double tx, double ty) {
    const double c0 = c00 + (c10 - c00) * tx;
    const double c1 = c01 + (c11 - c01) * tx;
    return c0 + (c1 - c0) * ty;
}

}  // namespace

std::string toString(EmitterEligibility eligibility) {
    switch (eligibility) {
    case EmitterEligibility::Active: return "active";
    case EmitterEligibility::RejectedZeroArea: return "rejected_zero_area";
    case EmitterEligibility::RejectedProxy: return "rejected_proxy";
    }
    return "rejected_zero_area";
}

std::string toString(StrategyAvailability availability) {
    switch (availability) {
    case StrategyAvailability::Enabled: return "enabled";
    case StrategyAvailability::Disabled: return "disabled";
    case StrategyAvailability::Fallback: return "fallback";
    }
    return "disabled";
}

bool SamplingStrategyState::enabled() const {
    return availability == StrategyAvailability::Enabled || availability == StrategyAvailability::Fallback;
}

std::string SamplingStrategyState::summary() const {
    std::string value = name + "=" + toString(availability);
    if (!diagnosticReason.empty()) {
        value += "(" + diagnosticReason + ")";
    }
    return value;
}

bool TextureImage::empty() const {
    return width <= 0 || height <= 0 || channels <= 0 || texels.empty();
}

Color TextureImage::sampleColor(const TexCoord& uv) const {
    if (empty()) {
        return {1.0, 1.0, 1.0};
    }

    const double wrappedU = wrapUv(uv.u);
    const double wrappedV = wrapUv(uv.v);
    const double x = wrappedU * (width - 1);
    const double y = (1.0 - wrappedV) * (height - 1);
    const int x0 = int(std::floor(x));
    const int y0 = int(std::floor(y));
    const int x1 = std::min(x0 + 1, width - 1);
    const int y1 = std::min(y0 + 1, height - 1);
    const double tx = x - x0;
    const double ty = y - y0;

    if (channels == 1) {
        const double value = bilerp(sampleChannel(*this, x0, y0, 0),
                                    sampleChannel(*this, x1, y0, 0),
                                    sampleChannel(*this, x0, y1, 0),
                                    sampleChannel(*this, x1, y1, 0),
                                    tx,
                                    ty);
        return {value, value, value};
    }

    return {
        bilerp(sampleChannel(*this, x0, y0, 0),
               sampleChannel(*this, x1, y0, 0),
               sampleChannel(*this, x0, y1, 0),
               sampleChannel(*this, x1, y1, 0),
               tx,
               ty),
        bilerp(sampleChannel(*this, x0, y0, 1),
               sampleChannel(*this, x1, y0, 1),
               sampleChannel(*this, x0, y1, 1),
               sampleChannel(*this, x1, y1, 1),
               tx,
               ty),
        bilerp(sampleChannel(*this, x0, y0, 2),
               sampleChannel(*this, x1, y0, 2),
               sampleChannel(*this, x0, y1, 2),
               sampleChannel(*this, x1, y1, 2),
               tx,
               ty),
    };
}

double TextureImage::sampleScalar(const TexCoord& uv) const {
    if (empty()) {
        return kDefaultOpacity;
    }

    const double wrappedU = wrapUv(uv.u);
    const double wrappedV = wrapUv(uv.v);
    const double x = wrappedU * (width - 1);
    const double y = (1.0 - wrappedV) * (height - 1);
    const int x0 = int(std::floor(x));
    const int y0 = int(std::floor(y));
    const int x1 = std::min(x0 + 1, width - 1);
    const int y1 = std::min(y0 + 1, height - 1);
    const double tx = x - x0;
    const double ty = y - y0;

    return bilerp(sampleChannel(*this, x0, y0, 0),
                  sampleChannel(*this, x1, y0, 0),
                  sampleChannel(*this, x0, y1, 0),
                  sampleChannel(*this, x1, y1, 0),
                  tx,
                  ty);
}

const Material* Scene::findMaterial(const std::string& name) const {
    auto it = materials.find(name);
    if (it == materials.end()) {
        return nullptr;
    }
    return &it->second;
}

const SamplableEmitter* Scene::findEmitterByMaterial(const std::string& materialName) const {
    for (const SamplableEmitter& emitter : emitters) {
        if (emitter.materialName == materialName && emitter.eligibility == EmitterEligibility::Active) {
            return &emitter;
        }
    }
    return nullptr;
}

int Scene::activeEmitterCount() const {
    int count = 0;
    for (const SamplableEmitter& emitter : emitters) {
        if (emitter.eligibility == EmitterEligibility::Active) {
            ++count;
        }
    }
    return count;
}

std::string Scene::strategySummary() const {
    return emitterStrategy.summary() + " "
        + environmentStrategy.summary() + " "
        + emissiveHitStrategy.summary();
}

Vec3 faceNormal(const Triangle& triangle) {
    return normalized(cross(triangle.b - triangle.a, triangle.c - triangle.a));
}

}  // namespace pt
