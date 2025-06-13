#include "engine/gl/vertex_array.h"

#include <utility>

namespace engine {

VertexArray::VertexArray() { glGenVertexArrays(1, &id_); }

VertexArray::~VertexArray() {
    if (id_ != 0) {
        glDeleteVertexArrays(1, &id_);
    }
}

VertexArray::VertexArray(VertexArray &&other) noexcept : id_(std::exchange(other.id_, 0)) {}

VertexArray &VertexArray::operator=(VertexArray &&other) noexcept {
    if (this != &other) {
        if (id_ != 0) {
            glDeleteVertexArrays(1, &id_);
        }
        id_ = std::exchange(other.id_, 0);
    }
    return *this;
}

void VertexArray::addFloatAttribute(const VertexBuffer &buffer, GLuint location, GLint components, GLsizei strideBytes,
                                    std::size_t offset) {
    glBindVertexArray(id_);
    glBindBuffer(GL_ARRAY_BUFFER, buffer.id());
    glVertexAttribPointer(location, components, GL_FLOAT, GL_FALSE, strideBytes,
                          reinterpret_cast<const void *>(offset));
    glEnableVertexAttribArray(location);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void VertexArray::setIndexBuffer(const IndexBuffer &buffer) {
    glBindVertexArray(id_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer.id());
    glBindVertexArray(0);
}

void VertexArray::bind() const { glBindVertexArray(id_); }

void VertexArray::unbind() { glBindVertexArray(0); }

} // namespace engine
