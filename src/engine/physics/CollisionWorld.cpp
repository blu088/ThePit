#include "CollisionWorld.hpp"
#include <algorithm>
#include <cmath>

using glm::vec3;

namespace {
constexpr float epsilon = .0001f;
}

bool Box::overlapsExcept(const Box &body, vec3 position, int axis) const {
    for (int i = 0; i < 3; ++i) {
        if (i == axis)
            continue;
        if (position[i] + body.hi[i] <= lo[i] + epsilon ||
            position[i] + body.lo[i] >= hi[i] - epsilon)
            return false;
    }
    return true;
}

bool Box::clipAxis(const Box &body, vec3 &position, int axis, float previous,
                   float displacement) const {
    if (!overlapsExcept(body, position, axis))
        return false;
    const float low = lo[axis] - body.hi[axis], high = hi[axis] - body.lo[axis];
    if (displacement > 0 && previous <= low + epsilon && position[axis] >= low)
        position[axis] = low;
    else if (displacement < 0 && previous >= high - epsilon &&
             position[axis] <= high)
        position[axis] = high;
    else
        return false;
    return true;
}

std::optional<SurfaceHit> trace(vec3 from, vec3 direction, float range,
                                const std::vector<Triangle> &surfaces,
                                std::size_t faceLimit) {
    std::optional<SurfaceHit> closest;
    for (std::size_t i = 0; i < std::min(faceLimit, surfaces.size()); ++i) {
        const auto &triangle = surfaces[i];
        const vec3 a = triangle[1] - triangle[0], b = triangle[2] - triangle[0];
        const vec3 cross = glm::cross(direction, b);
        const float determinant = glm::dot(a, cross);
        if (std::abs(determinant) < 1e-6f)
            continue;
        const vec3 offset = from - triangle[0];
        const float u = glm::dot(offset, cross) / determinant;
        const vec3 q = glm::cross(offset, a);
        const float v = glm::dot(direction, q) / determinant;
        const float distance = glm::dot(b, q) / determinant;
        if (u < -1e-5f || v < -1e-5f || u + v > 1.00001f || distance < .03f ||
            distance > range)
            continue;
        const vec3 normal = glm::normalize(glm::cross(a, b));
        range = distance;
        closest = SurfaceHit{from + direction * distance,
                             glm::dot(normal, direction) < 0 ? normal : -normal,
                             distance};
    }
    return closest;
}

std::optional<SurfaceHit>
CollisionWorld::Raycast::cast(const std::function<bool(int)> &enabled) const {
    if (range <= 0 || dir == vec3(0))
        return {};
    const vec3 ray = glm::normalize(dir);
    std::optional<SurfaceHit> closest;
    const auto test = [&](const Geometry &geometry, int group) {
        const auto &faces = geometry.surfaces;
        const auto limit = solid ? geometry.solidCount : faces.size();
        if (auto hit = trace(origin, ray, closest ? closest->distance : range,
                             faces, limit)) {
            hit->group = group;
            closest = hit;
        }
    };
    test(world.fixed, -1);
    for (int i = 0; i < int(world.groups.size()); ++i)
        if (!enabled || enabled(i))
            test(world.groups[i], i);
    return closest;
}
