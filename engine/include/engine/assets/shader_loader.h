#pragma once

#include <string_view>

#include "engine/assets/assets.h"
#include "engine/gl/shader.h"

namespace engine {

// Reads `<basePath>.vert` and `<basePath>.frag` from the assets and builds a shader.
// Throws AssetError for a missing file; a compile or link failure throws std::runtime_error
// whose message names both file paths.
Shader loadShader(const Assets &assets, std::string_view basePath);

} // namespace engine
