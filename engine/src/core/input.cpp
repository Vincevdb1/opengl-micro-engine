#include <engine/core/input.h>

#include <GLFW/glfw3.h>

namespace engine {

bool Input::rawKeyDown(int key) const { return glfwGetKey(window_, key) == GLFW_PRESS; }

bool Input::rawMouseDown(int button) const { return glfwGetMouseButton(window_, button) == GLFW_PRESS; }

void Input::update() {
    for (auto &[key, state] : keys_)
        state.update(rawKeyDown(key));
    for (auto &[button, state] : mouseButtons_)
        state.update(rawMouseDown(button));
}

const KeyState &Input::keyState(int key) const {
    auto it = keys_.find(key);
    if (it == keys_.end()) {
        KeyState state;
        // Twice: the second update clears the press edge of a key that is already down.
        state.update(rawKeyDown(key));
        state.update(rawKeyDown(key));
        it = keys_.emplace(key, state).first;
    }
    return it->second;
}

const KeyState &Input::mouseState(int button) const {
    auto it = mouseButtons_.find(button);
    if (it == mouseButtons_.end()) {
        KeyState state;
        state.update(rawMouseDown(button));
        state.update(rawMouseDown(button));
        it = mouseButtons_.emplace(button, state).first;
    }
    return it->second;
}

glm::dvec2 Input::cursorPosition() const {
    glm::dvec2 position;
    glfwGetCursorPos(window_, &position.x, &position.y);
    return position;
}

int Input::cursorMode() const { return glfwGetInputMode(window_, GLFW_CURSOR); }

void Input::setCursorMode(int glfwMode) { glfwSetInputMode(window_, GLFW_CURSOR, glfwMode); }

void Input::setCursorPosition(glm::dvec2 position) { glfwSetCursorPos(window_, position.x, position.y); }

} // namespace engine
