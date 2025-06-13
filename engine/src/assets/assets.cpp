#include "engine/assets/assets.h"

#include <fstream>
#include <sstream>

namespace engine {

std::filesystem::path executableDirectory() { return std::filesystem::read_symlink("/proc/self/exe").parent_path(); }

std::string readFileText(const std::filesystem::path &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw AssetError("cannot read file: " + path.string());
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

Assets::Assets(std::filesystem::path root) : root_(std::move(root)) {}

std::filesystem::path Assets::path(std::string_view relative) const {
    const std::filesystem::path full = std::filesystem::absolute(root_ / std::filesystem::path(relative));
    if (!std::filesystem::exists(full)) {
        throw AssetError("asset not found: " + full.string());
    }
    return full;
}

std::string Assets::readText(std::string_view relative) const { return readFileText(path(relative)); }

} // namespace engine
