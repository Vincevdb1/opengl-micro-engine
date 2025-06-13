#pragma once

#include <string>

struct GLFWwindow;

namespace engine {

struct WindowConfig {
    int width = 1000;
    int height = 1000;
    std::string title;
    bool resizable = false;
};

// Owns the GLFW library state, the window and the OpenGL 3.3 core context.
// Everything that holds GL objects must be destroyed before the Window.
class Window {
  public:
    // Throws std::runtime_error if GLFW, the window or glad cannot be initialized.
    explicit Window(const WindowConfig &config);
    ~Window();

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    GLFWwindow *handle() const { return window_; }
    bool shouldClose() const;
    void swapBuffers();
    // Shows the title from WindowConfig followed by the given status text (empty: title only).
    void setTitleStatus(const std::string &status);
    // Current window size in screen coordinates (the unit of cursor positions).
    int width() const;
    int height() const;
    // Current framebuffer size in pixels. Can differ from the window size on scaled displays,
    // and is 0 x 0 while the window is minimized.
    int framebufferWidth() const;
    int framebufferHeight() const;

  private:
    GLFWwindow *window_ = nullptr;
    std::string title_;
};

} // namespace engine
