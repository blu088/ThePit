#include "engine/core/Clock.hpp"
#include "engine/core/Debug.hpp"
#include "engine/core/Window.hpp"
#include "game/Game.hpp"
#include <exception>
#include <filesystem>

int main() try {
    const auto root = std::filesystem::canonical("/proc/self/exe").parent_path();

    Window window("pit", 1280, 720);
    Input input;
    AudioSystem audio;
    Renderer renderer;
    Game game(renderer, audio, root, 9077);
    Clock clock(120);
    window.captureCursor(game.captureCursor());

    while (window.open()) {
        window.poll();
        input.update(window);
        clock.tick();
        game.handleInput(input, clock.now());
        if (game.quitRequested())
            break;
        window.captureCursor(game.captureCursor());

        if (!game.playing())
            clock.discardSteps();
        while (clock.fixedStep())
            game.update(clock.fixedDelta());

        game.render();
        window.present();
    }
    return 0;
} catch (const std::exception &error) {
    debug(error.what());
    return 1;
}
