#pragma once
#include "RenderPass.hpp"

class Renderer {
  public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;
    RenderPass pass(const RenderTarget &target);
    RenderPass pass(RenderTarget &&) = delete;
    RenderPass screen(int width, int height);

  private:
    friend class RenderPass;
    GLuint fullscreenVao = 0;
    bool active = false;
};
