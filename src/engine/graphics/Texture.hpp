#pragma once

#include <filesystem>
#include <glad/glad.h>

enum class Filter { Nearest, Linear };
enum class Wrap { Repeat, Clamp };

class Texture {
  public:
    struct Builder;
    static Builder load(const std::filesystem::path &path);
    static Texture white();
    Texture(Texture &&other) noexcept;
    Texture(const Texture &) = delete;
    ~Texture();
    GLuint id() const { return handle; }

  private:
    friend class RenderTarget;
    Texture() = default;
    void allocate(int width, int height, GLenum format, const void *pixels,
                  Filter filter, Wrap wrap, bool mipmaps = false);
    GLuint handle = 0;
};

struct Texture::Builder {
    Builder &filter(Filter value) {
        sampling = value;
        return *this;
    }
    Builder &wrap(Wrap value) {
        wrapping = value;
        return *this;
    }
    Builder &mipmaps(bool value) {
        generateMips = value;
        return *this;
    }
    Texture build() const;

    std::filesystem::path path;
    Filter sampling = Filter::Nearest;
    Wrap wrapping = Wrap::Repeat;
    bool generateMips = false;
};
