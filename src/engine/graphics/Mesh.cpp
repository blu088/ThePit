#include "Mesh.hpp"
#include <cstddef>

Mesh::Mesh(const std::vector<Vertex> &vertices, GLenum usage) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &buffer);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    count = GLsizei(vertices.size());
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), usage);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, position)));
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, uv)));
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, color)));
    glVertexAttribPointer(
        4, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<void *>(offsetof(Vertex, auxiliary)));
    for (int i = 0; i < 5; ++i)
        glEnableVertexAttribArray(i);
}

void Mesh::update(const std::vector<Vertex> &vertices) {
    count = GLsizei(vertices.size());
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_STREAM_DRAW);
}

Mesh::~Mesh() {
    glDeleteBuffers(1, &instances);
    glDeleteBuffers(1, &buffer);
    glDeleteVertexArrays(1, &vao);
}

