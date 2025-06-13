#include "engine/math/cubic_bezier.h"

namespace engine {

glm::vec3 CubicBezier::pointAt(float t) const {
    const float u = 1.0f - t;
    return u * u * u * points[0] + 3.0f * u * u * t * points[1] + 3.0f * u * t * t * points[2] + t * t * t * points[3];
}

glm::vec3 CubicBezier::tangentAt(float t) const {
    const float u = 1.0f - t;
    return 3.0f * u * u * (points[1] - points[0]) + 6.0f * u * t * (points[2] - points[1]) +
           3.0f * t * t * (points[3] - points[2]);
}

std::vector<glm::vec3> CubicBezier::sample(int resolution) const {
    std::vector<glm::vec3> result;
    if (resolution < 1)
        return result;
    result.reserve(static_cast<size_t>(resolution) + 1);

    const float dt = 1.0f / resolution;
    const float dt2 = dt * dt;
    const float dt3 = dt2 * dt;

    const glm::vec3 &p0 = points[0];
    const glm::vec3 &p1 = points[1];
    const glm::vec3 &p2 = points[2];
    const glm::vec3 &p3 = points[3];

    const glm::vec3 f1 = 3.0f * (p1 - p0) * dt;
    const glm::vec3 f2 = 3.0f * (p0 - 2.0f * p1 + p2) * dt2;
    const glm::vec3 f3 = (p3 - p0 + 3.0f * (p1 - p2)) * dt3;

    glm::vec3 delta1 = f1 + f2 + f3;
    glm::vec3 delta2 = 2.0f * f2 + 6.0f * f3;
    const glm::vec3 delta3 = 6.0f * f3;

    glm::vec3 point = p0;
    for (int i = 0; i <= resolution; ++i) {
        result.push_back(point);
        point += delta1;
        delta1 += delta2;
        delta2 += delta3;
    }
    return result;
}

} // namespace engine
