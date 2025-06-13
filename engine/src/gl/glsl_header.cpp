#include "engine/gl/glsl_header.h"

#include <stdexcept>

namespace engine {

std::string addGlslHeader(std::string_view body) {
    // The directive keyword is the first 8 characters of the header.
    constexpr std::string_view kDirective = kGlslHeader.substr(0, 8);
    if (body.find(kDirective) != std::string_view::npos) {
        throw std::invalid_argument("GLSL source already contains a version directive");
    }
    std::string result;
    result.reserve(kGlslHeader.size() + body.size());
    result.append(kGlslHeader);
    result.append(body);
    return result;
}

} // namespace engine
