#pragma once

#include <engine/core/input.h>
#include <engine/core/window.h>
#include <engine/scene/camera.h>

namespace engine {

// Free-fly camera: WASD, Space and Left Control move, Left Shift is fast,
// a left click locks the cursor for mouse look and Escape releases it.
class FlyCameraController {
  public:
    void update(Camera &camera, Input &input, const Window &window, float dt);
    // True when mouse look was active at the start of the last update.
    bool looking() const { return looking_; }

    float moveSpeed = 6.0f;      // units per second
    float fastMoveSpeed = 18.0f; // units per second with Left Shift
    float sensitivity = 5.0f;

  private:
    bool looking_ = false;
    // Prevents the camera from jumping on the first frame of mouse look.
    bool hasLastCursor_ = false;
    glm::dvec2 lastCursor_{0.0};
};

} // namespace engine
