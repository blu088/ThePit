#include "Canvas.hpp"
#include <stdexcept>

Canvas::Canvas(glm::vec2 screen, BitmapFont font, glm::vec2 origin, float scale)
    : screen(screen), font(font), origin(origin), scale(scale) {
    if (screen.x <= 0 || screen.y <= 0 || scale <= 0)
        throw std::invalid_argument("invalid canvas dimensions");
    for (int i = 0; i < 2; ++i)
        if (font.glyph[i] <= 0 || font.glyph[i] > font.cell[i] ||
            font.cell[i] > font.atlas[i])
            throw std::invalid_argument("invalid bitmap font dimensions");
}

Canvas &Canvas::rect(float x, float y, float w, float h, glm::vec3 color,
                     float alpha) {
    quad(x, y, w, h, color, alpha, -1);
    return *this;
}

Canvas &Canvas::text(float x, float y, std::string_view label, float size,
                     glm::vec3 color) {
    for (unsigned char c : label) {
        if (c != ' ')
            quad(x, y, font.glyph.x * size, font.glyph.y * size, color, 1, c);
        x += font.advance * size;
    }
    return *this;
}

float Canvas::textWidth(std::string_view label, float size) const {
    return label.empty()
               ? 0.f
               : ((label.size() - 1) * font.advance + font.glyph.x) * size;
}

void Canvas::quad(float x, float y, float w, float h, glm::vec3 color,
                  float alpha, int tile) {
    const int columns = font.atlas.x / font.cell.x;
    const glm::vec2 cell(tile % columns * font.cell.x,
                         tile / columns * font.cell.y);
    const auto corner = [&](float u, float v) {
        auto pixel =
            glm::round(origin + scale * glm::vec2(x + w * u, y + h * v));
        auto ndc = (pixel / screen * 2.f - 1.f) * glm::vec2(1, -1);
        auto texel = tile < 0 ? glm::vec2(.5f)
                              : cell + glm::vec2(font.glyph) * glm::vec2(u, v);
        batch.push_back(
            {glm::vec3(ndc, alpha), {}, texel / glm::vec2(font.atlas), color});
    };
    corner(0, 0);
    corner(0, 1);
    corner(1, 1);
    corner(0, 0);
    corner(1, 1);
    corner(1, 0);
}
