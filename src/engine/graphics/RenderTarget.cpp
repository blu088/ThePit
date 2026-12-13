#include "RenderTarget.hpp"
#include <stdexcept>

RenderTarget::Builder &RenderTarget::Builder::color(Format format) {
    if (format == Format::Depth24)
        throw std::invalid_argument("expected a color format");
    colorFormat = format == Format::RGBA16F ? GL_RGBA16F : GL_RGBA8;
    return *this;
}

RenderTarget::Builder &RenderTarget::Builder::depth(Format format,
                                                    bool compare) {
    if (format != Format::Depth24)
        throw std::invalid_argument("expected a depth format");
    depthFormat = GL_DEPTH_COMPONENT24;
    compareDepth = compare;
    return *this;
}

RenderTarget RenderTarget::Builder::build() const {
    if ((!colorFormat && !depthFormat) || count < 1 || width < 1 || height < 1)
        throw std::invalid_argument("invalid render target configuration");
    if (count > 1) {
        GLint maxSamples = 0;
        glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
        if (count > maxSamples)
            throw std::invalid_argument("unsupported sample count");
    }
    return RenderTarget(*this);
}

RenderTarget::RenderTarget(const Builder &options) : RenderTarget() {
    config = options;
    if (config.colorFormat)
        mask |= GL_COLOR_BUFFER_BIT;
    if (config.depthFormat)
        mask |= GL_DEPTH_BUFFER_BIT;
    config.width = config.height = 0;
    resize(options.width, options.height);
}

RenderTarget::~RenderTarget() {
    glDeleteFramebuffers(1, &framebuffer);
    glDeleteFramebuffers(1, &multisample);
    glDeleteRenderbuffers(1, &colorBuffer);
    glDeleteRenderbuffers(1, &depthBuffer);
}

const Texture &RenderTarget::color() const {
    if (!config.colorFormat)
        throw std::logic_error("missing color attachment");
    return colorMap;
}
const Texture &RenderTarget::depth() const {
    if (!config.depthFormat)
        throw std::logic_error("missing depth attachment");
    return depthMap;
}

void RenderTarget::resize(int w, int h) {
    if (w == config.width && h == config.height)
        return;
    if (w <= 0 || h <= 0)
        throw std::invalid_argument("invalid render target dimensions");
    const auto attach = [&](GLenum slot, GLenum format, Texture &map,
                            GLuint &buffer, bool msaa) {
        if (!format)
            return;
        if (msaa) {
            if (!buffer)
                glGenRenderbuffers(1, &buffer);
            glBindRenderbuffer(GL_RENDERBUFFER, buffer);
            glRenderbufferStorageMultisample(GL_RENDERBUFFER, config.count,
                                             format, w, h);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, slot, GL_RENDERBUFFER,
                                      buffer);
        } else {
            const bool shadow =
                slot == GL_DEPTH_ATTACHMENT && config.compareDepth;
            map.allocate(w, h, format, nullptr,
                         shadow ? Filter::Linear : Filter::Nearest,
                         Wrap::Clamp);
            if (shadow) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE,
                                GL_COMPARE_REF_TO_TEXTURE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC,
                                GL_LEQUAL);
            }
            glFramebufferTexture2D(GL_FRAMEBUFFER, slot, GL_TEXTURE_2D,
                                   map.id(), 0);
        }
    };
    const auto setup = [&](GLuint &fbo, bool msaa) {
        if (!fbo)
            glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        attach(GL_COLOR_ATTACHMENT0, config.colorFormat, colorMap, colorBuffer,
               msaa);
        attach(GL_DEPTH_ATTACHMENT, config.depthFormat, depthMap, depthBuffer,
               msaa);
        if (!config.colorFormat) {
            glDrawBuffer(GL_NONE);
            glReadBuffer(GL_NONE);
        }
        const auto status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (status != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("incomplete render target");
    };
    setup(framebuffer, false);
    if (config.count > 1)
        setup(multisample, true);
    config.width = w;
    config.height = h;
}

void RenderTarget::resolve() const {
    if (!multisample)
        return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, multisample);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer);
    glBlitFramebuffer(0, 0, config.width, config.height, 0, 0, config.width,
                      config.height, mask, GL_NEAREST);
}
