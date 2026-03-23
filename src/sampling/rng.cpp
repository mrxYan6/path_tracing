#include "path_tracer/sampling/rng.h"

#include <cmath>

namespace pt {

namespace {

std::uint64_t splitmix64(std::uint64_t& state) {
    state += 0x9e3779b97f4a7c15ULL;
    std::uint64_t result = state;
    result = (result ^ (result >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    result = (result ^ (result >> 27U)) * 0x94d049bb133111ebULL;
    return result ^ (result >> 31U);
}

}  // namespace

Rng::Rng(std::uint64_t seed) : state_(seed == 0 ? 0x12345678abcdefULL : seed) {}

std::uint64_t Rng::nextU64() {
    return splitmix64(state_);
}

double Rng::uniform() {
    constexpr double scale = 1.0 / (1ULL << 53U);
    return double(nextU64() >> 11U) * scale;
}

Vec3 Rng::randomInUnitSphere() {
    while (true) {
        Vec3 sample {
            uniform() * 2.0 - 1.0,
            uniform() * 2.0 - 1.0,
            uniform() * 2.0 - 1.0,
        };
        if (lengthSquared(sample) < 1.0) {
            return sample;
        }
    }
}

Vec3 Rng::randomUnitVector() {
    return normalized(randomInUnitSphere());
}

}  // namespace pt
