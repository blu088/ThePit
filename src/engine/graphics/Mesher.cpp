#include "Mesher.hpp"

#include <stdexcept>
#include <utility>

using glm::vec3;

Mesher &Mesher::triangle(vec3 a, vec3 b, vec3 c, vec3 color) {
    const vec3 n = glm::normalize(glm::cross(b - a, c - a));
    vertices.insert(
        vertices.end(),
        {{a, n, {0, 0}, color}, {b, n, {1, 0}, color}, {c, n, {0, 1}, color}});
    return *this;
}

Mesher &Mesher::quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 color,
                     glm::vec2 tiles) {
    const vec3 n = glm::normalize(glm::cross(b - a, c - a));
    const Vertex p{a, n, {0, 0}, color}, q{b, n, {tiles.x, 0}, color},
        r{c, n, tiles, color}, s{d, n, {0, tiles.y}, color};
    vertices.insert(vertices.end(), {p, q, r, p, r, s});
    return *this;
}

Mesher &Mesher::box(vec3 center, vec3 size, vec3 color) {
    const vec3 a = center - size * .5f, b = center + size * .5f;
    const vec3 x(size.x, 0, 0), y(0, size.y, 0), z(0, 0, size.z);
    const auto face = [&](vec3 p, vec3 u, vec3 v) {
        quad(p, p + u, p + u + v, p + v, color,
             glm::vec2(glm::length(u), glm::length(v)) / 3.5f);
    };
    face(a + x, -x, y);
    face(a + z, x, y);
    face(a, z, y);
    face(b - y, -z, y);
    face(a + y, z, x);
    face(a, x, z);
    return *this;
}

Mesher &Mesher::append(const std::vector<Vertex> &triangles) {
    if (triangles.size() % 3)
        throw std::invalid_argument("expected complete triangles");
    vertices.insert(vertices.end(), triangles.begin(), triangles.end());
    return *this;
}

Mesher &Mesher::obj(const std::filesystem::path &path,
                    const std::string &object) {
    const auto start = vertices.size();
    for (const auto &part : loadObj(path))
        if (object.empty() || part.name == object)
            append(part.vertices);
    if (vertices.size() == start)
        throw std::runtime_error(path.string() + " missing object " + object);
    return *this;
}

std::vector<Vertex> Mesher::build() { return std::exchange(vertices, {}); }
