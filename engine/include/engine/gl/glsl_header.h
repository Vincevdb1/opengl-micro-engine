#pragma once

#include <string>
#include <string_view>

namespace engine {

// The one GLSL version directive used by every shader in the project.
#ifdef __EMSCRIPTEN__
constexpr std::string_view kGlslHeader = "#version 300 es\nprecision highp float;\nprecision highp sampler2D;\n";
#else
constexpr std::string_view kGlslHeader = "#version 330 core\n";
#endif

// Returns kGlslHeader followed by body. Throws std::invalid_argument when
// body already contains a version directive.
std::string addGlslHeader(std::string_view body);

} // namespace engine
