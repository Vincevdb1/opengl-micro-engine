#pragma once

#include <filesystem>
#include <vector>

#include "engine/assets/assets.h"

namespace engine {

// Decoded 8-bit image, tightly packed rows.
struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> pixels;
};

// Decodes an image file. forceChannels 0 keeps the channels of the file.
// Throws AssetError (with the path) on failure.
Image loadImage(const std::filesystem::path &path, bool flipVertically, int forceChannels = 0);

} // namespace engine
