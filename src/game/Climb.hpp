#pragma once

#include "engine/graphics/Camera.hpp"
#include "engine/physics/CharacterController.hpp"
#include <array>
#include <cstddef>
#include <optional>
#include <vector>

using glm::vec3;

constexpr float knockdownHeight = 14.f;
constexpr float knockdownTime = 3.f;
constexpr float fractureTime = 2.f;
struct Shaft {
    CollisionWorld world;
    std::vector<vec3> levels;
    struct Tier {
        vec3 outward;
        float top;
        bool distant = false;
    };
    std::vector<Tier> tiers;
    struct Ring {
        vec3 lo, hi;
    };
    std::vector<Ring> tower;
    static constexpr float lipHeight = 4.65f, lipWidth = 1.05f;
    static float radiusAt(float y) { return 4.05f - .01f * y; }
    Box towerBounds(float y, float height) const;
    std::array<vec3, 4> salvage;
    vec3 start;
    Box exit;
};

inline constexpr std::array<vec3, 4> salvageColors{{
    {0.88f, 0.64f, 0.40f},
    {0.84f, 0.74f, 0.58f},
    {0.68f, 0.73f, 0.72f},
    {0.69f, 0.74f, 0.81f},
}};
constexpr float eyeHeight = 1.65f;
constexpr float handReach = 2.f;
constexpr float grappleRange = 16.f;
constexpr float breathTime = 2.f;
constexpr float strikeCost = .03f;
constexpr float cableFrayStamina = .30f;

float staminaDrain(float ropeLength);

enum class ClimbEvent { none, fray, snap, hardLanding };

struct Climb {
    static constexpr CharacterController::Movement locomotion{
        4.8f,
        14.f,
        6.6f,
        14.5f,
        7.f,
        .65f
    };
    std::vector<float> fractureAge;
    bool cracking = false, collapsed = false;
    CharacterController character{.28f, 1.78f, locomotion};
    float recovery = 0, fallFov = 0, fallPeak = 0;
    float fallTime = 0, fallTilt = 0;
    void updateCamera(Camera &camera) const;
    bool broken(int id) const {
        return id >= 0 && fractureAge[id] >= fractureTime;
    }
    std::optional<SurfaceHit> ray(const Shaft &shaft, vec3 origin,
                                  vec3 direction, float range,
                                  bool concreteOnly = false) const;
    vec3 checkpoint{};
    std::array<std::optional<SurfaceHit>, 2> hooks{};
    std::array<float, 2> aimRange{};
    bool aiming() const { return aimRange[0] || aimRange[1]; }
    bool pulling = false;
    float breath = 0, breathFov = 0, launchPulse = 0;
    bool launched = false;
    bool attached() const { return hooks[0] || hooks[1]; }
    float stamina = 1;
    bool strikeWarning = false;
    float strikeAge = 1, strikeFrom = 1;
    float staminaTrail() const {
        const float t = glm::smoothstep(.09f, .52f, strikeAge);
        return glm::mix(std::max(stamina, strikeFrom), stamina, t);
    }
    struct Mantle {
        vec3 start, end;
        float age = 0;
        int fragile = -1;
    };
    std::optional<Mantle> mantle;
    bool escaped = false;
    std::array<bool, salvageColors.size()> collected{};

    void respawn(Camera &camera);
    void reset(Camera &camera, const Shaft &shaft);
    std::optional<SurfaceHit> target(const Camera &camera, const Shaft &shaft,
                                     float range = handReach) const;
    bool grip(int hand, bool held, bool pressed, bool longRange,
              const Camera &camera, const Shaft &shaft);
    void grapple(int hand, const std::optional<SurfaceHit> &hit);
    ClimbEvent step(float dt, vec3 wish, bool jump, const Shaft &shaft,
                    bool jumpHeld = false);
};
