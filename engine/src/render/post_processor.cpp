#include "engine/render/post_processor.h"

#include <algorithm>

#include <glad/glad.h>

#include "engine/assets/shader_loader.h"

namespace engine {

namespace {
// Fullscreen quad: 2D position + UV.
// clang-format off
constexpr float kScreenQuad[] = {
    // positions    // texCoords
    -1.0f,  1.0f,   0.0f, 1.0f,
    -1.0f, -1.0f,   0.0f, 0.0f,
     1.0f, -1.0f,   1.0f, 0.0f,

    -1.0f,  1.0f,   0.0f, 1.0f,
     1.0f, -1.0f,   1.0f, 0.0f,
     1.0f,  1.0f,   1.0f, 1.0f};
// clang-format on

// RGBA16F, clamped, linear, no mipmaps.
const ColorAttachment kHdrColor{GL_RGBA16F, GL_RGBA, GL_FLOAT};

// Scene color + bright color, with a depth buffer so that near objects hide far ones.
Framebuffer makeHdrFramebuffer(int width, int height) {
    return Framebuffer(width, height, {kHdrColor, kHdrColor}, true);
}

// The bloom blur runs at this fraction of the framebuffer size in each axis. Each blur pass spreads the glow further
// in screen space and touches fewer pixels.
constexpr int kBloomDownscale = 2;

int bloomSize(int size) { return std::max(1, size / kBloomDownscale); }

// One ping-pong target for the blur, at the reduced bloom size.
Framebuffer makePingpongFramebuffer(int width, int height) {
    return Framebuffer(bloomSize(width), bloomSize(height), {kHdrColor}, false);
}

// Scene colors before the screen effect: RGB, linear filtering, default (repeat) wrap.
Framebuffer makeIntermediateFramebuffer(int width, int height) {
    return Framebuffer(width, height,
                       {{GL_RGB, GL_RGB, GL_UNSIGNED_BYTE, TextureOptions{GL_REPEAT, GL_LINEAR, GL_LINEAR, false}}},
                       false);
}
} // namespace

PostProcessor::PostProcessor(const Assets &assets, int width, int height)
    : width_(width), height_(height), blurShader_(loadShader(assets, "engine/shaders/blur")),
      finalShader_(loadShader(assets, "engine/shaders/final")), postShader_(loadShader(assets, "engine/shaders/post")),
      chromaShader_(loadShader(assets, "engine/shaders/chroma")), quadBuffer_(kScreenQuad, sizeof(kScreenQuad)),
      hdrFbo_(makeHdrFramebuffer(width, height)),
      pingpongFbo_{makePingpongFramebuffer(width, height), makePingpongFramebuffer(width, height)},
      intermediateFbo_(makeIntermediateFramebuffer(width, height)) {
    quadVao_.addFloatAttribute(quadBuffer_, 0, 2, 4 * sizeof(float), 0);
    quadVao_.addFloatAttribute(quadBuffer_, 1, 2, 4 * sizeof(float), 2 * sizeof(float));
}

void PostProcessor::resize(int width, int height) {
    if (width == width_ && height == height_)
        return;
    hdrFbo_ = makeHdrFramebuffer(width, height);
    pingpongFbo_[0] = makePingpongFramebuffer(width, height);
    pingpongFbo_[1] = makePingpongFramebuffer(width, height);
    intermediateFbo_ = makeIntermediateFramebuffer(width, height);
    width_ = width;
    height_ = height;
}

void PostProcessor::beginScene() {
    hdrFbo_.bind();
    hdrFbo_.setDrawBuffers(2);
    glViewport(0, 0, width_, height_);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void PostProcessor::endScene(const PostSettings &settings) {
    // Blur the bright output with a two-pass Gaussian blur (ping-pong) at the reduced bloom size. The first pass
    // downsamples the full-size bright output with linear filtering.
    // Without bloom (or without passes), the unblurred bright output is bound with zero intensity.
    const bool bloom = settings.bloom && settings.blurPasses > 0;
    bool horizontal = true;
    if (bloom) {
        bool firstIteration = true;
        glViewport(0, 0, bloomSize(width_), bloomSize(height_));
        blurShader_.use();
        for (int i = 0; i < settings.blurPasses; i++) {
            pingpongFbo_[horizontal].bind();
            blurShader_.setInt("horizontal", horizontal);
            (firstIteration ? hdrFbo_.color(1) : pingpongFbo_[!horizontal].color(0)).bind(0);
            drawScreenQuad();
            horizontal = !horizontal;
            firstIteration = false;
        }
        glViewport(0, 0, width_, height_);
    }
    Framebuffer::bindDefault();

    // Combine scene with bloom into the intermediate framebuffer.
    intermediateFbo_.bind();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    finalShader_.use();
    hdrFbo_.color(0).bind(0);
    (bloom ? pingpongFbo_[!horizontal].color(0) : hdrFbo_.color(1)).bind(1);
    finalShader_.setInt("scene", 0);
    finalShader_.setInt("bloomBlur", 1);
    finalShader_.setFloat("bloomIntensity", bloom ? settings.bloomIntensity : 0.0f);
    finalShader_.setFloat("exposure", settings.exposure);
    drawScreenQuad();

    // Screen effect to the default framebuffer.
    Framebuffer::bindDefault();
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);

    postShader_.use();
    postShader_.setInt("effect", static_cast<int>(settings.effect));
    intermediateFbo_.color(0).bind(0);
    postShader_.setInt("screenTexture", 0);
    drawScreenQuad();

    // Overlay via chroma key.
    if (settings.overlay != nullptr) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        chromaShader_.use();
        settings.overlay->bind(0);
        chromaShader_.setInt("screenTexture", 0);
        drawScreenQuad();
    }
    glEnable(GL_DEPTH_TEST);
}

void PostProcessor::drawScreenQuad() const {
    quadVao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

} // namespace engine
