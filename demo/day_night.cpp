#include "day_night.h"

#include <array>
#include <cmath>

#include <glm/gtc/constants.hpp>

namespace demo {

namespace {

// Colors at one sun elevation (the y of the unit vector to the sun).
struct SkyKey {
    float elevation;
    glm::vec3 zenith;
    glm::vec3 horizon;
    glm::vec3 ambientSky;
    glm::vec3 ambientGround;
    glm::vec3 sun;
};

// Night, blue hour, sunset, golden hour, day. Sorted by elevation.
// clang-format off
constexpr std::array<SkyKey, 5> kSkyKeys{{
    {-0.35f, {0.010f, 0.018f, 0.055f}, {0.030f, 0.040f, 0.080f}, {0.035f, 0.045f, 0.090f}, {0.010f, 0.012f, 0.015f}, {0.0f, 0.0f, 0.0f}},
    {-0.12f, {0.035f, 0.050f, 0.160f}, {0.120f, 0.110f, 0.220f}, {0.080f, 0.090f, 0.180f}, {0.030f, 0.030f, 0.040f}, {0.0f, 0.0f, 0.0f}},
    { 0.00f, {0.110f, 0.150f, 0.360f}, {0.850f, 0.420f, 0.220f}, {0.280f, 0.220f, 0.260f}, {0.120f, 0.090f, 0.070f}, {1.0f, 0.40f, 0.15f}},
    { 0.12f, {0.170f, 0.290f, 0.600f}, {0.850f, 0.650f, 0.450f}, {0.350f, 0.360f, 0.420f}, {0.160f, 0.150f, 0.100f}, {1.6f, 1.05f, 0.60f}},
    { 0.40f, {0.150f, 0.370f, 0.850f}, {0.620f, 0.780f, 0.950f}, {0.400f, 0.480f, 0.600f}, {0.200f, 0.190f, 0.130f}, {1.7f, 1.58f, 1.38f}},
}};
// clang-format on

const glm::vec3 kMoonLight(0.16f, 0.20f, 0.32f);

SkyKey interpolate(float elevation) {
    if (elevation <= kSkyKeys.front().elevation)
        return kSkyKeys.front();
    for (size_t i = 1; i < kSkyKeys.size(); ++i) {
        const SkyKey &a = kSkyKeys[i - 1];
        const SkyKey &b = kSkyKeys[i];
        if (elevation <= b.elevation) {
            const float f = glm::smoothstep(a.elevation, b.elevation, elevation);
            return {elevation,
                    glm::mix(a.zenith, b.zenith, f),
                    glm::mix(a.horizon, b.horizon, f),
                    glm::mix(a.ambientSky, b.ambientSky, f),
                    glm::mix(a.ambientGround, b.ambientGround, f),
                    glm::mix(a.sun, b.sun, f)};
        }
    }
    return kSkyKeys.back();
}

} // namespace

DayNightState dayNightAt(float timeOfDay) {
    // The sun turns around a tilted axis: it rises at -x, is highest at noon and sets at +x, always on the -z side.
    // The start camera looks toward the sunset.
    const float angle = (timeOfDay - 0.25f) * glm::two_pi<float>();
    const glm::vec3 sunDirection = glm::normalize(glm::vec3(-std::cos(angle), std::sin(angle) * 0.85f, -0.9f));
    const float elevation = sunDirection.y;
    const SkyKey sky = interpolate(elevation);

    DayNightState state;
    engine::Environment &env = state.environment;
    env.sunDirection = sunDirection;
    env.skyZenith = sky.zenith;
    env.skyHorizon = sky.horizon;
    env.ambientSky = sky.ambientSky;
    env.ambientGround = sky.ambientGround;
    env.fogColor = sky.horizon;

    // The key light is the sun while it is up and the moon (opposite the sun) while the sun is down.
    // Both are 0 at the horizon, so the switch is not visible.
    if (elevation > 0.0f) {
        env.keyLightDirection = sunDirection;
        env.keyLightColor = sky.sun * glm::smoothstep(0.0f, 0.06f, elevation);
    } else {
        env.keyLightDirection = -sunDirection;
        env.keyLightColor = kMoonLight * glm::smoothstep(0.0f, 0.15f, -elevation);
    }

    const float night = 1.0f - glm::smoothstep(-0.3f, 0.0f, elevation);
    env.fogDensity = glm::mix(0.011f, 0.025f, night);
    state.lampLevel = 1.0f - glm::smoothstep(-0.08f, 0.10f, elevation);
    state.exposure = glm::mix(1.0f, 1.6f, night);
    return state;
}

} // namespace demo
