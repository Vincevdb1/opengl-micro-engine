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

    const int width = window.width();
    const int height = window.height();
    if (input.isMouseDown(GLFW_MOUSE_BUTTON_LEFT)) {
        input.setCursorMode(GLFW_CURSOR_HIDDEN);

        const glm::dvec2 center(width / 2, height / 2);
        if (firstClick_) {
            input.setCursorPosition(center);
            firstClick_ = false;
        }

        // Cursor offset from the window center, scaled to degrees.
        const glm::dvec2 mouse = input.cursorPosition();
        const float rotX = sensitivity * static_cast<float>(mouse.y - center.y) / height;
        const float rotY = sensitivity * static_cast<float>(mouse.x - center.x) / width;

        const glm::vec3 newOrientation = glm::rotate(camera.orientation, glm::radians(-rotX),
                                                     glm::normalize(glm::cross(camera.orientation, camera.up)));
        // Limit the vertical angle.
        if (std::abs(glm::angle(newOrientation, camera.up) - glm::radians(90.0f)) <= glm::radians(85.0f))
            camera.orientation = newOrientation;

        camera.orientation = glm::rotate(camera.orientation, glm::radians(-rotY), camera.up);

        // Keep the cursor in the middle so it does not roam around.
        input.setCursorPosition(center);
    } else {
        input.setCursorMode(GLFW_CURSOR_NORMAL);
        firstClick_ = true;
    }
}

} // namespace engine
