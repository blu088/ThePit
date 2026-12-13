#include "GameRenderer.hpp"
#include "engine/ui/Canvas.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
constexpr int shadowSize = 2048;
const vec3 sunDirection = glm::normalize(vec3(-.055f, 1.f, -.27f));
}

GameRenderer::Prop GameRenderer::prop(const std::filesystem::path &path,
                                      float size, const glm::mat3 &rotation) {
    auto objects = loadObj(path);
    vec3 lo(std::numeric_limits<float>::max()), hi(-lo);
    for (const auto &obj : objects)
        for (const auto &v : obj.vertices) {
            lo = glm::min(lo, v.position);
            hi = glm::max(hi, v.position);
        }
    const vec3 center = (hi + lo) * .5f;
    const vec3 extent = hi - lo;
    const float longest = std::max({extent.x, extent.y, extent.z});
    if (longest <= 0)
        throw std::runtime_error("empty prop bounds " + path.string());
    const float scale = size / longest;
    float sole = std::numeric_limits<float>::max();
    for (auto &obj : objects)
        for (auto &v : obj.vertices) {
            v.position = rotation * ((v.position - center) * scale);
            v.normal = rotation * v.normal;
            sole = std::min(sole, v.position.y);
        }

    Prop parts;
    for (auto &obj : objects) {
        for (auto &v : obj.vertices)
            v.position.y -= sole;
        const Texture *map = &white;
        if (!obj.texture.empty()) {
            auto found = materials.find(obj.texture);
            if (found == materials.end())
                found = materials
                            .emplace(obj.texture,
                                     Texture::load(obj.texture).build())
                            .first;
            map = &found->second;
        }
        parts.push_back({std::make_unique<Mesh>(obj.vertices), map});
    }
    return parts;
}

GameRenderer::GameRenderer(Renderer &graphics,
                           const std::filesystem::path &root,
                           const Ruin &source)
    : renderer(graphics),
      menuProgram(root / "shaders/menu.vert", root / "shaders/menu.frag"),
      concreteProgram(root / "shaders/world.vert",
                      root / "shaders/concrete.frag",
                      root / "shaders/lighting.glsl"),
      steelProgram(root / "shaders/steel.vert", root / "shaders/steel.frag",
                   root / "shaders/lighting.glsl"),
      propProgram(root / "shaders/world.vert", root / "shaders/prop.frag",
                  root / "shaders/lighting.glsl"),
      skyProgram(root / "shaders/world.vert", root / "shaders/sky.frag"),
      glowProgram(root / "shaders/world.vert", root / "shaders/glow.frag"),
      crosshairProgram(root / "shaders/fullscreen.vert",
                       root / "shaders/crosshair.frag"),
      displayProgram(root / "shaders/fullscreen.vert",
                     root / "shaders/display.frag"),
      gripProgram(root / "shaders/fullscreen.vert", root / "shaders/grips.frag",
                  root / "shaders/depth.glsl"),
      shadowProgram(root / "shaders/shadow.vert", root / "shaders/shadow.frag"),
      atlas(Texture::load(root / "assets/textures/Font.png")
                .wrap(Wrap::Clamp)
                .build()),
      concreteTexture(
          Texture::load(root / "assets/textures/Concrete1.png").build()),
      mouldTexture(
          Texture::load(root / "assets/textures/Concrete2.jpg").build()),
      steelTexture(Texture::load(root / "assets/models/Rebar/Rebar1/Rebar1.png")
                       .build()),
      white(Texture::white()), scene(RenderTarget::create()
                                         .color(Format::RGBA16F)
                                         .depth(Format::Depth24)
                                         .samples(4)
                                         .build()),
      shadow(RenderTarget::create()
                 .size(shadowSize, shadowSize)
                 .depth(Format::Depth24, true)
                 .build()),
      concrete(source.concrete), details(source.details), sky(source.sky),
      moving({}), ruin(source) {
    for (const auto &bar : source.steel)
        steel.push_back(std::make_unique<RodBatch>(bar));
    for (const auto &span : ruin.fragile)
        fragile.push_back(std::make_unique<SpanMesh>(span));
    const vec3 center(0, source.aperture.x * .55f, -8);
    lightMatrix =
        glm::ortho(-59.f, 59.f, -66.f, 66.f, 1.f, 260.f) *
        glm::lookAt(center + sunDirection * 125.f, center, vec3(0, 1, 0));
    const std::array<const char *, 4> names{"Rebar/Rebar2/Rebar2.obj",
                                            "Gear/Gear.obj", "Bolt/Bolt.obj",
                                            "Nut/Nut.obj"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        auto rotation =
            glm::rotate(glm::mat4(1), float(i) * 1.21f + .35f, vec3(0, 1, 0));
        rotation = glm::rotate(rotation, i == 0 ? 1.45f : .18f, vec3(0, 0, 1));
        props[i] = prop(root / "assets/models" / names[i], i == 0 ? .86f : .55f,
                        glm::mat3(rotation));
    }
}

