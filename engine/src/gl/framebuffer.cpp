#include "engine/gl/framebuffer.h"

#include <stdexcept>
#include <utility>

namespace engine {

Framebuffer::Framebuffer(int width, int height, std::vector<ColorAttachment> colors, bool depthStencil) {
    glGenFramebuffers(1, &id_);
    glBindFramebuffer(GL_FRAMEBUFFER, id_);

    for (std::size_t i = 0; i < colors.size(); ++i) {
        const ColorAttachment &c = colors[i];
        colors_.push_back(Texture2D::empty(width, height, c.internalFormat, c.format, c.type, c.options));
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i), GL_TEXTURE_2D,
                               colors_.back().id(), 0);
    }

    if (depthStencil) {
        glGenRenderbuffers(1, &depthStencil_);
        glBindRenderbuffer(GL_RENDERBUFFER, depthStencil_);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthStencil_);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
    }

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        release();
        throw std::runtime_error("framebuffer is not complete (status " + std::to_string(status) + ")");
    }
}

void Framebuffer::release() {
    if (depthStencil_ != 0) {
        glDeleteRenderbuffers(1, &depthStencil_);
        depthStencil_ = 0;
    }
    if (id_ != 0) {
        glDeleteFramebuffers(1, &id_);
        id_ = 0;
    }
}

Framebuffer::~Framebuffer() { release(); }

Framebuffer::Framebuffer(Framebuffer &&other) noexcept
    : id_(std::exchange(other.id_, 0)), depthStencil_(std::exchange(other.depthStencil_, 0)),
      colors_(std::move(other.colors_)) {}

Framebuffer &Framebuffer::operator=(Framebuffer &&other) noexcept {
    if (this != &other) {
        release();
        id_ = std::exchange(other.id_, 0);
        depthStencil_ = std::exchange(other.depthStencil_, 0);
        colors_ = std::move(other.colors_);
    }
    return *this;
}

void Framebuffer::bind() const { glBindFramebuffer(GL_FRAMEBUFFER, id_); }

void Framebuffer::bindDefault() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

void Framebuffer::setDrawBuffers(int count) const {
    std::vector<GLenum> attachments;
    for (int i = 0; i < count; ++i) {
        attachments.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(i));
    }
    glDrawBuffers(count, attachments.data());
}

} // namespace engine
