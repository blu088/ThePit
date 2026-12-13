#pragma once
#include "engine/graphics/Vertex.hpp"
#include <string_view>
#include <vector>

struct BitmapFont {
    glm::ivec2 atlas, cell, glyph;
    float advance;
};

class Canvas {
  public:
    Canvas(glm::vec2 screen, BitmapFont font, glm::vec2 origin = {},
           float scale = 1);
    Canvas &rect(float x, float y, float w, float h, glm::vec3 color,
                 float alpha = 1);
    Canvas &text(float x, float y, std::string_view label, float size,
                 glm::vec3 color);
    float textWidth(std::string_view label, float size) const;
    const std::vector<Vertex> &vertices() const { return batch; }

  private:
    void quad(float x, float y, float w, float h, glm::vec3 color, float alpha,
              int tile);
    glm::vec2 screen;
    BitmapFont font;
    glm::vec2 origin;
    float scale;
    std::vector<Vertex> batch;
};
