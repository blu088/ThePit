#include "Input.hpp"
#include "Window.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

void Input::update(const Window &window) {
    static constexpr int codes[] = {
        GLFW_KEY_W,     GLFW_KEY_A,  GLFW_KEY_S,   GLFW_KEY_D,
        GLFW_KEY_G,     GLFW_KEY_Q,  GLFW_KEY_R,   GLFW_KEY_ESCAPE,
        GLFW_KEY_SPACE, GLFW_KEY_F6, GLFW_KEY_TAB, GLFW_KEY_LEFT,
        GLFW_KEY_RIGHT, GLFW_KEY_UP, GLFW_KEY_DOWN};
    static_assert(sizeof(codes) / sizeof(*codes) == unsigned(Key::MouseLeft));
    auto *handle = window.handle;
    State next;
    for (unsigned i = 0; i < unsigned(Key::MouseLeft); ++i)
        next.buttons[i] = glfwGetKey(handle, codes[i]) == GLFW_PRESS;
    next.buttons[unsigned(Key::MouseLeft)] =
        glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    next.buttons[unsigned(Key::MouseRight)] =
        glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    next.size = window.size();
    next.focused = window.focused();
    next.captured = window.captured;
    glfwGetCursorPos(handle, &next.cursor.x, &next.cursor.y);
    glm::ivec2 logical;
    glfwGetWindowSize(handle, &logical.x, &logical.y);
    if (logical.x > 0 && logical.y > 0)
        next.pixelScale = glm::vec2(next.size) / glm::vec2(logical);
    update(next);
}

void Input::update(const State &next) {
    previous = current.buttons;
    delta = {};
    if (initialized && next.focused && current.focused &&
        next.captured == current.captured)
        delta = glm::vec2(next.cursor - current.cursor);
    current = next;
    initialized = true;
}
