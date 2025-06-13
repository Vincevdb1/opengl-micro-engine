#include "engine/gl/shader.h"

#include <utility>
#include <vector>

#include "engine/gl/glsl_header.h"

namespace engine {
namespace {

// Compiles one stage. On failure deletes the stage and throws ShaderError.
GLuint compileStage(GLenum type, const std::string &source, const char *stageName) {
    const GLuint stage = glCreateShader(type);
    const char *code = source.c_str();
    glShaderSource(stage, 1, &code, nullptr);
    glCompileShader(stage);

    GLint success = 0;
    glGetShaderiv(stage, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(stage, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<size_t>(logLength > 0 ? logLength : 1));
        glGetShaderInfoLog(stage, logLength, nullptr, log.data());
        glDeleteShader(stage);
        throw ShaderError(std::string(stageName) + " shader compilation failed:\n" + log.data());
    }
    return stage;
}

} // namespace

Shader::Shader(std::string_view vertexSource, std::string_view fragmentSource) {
    const std::string vertexCode = addGlslHeader(vertexSource);
    const std::string fragmentCode = addGlslHeader(fragmentSource);

    const GLuint vertexStage = compileStage(GL_VERTEX_SHADER, vertexCode, "vertex");
    GLuint fragmentStage = 0;
    try {
        fragmentStage = compileStage(GL_FRAGMENT_SHADER, fragmentCode, "fragment");
    } catch (...) {
        glDeleteShader(vertexStage);
        throw;
    }

    id_ = glCreateProgram();
    glAttachShader(id_, vertexStage);
    glAttachShader(id_, fragmentStage);
    glLinkProgram(id_);
    glDeleteShader(vertexStage);
    glDeleteShader(fragmentStage);

    GLint success = 0;
    glGetProgramiv(id_, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(id_, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<size_t>(logLength > 0 ? logLength : 1));
        glGetProgramInfoLog(id_, logLength, nullptr, log.data());
        glDeleteProgram(id_);
        id_ = 0;
        throw ShaderError(std::string("shader program linking failed:\n") + log.data());
    }
}

Shader::~Shader() {
    if (id_ != 0) {
        glDeleteProgram(id_);
    }
}

Shader::Shader(Shader &&other) noexcept : id_(std::exchange(other.id_, 0)) {}

Shader &Shader::operator=(Shader &&other) noexcept {
    if (this != &other) {
        if (id_ != 0) {
            glDeleteProgram(id_);
        }
        id_ = std::exchange(other.id_, 0);
    }
    return *this;
}

void Shader::use() const { glUseProgram(id_); }

void Shader::setInt(const std::string &name, int value) const {
    glUniform1i(glGetUniformLocation(id_, name.c_str()), value);
}

void Shader::setFloat(const std::string &name, float value) const {
    glUniform1f(glGetUniformLocation(id_, name.c_str()), value);
}

void Shader::setBool(const std::string &name, bool value) const {
    glUniform1i(glGetUniformLocation(id_, name.c_str()), static_cast<int>(value));
}

void Shader::setVec3(const std::string &name, const glm::vec3 &value) const {
    glUniform3fv(glGetUniformLocation(id_, name.c_str()), 1, &value[0]);
}

void Shader::setMat4(const std::string &name, const glm::mat4 &matrix) const {
    glUniformMatrix4fv(glGetUniformLocation(id_, name.c_str()), 1, GL_FALSE, &matrix[0][0]);
}

} // namespace engine
