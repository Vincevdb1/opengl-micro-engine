#include "track.h"

#include <algorithm>
#include <cmath>

#include <engine/render/primitives.h>

namespace demo {

namespace {

// Drops points equal to the one before: their direction would normalize to NaN.
std::vector<glm::vec3> withoutRepeats(const std::vector<glm::vec3> &line) {
    std::vector<glm::vec3> points;
    for (const glm::vec3 &p : line) {
        if (points.empty() || p != points.back())
            points.push_back(p);
    }
    return points;
}

const glm::vec3 kUp(0.0f, 1.0f, 0.0f);

// Horizontal unit vector across the line at point i (cross(up, direction)), from the neighbors of i.
glm::vec3 sideAt(const std::vector<glm::vec3> &points, size_t i) {
    const glm::vec3 &before = points[i == 0 ? 0 : i - 1];
    const glm::vec3 &after = points[std::min(i + 1, points.size() - 1)];
    return glm::normalize(glm::cross(kUp, after - before));
}

// Two triangles for the quad a0 a1 b1 b0, all with one normal per end (a, b).
void addQuad(std::vector<engine::Vertex> &out, const glm::vec3 &a0, const glm::vec3 &a1, const glm::vec3 &b0,
             const glm::vec3 &b1, const glm::vec3 &normalA, const glm::vec3 &normalB) {
    const glm::vec3 white(1.0f);
    const glm::vec2 uv(0.0f);
    out.push_back({a0, normalA, white, uv});
    out.push_back({a1, normalA, white, uv});
    out.push_back({b1, normalB, white, uv});
    out.push_back({b1, normalB, white, uv});
    out.push_back({b0, normalB, white, uv});
    out.push_back({a0, normalA, white, uv});
}

} // namespace

constexpr int kSamplesPerCurve = 64;

TrackLoop::TrackLoop(const std::vector<glm::vec3> &waypoints) {
    // One curve from each waypoint P1 to the next P2, with the neighbors P0 and P3 setting the tangents.
    // Bezier handles of the centripetal Catmull-Rom segment (alpha = 0.5), from Yuksel, Schaefer and Keyser,
    // "Parameterization and applications of Catmull-Rom curves" (2011).
    const size_t n = waypoints.size();
    for (size_t i = 0; i < n; ++i) {
        const glm::vec3 &p0 = waypoints[(i + n - 1) % n];
        const glm::vec3 &p1 = waypoints[i];
        const glm::vec3 &p2 = waypoints[(i + 1) % n];
        const glm::vec3 &p3 = waypoints[(i + 2) % n];
        const float d1 = std::sqrt(glm::length(p1 - p0));
        const float d2 = std::sqrt(glm::length(p2 - p1));
        const float d3 = std::sqrt(glm::length(p3 - p2));
        const glm::vec3 b1 =
            (d1 * d1 * p2 - d2 * d2 * p0 + (2.0f * d1 * d1 + 3.0f * d1 * d2 + d2 * d2) * p1) / (3.0f * d1 * (d1 + d2));
        const glm::vec3 b2 =
            (d3 * d3 * p1 - d2 * d2 * p3 + (2.0f * d3 * d3 + 3.0f * d3 * d2 + d2 * d2) * p2) / (3.0f * d3 * (d3 + d2));
        curves_.push_back({{p1, b1, b2, p2}});
    }

    arcLength_.reserve(curves_.size() * kSamplesPerCurve + 1);
    arcLength_.push_back(0.0f);
    for (const engine::CubicBezier &curve : curves_) {
        const std::vector<glm::vec3> points = curve.sample(kSamplesPerCurve);
        for (size_t i = 1; i < points.size(); ++i)
            arcLength_.push_back(arcLength_.back() + glm::length(points[i] - points[i - 1]));
    }
}

std::pair<const engine::CubicBezier *, float> TrackLoop::curveAt(float distance) const {
    // The table step that holds the distance, then a linear guess of the parameter inside that step.
    const auto it = std::upper_bound(arcLength_.begin(), arcLength_.end(), distance);
    const size_t step = std::clamp<size_t>(static_cast<size_t>(it - arcLength_.begin()), 1, arcLength_.size() - 1) - 1;
    const float stepLength = arcLength_[step + 1] - arcLength_[step];
    const float fraction =
        stepLength > 0.0f ? glm::clamp((distance - arcLength_[step]) / stepLength, 0.0f, 1.0f) : 0.0f;

    const size_t curve = step / kSamplesPerCurve;
    const float localT = (static_cast<float>(step % kSamplesPerCurve) + fraction) / kSamplesPerCurve;
    return {&curves_[curve], localT};
}

glm::vec3 TrackLoop::positionAt(float t) const {
    const auto [curve, localT] = curveAt((t - std::floor(t)) * length());
    return curve->pointAt(localT);
}

glm::vec3 TrackLoop::directionAt(float t) const {
    const auto [curve, localT] = curveAt((t - std::floor(t)) * length());
    return glm::normalize(curve->tangentAt(localT));
}

std::vector<glm::vec3> TrackLoop::centerLine(float step) const {
    const int count = std::max(1, static_cast<int>(std::ceil(length() / step)));
    std::vector<glm::vec3> points;
    points.reserve(static_cast<size_t>(count) + 1);
    for (int i = 0; i < count; ++i)
        points.push_back(positionAt(static_cast<float>(i) / count));
    points.push_back(points.front());
    return points;
}

namespace {

// The station: a straight run along +z through the origin that both loops share.
const glm::vec3 kStationIn(0.0f, 0.01f, -12.0f);
const glm::vec3 kStation(0.0f, 0.01f, 0.0f);
const glm::vec3 kStationOut(0.0f, 0.01f, 12.0f);

glm::vec3 ground(float x, float z) { return glm::vec3(x, 0.01f, z); }

} // namespace

TrackLoop mainLoop() {
    // A wide loop to the west, with an S-bend on the far side.
    return TrackLoop({kStation, kStationOut, ground(-3.0f, 24.0f), ground(-12.0f, 32.0f), ground(-25.0f, 33.0f),
                      ground(-34.0f, 25.0f), ground(-35.0f, 12.0f), ground(-28.0f, 2.0f), ground(-24.0f, -8.0f),
                      ground(-28.0f, -19.0f), ground(-24.0f, -31.0f), ground(-13.0f, -37.0f), ground(-3.0f, -30.0f),
                      kStationIn});
}

TrackLoop alternateLoop() {
    // A loop to the east that comes back to the station from the south-east.
    return TrackLoop({kStation, kStationOut, ground(5.0f, 22.0f), ground(16.0f, 27.0f), ground(28.0f, 23.0f),
                      ground(33.0f, 11.0f), ground(32.0f, -2.0f), ground(29.0f, -15.0f), ground(22.0f, -27.0f),
                      ground(12.0f, -34.0f), ground(4.0f, -30.0f), kStationIn});
}

std::vector<glm::vec3> buildRoadStrip(const std::vector<glm::vec3> &centerLine, float width) {
    const std::vector<glm::vec3> points = withoutRepeats(centerLine);

    std::vector<glm::vec3> strip;
    if (points.size() < 2)
        return strip;
    strip.reserve(points.size() * 2);

    for (size_t i = 0; i < points.size(); ++i) {
        const glm::vec3 side = sideAt(points, i);
        strip.push_back(points[i] + side * (width / 2.0f));
        strip.push_back(points[i] - side * (width / 2.0f));
    }
    return strip;
}

std::vector<engine::Vertex> buildRails(const std::vector<glm::vec3> &centerLine, const RailProfile &profile) {
    const std::vector<glm::vec3> points = withoutRepeats(centerLine);
    std::vector<engine::Vertex> vertices;
    if (points.size() < 2)
        return vertices;
    vertices.reserve((points.size() - 1) * 2 * 3 * 6);

    const float halfWidth = profile.width / 2.0f;
    for (const float rail : {-1.0f, 1.0f}) {
        // Corners of the cross section at point i: bottom and top of the -side and +side faces.
        struct Section {
            glm::vec3 lowMinus, highMinus, lowPlus, highPlus, side;
        };
        auto sectionAt = [&](size_t i) {
            const glm::vec3 side = sideAt(points, i);
            const glm::vec3 center = points[i] + side * (rail * profile.gauge / 2.0f) + kUp * profile.base;
            const glm::vec3 top = kUp * profile.height;
            return Section{center - side * halfWidth, center - side * halfWidth + top, center + side * halfWidth,
                           center + side * halfWidth + top, side};
        };
        Section a = sectionAt(0);
        for (size_t i = 0; i + 1 < points.size(); ++i) {
            const Section b = sectionAt(i + 1);
            addQuad(vertices, a.highMinus, a.highPlus, b.highMinus, b.highPlus, kUp, kUp);
            addQuad(vertices, a.lowPlus, a.highPlus, b.lowPlus, b.highPlus, a.side, b.side);
            addQuad(vertices, a.lowMinus, a.highMinus, b.lowMinus, b.highMinus, -a.side, -b.side);
            a = b;
        }
    }
    return vertices;
}

std::vector<engine::Vertex> buildSleepers(const std::vector<glm::vec3> &centerLine, float spacing,
                                          const glm::vec3 &size) {
    const std::vector<glm::vec3> points = withoutRepeats(centerLine);
    const std::vector<engine::Vertex> cube = engine::cubeVertices();
    std::vector<engine::Vertex> vertices;

    // Walk the line and put a sleeper each time the walked length passes the next multiple of spacing.
    float nextAt = spacing / 2.0f;
    float walked = 0.0f;
    for (size_t i = 0; i + 1 < points.size(); ++i) {
        const glm::vec3 segment = points[i + 1] - points[i];
        const float length = glm::length(segment);
        const glm::vec3 forward = segment / length;
        const glm::vec3 side = glm::normalize(glm::cross(kUp, forward));
        while (nextAt <= walked + length) {
            const glm::vec3 center = points[i] + forward * (nextAt - walked) + kUp * (size.y / 2.0f);
            for (const engine::Vertex &v : cube) {
                const glm::vec3 position = center + side * (v.position.x * size.x) + kUp * (v.position.y * size.y) +
                                           forward * (v.position.z * size.z);
                const glm::vec3 normal = side * v.normal.x + kUp * v.normal.y + forward * v.normal.z;
                vertices.push_back({position, normal, glm::vec3(1.0f), v.texUV});
            }
            nextAt += spacing;
        }
        walked += length;
    }
    return vertices;
}

void TrackRunner::advance(float distance) {
    t_ += distance;
    if (t_ >= 1.0f) {
        t_ = std::fmod(t_, 1.0f);
        if (switchPending_) {
            onAlternate_ = !onAlternate_;
            switchPending_ = false;
        }
    }
}

} // namespace demo
