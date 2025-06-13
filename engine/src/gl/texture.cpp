#include "engine/gl/texture.h"

#include <utility>

namespace engine {
namespace {

void applyOptions(const TextureOptions &options) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, options.minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, options.magFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, options.wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, options.wrap);
}

} // namespace

Texture2D Texture2D::fromImage(const Image &image, TextureOptions options) {
    GLint internalFormat = GL_RGBA;
    GLenum format = GL_RGBA;
    if (image.channels == 4) {
        internalFormat = GL_RGBA;
        format = GL_RGBA;
    } else if (image.channels == 3) {
        internalFormat = GL_RGB;
        format = GL_RGB;
    } else if (image.channels == 1) {
        internalFormat = GL_RGBA;
        format = GL_RED;
    } else {
        throw AssetError("unsupported texture channel count: " + std::to_string(image.channels));
    }

    Texture2D texture;
    glGenTextures(1, &texture.id_);
    glBindTexture(GL_TEXTURE_2D, texture.id_);
    applyOptions(options);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, image.width, image.height, 0, format, GL_UNSIGNED_BYTE,
                 image.pixels.data());
    if (options.mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

Texture2D Texture2D::empty(int width, int height, GLint internalFormat, GLenum format, GLenum type,
                           TextureOptions options) {
    Texture2D texture;
    glGenTextures(1, &texture.id_);
    glBindTexture(GL_TEXTURE_2D, texture.id_);
    applyOptions(options);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, type, nullptr);
    if (options.mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

Texture2D::~Texture2D() {
    if (id_ != 0) {
        glDeleteTextures(1, &id_);
    }
}

Texture2D::Texture2D(Texture2D &&other) noexcept : id_(std::exchange(other.id_, 0)) {}

Texture2D &Texture2D::operator=(Texture2D &&other) noexcept {
    if (this != &other) {
        if (id_ != 0) {
            glDeleteTextures(1, &id_);
        }
        id_ = std::exchange(other.id_, 0);
    }
    return *this;
}

void Texture2D::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(GL_TEXTURE_2D, id_);
}

} // namespace engine
