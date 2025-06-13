#pragma once

#include <vector>

#include "engine/render/vertex.h"

namespace engine {

// CPU-side vertex data for simple shapes (no GL calls).

// 36 vertices of a unit cube centred at the origin (6 faces, 2 triangles each, red vertex color).
std::vector<Vertex> cubeVertices();
// The first 6 vertices of the cube: one square facing -Z.
std::vector<Vertex> quadVertices();
// Two triangles on y = 0 spanning [-halfSize, halfSize] in x and z. Normal (0,1,0), color (0,0,0),
// texture coordinates from 0 to uvRepeat.
std::vector<Vertex> planeVertices(float halfSize, float uvRepeat);

} // namespace engine
