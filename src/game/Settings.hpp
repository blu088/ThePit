#pragma once
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <glm/glm.hpp>

struct Settings {
    int volume = 100, sensitivity = 100;
    float mouseScale() const { return .06f * (sensitivity / 100.f); }
    void load(const std::filesystem::path &path);
    void save(const std::filesystem::path &path) const;
};

struct Menu {
    Settings settings;
    int selected = 0, drag = -1;
    bool resumeHover = false;
    static constexpr float width = 560, height = 720;
    static constexpr float left = 274, track = 282;
    static constexpr float resumeY = height * .78f;
    static constexpr float bar(int row) { return height * .5f - 32 + 64 * row; }
    static float scale(int w, int h) {
        return std::min(w / (width + 48), h / height);
    }
    static glm::vec2 local(glm::vec2 point, int w, int h) {
        return (point - glm::vec2(w, h) * .5f) / scale(w, h) +
               glm::vec2(width, height) * .5f;
    }
    float fraction(int row) const;
    void adjust(int delta);
    bool pointer(glm::vec2 point, bool pressed, bool held);
};
