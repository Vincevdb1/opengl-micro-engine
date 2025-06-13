#pragma once

#include <array>

#include "engine/assets/assets.h"
#include "engine/gl/buffer.h"
#include "engine/gl/framebuffer.h"
#include "engine/gl/shader.h"
#include "engine/gl/texture.h"
#include "engine/gl/vertex_array.h"

namespace engine {

enum class ScreenEffect { None = 0, Blur = 1, Edges = 2 };

struct PostSettings {
    ScreenEffect effect = ScreenEffect::None;
    // Bloom costs blurPasses half-resolution passes each frame, so it is off by default. The demo turns it on.
    bool bloom = false;
    float bloomIntensity = 5.0f;
    int blurPasses = 10;
    // Multiplies the HDR color before the tone mapping.
    float exposure = 1.0f;
    // Drawn on top of the result with chroma keying. Not owned; nullptr means no overlay.
    const Texture2D *overlay = nullptr;
};

// Bloom, screen effect and overlay. Owns the render targets, the fullscreen quad and the shaders.
class PostProcessor {
  public:
    PostProcessor(const Assets &assets, int width, int height);

    // Makes the render targets again at the new size. Does nothing if the size is unchanged.
    void resize(int width, int height);

    // Binds the HDR target (2 color outputs and a depth buffer), clears it to (0,0,0,0) and enables the depth test.
    void beginScene();
    // Blurs the bright output (if bloom is on), combines it with the scene, applies the effect and the overlay, and
    // draws to the default framebuffer. Leaves the depth test enabled.
    void endScene(const PostSettings &settings);

  private:
    void drawScreenQuad() const;

    int width_;
    int height_;
    Shader blurShader_;
    Shader finalShader_;
    Shader postShader_;
    Shader chromaShader_;
    VertexBuffer quadBuffer_;
    VertexArray quadVao_;
    Framebuffer hdrFbo_;
    std::array<Framebuffer, 2> pingpongFbo_;
    Framebuffer intermediateFbo_;
};

} // namespace engine
