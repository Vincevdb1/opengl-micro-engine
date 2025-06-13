#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include <glm/glm.hpp>

#include "engine/assets/assets.h"
#include "engine/render/vertex.h"

namespace engine {

// One drawable piece of a glTF file (the first primitive of a mesh node).
struct GltfPrimitive {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    glm::mat4 transform{1.0f};
    // Image paths in the order of the glTF "images" array, split by role (baseColor, metallicRoughness).
    std::vector<std::filesystem::path> baseColorImages;
    std::vector<std::filesystem::path> metallicRoughnessImages;
};

// Reads a .gltf file with an external .bin buffer. Walks the node tree from node 0.
// Throws AssetError (with the path) on missing files or malformed content.
std::vector<GltfPrimitive> loadGltf(const std::filesystem::path &path);

} // namespace engine
