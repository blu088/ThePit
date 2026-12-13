#include "CharacterController.hpp"
#include <algorithm>
#include <cmath>

using glm::vec3;

void CharacterController::walk(float dt, vec3 wish, bool jump) {
    if (grounded && jump) {
        velocity.y = movement.jumpSpeed;
        grounded = false;
        support = -1;
    }
    wish.y = 0;
    if (grounded) {
        const vec3 desired = wish * movement.speed;
        const float response = std::min(1.f, dt * movement.groundResponse);
        velocity.x = glm::mix(velocity.x, desired.x, response);
        velocity.z = glm::mix(velocity.z, desired.z, response);
    } else {
        velocity += wish * movement.airAcceleration * dt;
        const float drag = std::max(0.f, 1 - dt * movement.airDrag);
        velocity.x *= drag;
        velocity.z *= drag;
    }
    velocity.y -= movement.gravity * dt;
}

void CharacterController::move(float dt, const CollisionWorld &world,
                               const std::function<bool(int)> &enabled,
                               const std::function<void(float)> &onLanding) {
    const Box bounds = body();
    const bool airborne = !grounded;
    const float impactSpeed = -velocity.y;
    grounded = false;
    support = -1;
    for (int axis : {1, 0, 2}) {
        const float old = feet[axis];
        const float displacement = velocity[axis] * dt;
        feet[axis] += displacement;
        for (const auto &box : world.boxes) {
            if (box.group >= 0 && enabled && !enabled(box.group))
                continue;
            if (!box.clipAxis(bounds, feet, axis, old, displacement))
                continue;
            velocity[axis] = 0;
            if (axis == 1 && displacement < 0) {
                grounded = true;
                support = box.group;
            }
        }
        if (axis == 1 && airborne && grounded && onLanding)
            onLanding(impactSpeed);
    }
}

bool CharacterController::clipCeiling(const Box &ceiling, float dt) {
    const float head = feet.y + height;
    if (velocity.y <= 0 || head < ceiling.lo.y ||
        head - velocity.y * dt > ceiling.lo.y + .0001f ||
        !ceiling.overlapsExcept(body(), feet, 1))
        return false;
    feet.y = ceiling.lo.y - height;
    velocity.y = 0;
    return true;
}

void CharacterController::pushOutSides(const Box &bounds) {
    const vec3 mid = (bounds.lo + bounds.hi) * .5f;
    const vec3 depth =
        (bounds.hi - bounds.lo) * .5f + vec3(radius) - glm::abs(feet - mid);
    const int axis = depth.x < depth.z ? 0 : 2;
    if (depth[axis] <= 0)
        return;
    const float shift = std::copysign(depth[axis], feet[axis] - mid[axis]);
    feet[axis] += shift;
    if (velocity[axis] * shift < 0)
        velocity[axis] = 0;
}
