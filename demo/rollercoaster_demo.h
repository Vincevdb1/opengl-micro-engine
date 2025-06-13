#pragma once

#include <vector>

#include <glm/glm.hpp>

#include <engine/core/application.h>
#include <engine/gl/shader.h>
#include <engine/gl/texture.h>
#include <engine/render/mesh.h>
#include <engine/render/picking_pass.h>
#include <engine/render/post_processor.h>
#include <engine/render/renderer.h>
#include <engine/scene/camera.h>
#include <engine/scene/fly_camera_controller.h>
#include <engine/scene/scene.h>

#include "track.h"

namespace demo {

// The rollercoaster scene on top of engine::Application.
// Members that hold GL objects are destroyed before the Application base (and its Window),
// so the GL context outlives them.
class RollercoasterDemo : public engine::Application {
  public:
    RollercoasterDemo();

  protected:
    void update(float dt) override;
    void render() override;

  private:
    // Sky, ground, gravel bed, sleepers, rails, control post, cart, then the lamp posts (draw order = insertion order).
    void buildScene();
    // Adds the lamp posts along both loops: a plinth, a pole, a lantern with glowing glass and a point light each.
    void addLampPosts();
    // Adds the control post at the station: a pole with a sloped box and the red push button on it.
    void addControlPost();
    // Moves the button cap down while it is pressed and makes it glow while a track switch is pending.
    void placeButton();
    // Moves the time of day and sets the sky, the lights and the lamp brightness from it.
    void updateDayNight(float dt);
    // Position on the active loop at progress t, and the unit direction of travel there.
    struct TrackPoint {
        glm::vec3 position;
        glm::vec3 direction;
    };
    TrackPoint trackPoint(float t) const;
    const TrackLoop &activeLoop() const { return runner_.onAlternateLoop() ? alternateLoop_ : mainLoop_; }
    // The cart stands on the rails at the current progress, facing along it (no scale).
    glm::mat4 cartTransform() const;
    // Moves every cart part to the cart's current place on the track. Hides the cart in ride mode.
    void placeCart();

    // Plain data (no GL objects).
    TrackLoop mainLoop_;
    TrackLoop alternateLoop_;
    TrackRunner runner_;
    engine::Camera camera_;
    engine::Camera savedCamera_;
    engine::FlyCameraController flyController_;
    engine::Scene scene_;
    engine::Renderer renderer_;
    std::vector<engine::ObjectId> buttonCapIds_; // in the order of kButtonCapParts, all pickable
    float pressTime_ = 0.0f;                     // seconds left of the press animation
    std::vector<engine::ObjectId> cartPartIds_;  // in the order of kCartParts
    bool povMode_ = false;
    float speed_ = 1.0f;
    engine::ScreenEffect effect_ = engine::ScreenEffect::None;
    bool bloom_ = true;
    float timeOfDay_ = 0.62f; // afternoon, a little before the sunset
    bool cyclePaused_ = false;
    float exposure_ = 1.0f;
    float elapsed_ = 0.0f; // seconds since the start, for the lamp flicker
    std::vector<engine::ObjectId> lampGlassIds_;

    // GL objects, in construction order.
    engine::Shader bezierShader_;
    engine::Shader groundShader_;
    engine::Shader defaultShader_;
    engine::Shader lightsourceShader_;
    engine::Shader skyShader_;
    engine::Mesh cubeMesh_;
    engine::Mesh groundMesh_;
    engine::Mesh roadMesh_;
    engine::Mesh railMesh_;
    engine::Mesh sleeperMesh_;
    engine::Mesh skyMesh_;
    engine::Texture2D whiteTexture_;
    engine::PickingPass picking_;
    engine::PostProcessor post_;
    engine::Texture2D overlayTexture_;
};

} // namespace demo
