#pragma once

#include "Climb.hpp"
#include "engine/graphics/Mesher.hpp"

struct Ruin {
    std::vector<Vertex> concrete, details, sky;
    struct Rod {
        vec3 anchor;
        std::vector<Vertex> mesh, proxy;
    };
    std::vector<Rod> steel;
    struct RodInstance {
        glm::mat4 model;
        glm::vec4 crop;
    };
    struct Reinforcement {
        glm::mat4 model;
        int fragile;
        std::vector<RodInstance> rods;
    };
    std::vector<Reinforcement> reinforcement;
    struct Span {
        std::vector<Vertex> concrete, steel;
    };
    std::vector<Span> fragile;
    Shaft shaft;
    glm::vec4 aperture;
    explicit Ruin(const std::filesystem::path &assets, unsigned seed = 9077);
};
