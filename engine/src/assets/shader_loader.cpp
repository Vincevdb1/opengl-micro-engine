#include "engine/assets/shader_loader.h"

#include <stdexcept>
#include <string>

namespace engine {

Shader loadShader(const Assets &assets, std::string_view basePath) {
    const std::string vertPath = std::string(basePath) + ".vert";
    const std::string fragPath = std::string(basePath) + ".frag";
    const std::string vert = assets.readText(vertPath);
    const std::string frag = assets.readText(fragPath);
    try {
        return Shader(vert, frag);
    } catch (const std::exception &e) {
        throw std::runtime_error("shader " + assets.path(vertPath).string() + " / " + assets.path(fragPath).string() +
                                 ": " + e.what());
    }
}

} // namespace engine
