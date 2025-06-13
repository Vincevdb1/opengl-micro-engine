#pragma once

#include <cstddef>

#include <glad/glad.h>

namespace engine {

// A GL_ARRAY_BUFFER filled once with static data. Owns the buffer object (move-only).
class VertexBuffer {
  public:
    VertexBuffer(const void *data, std::size_t sizeBytes);
    ~VertexBuffer();
    VertexBuffer(const VertexBuffer &) = delete;
    VertexBuffer &operator=(const VertexBuffer &) = delete;
    VertexBuffer(VertexBuffer &&other) noexcept;
    VertexBuffer &operator=(VertexBuffer &&other) noexcept;

    GLuint id() const { return id_; }

  private:
    GLuint id_ = 0;
};

// A GL_ELEMENT_ARRAY_BUFFER of 32-bit indices. Owns the buffer object (move-only).
class IndexBuffer {
  public:
    IndexBuffer(const GLuint *indices, std::size_t count);
    ~IndexBuffer();
    IndexBuffer(const IndexBuffer &) = delete;
    IndexBuffer &operator=(const IndexBuffer &) = delete;
    IndexBuffer(IndexBuffer &&other) noexcept;
    IndexBuffer &operator=(IndexBuffer &&other) noexcept;

    GLuint id() const { return id_; }
    std::size_t count() const { return count_; }

  private:
    GLuint id_ = 0;
    std::size_t count_ = 0;
};

} // namespace engine
