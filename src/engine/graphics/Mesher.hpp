#pragma once
#include "Obj.hpp"

struct Mesher {
    std::vector<Vertex> vertices;

    Mesher &triangle(glm::vec3 a, glm::vec3 b, glm::vec3 c,
                     glm::vec3 color = glm::vec3(1));
    Mesher &quad(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
                 glm::vec3 color = glm::vec3(1), glm::vec2 tiles = {1, 1});
    Mesher &box(glm::vec3 center, glm::vec3 size,
                glm::vec3 color = glm::vec3(1));
    Mesher &append(const std::vector<Vertex> &triangles);
    Mesher &obj(const std::filesystem::path &path,
                const std::string &object = {});
    std::vector<Vertex> build();
};
