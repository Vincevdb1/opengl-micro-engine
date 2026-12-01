#include <engine/core/window.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <stdexcept>

namespace engine {

Window::Window(const WindowConfig &config) : title_(config.title) {
    if (!glfwInit())
        throw std::runtime_error("failed to initialize GLFW");
#ifdef __EMSCRIPTEN__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#endif
    glfwWindowHint(GLFW_RESIZABLE, config.resizable ? GLFW_TRUE : GLFW_FALSE);

    window_ = glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("failed to create the GLFW window (OpenGL 3.3 core)");
    }
    glfwMakeContextCurrent(window_);
    if (!gladLoadGL()) {
        glfwDestroyWindow(window_);
        glfwTerminate();
        throw std::runtime_error("failed to load OpenGL functions with glad");
    }
    glfwSwapInterval(1);
    glViewport(0, 0, framebufferWidth(), framebufferHeight());
}

Window::~Window() {
    glfwDestroyWindow(window_);
    glfwTerminate();
}

bool Window::shouldClose() const { return glfwWindowShouldClose(window_) != 0; }

void Window::swapBuffers() { glfwSwapBuffers(window_); }

void Window::setTitleStatus(const std::string &status) {
    const std::string full = status.empty() ? title_ : title_ + " - " + status;
    glfwSetWindowTitle(window_, full.c_str());
}

int Window::width() const {
    int width = 0;
    glfwGetWindowSize(window_, &width, nullptr);
    return width;
}

int Window::height() const {
    int height = 0;
    glfwGetWindowSize(window_, nullptr, &height);
    return height;
}

int Window::framebufferWidth() const {
    int width = 0;
    glfwGetFramebufferSize(window_, &width, nullptr);
    return width;
}

int Window::framebufferHeight() const {
    int height = 0;
    glfwGetFramebufferSize(window_, nullptr, &height);
    return height;
}

} // namespace engine
