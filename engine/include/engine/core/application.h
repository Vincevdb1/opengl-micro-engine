#pragma once

#include <engine/assets/assets.h>
#include <engine/core/input.h>
#include <engine/core/window.h>

#include <filesystem>

namespace engine {

struct AppConfig {
    WindowConfig window;
    std::filesystem::path assetRoot;
};

// Owns the window, input and assets and runs the frame loop.
// Members of a subclass are destroyed before the Application members, so the GL context
// (owned by the Window, declared first) outlives every GL object of the subclass.
class Application {
  public:
    explicit Application(AppConfig config);
    virtual ~Application();

    Application(const Application &) = delete;
    Application &operator=(const Application &) = delete;

    // Runs until the window closes. Returns the process exit code.
    int run();

  protected:
    virtual void update(float dt) = 0;
    virtual void render() = 0;

    Window &window() { return window_; }
    Input &input() { return input_; }
    const Assets &assets() const { return assets_; }

  private:
    Window window_;
    Input input_;
    Assets assets_;
};

} // namespace engine
