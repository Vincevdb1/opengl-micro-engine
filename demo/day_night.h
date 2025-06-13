#pragma once

#include <engine/scene/scene.h>

namespace demo {

// Sky, light and fog at one time of day.
struct DayNightState {
    engine::Environment environment;
    // 0 by day, 1 at night. Lamps fade in at dusk and fade out at dawn.
    float lampLevel = 0.0f;
    // Exposure for the tone mapping. A little higher at night so the moonlit scene stays readable.
    float exposure = 1.0f;
};

// timeOfDay in [0, 1): 0 is midnight, 0.25 sunrise, 0.5 noon, 0.75 sunset.
DayNightState dayNightAt(float timeOfDay);

} // namespace demo
