#include "engine/render/mesh.h"

#include <cstddef>
#include <utility>

namespace engine {

Mesh::Mesh(VertexBuffer vertexBuffer, GLsizei vertexCount, GLenum mode)
    : vertexBuffer_(std::move(vertexBuffer)), vertexCount_(vertexCount), mode_(mode) {}

Mesh::Mesh(std::span<const Vertex> vertices, std::span<const uint32_t> indices, GLenum mode)
    : vertexBuffer_(vertices.data(), vertices.size_bytes()), vertexCount_(static_cast<GLsizei>(vertices.size())),
      mode_(mode) {
    const auto stride = static_cast<GLsizei>(sizeof(Vertex));
    vertexArray_.addFloatAttribute(vertexBuffer_, 0, 3, stride, offsetof(Vertex, position));
    vertexArray_.addFloatAttribute(vertexBuffer_, 1, 3, stride, offsetof(Vertex, normal));
    vertexArray_.addFloatAttribute(vertexBuffer_, 2, 3, stride, offsetof(Vertex, color));
    vertexArray_.addFloatAttribute(vertexBuffer_, 3, 2, stride, offsetof(Vertex, texUV));
    if (!indices.empty()) {
        indexBuffer_.emplace(indices.data(), indices.size());
        vertexArray_.setIndexBuffer(*indexBuffer_);
    }
}

Mesh Mesh::positionsOnly(std::span<const glm::vec3> positions, GLenum mode) {
    Mesh mesh(VertexBuffer(positions.data(), positions.size_bytes()), static_cast<GLsizei>(positions.size()), mode);
    mesh.vertexArray_.addFloatAttribute(mesh.vertexBuffer_, 0, 3, static_cast<GLsizei>(sizeof(glm::vec3)), 0);
    return mesh;
}

void Mesh::draw() const {
    vertexArray_.bind();
    if (indexBuffer_) {
        glDrawElements(mode_, static_cast<GLsizei>(indexBuffer_->count()), GL_UNSIGNED_INT, nullptr);
    } else {
        glDrawArrays(mode_, 0, vertexCount_);
    }
    VertexArray::unbind();
}

} // namespace engine
