#pragma once

#include <engine/core/input.h>
#include <engine/core/window.h>
#include <engine/scene/camera.h>

namespace engine {

// Free-fly camera: WASD, Space and Left Control move, Left Shift is fast,
// mouse look works while the left button is held.
class FlyCameraController {
  public:
    void update(Camera &camera, Input &input, const Window &window, float dt);

    float moveSpeed = 6.0f;      // units per second
    float fastMoveSpeed = 18.0f; // units per second with Left Shift
    float sensitivity = 5.0f;

  private:
    // Prevents the camera from jumping on the first click of a mouse-look drag.
    bool firstClick_ = true;
};

} // namespace engine
