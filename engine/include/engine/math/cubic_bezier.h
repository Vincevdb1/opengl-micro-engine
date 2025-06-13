#pragma once

#include <array>
#include <vector>

#include <glm/glm.hpp>

namespace engine {

// A cubic Bezier curve given by its 4 control points.
struct CubicBezier {
    std::array<glm::vec3, 4> points;

    // Point at parameter t (Bernstein form).
    glm::vec3 pointAt(float t) const;
    // First derivative dP/dt at parameter t (not normalized).
    glm::vec3 tangentAt(float t) const;
    // resolution + 1 points from t = 0 to t = 1 (forward differencing).
    std::vector<glm::vec3> sample(int resolution) const;
};

} // namespace engine
