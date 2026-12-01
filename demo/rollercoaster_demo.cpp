#include "rollercoaster_demo.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string>

#include <engine/assets/assets.h>
#include <engine/assets/image.h>
#include <engine/assets/shader_loader.h>
#include <engine/render/primitives.h>

#include "day_night.h"

namespace demo {

namespace {

constexpr int kWidth = 1000;
constexpr int kHeight = 1000;
constexpr float kCenterLineStep = 0.25f; // distance between the points of the track meshes
constexpr float kRoadWidth = 1.5f;       // the gravel bed under the sleepers

// Rails on wooden sleepers. The rail gauge matches the cart's wheel spacing.
constexpr float kSleeperHeight = 0.08f;
const glm::vec3 kSleeperSize(1.2f, kSleeperHeight, 0.18f); // across, height, along the track
constexpr float kSleeperSpacing = 0.6f;
constexpr RailProfile kRailProfile{0.86f, 0.07f, 0.1f, kSleeperHeight};
const float kRailTop = kRailProfile.base + kRailProfile.height; // the cart wheels stand here
const glm::vec3 kRailColor(0.55f, 0.56f, 0.6f);
const glm::vec3 kSleeperColor(0.32f, 0.2f, 0.12f);
constexpr float kTrackSpeed = 10.0f; // units per second at speed 1

constexpr float kBloomIntensity = 1.0f;

// Day-night cycle
constexpr float kDayLengthSeconds = 120.0f;
constexpr float kScrubSpeed = 0.15f; // days per second while [ or ] is held

// Lamp posts
constexpr int kMainLoopLamps = 8;
constexpr int kAlternateLoopLamps = 3;
constexpr float kLampSideOffset = 1.6f;
constexpr float kLampHeight = 2.6f; // the middle of the lantern glass
const glm::vec3 kLampColor(1.0f, 0.68f, 0.32f);
constexpr float kLampLightStrength = 3.0f; // point light at night
constexpr float kLampGlowDay = 0.1f;       // emitted light of an unlit lamp
constexpr float kLampGlowNight = 3.5f;     // emitted light of a lit lamp
const glm::vec3 kLampGlassSize(0.24f, 0.36f, 0.24f);
const glm::vec3 kIronColor(0.09f, 0.09f, 0.1f);
const glm::vec3 kPlinthColor(0.3f, 0.29f, 0.27f);

// The dark parts of a lamp post: boxes relative to the post's foot. y is up, kLampHeight is the lantern middle.
struct LampPart {
    glm::vec3 center;
    glm::vec3 size;
    glm::vec3 color;
};
const std::array<LampPart, 13> kLampParts{{
    {{0.0f, 0.15f, 0.0f}, {0.3f, 0.3f, 0.3f}, kPlinthColor},  // stone plinth
    {{0.0f, 0.33f, 0.0f}, {0.18f, 0.06f, 0.18f}, kIronColor}, // foot of the pole
    {{0.0f, (kLampHeight - 0.24f + 0.36f) * 0.5f, 0.0f}, {0.07f, kLampHeight - 0.6f, 0.07f}, kIronColor}, // pole
    {{0.0f, kLampHeight - 0.25f, 0.0f}, {0.16f, 0.06f, 0.16f}, kIronColor},                               // collar
    {{0.0f, kLampHeight - 0.2f, 0.0f}, {0.32f, 0.04f, 0.32f}, kIronColor}, // floor of the lantern
    {{-0.13f, kLampHeight, -0.13f}, {0.035f, 0.38f, 0.035f}, kIronColor},  // corner posts
    {{0.13f, kLampHeight, -0.13f}, {0.035f, 0.38f, 0.035f}, kIronColor},
    {{-0.13f, kLampHeight, 0.13f}, {0.035f, 0.38f, 0.035f}, kIronColor},
    {{0.13f, kLampHeight, 0.13f}, {0.035f, 0.38f, 0.035f}, kIronColor},
    {{0.0f, kLampHeight + 0.21f, 0.0f}, {0.42f, 0.05f, 0.42f}, kIronColor}, // roof, in steps
    {{0.0f, kLampHeight + 0.27f, 0.0f}, {0.28f, 0.07f, 0.28f}, kIronColor},
    {{0.0f, kLampHeight + 0.33f, 0.0f}, {0.14f, 0.05f, 0.14f}, kIronColor},
    {{0.0f, kLampHeight + 0.39f, 0.0f}, {0.04f, 0.08f, 0.04f}, kIronColor}, // finial
}};

// Brightness of a flame at time t: 1 with a small, uneven flicker. Each lamp has its own phase.
float flameFlicker(float t, float phase) {
    return 1.0f + 0.05f * std::sin(t * 7.3f + phase) + 0.035f * std::sin(t * 13.1f + phase * 2.3f) +
           0.02f * std::sin(t * 23.7f + phase * 1.7f);
}

// Control post at the station, beside the track, with the panel sloped toward the track.
const glm::vec3 kPostFoot(2.2f, 0.0f, -2.0f);
constexpr float kPostHeight = 1.0f;      // the top of the sloped box
constexpr float kPanelTilt = 30.0f;      // degrees from level, the panel faces -x (the track)
constexpr float kPressDuration = 0.15f;  // seconds down and up again
constexpr float kPressDepth = 0.025f;    // how far the cap goes down
constexpr float kButtonIdleGlow = 0.15f; // emitted light of the cap without a pending switch
constexpr float kButtonArmedGlow = 3.0f; // emitted light while a switch is pending
const glm::vec3 kButtonColor(0.8f, 0.06f, 0.04f);
const glm::vec3 kButtonGlowColor(1.0f, 0.12f, 0.06f);
const glm::vec3 kHousingColor(0.85f, 0.62f, 0.1f);

// Boxes of the post relative to its foot (y up), and of its head relative to the panel middle
// (y is the panel normal, x points down the slope). The head is rotated by kPanelTilt.
struct PostPart {
    glm::vec3 center;
    glm::vec3 size;
    glm::vec3 color;
};
const std::array<PostPart, 3> kPostParts{{
    {{0.0f, 0.04f, 0.0f}, {0.26f, 0.08f, 0.26f}, kPlinthColor}, // concrete foot
    {{0.0f, (0.08f + kPostHeight - 0.1f) * 0.5f, 0.0f}, {0.08f, kPostHeight - 0.18f, 0.08f}, kIronColor}, // pole
    {{0.0f, kPostHeight - 0.16f, 0.0f}, {0.14f, 0.04f, 0.14f}, kIronColor}, // bracket under the head
}};
const std::array<PostPart, 2> kHeadParts{{
    {{0.0f, -0.09f, 0.0f}, {0.36f, 0.18f, 0.32f}, kHousingColor}, // box, its top is the panel
    {{0.0f, 0.01f, 0.0f}, {0.2f, 0.02f, 0.2f}, kIronColor},       // ring around the button
}};
// The cap: two boxes, the second turned 45 degrees about the panel normal, so the top is an octagon.
struct CapPart {
    glm::vec3 center;
    glm::vec3 size;
    float turn; // degrees about the panel normal
};
const std::array<CapPart, 2> kButtonCapParts{{
    {{0.0f, 0.045f, 0.0f}, {0.13f, 0.05f, 0.13f}, 0.0f},
    {{0.0f, 0.045f, 0.0f}, {0.13f, 0.05f, 0.13f}, 45.0f},
}};

// The panel middle in world space: y is the panel normal.
glm::mat4 panelTransform() {
    const glm::mat4 top = glm::translate(glm::mat4(1.0f), kPostFoot + glm::vec3(0.0f, kPostHeight, 0.0f));
    return glm::rotate(top, glm::radians(kPanelTilt), glm::vec3(0.0f, 0.0f, 1.0f));
}

// Cart: boxes in cart space (x sideways, y up, z forward, origin on the track), drawn with the cube mesh.
struct CartPart {
    glm::vec3 center;
    glm::vec3 size;
    glm::vec3 color;
};
const glm::vec3 kCartBodyColor(0.75f, 0.1f, 0.08f);
const glm::vec3 kCartTrimColor(0.95f, 0.75f, 0.15f);
const glm::vec3 kCartSeatColor(0.15f, 0.15f, 0.18f);
const glm::vec3 kCartWheelColor(0.08f, 0.08f, 0.08f);
const std::array<CartPart, 13> kCartParts{{
    {{0.0f, 0.3f, 0.0f}, {0.8f, 0.15f, 1.4f}, kCartBodyColor},       // floor
    {{-0.375f, 0.55f, 0.0f}, {0.05f, 0.4f, 1.4f}, kCartBodyColor},   // left wall
    {{0.375f, 0.55f, 0.0f}, {0.05f, 0.4f, 1.4f}, kCartBodyColor},    // right wall
    {{0.0f, 0.6f, 0.675f}, {0.7f, 0.5f, 0.05f}, kCartBodyColor},     // front wall
    {{0.0f, 0.55f, -0.675f}, {0.7f, 0.4f, 0.05f}, kCartBodyColor},   // back wall
    {{-0.375f, 0.77f, 0.0f}, {0.07f, 0.04f, 1.42f}, kCartTrimColor}, // left rail
    {{0.375f, 0.77f, 0.0f}, {0.07f, 0.04f, 1.42f}, kCartTrimColor},  // right rail
    {{0.0f, 0.45f, -0.2f}, {0.7f, 0.15f, 0.45f}, kCartSeatColor},    // seat
    {{0.0f, 0.65f, -0.45f}, {0.7f, 0.35f, 0.08f}, kCartSeatColor},   // backrest
    {{-0.43f, 0.15f, 0.45f}, {0.08f, 0.3f, 0.3f}, kCartWheelColor},  // wheels
    {{0.43f, 0.15f, 0.45f}, {0.08f, 0.3f, 0.3f}, kCartWheelColor},
    {{-0.43f, 0.15f, -0.45f}, {0.08f, 0.3f, 0.3f}, kCartWheelColor},
    {{0.43f, 0.15f, -0.45f}, {0.08f, 0.3f, 0.3f}, kCartWheelColor},
}};

engine::AppConfig makeConfig() {
    engine::AppConfig config;
    config.window.width = kWidth;
    config.window.height = kHeight;
    config.window.title = "Train on Bezier Track";
    config.window.resizable = true;
    config.assetRoot = engine::executableDirectory() / "resources";
    return config;
}

// Loads a texture file (flipped vertically) into a GL texture.
engine::Texture2D loadTexture(const engine::Assets &assets, const std::string &relative,
                              const engine::TextureOptions &options, int forceChannels = 0) {
    return engine::Texture2D::fromImage(engine::loadImage(assets.path(relative), true, forceChannels), options);
}

// The rails of both loops in one vertex list.
std::vector<engine::Vertex> railVertices(const TrackLoop &main, const TrackLoop &alternate) {
    std::vector<engine::Vertex> vertices = buildRails(main.centerLine(kCenterLineStep), kRailProfile);
    const std::vector<engine::Vertex> other = buildRails(alternate.centerLine(kCenterLineStep), kRailProfile);
    vertices.insert(vertices.end(), other.begin(), other.end());
    return vertices;
}

// The sleepers of both loops in one vertex list.
std::vector<engine::Vertex> sleeperVertices(const TrackLoop &main, const TrackLoop &alternate) {
    std::vector<engine::Vertex> vertices =
        buildSleepers(main.centerLine(kCenterLineStep), kSleeperSpacing, kSleeperSize);
    const std::vector<engine::Vertex> other =
        buildSleepers(alternate.centerLine(kCenterLineStep), kSleeperSpacing, kSleeperSize);
    vertices.insert(vertices.end(), other.begin(), other.end());
    return vertices;
}

// The main loop, then the alternate loop. Both start and end at the station, so the strip runs on without a jump.
std::vector<glm::vec3> roadCenterLine(const TrackLoop &main, const TrackLoop &alternate) {
    std::vector<glm::vec3> points = main.centerLine(kCenterLineStep);
    const std::vector<glm::vec3> other = alternate.centerLine(kCenterLineStep);
    points.insert(points.end(), other.begin(), other.end());
    return points;
}

// A 1x1 texture of one color, for objects without an image.
engine::Texture2D solidTexture(unsigned char r, unsigned char g, unsigned char b) {
    engine::Image image;
    image.width = 1;
    image.height = 1;
    image.channels = 3;
    image.pixels = {r, g, b};
    return engine::Texture2D::fromImage(image, engine::TextureOptions{GL_REPEAT, GL_NEAREST, GL_NEAREST, false});
}

// Two triangles that cover the screen in normalized device coordinates (triangle strip).
constexpr std::array<glm::vec3, 4> kScreenCorners{
    {{-1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, 0.0f}, {-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}}};

void printControls() {
    std::cout << "Controls:\n"
                 "  WASD          fly the camera (Shift: faster, Space / Ctrl: up / down)\n"
                 "  Left click    look around (Escape: stop)\n"
                 "  C             ride the track / free camera\n"
                 "  Up / Down     faster / slower\n"
                 "  Left click    the red button at the station switches the track at the end of the lap\n"
                 "  N             jump to noon or midnight\n"
                 "  T             pause / resume the day-night cycle\n"
                 "  [ / ]         move the time of day back / forward\n"
                 "  B             bloom on / off (best at night)\n"
                 "  1 / 2 / 3     no effect / blur / edges"
              << std::endl;
}

} // namespace

RollercoasterDemo::RollercoasterDemo()
    : engine::Application(makeConfig()), mainLoop_(mainLoop()), alternateLoop_(alternateLoop()),
      bezierShader_(engine::loadShader(assets(), "demo/shaders/bezier")),
      groundShader_(engine::loadShader(assets(), "demo/shaders/ground")),
      defaultShader_(engine::loadShader(assets(), "demo/shaders/default")),
      lightsourceShader_(engine::loadShader(assets(), "demo/shaders/lightsource")),
      skyShader_(engine::loadShader(assets(), "demo/shaders/sky")),
      // Boxes with the shared Vertex layout.
      cubeMesh_(engine::cubeVertices()),
      // Large enough that its edge is always lost in the fog. The grass is procedural (no texture).
      groundMesh_(engine::planeVertices(300.0f, 300.0f)),
      roadMesh_(engine::Mesh::positionsOnly(buildRoadStrip(roadCenterLine(mainLoop_, alternateLoop_), kRoadWidth),
                                            GL_TRIANGLE_STRIP)),
      railMesh_(railVertices(mainLoop_, alternateLoop_)), sleeperMesh_(sleeperVertices(mainLoop_, alternateLoop_)),
      skyMesh_(engine::Mesh::positionsOnly(kScreenCorners, GL_TRIANGLE_STRIP)),
      whiteTexture_(solidTexture(255, 255, 255)),
      picking_(assets(), window().framebufferWidth(), window().framebufferHeight()),
      post_(assets(), window().framebufferWidth(), window().framebufferHeight()),
      overlayTexture_(loadTexture(assets(), "demo/textures/GreenScreen.png",
                                  engine::TextureOptions{GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, true}, 4)) {
    // Start above the scene, looking over the track toward the sunset side.
    camera_.position = glm::vec3(-22.0f, 7.0f, 28.0f);
    camera_.orientation = glm::normalize(glm::vec3(6.0f, 0.0f, -4.0f) - camera_.position);
    camera_.farPlane = 400.0f;
    buildScene();
    updateDayNight(0.0f);
    printControls();
}

RollercoasterDemo::TrackPoint RollercoasterDemo::trackPoint(float t) const {
    const TrackLoop &loop = activeLoop();
    return {loop.positionAt(t), loop.directionAt(t)};
}

void RollercoasterDemo::update(float dt) {
    if (input().wasKeyPressed(GLFW_KEY_C)) {
        povMode_ = !povMode_;
        input().setCursorMode(GLFW_CURSOR_NORMAL);
        if (povMode_)
            savedCamera_ = camera_;
        else
            camera_ = savedCamera_;
    }

    // Animation speed control
    if (input().isKeyDown(GLFW_KEY_UP))
        speed_ += 0.6f * dt;
    if (input().isKeyDown(GLFW_KEY_DOWN))
        speed_ -= 0.6f * dt;

    // Camera update
    if (povMode_) {
        const TrackPoint cart = trackPoint(runner_.progress());
        camera_.position = cart.position + glm::vec3(0, kRailTop + 1.1f, 0); // above the cart walls
        camera_.orientation = cart.direction;
        camera_.up = glm::vec3(0, 1, 0);
    } else {
        flyController_.update(camera_, input(), window(), dt);
    }

    // Effect selection
    if (input().isKeyDown(GLFW_KEY_1))
        effect_ = engine::ScreenEffect::None;
    if (input().isKeyDown(GLFW_KEY_2))
        effect_ = engine::ScreenEffect::Blur;
    if (input().isKeyDown(GLFW_KEY_3))
        effect_ = engine::ScreenEffect::Edges;

    // Bloom toggle (on by default; it is the most expensive pass)
    if (input().wasKeyPressed(GLFW_KEY_B))
        bloom_ = !bloom_;

    updateDayNight(dt);
    pressTime_ = std::max(pressTime_ - dt, 0.0f);

    // Move along the track at the same speed on both loops; the runner applies a pending switch at the lap end.
    const bool wasAlternate = runner_.onAlternateLoop();
    runner_.advance(kTrackSpeed * speed_ * dt / activeLoop().length());
    if (runner_.onAlternateLoop() != wasAlternate)
        std::cout << (runner_.onAlternateLoop() ? "Switch is ON" : "Switch is OFF") << std::endl;
}

void RollercoasterDemo::render() {
    // The render targets follow the framebuffer size. A minimized window has no pixels to draw.
    const int pixelWidth = window().framebufferWidth();
    const int pixelHeight = window().framebufferHeight();
    if (pixelWidth == 0 || pixelHeight == 0)
        return;
    picking_.resize(pixelWidth, pixelHeight);
    post_.resize(pixelWidth, pixelHeight);
    const float aspect = static_cast<float>(pixelWidth) / pixelHeight;

    scene_.camera = camera_;
    placeCart();

    // 1. Picking pass, only on a left click with a free cursor
    if (input().wasMousePressed(GLFW_MOUSE_BUTTON_LEFT) && (povMode_ || !flyController_.looking())) {
        // The cursor is in screen coordinates; the picking buffer is in framebuffer pixels.
        const glm::dvec2 cursor = input().cursorPosition();
        const glm::dvec2 scale(static_cast<double>(pixelWidth) / window().width(),
                               static_cast<double>(pixelHeight) / window().height());
        const engine::ObjectId picked = picking_.pick(
            scene_, aspect, glm::ivec2(static_cast<int>(cursor.x * scale.x), static_cast<int>(cursor.y * scale.y)));
        if (picked != 0 && std::find(buttonCapIds_.begin(), buttonCapIds_.end(), picked) != buttonCapIds_.end()) {
            runner_.requestSwitch();
            pressTime_ = kPressDuration;
            std::cout << "Button pressed!" << std::endl;
        }
    }

    placeButton();

    // 2. Main render pass into the HDR targets
    post_.beginScene();

    // Ground, track, control post, cart and the light sources, in insertion order
    renderer_.render(scene_, aspect);

    // 3. Bloom, screen effect and overlay to the screen
    engine::PostSettings settings;
    settings.effect = effect_;
    settings.bloom = bloom_;
    settings.bloomIntensity = kBloomIntensity;
    settings.exposure = exposure_;
    settings.overlay = &overlayTexture_;
    post_.endScene(settings);
}

void RollercoasterDemo::updateDayNight(float dt) {
    if (input().wasKeyPressed(GLFW_KEY_T))
        cyclePaused_ = !cyclePaused_;
    if (input().wasKeyPressed(GLFW_KEY_N)) {
        // Day goes to midnight, night goes to noon.
        const bool sunUp = timeOfDay_ > 0.25f && timeOfDay_ < 0.75f;
        timeOfDay_ = sunUp ? 0.0f : 0.5f;
    }
    if (input().isKeyDown(GLFW_KEY_LEFT_BRACKET))
        timeOfDay_ -= kScrubSpeed * dt;
    if (input().isKeyDown(GLFW_KEY_RIGHT_BRACKET))
        timeOfDay_ += kScrubSpeed * dt;
    if (!cyclePaused_)
        timeOfDay_ += dt / kDayLengthSeconds;
    timeOfDay_ -= std::floor(timeOfDay_);

    const DayNightState state = dayNightAt(timeOfDay_);
    scene_.environment = state.environment;
    exposure_ = state.exposure;

    // The point lights and the glass flicker together. The lights are the lamps, in the order of lampGlassIds_.
    elapsed_ += dt;
    const float glow = glm::mix(kLampGlowDay, kLampGlowNight, state.lampLevel);
    for (size_t i = 0; i < lampGlassIds_.size(); ++i) {
        const float flicker = glm::mix(1.0f, flameFlicker(elapsed_, static_cast<float>(i) * 2.17f), state.lampLevel);
        scene_.lights[i].color = kLampColor * (kLampLightStrength * state.lampLevel * flicker);
        scene_.object(lampGlassIds_[i]).material.color = kLampColor * (glow * flicker);
    }
}

void RollercoasterDemo::addLampPosts() {
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    int side = 1;
    for (const auto &[loop, count] :
         {std::pair{&mainLoop_, kMainLoopLamps}, std::pair{&alternateLoop_, kAlternateLoopLamps}}) {
        for (int i = 0; i < count; ++i) {
            // Spread the lamps over the loop, a little away from the shared start point.
            const float t = (i + 0.5f) / count;
            const glm::vec3 center = loop->positionAt(t);
            const glm::vec3 right = glm::normalize(glm::cross(loop->directionAt(t), up));
            const glm::vec3 base = center + right * (kLampSideOffset * side);
            side = -side;

            const glm::vec3 foot(base.x, 0.0f, base.z);
            const glm::vec3 lampPosition = foot + glm::vec3(0.0f, kLampHeight, 0.0f);
            scene_.lights.push_back({lampPosition, glm::vec3(0.0f)});

            for (const LampPart &part : kLampParts) {
                engine::RenderObject object;
                object.mesh = &cubeMesh_;
                object.material.shader = &defaultShader_;
                object.material.textures = {{"diffuse0", &whiteTexture_}};
                object.material.color = part.color;
                object.transform = glm::scale(glm::translate(glm::mat4(1.0f), foot + part.center), part.size);
                scene_.add(object);
            }

            engine::RenderObject glass;
            glass.mesh = &cubeMesh_;
            glass.material.shader = &lightsourceShader_;
            glass.material.useSceneLights = false;
            glass.transform = glm::scale(glm::translate(glm::mat4(1.0f), lampPosition), kLampGlassSize);
            lampGlassIds_.push_back(scene_.add(glass));
        }
    }
}

void RollercoasterDemo::addControlPost() {
    auto addBox = [this](const glm::mat4 &transform, const glm::vec3 &color) {
        engine::RenderObject object;
        object.mesh = &cubeMesh_;
        object.material.shader = &defaultShader_;
        object.material.textures = {{"diffuse0", &whiteTexture_}};
        object.material.color = color;
        object.transform = transform;
        return scene_.add(object);
    };

    for (const PostPart &part : kPostParts)
        addBox(glm::scale(glm::translate(glm::mat4(1.0f), kPostFoot + part.center), part.size), part.color);

    const glm::mat4 panel = panelTransform();
    for (const PostPart &part : kHeadParts)
        addBox(glm::scale(glm::translate(panel, part.center), part.size), part.color);

    for (size_t i = 0; i < kButtonCapParts.size(); ++i) {
        const engine::ObjectId id = addBox(glm::mat4(1.0f), kButtonColor);
        scene_.object(id).pickable = true;
        buttonCapIds_.push_back(id);
    }
    placeButton();
}

void RollercoasterDemo::placeButton() {
    // Down and up again in a straight line: 0 at the start and the end, the full depth in the middle.
    const float s = 1.0f - pressTime_ / kPressDuration;
    const float depth = pressTime_ > 0.0f ? kPressDepth * (1.0f - std::abs(2.0f * s - 1.0f)) : 0.0f;

    // A slow pulse while the switch waits for the end of the lap.
    const float pulse = 0.75f + 0.25f * std::sin(elapsed_ * 4.0f);
    const float glow = runner_.switchPending() ? kButtonArmedGlow * pulse : kButtonIdleGlow;

    const glm::mat4 panel = panelTransform();
    for (size_t i = 0; i < kButtonCapParts.size(); ++i) {
        const CapPart &part = kButtonCapParts[i];
        glm::mat4 transform = glm::translate(panel, part.center - glm::vec3(0.0f, depth, 0.0f));
        transform = glm::rotate(transform, glm::radians(part.turn), glm::vec3(0.0f, 1.0f, 0.0f));
        engine::RenderObject &object = scene_.object(buttonCapIds_[i]);
        object.transform = glm::scale(transform, part.size);
        object.material.emission = kButtonGlowColor * glow;
    }
}

void RollercoasterDemo::buildScene() {
    // The sky is drawn first, just in front of the far plane; everything else hides it.
    engine::RenderObject sky;
    sky.mesh = &skyMesh_;
    sky.material.shader = &skyShader_;
    sky.material.useSceneLights = false;
    scene_.add(sky);

    engine::RenderObject ground;
    ground.mesh = &groundMesh_;
    ground.material.shader = &groundShader_;
    scene_.add(ground);

    engine::RenderObject trackObject;
    trackObject.mesh = &roadMesh_;
    trackObject.material.shader = &bezierShader_;
    scene_.add(trackObject);

    engine::RenderObject sleepers;
    sleepers.mesh = &sleeperMesh_;
    sleepers.material.shader = &defaultShader_;
    sleepers.material.textures = {{"diffuse0", &whiteTexture_}};
    sleepers.material.color = kSleeperColor;
    scene_.add(sleepers);

    engine::RenderObject rails;
    rails.mesh = &railMesh_;
    rails.material.shader = &defaultShader_;
    rails.material.textures = {{"diffuse0", &whiteTexture_}};
    rails.material.color = kRailColor;
    scene_.add(rails);

    addControlPost();

    for (const CartPart &part : kCartParts) {
        engine::RenderObject object;
        object.mesh = &cubeMesh_;
        object.material.shader = &defaultShader_;
        object.material.textures = {{"diffuse0", &whiteTexture_}};
        object.material.color = part.color;
        cartPartIds_.push_back(scene_.add(object));
    }
    placeCart();

    addLampPosts();

    scene_.camera = camera_;
}

glm::mat4 RollercoasterDemo::cartTransform() const {
    const TrackPoint point = trackPoint(runner_.progress());
    const glm::vec3 up(0, 1, 0);
    // cross(up, forward) keeps the basis right-handed (a rotation, not a mirror).
    const glm::vec3 side = glm::normalize(glm::cross(up, point.direction));
    const glm::vec3 cartUp = glm::normalize(glm::cross(point.direction, side));

    // Columns: cart x (side), y (up) and z (forward) in world space, then the position.
    glm::mat4 transform(1.0f);
    transform[0] = glm::vec4(side, 0.0f);
    transform[1] = glm::vec4(cartUp, 0.0f);
    transform[2] = glm::vec4(point.direction, 0.0f);
    transform[3] = glm::vec4(point.position + cartUp * kRailTop, 1.0f);
    return transform;
}

void RollercoasterDemo::placeCart() {
    const glm::mat4 cart = cartTransform();
    for (size_t i = 0; i < kCartParts.size(); ++i) {
        const CartPart &part = kCartParts[i];
        engine::RenderObject &object = scene_.object(cartPartIds_[i]);
        object.transform = glm::scale(glm::translate(cart, part.center), part.size);
        object.visible = !povMode_; // the ride camera sits in the cart
    }
}

} // namespace demo
