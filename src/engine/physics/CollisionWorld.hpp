#pragma once
#include <array>
#include <functional>
#include <glm/glm.hpp>
#include <optional>
#include <vector>

struct Box {
    glm::vec3 lo, hi;
    int group = -1;

    bool overlapsExcept(const Box &body, glm::vec3 position, int axis) const;
    bool clipAxis(const Box &body, glm::vec3 &position, int axis,
                  float previous, float displacement) const;
};

using Triangle = std::array<glm::vec3, 3>;

struct SurfaceHit {
    glm::vec3 point, normal;
    float distance;
    int group = -1;
};

std::optional<SurfaceHit> trace(glm::vec3 from, glm::vec3 direction,
                                float range,
                                const std::vector<Triangle> &surfaces,
                                std::size_t faceLimit = std::size_t(-1));

struct CollisionWorld {
    struct Geometry {
        std::vector<Triangle> surfaces;
        std::size_t solidCount = 0;
    };
    std::vector<Box> boxes;
    Geometry fixed;
    std::vector<Geometry> groups;

    class Raycast {
      public:
        explicit Raycast(const CollisionWorld &world) : world(world) {}
        Raycast &from(glm::vec3 point) {
            origin = point;
            return *this;
        }
        Raycast &direction(glm::vec3 value) {
            dir = value;
            return *this;
        }
        Raycast &distance(float value) {
            range = value;
            return *this;
        }
        Raycast &solidsOnly(bool value = true) {
            solid = value;
            return *this;
        }
        std::optional<SurfaceHit>
        cast(const std::function<bool(int)> &enabled = {}) const;

      private:
        const CollisionWorld &world;
        glm::vec3 origin{}, dir{};
        float range = 0;
        bool solid = false;
    };
    Raycast raycast() const { return Raycast(*this); }
};
