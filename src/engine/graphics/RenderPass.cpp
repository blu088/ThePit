#include "Renderer.hpp"
#include <stdexcept>

Renderer::Renderer() { glGenVertexArrays(1, &fullscreenVao); }
Renderer::~Renderer() { glDeleteVertexArrays(1, &fullscreenVao); }

RenderPass Renderer::pass(const RenderTarget &target) {
    return RenderPass(*this, &target, target.config.width,
                      target.config.height);
}

RenderPass Renderer::screen(int width, int height) {
    return RenderPass(*this, nullptr, width, height);
}

RenderPass::RenderPass(Renderer &owner, const RenderTarget *output, int width,
                       int height)
    : renderer(owner), target(output) {
    if (renderer.active)
        throw std::logic_error("finish the current render pass first");
    renderer.active = true;
    glBindFramebuffer(GL_FRAMEBUFFER,
                      target ? (target->multisample ? target->multisample
                                                    : target->framebuffer)
                             : 0);
    glViewport(0, 0, width, height);
    depthTest(false).depthWrite(true).blend(Blend::Opaque);
}

RenderPass::~RenderPass() { submit(); }

void RenderPass::submit() {
    if (finished)
        return;
    if (target)
        target->resolve();
    finished = true;
    renderer.active = false;
}

void RenderPass::requireActive() const {
    if (finished)
        throw std::logic_error("render pass already submitted");
}

RenderPass &RenderPass::clear(glm::vec4 color) {
    requireActive();
    glClearColor(color.r, color.g, color.b, color.a);
    glClear(target ? target->mask : GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return *this;
}

RenderPass &RenderPass::depthTest(bool enabled) {
    requireActive();
    if (enabled)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);
    return *this;
}

RenderPass &RenderPass::depthWrite(bool enabled) {
    requireActive();
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
    return *this;
}

RenderPass &RenderPass::blend(Blend mode) {
    requireActive();
    if (mode == Blend::Opaque)
        glDisable(GL_BLEND);
    else {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA,
                            mode == Blend::Alpha ? GL_ONE_MINUS_SRC_ALPHA
                                                 : GL_ONE,
                            GL_ZERO, GL_ONE);
    }
    return *this;
}

RenderPass &RenderPass::shader(ShaderProgram &value) {
    requireActive();
    program = &value.use();
    return *this;
}

ShaderProgram &RenderPass::shader() const {
    requireActive();
    if (!program)
        throw std::logic_error("a draw requires an active pass and shader");
    return *program;
}

RenderPass &RenderPass::texture(const char *name, const Texture &map,
                                int unit) {
    shader().texture(name, map.id(), unit);
    return *this;
}

RenderPass &RenderPass::draw(const Mesh &mesh) {
    shader();
    glBindVertexArray(mesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, mesh.count);
    return *this;
}

RenderPass &RenderPass::drawInstanced(Mesh &mesh,
                                      const std::vector<Instance> &batch) {
    shader();
    if (batch.empty())
        return *this;
    glBindVertexArray(mesh.vao);
    if (!mesh.instances) {
        glGenBuffers(1, &mesh.instances);
        glBindBuffer(GL_ARRAY_BUFFER, mesh.instances);
        for (GLuint i = 0; i < 5; ++i) {
            const auto offset =
                i < 4 ? offsetof(Instance, model) + i * sizeof(glm::vec4)
                      : offsetof(Instance, data);
            glVertexAttribPointer(5 + i, 4, GL_FLOAT, GL_FALSE,
                                  sizeof(Instance),
                                  reinterpret_cast<void *>(offset));
            glEnableVertexAttribArray(5 + i);
            glVertexAttribDivisor(5 + i, 1);
        }
    } else
        glBindBuffer(GL_ARRAY_BUFFER, mesh.instances);
    glBufferData(GL_ARRAY_BUFFER, batch.size() * sizeof(Instance), batch.data(),
                 GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLES, 0, mesh.count, GLsizei(batch.size()));
    return *this;
}

RenderPass &RenderPass::fullscreen() {
    shader();
    glBindVertexArray(renderer.fullscreenVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    return *this;
}
