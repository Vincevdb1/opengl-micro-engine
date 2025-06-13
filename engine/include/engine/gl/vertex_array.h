#pragma once

#include <cstddef>

#include <glad/glad.h>

#include "engine/gl/buffer.h"

namespace engine {

// A vertex array object. Owns the VAO (move-only). Buffers are not owned; they must outlive draw calls.
class VertexArray {
  public:
    VertexArray();
    ~VertexArray();
    VertexArray(const VertexArray &) = delete;
    VertexArray &operator=(const VertexArray &) = delete;
    VertexArray(VertexArray &&other) noexcept;
    VertexArray &operator=(VertexArray &&other) noexcept;

    // Describes a float attribute read from `buffer`: `components` floats at byte `offset`, `strideBytes` apart.
    void addFloatAttribute(const VertexBuffer &buffer, GLuint location, GLint components, GLsizei strideBytes,
                           std::size_t offset);
    // Records the index buffer in the VAO state.
    void setIndexBuffer(const IndexBuffer &buffer);

    void bind() const;
    static void unbind();

  private:
    GLuint id_ = 0;
};

} // namespace engine