void GameRenderer::shadows(const Climb &climb) {
    bool dirty = missing.size() != fragile.size();
    missing.resize(fragile.size());
    for (int i = 0; i < int(fragile.size()); ++i) {
        dirty |= missing[i] != climb.broken(i);
        missing[i] = climb.broken(i);
    }
    if (!dirty)
        return;
    auto pass = renderer.pass(shadow);
    pass.clear()
        .depthTest(true)
        .shader(shadowProgram)
        .set("lightMatrix", lightMatrix)
        .draw(concrete)
        .draw(details);
    for (std::size_t i = 0; i < fragile.size(); ++i)
        if (!missing[i])
            pass.draw(fragile[i]->concrete).draw(fragile[i]->steel);
}

void GameRenderer::drawSteel(RenderPass &pass, const glm::mat4 &view,
                             const glm::mat4 &projection) {
    for (auto &batch : steel)
        batch->visible.clear();
    for (const auto &bars : ruin.reinforcement) {
        if (bars.fragile >= 0 && missing[bars.fragile])
            continue;
        const vec3 center(view * bars.model * glm::vec4(0, 0, 1, 1));
        constexpr float radius = 6.f;
        if (center.z > radius ||
            (std::abs(center.x) - radius) * projection[0][0] >
                radius - center.z ||
            (std::abs(center.y) - radius) * projection[1][1] >
                radius - center.z)
            continue;
        for (std::size_t i = 0; i < bars.rods.size(); ++i) {
            const auto &rod = bars.rods[i];
            steel[i]->visible.push_back({rod.model, rod.crop});
        }
    }
    pass.texture("albedo", steelTexture);
    for (auto &batch : steel)
        pass.drawInstanced(batch->mesh, batch->visible);
}

void GameRenderer::draw(int width, int height, const Camera &camera,
                        const Climb &climb, bool target, int texels,
                        const Menu *menu) {
    shadows(climb);
    scene.resize(width, height);
    auto pass = renderer.pass(scene);
    pass.clear({.0011f, .0014f, .0019f, 1}).depthTest(true);
    const glm::mat4 view = camera.view();
    const auto projection = camera.projection(float(width) / height);
    const auto perspective = projection * view;
    std::array<glm::vec4, 4> lamps;
    std::array<vec3, 4> colors, centers;
    for (std::size_t i = 0; i < salvageColors.size(); ++i) {
        centers[i] = ruin.shaft.salvage[i] + vec3(0, i == 0 ? .29f : .19f, 0);
        lamps[i] = glm::vec4(centers[i], climb.collected[i] ? 0.0f : .82f);
        colors[i] = salvageColors[i];
    }
    const glm::mat4 identity(1);
    const auto lit = [&](ShaderProgram &shader) -> RenderPass & {
        return pass.shader(shader)
            .set("aperture", ruin.aperture)
            .set("viewProjection", perspective)
            .set("eye", camera.position)
            .set("texels", texels)
            .set("lamps", lamps)
            .set("lampColors", colors)
            .set("lightMatrix", lightMatrix)
            .set("sunDirection", sunDirection)
            .texture("shadowMap", shadow.depth(), 3);
    };

    pass.shader(skyProgram)
        .set("viewProjection", perspective)
        .set("model", identity)
        .draw(sky);
    lit(concreteProgram)
        .set("model", identity)
        .texture("mouldMap", mouldTexture, 1)
        .texture("albedo", concreteTexture)
        .draw(concrete);
    for (std::size_t i = 0; i < fragile.size(); ++i)
        if (!missing[i])
            pass.draw(fragile[i]->concrete);

    drawSteel(lit(steelProgram), view, projection);

    lit(propProgram);
    for (std::size_t i = 0; i < salvageColors.size(); ++i) {
        if (climb.collected[i])
            continue;
        const auto transform =
            glm::translate(identity, ruin.shaft.salvage[i] + vec3(0, .016f, 0));
        pass.set("model", transform).set("emission", colors[i] * .41f);
        for (const auto &part : props[i])
            pass.texture("albedo", *part.texture).draw(*part.mesh);
    }

    const glm::mat4 eyeToWorld = glm::inverse(view);
    const vec3 x = vec3(eyeToWorld[0]) * .55f, y = vec3(eyeToWorld[1]) * .55f;
    Mesher glows;
    for (std::size_t i = 0; i < salvageColors.size(); ++i) {
        if (climb.collected[i])
            continue;
        const vec3 center = centers[i] + vec3(0, .12f, 0);
        glows.quad(center - x - y, center + x - y, center + x + y,
                   center - x + y, colors[i] * .52f);
    }
    if (!glows.vertices.empty()) {
        moving.update(glows.vertices);
        pass.shader(glowProgram)
            .set("viewProjection", perspective)
            .set("model", identity)
            .blend(Blend::Additive)
            .depthWrite(false)
            .draw(moving);
    }
    pass.submit();

    constexpr float blackoutTime = .35f;
    constexpr float fadeTime = knockdownTime - blackoutTime;
    const float visibility =
        glm::clamp(1.f - climb.recovery / fadeTime, 0.f, 1.f);
    auto screen = renderer.screen(width, height);
    screen.shader(displayProgram)
        .set("visibility", visibility)
        .texture("sceneColor", scene.color())
        .fullscreen();
    screen.blend(Blend::Alpha);
    if (menu) {
        settingsMenu(screen, width, height, *menu);
    } else {
        drawGrips(screen, camera, climb, view, projection);
        crosshair(screen, {width * .5f, height * .5f},
                  target || (climb.attached() && !climb.aiming()), climb,
                  visibility);
    }
}

