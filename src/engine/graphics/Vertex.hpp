#pragma once
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position, normal;
    glm::vec2 uv;
    glm::vec3 color{1};
    glm::vec2 auxiliary{0};
};

