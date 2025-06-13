#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace engine {

// Vertex layout shared by all meshes: attributes 0..3 in this order.
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    glm::vec2 texUV;
};

} // namespace engine
