#pragma once

#include <string>
#include <string_view>

namespace engine {

// The one GLSL version directive used by every shader in the project.
constexpr std::string_view kGlslHeader = "#version 330 core\n";

// Returns kGlslHeader followed by body. Throws std::invalid_argument when
// body already contains a version directive.
std::string addGlslHeader(std::string_view body);

} // namespace engine
