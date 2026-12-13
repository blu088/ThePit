#pragma once
#include "Vertex.hpp"
#include <vector>
#include <glad/glad.h>

struct Instance {
    glm::mat4 model{1};
    glm::vec4 data{};
};

class Mesh {
  public:
    explicit Mesh(const std::vector<Vertex> &vertices,
                  GLenum usage = GL_STATIC_DRAW);
    void update(const std::vector<Vertex> &vertices);
    ~Mesh();
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;

  private:
    friend class RenderPass;
    GLuint vao = 0, buffer = 0, instances = 0;
    GLsizei count = 0;
};

