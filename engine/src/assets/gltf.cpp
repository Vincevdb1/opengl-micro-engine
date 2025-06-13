#include "engine/assets/gltf.h"

#include <cstring>
#include <string>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <nlohmann/json.hpp>

namespace engine {
namespace {

using json = nlohmann::json;

// Reads the glTF file and decodes its buffer; builds the primitive list.
class GltfReader {
  public:
    explicit GltfReader(const std::filesystem::path &file) : file_(file), dir_(file.parent_path()) {
        json_ = json::parse(readFileText(file_));
        data_ = extractBinaryData();
    }

    std::vector<GltfPrimitive> read() {
        walkNodeTree(0, glm::mat4(1.0f));
        return std::move(primitives_);
    }

  private:
    std::filesystem::path file_;
    std::filesystem::path dir_;
    json json_;
    std::vector<unsigned char> data_;
    std::vector<GltfPrimitive> primitives_;

    std::vector<unsigned char> extractBinaryData() const {
        const std::string uri = json_["buffers"][0]["uri"];
        const std::string bytes = readFileText(dir_ / uri);
        return std::vector<unsigned char>(bytes.begin(), bytes.end());
    }

    // Checks that [start, start + size) lies inside the buffer.
    void requireRange(size_t start, size_t size) const {
        if (start + size > data_.size()) {
            throw AssetError("glTF accessor reads outside the buffer: " + file_.string());
        }
    }

    void parseMesh(unsigned int meshIdx, const glm::mat4 &modelMat) {
        const auto &prim = json_["meshes"][meshIdx]["primitives"][0];
        const unsigned int posIdx = prim["attributes"]["POSITION"];
        const unsigned int normIdx = prim["attributes"]["NORMAL"];
        const unsigned int uvIdx = prim["attributes"]["TEXCOORD_0"];
        const unsigned int idxIdx = prim["indices"];

        const std::vector<float> pos = decodeFloatValues(json_["accessors"][posIdx]);
        const std::vector<float> norm = decodeFloatValues(json_["accessors"][normIdx]);
        const std::vector<float> uv = decodeFloatValues(json_["accessors"][uvIdx]);

        GltfPrimitive primitive;
        const size_t vertexCount = pos.size() / 3;
        primitive.vertices.reserve(vertexCount);
        for (size_t i = 0; i < vertexCount; ++i) {
            if (i * 3 + 2 >= norm.size() || i * 2 + 1 >= uv.size()) {
                throw AssetError("glTF attribute counts differ: " + file_.string());
            }
            primitive.vertices.push_back(Vertex{glm::vec3(pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]),
                                                glm::vec3(norm[i * 3], norm[i * 3 + 1], norm[i * 3 + 2]),
                                                glm::vec3(1.0f), glm::vec2(uv[i * 2], uv[i * 2 + 1])});
        }
        primitive.indices = decodeIndexValues(json_["accessors"][idxIdx]);
        primitive.transform = modelMat;
        resolveTextures(primitive);
        primitives_.push_back(std::move(primitive));
    }

    void walkNodeTree(unsigned int nodeIdx, const glm::mat4 &accMat) {
        const json curNode = json_["nodes"][nodeIdx];

        glm::vec3 tVec(0.0f);
        if (curNode.contains("translation")) {
            float tArr[3] = {0};
            for (unsigned int k = 0; k < curNode["translation"].size() && k < 3; ++k)
                tArr[k] = curNode["translation"][k];
            tVec = glm::make_vec3(tArr);
        }

        glm::quat qRot(1.0f, 0.0f, 0.0f, 0.0f);
        if (curNode.contains("rotation")) {
            float qArr[4] = {curNode["rotation"][3], curNode["rotation"][0], curNode["rotation"][1],
                             curNode["rotation"][2]};
            qRot = glm::make_quat(qArr);
        }

        glm::vec3 sVec(1.0f);
        if (curNode.contains("scale")) {
            float sArr[3] = {1.0f, 1.0f, 1.0f};
            for (unsigned int k = 0; k < curNode["scale"].size() && k < 3; ++k)
                sArr[k] = curNode["scale"][k];
            sVec = glm::make_vec3(sArr);
        }

        glm::mat4 mNode(1.0f);
        if (curNode.contains("matrix")) {
            float matArr[16];
            for (unsigned int k = 0; k < curNode["matrix"].size() && k < 16; ++k)
                matArr[k] = curNode["matrix"][k];
            mNode = glm::make_mat4(matArr);
        }

        const glm::mat4 transMat = glm::translate(glm::mat4(1.0f), tVec);
        const glm::mat4 rotMat = glm::mat4_cast(qRot);
        const glm::mat4 scaleMat = glm::scale(glm::mat4(1.0f), sVec);

        const glm::mat4 modelMat = accMat * mNode * transMat * rotMat * scaleMat;

        if (curNode.contains("mesh")) {
            parseMesh(curNode["mesh"], modelMat);
        }

        if (curNode.contains("children")) {
            for (const auto &child : curNode["children"])
                walkNodeTree(child, modelMat);
        }
    }

