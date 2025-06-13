#include "engine/render/model.h"

#include "engine/assets/gltf.h"
#include "engine/assets/image.h"

namespace engine {

Model Model::load(const Assets &assets, std::string_view relativePath) {
    const std::vector<GltfPrimitive> primitives = loadGltf(assets.path(relativePath));
    const TextureOptions options{GL_REPEAT, GL_NEAREST_MIPMAP_LINEAR, GL_NEAREST, true};

    Model model;
    // Textures are shared by file path.
    auto texture = [&](const std::filesystem::path &imagePath) -> const Texture2D * {
        auto it = model.textures_.find(imagePath);
        if (it == model.textures_.end()) {
            it = model.textures_.emplace(imagePath, Texture2D::fromImage(loadImage(imagePath, true), options)).first;
        }
        return &it->second;
    };

    for (const GltfPrimitive &primitive : primitives) {
        Part part{Mesh(primitive.vertices, primitive.indices), primitive.transform, {}};
        int diffuseCount = 0;
        int specularCount = 0;
        for (const auto &image : primitive.baseColorImages)
            part.textures.emplace_back(texture(image), "diffuse" + std::to_string(diffuseCount++));
        for (const auto &image : primitive.metallicRoughnessImages)
            part.textures.emplace_back(texture(image), "specular" + std::to_string(specularCount++));
        model.parts_.push_back(std::move(part));
    }
    return model;
}

void Model::draw(const Shader &shader, const glm::mat4 &transform) const {
    for (const Part &part : parts_) {
        for (size_t unit = 0; unit < part.textures.size(); ++unit) {
            shader.setInt(part.textures[unit].second, static_cast<int>(unit));
            part.textures[unit].first->bind(static_cast<int>(unit));
        }
        shader.setMat4("model", transform * part.transform);
        part.mesh.draw();
    }
}

} // namespace engine
