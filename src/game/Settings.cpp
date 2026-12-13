#include "Settings.hpp"
#include "engine/core/Debug.hpp"
#include <fstream>

void Settings::load(const std::filesystem::path &path) {
    std::ifstream file(path);
    int v, s;
    if (file >> v >> s) {
        volume = std::clamp(v, 0, 100);
        sensitivity = std::clamp(s, 10, 300);
    }
}

void Settings::save(const std::filesystem::path &path) const {
    std::ofstream file(path);
    if (!(file << volume << ' ' << sensitivity << std::endl))
        debug("could not save settings");
}

float Menu::fraction(int row) const {
    return row == 0 ? settings.volume / 100.f
                    : (settings.sensitivity - 10) / 290.f;
}

void Menu::adjust(int delta) {
    if (selected == 0)
        settings.volume = std::clamp(settings.volume + delta, 0, 100);
    else
        settings.sensitivity =
            std::clamp(settings.sensitivity + delta, 10, 300);
}

bool Menu::pointer(glm::vec2 point, bool pressed, bool held) {
    if (!held)
        drag = -1;
    resumeHover = drag < 0 && std::abs(point.x - width * .5f) <= 76 &&
                  std::abs(point.y - resumeY) <= 26;
    if (pressed && resumeHover)
        return true;
    if (pressed && point.x >= left - 10 && point.x <= left + track + 10) {
        for (int i = 0; i < 2; ++i)
            if (std::abs(point.y - bar(i)) <= 21)
                selected = drag = i;
    }
    if (drag >= 0) {
        const float f = std::clamp((point.x - left) / track, 0.f, 1.f);
        if (drag == 0)
            settings.volume = int(std::round(f * 100));
        else
            settings.sensitivity = 10 + int(std::round(f * 290));
    }
    return false;
}
