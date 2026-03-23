#pragma once

#include "path_tracer/math/vec3.h"

#include <vector>

namespace pt {

class Film {
public:
    Film(int width, int height);

    void addSample(int x, int y, const Color& color);
    [[nodiscard]] int width() const;
    [[nodiscard]] int height() const;
    [[nodiscard]] const std::vector<Color>& pixels() const;
    [[nodiscard]] Color pixel(int x, int y) const;
    [[nodiscard]] std::vector<Color> tonemapped() const;

private:
    int width_ {0};
    int height_ {0};
    std::vector<Color> pixels_;
};

}  // namespace pt
