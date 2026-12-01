#include <engine/scene/fly_camera_controller.h>

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/vector_angle.hpp>

#include <cmath>

namespace engine {

void FlyCameraController::update(Camera &camera, Input &input, const Window &window, float dt) {
    const float speed = (input.isKeyDown(GLFW_KEY_LEFT_SHIFT) ? fastMoveSpeed : moveSpeed) * dt;
    const glm::vec3 right = glm::normalize(glm::cross(camera.orientation, camera.up));

    if (input.isKeyDown(GLFW_KEY_W))
        camera.position += speed * camera.orientation;
    if (input.isKeyDown(GLFW_KEY_A))
        camera.position += speed * -right;
    if (input.isKeyDown(GLFW_KEY_S))
        camera.position += speed * -camera.orientation;
    if (input.isKeyDown(GLFW_KEY_D))
        camera.position += speed * right;
    if (input.isKeyDown(GLFW_KEY_SPACE))
        camera.position += speed * camera.up;
    if (input.isKeyDown(GLFW_KEY_LEFT_CONTROL))
        camera.position += speed * -camera.up;

    // In the browser the pointer lock ends on Escape by itself, so read the mode back each frame.
    looking_ = input.cursorMode() == GLFW_CURSOR_DISABLED;
    if (!looking_) {
        hasLastCursor_ = false;
        if (input.wasMousePressed(GLFW_MOUSE_BUTTON_LEFT))
            input.setCursorMode(GLFW_CURSOR_DISABLED);
        return;
    }
    if (input.wasKeyPressed(GLFW_KEY_ESCAPE)) {
        input.setCursorMode(GLFW_CURSOR_NORMAL);
        return;
    }

    const glm::dvec2 mouse = input.cursorPosition();
    const glm::dvec2 delta = hasLastCursor_ ? mouse - lastCursor_ : glm::dvec2(0.0);
    lastCursor_ = mouse;
    hasLastCursor_ = true;
    // Cursor movement since the last frame, scaled to degrees.
    const float rotX = sensitivity * static_cast<float>(delta.y) / window.height();
    const float rotY = sensitivity * static_cast<float>(delta.x) / window.width();

    const glm::vec3 newOrientation = glm::rotate(camera.orientation, glm::radians(-rotX),
                                                 glm::normalize(glm::cross(camera.orientation, camera.up)));
    // Limit the vertical angle.
    if (std::abs(glm::angle(newOrientation, camera.up) - glm::radians(90.0f)) <= glm::radians(85.0f))
        camera.orientation = newOrientation;

    camera.orientation = glm::rotate(camera.orientation, glm::radians(-rotY), camera.up);
}

} // namespace engine
