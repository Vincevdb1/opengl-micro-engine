#pragma once

#include <cstdint>

#include <glm/glm.hpp>

#include "engine/assets/assets.h"
#include "engine/gl/framebuffer.h"
#include "engine/gl/shader.h"
#include "engine/scene/scene.h"

namespace engine {

// 24-bit RGB code of an object ID: r = low byte, g = middle byte, b = high byte, each divided by 255.
glm::vec3 encodePickId(ObjectId id);
// Inverse of encodePickId for 8-bit pixel values. Black (0,0,0) gives 0 = no object.
ObjectId decodePickId(uint8_t r, uint8_t g, uint8_t b);

// Finds the object under a window pixel by drawing the pickable objects with ID colors.
class PickingPass {
  public:
    PickingPass(const Assets &assets, int width, int height);

    // Makes the framebuffer again at the new size. Does nothing if the size is unchanged.
    void resize(int width, int height);

    // Renders only when called. windowPixel is in framebuffer pixels; y counts from the top.
    // Returns 0 when no object is there (or the pixel is outside the buffer).
    // Leaves the default framebuffer bound.
    ObjectId pick(const Scene &scene, float aspect, glm::ivec2 windowPixel);

  private:
    int width_;
    int height_;
    Shader shader_;
    Framebuffer framebuffer_;
};

} // namespace engine
