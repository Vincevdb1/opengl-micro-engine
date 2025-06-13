#include "engine/gl/buffer.h"

#include <utility>

namespace engine {

VertexBuffer::VertexBuffer(const void *data, std::size_t sizeBytes) {
    glGenBuffers(1, &id_);
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeBytes), data, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

VertexBuffer::~VertexBuffer() {
    if (id_ != 0) {
        glDeleteBuffers(1, &id_);
    }
}

VertexBuffer::VertexBuffer(VertexBuffer &&other) noexcept : id_(std::exchange(other.id_, 0)) {}

VertexBuffer &VertexBuffer::operator=(VertexBuffer &&other) noexcept {
    if (this != &other) {
        if (id_ != 0) {
            glDeleteBuffers(1, &id_);
        }
        id_ = std::exchange(other.id_, 0);
    }
    return *this;
}

IndexBuffer::IndexBuffer(const GLuint *indices, std::size_t count) : count_(count) {
    glGenBuffers(1, &id_);
    // Bound to the array-buffer target so the element binding of the current VAO stays untouched.
    glBindBuffer(GL_ARRAY_BUFFER, id_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(count * sizeof(GLuint)), indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

IndexBuffer::~IndexBuffer() {
    if (id_ != 0) {
        glDeleteBuffers(1, &id_);
    }
}

IndexBuffer::IndexBuffer(IndexBuffer &&other) noexcept
    : id_(std::exchange(other.id_, 0)), count_(std::exchange(other.count_, 0)) {}

IndexBuffer &IndexBuffer::operator=(IndexBuffer &&other) noexcept {
    if (this != &other) {
        if (id_ != 0) {
            glDeleteBuffers(1, &id_);
        }
        id_ = std::exchange(other.id_, 0);
        count_ = std::exchange(other.count_, 0);
    }
    return *this;
}

} // namespace engine
