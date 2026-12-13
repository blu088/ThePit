#pragma once
#include "Texture.hpp"

enum class Format { RGBA8, RGBA16F, Depth24 };

class RenderTarget {
  public:
    struct Builder {
        Builder &size(int w, int h) {
            width = w;
            height = h;
            return *this;
        }
        Builder &color(Format format);
        Builder &depth(Format format, bool compare = false);
        Builder &samples(int n) {
            count = n;
            return *this;
        }
        RenderTarget build() const;

      private:
        friend class RenderTarget;
        friend class Renderer;
        int width = 1, height = 1, count = 1;
        GLenum colorFormat = 0, depthFormat = 0;
        bool compareDepth = false;
    };

    static Builder create() { return {}; }
    RenderTarget(const RenderTarget &) = delete;
    ~RenderTarget();
    void resize(int width, int height);
    const Texture &color() const;
    const Texture &depth() const;

  private:
    friend class Renderer;
    friend class RenderPass;
    RenderTarget() = default;
    explicit RenderTarget(const Builder &config);
    void resolve() const;
    Builder config;
    Texture colorMap, depthMap;
    GLuint framebuffer = 0, multisample = 0, colorBuffer = 0, depthBuffer = 0;
    GLbitfield mask = 0;
};
