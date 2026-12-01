#include "engine/render/picking_pass.h"

#include <glad/glad.h>

#include "engine/assets/shader_loader.h"
#include "engine/render/mesh.h"
#include "engine/render/model.h"

namespace engine {

glm::vec3 encodePickId(ObjectId id) {
    return glm::vec3(static_cast<float>(id & 0xFFu), static_cast<float>((id >> 8) & 0xFFu),
                     static_cast<float>((id >> 16) & 0xFFu)) /
           255.0f;
}

ObjectId decodePickId(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<ObjectId>(r) | (static_cast<ObjectId>(g) << 8) | (static_cast<ObjectId>(b) << 16);
}

namespace {
// No mipmaps and a depth buffer. Pixels must be exact, so no blending of IDs.
Framebuffer makePickingFramebuffer(int width, int height) {
    return Framebuffer(
        width, height,
        {{GL_RGB, GL_RGB, GL_UNSIGNED_BYTE, TextureOptions{GL_CLAMP_TO_EDGE, GL_NEAREST, GL_NEAREST, false}}}, true);
}
} // namespace

PickingPass::PickingPass(const Assets &assets, int width, int height)
    : width_(width), height_(height), shader_(loadShader(assets, "engine/shaders/picking")),
      framebuffer_(makePickingFramebuffer(width, height)) {}

void PickingPass::resize(int width, int height) {
    if (width == width_ && height == height_)
        return;
    framebuffer_ = makePickingFramebuffer(width, height);
    width_ = width;
    height_ = height;
}

ObjectId PickingPass::pick(const Scene &scene, float aspect, glm::ivec2 windowPixel) {
    if (windowPixel.x < 0 || windowPixel.x >= width_ || windowPixel.y < 0 || windowPixel.y >= height_)
        return 0;

    const glm::mat4 camMatrix = scene.camera.viewProjection(aspect);

    // Set every piece of state this pass needs; the caller's state is not relied on.
    framebuffer_.bind();
    glViewport(0, 0, width_, height_);
    glDisable(GL_BLEND); // blending would change the encoded colors
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader_.use();
    shader_.setMat4("camMatrix", camMatrix);
    for (const auto &entry : scene.objects()) {
        const RenderObject &object = entry.second;
        if (!object.visible || !object.pickable)
            continue;
        shader_.setMat4("model", object.transform);
        shader_.setVec3("pickColor", encodePickId(entry.first));
        if (object.mesh != nullptr)
            object.mesh->draw();
        if (object.model != nullptr)
            object.model->draw(shader_, object.transform);
    }

    glFlush();
    glFinish();
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    unsigned char data[4] = {0, 0, 0, 0};
    glReadPixels(windowPixel.x, height_ - 1 - windowPixel.y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);

    Framebuffer::bindDefault();
    glEnable(GL_BLEND);
    return decodePickId(data[0], data[1], data[2]);
}

} // namespace engine
