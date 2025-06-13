#pragma once

#include <utility>
#include <vector>

#include <glm/glm.hpp>

#include <engine/math/cubic_bezier.h>
#include <engine/render/vertex.h>

namespace demo {

// A closed track through a list of waypoints, with positions by arc length (constant speed).
class TrackLoop {
  public:
    // Centripetal Catmull-Rom spline through the waypoints, closed back to the first one, as one cubic Bezier
    // per waypoint. The centripetal form has no cusps or self-loops, and the tangent is continuous at each waypoint.
    explicit TrackLoop(const std::vector<glm::vec3> &waypoints);

    float length() const { return arcLength_.back(); }
    // t is the fraction of the length from the first waypoint; it wraps around, so t = 1 is the start again.
    glm::vec3 positionAt(float t) const;
    // Unit direction of travel at t.
    glm::vec3 directionAt(float t) const;
    // Points spaced evenly along the loop, at most `step` apart. The last point equals the first.
    std::vector<glm::vec3> centerLine(float step) const;

  private:
    // The curve and its parameter at distance d along the loop (d in [0, length]).
    std::pair<const engine::CubicBezier *, float> curveAt(float distance) const;

    std::vector<engine::CubicBezier> curves_;
    // Length along the loop at each of kSamplesPerCurve equal parameter steps of every curve, from 0.
    std::vector<float> arcLength_;
};

// Both loops start at the origin heading +z and share the waypoints just before and after it (the station),
// so the direction is the same at the switch point.
TrackLoop mainLoop();
TrackLoop alternateLoop();

// Triangle strip vertices (left, right, left, right, ...) for a flat road along the center line.
// A point equal to the one before is skipped.
std::vector<glm::vec3> buildRoadStrip(const std::vector<glm::vec3> &centerLine, float width);

// Cross section of one rail: distance between the two rail centers, rail width and height, and the
// height of the rail bottom above the center line.
struct RailProfile {
    float gauge;
    float width;
    float height;
    float base;
};

// Triangles (GL_TRIANGLES) for the two rails along one loop: top, inner and outer faces of each rail.
std::vector<engine::Vertex> buildRails(const std::vector<glm::vec3> &centerLine, const RailProfile &profile);

// Triangles (GL_TRIANGLES) for boxes across the track every `spacing` units of length along the center line.
// size: length across the track, height, width along the track. Each box stands on the center line.
std::vector<engine::Vertex> buildSleepers(const std::vector<glm::vec3> &centerLine, float spacing,
                                          const glm::vec3 &size);

// Progress along the current loop and the pending switch between the two loops.
class TrackRunner {
  public:
    // t += distance; when t passes 1 it wraps into [0,1) and a pending switch is applied once.
    void advance(float distance);
    void requestSwitch() { switchPending_ = true; }
    float progress() const { return t_; }
    bool onAlternateLoop() const { return onAlternate_; }
    bool switchPending() const { return switchPending_; }

  private:
    float t_ = 0.0f;
    bool onAlternate_ = false;
    bool switchPending_ = false;
};

} // namespace demo
