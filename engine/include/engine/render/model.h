#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

#include "engine/assets/assets.h"
#include "engine/gl/shader.h"
#include "engine/gl/texture.h"
#include "engine/render/mesh.h"

namespace engine {

// A glTF model: one Mesh per primitive plus the textures they use. Owns all GPU data (move-only).
class Model {
  public:
    static Model load(const Assets &assets, std::string_view relativePath);

    // Binds diffuse0.. and specular0.. textures (unit k for the k-th texture of a primitive), sets
    // `model = transform * primitive.transform` and draws each primitive. The shader must be in use.
    void draw(const Shader &shader, const glm::mat4 &transform) const;

  private:
    struct Part {
        Mesh mesh;
        glm::mat4 transform;
        // Texture and sampler uniform name, in unit order. Points into textures_.
        std::vector<std::pair<const Texture2D *, std::string>> textures;
    };

    Model() = default;

    // Declared first so it is destroyed last; node addresses stay valid when the Model is moved.
    std::map<std::filesystem::path, Texture2D> textures_;
    std::vector<Part> parts_;
};

} // namespace engine
