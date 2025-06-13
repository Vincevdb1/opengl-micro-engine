#pragma once

#include <glad/glad.h>

#include "engine/assets/image.h"

namespace engine {

struct TextureOptions {
    GLint wrap = GL_REPEAT;
    GLint minFilter = GL_LINEAR_MIPMAP_LINEAR;
    GLint magFilter = GL_LINEAR;
    bool mipmaps = true;
};

// A 2D texture. Owns the GL texture object (move-only).
class Texture2D {
  public:
    // Uploads an image with 1, 3 or 4 channels. Throws AssetError for other channel counts.
    static Texture2D fromImage(const Image &image, TextureOptions options);
    // Allocates an uninitialised texture (for render targets).
    static Texture2D empty(int width, int height, GLint internalFormat, GLenum format, GLenum type,
                           TextureOptions options);

    ~Texture2D();
    Texture2D(const Texture2D &) = delete;
    Texture2D &operator=(const Texture2D &) = delete;
    Texture2D(Texture2D &&other) noexcept;
    Texture2D &operator=(Texture2D &&other) noexcept;

    // Makes the texture unit current and binds this texture to it.
    void bind(int unit) const;
    GLuint id() const { return id_; }

  private:
    Texture2D() = default;
    GLuint id_ = 0;
};

} // namespace engine
