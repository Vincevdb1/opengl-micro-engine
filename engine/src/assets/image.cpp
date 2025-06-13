#include "engine/assets/image.h"

#include <stb/stb_image.h>

namespace engine {

Image loadImage(const std::filesystem::path &path, bool flipVertically, int forceChannels) {
    stbi_set_flip_vertically_on_load_thread(flipVertically ? 1 : 0);

    int width = 0;
    int height = 0;
    int fileChannels = 0;
    unsigned char *data = stbi_load(path.string().c_str(), &width, &height, &fileChannels, forceChannels);
    if (data == nullptr) {
        const char *reason = stbi_failure_reason();
        throw AssetError("cannot load image " + path.string() + ": " + (reason != nullptr ? reason : "unknown error"));
    }

    Image image;
    image.width = width;
    image.height = height;
    image.channels = forceChannels != 0 ? forceChannels : fileChannels;
    image.pixels.assign(data, data + static_cast<size_t>(width) * static_cast<size_t>(height) *
                                         static_cast<size_t>(image.channels));
    stbi_image_free(data);
    return image;
}

} // namespace engine
