#pragma once

#include <glm/glm.hpp>

namespace engine {

// Perspective camera described by a position and a viewing direction.
struct Camera {
    glm::vec3 position{0.0f};
    glm::vec3 orientation{0.0f, 0.0f, -1.0f};
    glm::vec3 up{0.0f, 1.0f, 0.0f};
    float fovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    glm::mat4 viewProjection(float aspect) const;
};

} // namespace engine
