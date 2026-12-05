#pragma once

#include "rhi/rhi.h"
#include "gl_context.h"
#include "gl_loader.h"
#include <string>
#include <vector>

namespace cetus::gl {

class GLDevice final : public IDevice {
public:
    ~GLDevice() override;
    CtResult init();
    CtBackend backend() const override { return CT_BACKEND_OPENGL; }
    uint32_t apiVersion() const override;
    CtResult createSwapchain(IWindowRHI* window, ISwapchain** out) override;
    CtResult createShader(const void* vsCode, size_t vsSize,
                          const void* fsCode, size_t fsSize,
                          CtShaderFormat format, IShader** out) override;
    CtResult createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) override;
    CtResult createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                     bool use3D, bool depthTest, IPipeline** out) override;
    CtResult createTexture(uint32_t width, uint32_t height,
                           const void* pixels, ITexture** out) override;
    CtResult createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height,
                                bool depth, IRenderTarget** out) override;
    CtResult createBuffer(size_t size, const void* data, IBuffer** out) override;
    void waitIdle() override;

    GLContext* context = nullptr;
    Functions fn;
    uint32_t requestedVersion = CT_OPENGL_AUTO;
};

class GLShader final : public IShader {
public:
    explicit GLShader(GLDevice* dev) : dev(dev) {}
    ~GLShader() override = default;
    std::string vertexSource;
    std::string fragmentSource;
    GLDevice* dev;
};

class GLPipeline final : public IPipeline {
public:
    explicit GLPipeline(GLDevice* dev) : dev(dev) {}
    ~GLPipeline() override;
    GLDevice* dev;
    GLuint program = 0;
    GLint textureUniform = -1;
    bool depthTest = false;
};

class GLBuffer final : public IBuffer {
public:
    GLBuffer() = default;
    ~GLBuffer() override = default;
    CtResult update(size_t offset, const void* data, size_t size) override;
    size_t size() const override { return data.size(); }
    std::vector<unsigned char> data;
};

class GLTexture final : public ITexture {
public:
    explicit GLTexture(GLDevice* dev) : dev(dev) {}
    ~GLTexture() override;
    CtResult init(uint32_t width, uint32_t height, const void* pixels);
    CtResult update(const void* pixels, uint32_t width, uint32_t height) override;
    uint32_t width() const override { return texWidth; }
    uint32_t height() const override { return texHeight; }

    GLDevice* dev;
    GLuint texture = 0;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
};

class GLSwapchain final : public ISwapchain {
public:
    GLSwapchain(GLDevice* dev, IWindowRHI* window) : dev(dev), window(window) {}
    ~GLSwapchain() override;
    CtResult init();
    CtResult beginFrame() override;
    CtResult beginPass(float r, float g, float b, float a) override;
    void bindPipeline(IPipeline* pipeline) override;
    void bindTexture(ITexture* texture) override;
    void setScissor(bool enable, float x, float y, float width, float height) override;
    void draw(uint32_t vertexCount, uint32_t instanceCount) override;
    CtResult drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) override;
    void endPass() override;
    CtResult present(bool vsync) override;
    void getSize(uint32_t& width, uint32_t& height) const override;

    GLDevice* dev;
    IWindowRHI* window;
    GLuint vertexArray = 0;
    GLuint vertexBuffer = 0;
    size_t vertexCapacity = 0;
    GLPipeline* currentPipeline = nullptr;
    bool scissorEnabled = false;
    bool recording = false;
};

class GLRenderTarget final : public IRenderTarget, public ITexture {
public:
    GLRenderTarget(GLDevice* dev, uint32_t width, uint32_t height, bool depth)
        : dev(dev), color(dev), texWidth(width), texHeight(height), hasDepth(depth) {}
    ~GLRenderTarget() override;
    CtResult init();
    CtResult beginPass(float r, float g, float b, float a) override;
    void bindPipeline(IPipeline* pipeline) override;
    void bindTexture(ITexture* texture) override;
    void draw(uint32_t vertexCount, uint32_t instanceCount) override;
    CtResult drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) override;
    void endPass() override;
    void getSize(uint32_t& width, uint32_t& height) const override;
    CtResult readPixels(void* pixels, size_t size) override;
    ITexture* texture() override { return &color; }
    CtResult update(const void*, uint32_t, uint32_t) override { return CT_ERR_NOT_SUPPORTED; }
    uint32_t width() const override { return texWidth; }
    uint32_t height() const override { return texHeight; }

    GLDevice* dev;
    GLTexture color;
    GLuint framebuffer = 0;
    GLuint depthBuffer = 0;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
    bool hasDepth = false;
    bool recording = false;
    GLPipeline* currentPipeline = nullptr;
};

CtResult createGLDevice(IDevice** out, uint32_t version);

} // namespace cetus::gl
