#pragma once

#include "GameRenderer.hpp"
#include "ReelAudio.hpp"
#include "engine/core/Input.hpp"

class Game {
  public:
    Game(Renderer &renderer, AudioSystem &audio,
         const std::filesystem::path &root, unsigned seed);
    ~Game();

    void handleInput(const Input &input, double now);
    void update(float dt);
    void render();
    bool playing() const { return focused && !paused && !climb.escaped; }
    bool captureCursor() const { return !paused; }
    bool quitRequested() const { return quit; }

  private:
    void controls(const Input &input, bool toggled);
    void pauseMenu(const Input &input);
    void saveSettings();

    Ruin ruin;
    ReelAudio reel;
    GameRenderer graphics;
    Camera camera;
    Climb climb;
    Menu menu;
    std::filesystem::path config;
    glm::ivec2 size{};
    vec3 wish{};
    int texelIndex = 2, lastRetro = 2;
    double now = 0, repeatAt = 0;
    bool paused = false, focused = true, quit = false, dirty = false;
    bool queuedJump = false, jumpHeld = false, longRange = false;
};
