#pragma once
#include <bitset>
#include <glm/vec2.hpp>

class Window;

enum class Key {
    W,
    A,
    S,
    D,
    G,
    Q,
    R,
    Escape,
    Space,
    F6,
    Tab,
    Left,
    Right,
    Up,
    Down,
    MouseLeft,
    MouseRight,
    Count
};

class Input {
  public:
    struct State {
        std::bitset<static_cast<unsigned>(Key::Count)> buttons;
        glm::dvec2 cursor{};
        glm::ivec2 size{};
        glm::vec2 pixelScale{1};
        bool focused = true, captured = false;
    };

    void update(const Window &window);
    void update(const State &next);
    bool held(Key key) const { return current.buttons[unsigned(key)]; }
    bool pressed(Key key) const {
        return held(key) && !previous[unsigned(key)];
    }
    bool released(Key key) const {
        return !held(key) && previous[unsigned(key)];
    }
    bool focused() const { return current.focused; }
    glm::ivec2 size() const { return current.size; }
    glm::vec2 mousePosition() const {
        return glm::vec2(current.cursor) * current.pixelScale;
    }
    glm::vec2 mouseDelta() const { return delta; }

  private:
    State current;
    decltype(State::buttons) previous;
    glm::vec2 delta{};
    bool initialized = false;
};
