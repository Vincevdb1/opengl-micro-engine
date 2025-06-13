#pragma once

#include <vector>

#include <glad/glad.h>

#include "engine/gl/texture.h"

namespace engine {

// Format of one color attachment (a texture), as passed to glTexImage2D.
struct ColorAttachment {
    GLint internalFormat;
    GLenum format;
    GLenum type;
    // Sampling parameters of the attachment texture (no mipmaps, clamped, linear by default).
    TextureOptions options{GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, false};
};

// A framebuffer with texture color attachments and an optional depth-stencil renderbuffer.
// Owns the GL objects (move-only).
class Framebuffer {
  public:
    // Throws std::runtime_error when the framebuffer is not complete. Leaves the default framebuffer bound.
    Framebuffer(int width, int height, std::vector<ColorAttachment> colors, bool depthStencil);
    ~Framebuffer();
    Framebuffer(const Framebuffer &) = delete;
    Framebuffer &operator=(const Framebuffer &) = delete;
    Framebuffer(Framebuffer &&other) noexcept;
    Framebuffer &operator=(Framebuffer &&other) noexcept;

    void bind() const;
    static void bindDefault();
    const Texture2D &color(int i) const { return colors_.at(static_cast<std::size_t>(i)); }
    // Draws into the first `count` color attachments (needed for more than one target).
    void setDrawBuffers(int count) const;

  private:
    void release();

    GLuint id_ = 0;
    GLuint depthStencil_ = 0;
    std::vector<Texture2D> colors_;
};

} // namespace engine