void GameRenderer::drawGrips(RenderPass &pass, const Camera &camera,
                             const Climb &climb, const glm::mat4 &view,
                             const glm::mat4 &projection) {
    if (climb.escaped || climb.mantle || climb.recovery > 0)
        return;

    std::array<glm::vec4, 2> gripCenters{};
    for (int hand = 0; hand < 2; ++hand) {
        const float range = climb.aimRange[hand];
        const auto hook =
            range ? climb.target(camera, ruin.shaft, range) : climb.hooks[hand];
        if (hook)
            gripCenters[hand] = glm::vec4(
                vec3(view * glm::vec4(hook->point, 1)), range ? .48f : .28f);
    }
    if (gripCenters[0].w == 0 && gripCenters[1].w == 0)
        return;

    pass.shader(gripProgram)
        .set("grips", gripCenters)
        .set("inverseProjection", glm::inverse(projection))
        .texture("sceneDepth", scene.depth())
        .fullscreen();
}

void GameRenderer::crosshair(RenderPass &pass, glm::vec2 center,
                             bool canGrapple, const Climb &climb,
                             float visibility) {
    pass.shader(crosshairProgram)
        .set("visibility", visibility)
        .set("stamina", climb.stamina)
        .set("trail", climb.staminaTrail())
        .set("strikeAge", climb.strikeAge)
        .set("breath", climb.breath / breathTime)
        .set("center", center)
        .set("opacity", canGrapple ? .85f : .52f)
        .fullscreen();
}

void GameRenderer::settingsMenu(RenderPass &pass, int width, int height,
                                const Menu &menu) {
    const glm::vec2 screen(width, height);
    const float scale = Menu::scale(width, height);
    const glm::vec2 origin =
        (screen - scale * glm::vec2(Menu::width, Menu::height)) * .5f;
    constexpr BitmapFont font{{128, 64}, {8, 8}, {5, 8}, 6};
    Canvas canvas(screen, font, origin, scale);
    const vec3 white(.97f, .96f, .92f), muted(.76f, .76f, .74f);
    canvas.rect(-origin.x / scale, -origin.y / scale, width / scale,
                height / scale, {0, 0, 0}, .62f);
    const auto centered = [&](float y, std::string_view label, float size,
                              vec3 color) {
        const float span = canvas.textWidth(label, size);
        canvas.text((Menu::width - span) * .5f, y - 3.5f * size, label, size,
                    color);
    };
    centered(Menu::height * .17f, "Settings", 5, white);
    for (int row = 0; row < 2; ++row) {
        const float y = Menu::bar(row);
        const float fill = Menu::track * menu.fraction(row);
        const vec3 color = menu.selected == row ? white : muted;
        canvas.text(0, y - 10.5f, row == 0 ? "Sound effects" : "Mouse speed", 3,
                    color);
        canvas.rect(Menu::left, y - 1.5f, Menu::track, 3, white, .25f);
        if (fill > 0)
            canvas.rect(Menu::left, y - 1.5f, fill, 3, color);
        canvas.rect(Menu::left + fill - 4, y - 10, 8, 20, color);
    }
    centered(Menu::resumeY, "Resume", 3, menu.resumeHover ? white : muted);
    if (menu.resumeHover)
        canvas.rect((Menu::width - 105) * .5f, Menu::resumeY + 17, 105, 2,
                    white);

    moving.update(canvas.vertices());
    pass.shader(menuProgram).texture("atlas", atlas).draw(moving);
}
