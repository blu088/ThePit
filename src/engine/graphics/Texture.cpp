#include "Texture.hpp"
#include <memory>
#include <stb_image.h>
#include <stdexcept>
#include <utility>

Texture::Texture(Texture &&other) noexcept
    : handle(std::exchange(other.handle, 0)) {}
Texture::~Texture() {
    if (handle)
        glDeleteTextures(1, &handle);
}

Texture::Builder Texture::load(const std::filesystem::path &path) {
    return {path};
}

Texture Texture::Builder::build() const {
    int w, h;
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(path.c_str(), &w, &h, nullptr, 4), stbi_image_free);
    if (!pixels)
        throw std::runtime_error("cannot read texture " + path.string());
    Texture texture;
    texture.allocate(w, h, GL_SRGB8_ALPHA8, pixels.get(), sampling, wrapping,
                     generateMips);
    return texture;
}

Texture Texture::white() {
    const unsigned char pixel[]{255, 255, 255, 255};
    Texture texture;
    texture.allocate(1, 1, GL_SRGB8_ALPHA8, pixel, Filter::Nearest,
                     Wrap::Clamp);
    return texture;
}

void Texture::allocate(int w, int h, GLenum format, const void *pixels,
                       Filter filter, Wrap wrap, bool mipmaps) {
    if (!handle)
        glGenTextures(1, &handle);
    glBindTexture(GL_TEXTURE_2D, handle);
    const bool depth = format == GL_DEPTH_COMPONENT24;
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0,
                 depth ? GL_DEPTH_COMPONENT : GL_RGBA,
                 depth                  ? GL_UNSIGNED_INT
                 : format == GL_RGBA16F ? GL_FLOAT
                                        : GL_UNSIGNED_BYTE,
                 pixels);
    const bool nearest = filter == Filter::Nearest;
    const auto mag = nearest ? GL_NEAREST : GL_LINEAR;
    const auto min = mipmaps ? (nearest ? GL_NEAREST_MIPMAP_NEAREST
                                        : GL_LINEAR_MIPMAP_LINEAR)
                             : mag;
    const auto edge = wrap == Wrap::Repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, edge);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, edge);
    if (mipmaps)
        glGenerateMipmap(GL_TEXTURE_2D);
}
