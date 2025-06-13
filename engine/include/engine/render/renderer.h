#pragma once

#include "engine/scene/scene.h"

namespace engine {

// Draws the visible objects of a scene in insertion order into the framebuffer that is bound.
class Renderer {
  public:
    void render(const Scene &scene, float aspect) const;
};

} // namespace engine
