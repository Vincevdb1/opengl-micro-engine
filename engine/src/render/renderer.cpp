#include "engine/render/renderer.h"

#include <string>

#include "engine/gl/shader.h"
#include "engine/gl/texture.h"
#include "engine/render/mesh.h"
#include "engine/render/model.h"

namespace engine {

void Renderer::render(const Scene &scene, float aspect) const {
    // Alpha blending for every object of the scene pass.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const glm::mat4 camMatrix = scene.camera.viewProjection(aspect);

    for (const auto &entry : scene.objects()) {
        const RenderObject &object = entry.second;
        const Material &material = object.material;
        if (!object.visible || material.shader == nullptr)
            continue;

        const Shader &shader = *material.shader;
        shader.use();
        shader.setMat4("camMatrix", camMatrix);
        shader.setMat4("model", object.transform);
        shader.setVec3("viewPos", scene.camera.position);
        shader.setVec3("objectColor", material.color);
        shader.setVec3("emission", material.emission);

        const Environment &env = scene.environment;
        shader.setVec3("sunDirection", env.sunDirection);
        shader.setVec3("keyLightDirection", env.keyLightDirection);
        shader.setVec3("keyLightColor", env.keyLightColor);
        shader.setVec3("skyZenith", env.skyZenith);
        shader.setVec3("skyHorizon", env.skyHorizon);
        shader.setVec3("ambientSky", env.ambientSky);
        shader.setVec3("ambientGround", env.ambientGround);
        shader.setVec3("fogColor", env.fogColor);
        shader.setFloat("fogDensity", env.fogDensity);

        if (material.useSceneLights) {
            for (size_t i = 0; i < scene.lights.size(); ++i) {
                const std::string base = "lights[" + std::to_string(i) + "]";
                shader.setVec3(base + ".position", scene.lights[i].position);
                shader.setVec3(base + ".color", scene.lights[i].color);
            }
            shader.setInt("numLights", static_cast<int>(scene.lights.size()));
        }

        for (size_t k = 0; k < material.textures.size(); ++k) {
            material.textures[k].texture->bind(static_cast<int>(k));
            shader.setInt(material.textures[k].uniform, static_cast<int>(k));
        }

        if (object.mesh != nullptr)
            object.mesh->draw();
        if (object.model != nullptr)
            object.model->draw(shader, object.transform);
    }
}

} // namespace engine
