#pragma once

#include <glm/vec2.hpp>

struct GLFWwindow;

class Window {
  public:
    Window(const char *title, int width, int height);
    ~Window();
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;
    bool open() const;
    void close();
    void poll();
    void present();
    void captureCursor(bool capture);
    glm::ivec2 size() const { return pixels; }
    bool focused() const;

  private:
    friend class Input;
    GLFWwindow *handle = nullptr;
    glm::ivec2 pixels{};
    bool captured = false;
};
