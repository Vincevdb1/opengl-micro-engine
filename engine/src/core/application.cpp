#include <engine/core/application.h>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdio>
#include <utility>

namespace engine {

namespace {
constexpr float kMaxFrameTime = 0.1f;
// Seconds between two updates of the frame rate in the window title.
constexpr double kFpsInterval = 0.5;
}

Application::Application(AppConfig config)
    : window_(config.window), input_(window_.handle()), assets_(std::move(config.assetRoot)) {}

Application::~Application() = default;

int Application::run() {
    double previous = glfwGetTime();
    double fpsStart = previous;
    int fpsFrames = 0;
    while (!window_.shouldClose()) {
        const double now = glfwGetTime();
        const float dt = std::min(static_cast<float>(now - previous), kMaxFrameTime);
        previous = now;

        input_.update();
        update(dt);
        render();
        window_.swapBuffers();
        glfwPollEvents();

        ++fpsFrames;
        const double fpsElapsed = now - fpsStart;
        if (fpsElapsed >= kFpsInterval) {
            char status[64];
            std::snprintf(status, sizeof(status), "%.0f FPS (%.2f ms)", fpsFrames / fpsElapsed,
                          1000.0 * fpsElapsed / fpsFrames);
            window_.setTitleStatus(status);
            fpsStart = now;
            fpsFrames = 0;
        }
    }
    return 0;
}

} // namespace engine