    std::vector<float> decodeFloatValues(const json &acc) const {
        std::vector<float> result;
        const unsigned int viewIdx = acc.value("bufferView", 1);
        const unsigned int count = acc["count"];
        const unsigned int offAcc = acc.value("byteOffset", 0);
        const std::string kind = acc["type"];

        const json &view = json_["bufferViews"][viewIdx];
        const unsigned int offView = view["byteOffset"];

        unsigned int numElems = 0;
        if (kind == "SCALAR")
            numElems = 1;
        else if (kind == "VEC2")
            numElems = 2;
        else if (kind == "VEC3")
            numElems = 3;
        else if (kind == "VEC4")
            numElems = 4;
        else
            throw AssetError("unsupported glTF accessor type " + kind + ": " + file_.string());

        const size_t start = static_cast<size_t>(offView) + offAcc;
        const size_t size = static_cast<size_t>(count) * 4 * numElems;
        requireRange(start, size);

        result.reserve(size / 4);
        for (size_t i = start; i < start + size; i += 4) {
            float f;
            std::memcpy(&f, &data_[i], sizeof(float));
            result.push_back(f);
        }
        return result;
    }

    std::vector<uint32_t> decodeIndexValues(const json &acc) const {
        std::vector<uint32_t> idxs;
        const unsigned int viewIdx = acc.value("bufferView", 0);
        const unsigned int count = acc["count"];
        const unsigned int accOffset = acc.value("byteOffset", 0);
        const unsigned int compType = acc["componentType"];

        const json &view = json_["bufferViews"][viewIdx];
        const unsigned int viewOffset = view["byteOffset"];
        const size_t start = static_cast<size_t>(viewOffset) + accOffset;

        if (compType == 5125) {
            requireRange(start, static_cast<size_t>(count) * 4);
            for (size_t i = start; i < start + static_cast<size_t>(count) * 4; i += 4) {
                unsigned int val;
                std::memcpy(&val, &data_[i], sizeof(unsigned int));
                idxs.push_back(static_cast<uint32_t>(val));
            }
        } else if (compType == 5123) {
            requireRange(start, static_cast<size_t>(count) * 2);
            for (size_t i = start; i < start + static_cast<size_t>(count) * 2; i += 2) {
                unsigned short val;
                std::memcpy(&val, &data_[i], sizeof(unsigned short));
                idxs.push_back(static_cast<uint32_t>(val));
            }
        } else if (compType == 5122) {
            requireRange(start, static_cast<size_t>(count) * 2);
            for (size_t i = start; i < start + static_cast<size_t>(count) * 2; i += 2) {
                short val;
                std::memcpy(&val, &data_[i], sizeof(short));
                idxs.push_back(static_cast<uint32_t>(val));
            }
        }
        return idxs;
    }

    // Splits the "images" array by role, keeping its order. Other images are skipped.
    void resolveTextures(GltfPrimitive &primitive) const {
        if (!json_.contains("images")) {
            return;
        }
        for (const auto &image : json_["images"]) {
            const std::string uri = image["uri"];
            if (uri.find("baseColor") != std::string::npos) {
                primitive.baseColorImages.push_back(dir_ / uri);
            } else if (uri.find("metallicRoughness") != std::string::npos) {
                primitive.metallicRoughnessImages.push_back(dir_ / uri);
            }
        }
    }
};

} // namespace

std::vector<GltfPrimitive> loadGltf(const std::filesystem::path &path) {
    try {
        return GltfReader(path).read();
    } catch (const AssetError &) {
        throw;
    } catch (const std::exception &e) {
        throw AssetError("invalid glTF file " + path.string() + ": " + e.what());
    }
}

} // namespace engine
