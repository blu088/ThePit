#include "Game.hpp"

namespace {
constexpr std::array texelSizes{32, 64, 128, 256, 0};
constexpr int fullResolution = int(texelSizes.size()) - 1;
constexpr std::array hands{Key::MouseLeft, Key::MouseRight};
}

Game::Game(Renderer &renderer, AudioSystem &audio,
           const std::filesystem::path &root, unsigned seed)
    : ruin(root / "assets", seed), reel(audio, root),
      graphics(renderer, root, ruin), config(root / "pit.cfg") {
    menu.settings.load(config);
    reel.setVolume(menu.settings.volume);
    climb.reset(camera, ruin.shaft);
}

Game::~Game() { saveSettings(); }

void Game::saveSettings() {
    if (dirty) {
        menu.settings.save(config);
        dirty = false;
    }
}

void Game::pauseMenu(const Input &input) {
    const Settings before = menu.settings;
    const auto point = Menu::local(input.mousePosition(), size.x, size.y);
    if (menu.pointer(point, input.pressed(Key::MouseLeft),
                     input.held(Key::MouseLeft)))
        paused = false;
    if (menu.drag < 0) {
        if (input.pressed(Key::Up) || input.pressed(Key::Down) ||
            input.pressed(Key::Tab))
            menu.selected = 1 - menu.selected;
        const bool left = input.held(Key::Left), right = input.held(Key::Right);
        const bool pressed =
            input.pressed(Key::Left) || input.pressed(Key::Right);
        if (left != right && (pressed || now >= repeatAt)) {
            menu.adjust(right ? 1 : -1);
            repeatAt = now + (pressed ? .32 : .035);
        }
    }
    if (menu.settings.volume != before.volume)
        reel.setVolume(menu.settings.volume);
    dirty |= menu.settings.volume != before.volume ||
             menu.settings.sensitivity != before.sensitivity;
}

void Game::handleInput(const Input &input, double time) {
    now = time;
    focused = input.focused();
    size = input.size();
    const bool wasPaused = paused;
    if (focused && input.pressed(Key::Escape))
        paused = !paused;
    else if (paused && focused && size.x > 0 && size.y > 0)
        pauseMenu(input);
    const bool toggled = paused != wasPaused;
    if (toggled) {
        menu.drag = -1;
        if (!paused)
            saveSettings();
    }
    quit = (paused || climb.escaped) && input.held(Key::Q);
    const bool reset = focused && !paused && input.pressed(Key::R);
    if (reset) {
        reel.silence();
        if (climb.escaped)
            climb.reset(camera, ruin.shaft);
        else
            climb.respawn(camera);
    }
    if (focused && !paused) {
        if (input.pressed(Key::F6))
            texelIndex =
                texelIndex == fullResolution ? lastRetro : fullResolution;
        else if (!toggled) {
            constexpr int count = int(texelSizes.size());
            texelIndex = (texelIndex + input.pressed(Key::Right) -
                          input.pressed(Key::Left) + count) %
                         count;
        }
        if (texelIndex != fullResolution)
            lastRetro = texelIndex;
    }
    if (playing()) {
        controls(input, toggled || reset);
    } else {
        queuedJump = false;
        climb.hooks = {};
        climb.aimRange = {};
        climb.breath = climb.breathFov = climb.launchPulse = 0;
        if (!focused || paused)
            reel.silence();
    }
}

void Game::controls(const Input &input, bool suppressPointer) {
    longRange = input.held(Key::G);
    if (!suppressPointer) {
        for (int hand = 0; hand < 2; ++hand)
            if (input.pressed(hands[hand]))
                climb.grip(hand, true, true, longRange, camera, ruin.shaft);
        if (climb.recovery == 0) {
            const auto look = input.mouseDelta() * menu.settings.mouseScale();
            camera.yaw += look.x;
            camera.pitch = glm::clamp(camera.pitch - look.y, -89.f, 89.f);
        }
    }
    for (int hand = 0; hand < 2; ++hand)
        if (!input.held(hands[hand]) && climb.aimRange[hand] &&
            climb.grip(hand, false, false, longRange, camera, ruin.shaft))
            reel.scheduleImpact(hand, climb.hooks[hand], now);

    const float yaw = glm::radians(camera.yaw);
    const vec3 facing(std::cos(yaw), 0, std::sin(yaw));
    const vec3 strafe(-facing.z, 0, facing.x);
    wish = facing * float(input.held(Key::W) - input.held(Key::S)) +
           strafe * float(input.held(Key::D) - input.held(Key::A));
    if (wish != vec3(0))
        wish = glm::normalize(wish);
    jumpHeld = input.held(Key::Space);
    queuedJump |= input.pressed(Key::Space);
}

void Game::update(float dt) {
    const auto before = climb.character.feet;
    const bool running = climb.character.grounded && !climb.mantle &&
                         !climb.attached() && wish != vec3(0);
    reel.event(climb.step(dt, wish, queuedJump, ruin.shaft, jumpHeld));
    queuedJump = false;
    const auto delta = climb.character.feet - before;
    reel.footsteps(running && climb.character.grounded && !climb.escaped
                       ? std::hypot(delta.x, delta.z)
                       : 0.f);
    if (climb.collapsed)
        reel.crumble();
    if (climb.character.feet.y < -8.f)
        climb.respawn(camera);
}

void Game::render() {
    bool target = false;
    if (playing()) {
        climb.updateCamera(camera);
        const float aiming = std::max(climb.aimRange[0], climb.aimRange[1]);
        const float range =
            aiming ? aiming : (longRange ? grappleRange : handReach);
        target = climb.target(camera, ruin.shaft, range).has_value();
    }
    reel.update(camera, now);
    if (size.x > 0 && size.y > 0)
        graphics.draw(size.x, size.y, camera, climb, target,
                      texelSizes[texelIndex], paused ? &menu : nullptr);
}
