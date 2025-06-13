#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include <glad/glad.h>
#include <glm/vec3.hpp>

#include "engine/gl/buffer.h"
#include "engine/gl/vertex_array.h"
#include "engine/render/vertex.h"

namespace engine {

// Vertex data on the GPU, drawn with one call. Owns its buffers and VAO (move-only).
// Attribute locations: 0 position, 1 normal, 2 color, 3 texUV.
class Mesh {
  public:
    // Without indices the mesh is drawn with glDrawArrays, otherwise with glDrawElements.
    explicit Mesh(std::span<const Vertex> vertices, std::span<const uint32_t> indices = {}, GLenum mode = GL_TRIANGLES);
    // A mesh with only a position attribute (location 0), for example the road strip.
    static Mesh positionsOnly(std::span<const glm::vec3> positions, GLenum mode);

    void draw() const;

  private:
    Mesh(VertexBuffer vertexBuffer, GLsizei vertexCount, GLenum mode);

    VertexBuffer vertexBuffer_;
    std::optional<IndexBuffer> indexBuffer_;
    VertexArray vertexArray_;
    GLsizei vertexCount_ = 0;
    GLenum mode_ = GL_TRIANGLES;
};

} // namespace engine
