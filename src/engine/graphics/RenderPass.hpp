#pragma once
#include "Mesh.hpp"
#include "RenderTarget.hpp"
#include "ShaderProgram.hpp"

enum class Blend { Opaque, Alpha, Additive };

class Renderer;

class RenderPass {
  public:
    RenderPass(const RenderPass &) = delete;
    RenderPass &operator=(const RenderPass &) = delete;
    ~RenderPass();
    RenderPass &clear(glm::vec4 color = {});
    RenderPass &depthTest(bool enabled);
    RenderPass &depthWrite(bool enabled);
    RenderPass &blend(Blend mode);
    RenderPass &shader(ShaderProgram &program);
    template <class T> RenderPass &set(const char *name, const T &value) {
        shader().set(name, value);
        return *this;
    }
    RenderPass &texture(const char *name, const Texture &texture, int unit = 0);
    RenderPass &draw(const Mesh &mesh);
    RenderPass &drawInstanced(Mesh &mesh,
                              const std::vector<Instance> &instances);
    RenderPass &fullscreen();
    void submit();

  private:
    friend class Renderer;
    RenderPass(Renderer &renderer, const RenderTarget *target, int width,
               int height);
    void requireActive() const;
    ShaderProgram &shader() const;
    Renderer &renderer;
    const RenderTarget *target;
    ShaderProgram *program = nullptr;
    bool finished = false;
};

