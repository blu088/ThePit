#pragma once
#include "CollisionWorld.hpp"

struct CharacterController {
    struct Movement {
        float speed, groundResponse, jumpSpeed, gravity, airAcceleration,
            airDrag;
    };
    CharacterController(float radius, float height, Movement movement)
        : radius(radius), height(height), movement(movement) {}

    float radius, height;
    Movement movement;
    glm::vec3 feet{}, velocity{};
    bool grounded = false;
    int support = -1;

    void walk(float dt, glm::vec3 wish, bool jump);
    void move(float dt, const CollisionWorld &world,
              const std::function<bool(int)> &enabled = {},
              const std::function<void(float)> &onLanding = {});

    bool clipCeiling(const Box &ceiling, float dt);
    void pushOutSides(const Box &bounds);

  private:
    Box body() const {
        return {{-radius, 0, -radius}, {radius, height, radius}};
    }
};
