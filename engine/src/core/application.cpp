#include <engine/core/application.h>

#include <GLFW/glfw3.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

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
    auto frame = [this, previous, fpsStart, fpsFrames]() mutable {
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
    };
#ifdef __EMSCRIPTEN__
    // run() never returns here and its stack gets reused, so the frame lives on the heap.
    auto *loop = new decltype(frame)(frame);
    emscripten_set_main_loop_arg([](void *arg) { (*static_cast<decltype(frame) *>(arg))(); }, loop, 0, true);
#else
    while (!window_.shouldClose())
        frame();
#endif
    return 0;
}

} // namespace engine
