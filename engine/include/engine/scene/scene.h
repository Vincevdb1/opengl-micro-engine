#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

#include "engine/scene/camera.h"

namespace engine {

class Mesh;
class Model;
class Shader;
class Texture2D;

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
};

// Sky, key light (sun or moon), ambient light and fog. The renderer sets these as uniforms on every object's shader:
// sunDirection, keyLightDirection, keyLightColor, skyZenith, skyHorizon, ambientSky, ambientGround, fogColor,
// fogDensity. A shader that does not declare a uniform ignores it.
struct Environment {
    // Unit vector from the scene to the sun. It points below the horizon at night.
    glm::vec3 sunDirection{0.0f, 1.0f, 0.0f};
    // Unit vector to the main directional light (the sun by day, the moon by night) and its color.
    glm::vec3 keyLightDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 keyLightColor{1.0f};
    glm::vec3 skyZenith{0.2f, 0.4f, 0.8f};
    glm::vec3 skyHorizon{0.6f, 0.75f, 0.9f};
    // Hemisphere ambient light: from above and from below.
    glm::vec3 ambientSky{0.3f};
    glm::vec3 ambientGround{0.1f};
    glm::vec3 fogColor{0.6f, 0.75f, 0.9f};
    // Squared exponential fog: visibility = exp(-(distance * fogDensity)^2). 0 means no fog.
    float fogDensity = 0.0f;
};

// A texture bound to the sampler uniform `uniform`. The k-th binding of a material uses unit k.
struct TextureBinding {
    std::string uniform;
    const Texture2D *texture;
};

struct Material {
    const Shader *shader = nullptr;
    std::vector<TextureBinding> textures;
    glm::vec3 color{1.0f};
    // Emitted light, set as the `emission` uniform. Shaders that glow add it to the color and the bloom.
    glm::vec3 emission{0.0f};
    // When false, the renderer sets no lights[] and numLights.
    bool useSceneLights = true;
};

// A drawable thing. The scene does not own the mesh, model, shader or textures it points to.
struct RenderObject {
    const Mesh *mesh = nullptr;
    const Model *model = nullptr;
    Material material;
    glm::mat4 transform{1.0f};
    bool visible = true;
    bool pickable = false;
};

using ObjectId = uint32_t; // 0 = no object

// Objects in insertion order (which is the draw order), lights and a camera.
class Scene {
  public:
    // Returns the new object's ID. IDs start at 1.
    ObjectId add(RenderObject object);
    // Throws std::out_of_range for an unknown ID.
    RenderObject &object(ObjectId id);
    const std::vector<std::pair<ObjectId, RenderObject>> &objects() const { return objects_; }

    std::vector<PointLight> lights;
    Environment environment;
    Camera camera;

  private:
    std::vector<std::pair<ObjectId, RenderObject>> objects_;
};

} // namespace engine
