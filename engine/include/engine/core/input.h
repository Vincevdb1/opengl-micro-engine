#pragma once

#include <glm/vec2.hpp>

#include <map>

struct GLFWwindow;

namespace engine {

// Tracks one key or button across frames.
class KeyState {
  public:
    // Feed the current state once per frame.
    void update(bool down) {
        pressed_ = down && !down_;
        down_ = down;
    }
    bool isDown() const { return down_; }
    // True for exactly one update after the state went from up to down.
    bool wasPressed() const { return pressed_; }

  private:
    bool down_ = false;
    bool pressed_ = false;
};

// Polls keys, mouse buttons and the cursor of one window.
// States exist only for keys and buttons that were asked for. The first query of a key
// primes its state from the current hardware state without a press edge, so a key that
// was already held down is not reported as "pressed". Presses are therefore seen only
// from the update() after the first query.
class Input {
  public:
    explicit Input(GLFWwindow *window) : window_(window) {}

    // Call once per frame, before the game update.
    void update();

    bool isKeyDown(int key) const { return keyState(key).isDown(); }
    bool wasKeyPressed(int key) const { return keyState(key).wasPressed(); }
    bool isMouseDown(int button) const { return mouseState(button).isDown(); }
    bool wasMousePressed(int button) const { return mouseState(button).wasPressed(); }

    glm::dvec2 cursorPosition() const;
    int cursorMode() const;
    void setCursorMode(int glfwMode);
    void setCursorPosition(glm::dvec2 position);

  private:
    const KeyState &keyState(int key) const;
    const KeyState &mouseState(int button) const;
    bool rawKeyDown(int key) const;
    bool rawMouseDown(int button) const;

    GLFWwindow *window_;
    mutable std::map<int, KeyState> keys_;
    mutable std::map<int, KeyState> mouseButtons_;
};

} // namespace engine
