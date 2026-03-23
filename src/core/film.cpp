#include "path_tracer/core/film.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace pt {

Film::Film(int width, int height) : width_(width), height_(height), pixels_(width * height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("film dimensions must be positive");
    }
}

void Film::addSample(int x, int y, const Color& color) {
    pixels_.at(y * width_ + x) += color;
}

int Film::width() const { return width_; }
int Film::height() const { return height_; }
const std::vector<Color>& Film::pixels() const { return pixels_; }

Color Film::pixel(int x, int y) const {
    return pixels_.at(y * width_ + x);
}

std::vector<Color> Film::tonemapped() const {
    std::vector<Color> result;
    result.reserve(pixels_.size());
    for (const Color& color : pixels_) {
        Color mapped {
            color.x / (1.0 + color.x),
            color.y / (1.0 + color.y),
            color.z / (1.0 + color.z),
        };
        mapped.x = std::pow(std::clamp(mapped.x, 0.0, 1.0), 1.0 / 2.2);
        mapped.y = std::pow(std::clamp(mapped.y, 0.0, 1.0), 1.0 / 2.2);
        mapped.z = std::pow(std::clamp(mapped.z, 0.0, 1.0), 1.0 / 2.2);
        result.push_back(mapped);
    }
    return result;
}

}  // namespace pt
