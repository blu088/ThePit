#pragma once

#include "Ruin.hpp"
#include "Settings.hpp"
#include "engine/graphics/Renderer.hpp"
#include <memory>
#include <unordered_map>

class GameRenderer {
  public:
    GameRenderer(Renderer &renderer, const std::filesystem::path &root,
                 const Ruin &ruin);
    void draw(int width, int height, const Camera &camera, const Climb &climb,
              bool target, int texels, const Menu *menu = nullptr);

  private:
    struct Part {
        std::unique_ptr<Mesh> mesh;
        const Texture *texture;
    };
    using Prop = std::vector<Part>;
    struct SpanMesh {
        Mesh concrete, steel;
        explicit SpanMesh(const Ruin::Span &span)
            : concrete(span.concrete), steel(span.steel) {}
    };
    struct RodBatch {
        Mesh mesh;
        std::vector<Instance> visible;
        explicit RodBatch(const Ruin::Rod &rod) : mesh(rod.mesh) {}
    };

    Renderer &renderer;
    ShaderProgram menuProgram, concreteProgram, steelProgram, propProgram,
        skyProgram, glowProgram, crosshairProgram, displayProgram, gripProgram,
        shadowProgram;
    Texture atlas, concreteTexture, mouldTexture, steelTexture, white;
    RenderTarget scene, shadow;
    glm::mat4 lightMatrix;
    std::vector<std::unique_ptr<SpanMesh>> fragile;
    std::vector<bool> missing;
    Mesh concrete, details, sky, moving;
    std::vector<std::unique_ptr<RodBatch>> steel;
    std::unordered_map<std::filesystem::path, Texture> materials;
    std::array<Prop, salvageColors.size()> props;
    const Ruin &ruin;

    Prop prop(const std::filesystem::path &path, float size,
              const glm::mat3 &rotation);
    void shadows(const Climb &climb);
    void drawSteel(RenderPass &pass, const glm::mat4 &view,
                   const glm::mat4 &projection);
    void drawGrips(RenderPass &pass, const Camera &camera, const Climb &climb,
                   const glm::mat4 &view, const glm::mat4 &projection);
    void crosshair(RenderPass &pass, glm::vec2 center, bool canGrapple,
                   const Climb &climb, float visibility);
    void settingsMenu(RenderPass &pass, int width, int height,
                      const Menu &menu);
};
