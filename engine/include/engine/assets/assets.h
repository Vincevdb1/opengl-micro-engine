#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace engine {

// Thrown when an asset cannot be found, read or decoded. what() holds the full path.
class AssetError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Directory that holds the running executable (Linux only).
std::filesystem::path executableDirectory();

// Resolves and reads files below one root directory.
class Assets {
  public:
    explicit Assets(std::filesystem::path root);

    // Absolute path of an existing file below the root. Throws AssetError if it does not exist.
    std::filesystem::path path(std::string_view relative) const;

    // Whole file content. Throws AssetError if the file cannot be read.
    std::string readText(std::string_view relative) const;

  private:
    std::filesystem::path root_;
};

// Reads a whole file as bytes-in-a-string. Throws AssetError naming the path.
std::string readFileText(const std::filesystem::path &path);

} // namespace engine
