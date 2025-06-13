#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <stdexcept>
#include <string>
#include <string_view>

namespace engine {

// Thrown when a shader fails to compile or link; what() holds the GL info log.
class ShaderError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// A linked GLSL program. Owns the GL program object (move-only).
class Shader {
  public:
    // Both sources must not contain a version directive; it is added here.
    Shader(std::string_view vertexSource, std::string_view fragmentSource);
    ~Shader();

    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;
    Shader(Shader &&other) noexcept;
    Shader &operator=(Shader &&other) noexcept;

    void use() const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;
    void setBool(const std::string &name, bool value) const;
    void setVec3(const std::string &name, const glm::vec3 &value) const;
    void setMat4(const std::string &name, const glm::mat4 &matrix) const;

    GLuint id() const { return id_; }

  private:
    GLuint id_ = 0;
};

} // namespace engine
