#pragma once

#include "cetus/cetus.h"
#include "cetus/render3d.h"
#include <cstddef>

namespace cetus {

class IWindowRHI {
public:
    virtual ~IWindowRHI() = default;
    virtual void* nativeHandle() const = 0;
    virtual uint32_t width() const = 0;
    virtual uint32_t height() const = 0;
};

class IShader {
public:
    virtual ~IShader() = default;
};

class IPipeline {
public:
    virtual ~IPipeline() = default;
};

class IBuffer {
public:
    virtual ~IBuffer() = default;
    virtual CtResult update(size_t offset, const void* data, size_t size) = 0;
    virtual size_t size() const = 0;
};

class ITexture {
public:
    virtual ~ITexture() = default;
    virtual CtResult update(const void* pixels, uint32_t width, uint32_t height) = 0;
    virtual uint32_t width() const = 0;
    virtual uint32_t height() const = 0;
};

class IRenderTarget {
public:
    virtual ~IRenderTarget() = default;
    virtual CtResult beginPass(float r, float g, float b, float a) = 0;
    virtual void bindPipeline(IPipeline* pipeline) = 0;
    virtual void bindTexture(ITexture* texture) = 0;
    virtual void draw(uint32_t vertexCount, uint32_t instanceCount) = 0;
    virtual CtResult drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) = 0;
    virtual void endPass() = 0;
    virtual void getSize(uint32_t& width, uint32_t& height) const = 0;
    virtual CtResult readPixels(void* pixels, size_t size) = 0;
    virtual ITexture* texture() = 0;
};

class ISwapchain {
public:
    virtual ~ISwapchain() = default;
    virtual CtResult beginFrame() = 0;
    virtual CtResult beginPass(float r, float g, float b, float a) = 0;
    virtual void bindPipeline(IPipeline* pipeline) = 0;
    virtual void bindTexture(ITexture* texture) = 0;
    virtual void setScissor(bool enable, float x, float y, float width, float height) = 0;
    virtual void draw(uint32_t vertexCount, uint32_t instanceCount) = 0;
    virtual CtResult drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) = 0;
    virtual void endPass() = 0;
    virtual CtResult present(bool vsync) = 0;
    virtual void getSize(uint32_t& width, uint32_t& height) const = 0;
};

class IDevice {
public:
    virtual ~IDevice() = default;
    virtual CtBackend backend() const = 0;
    virtual uint32_t apiVersion() const { return 0; }
    virtual CtResult createSwapchain(IWindowRHI* window, ISwapchain** out) = 0;
    virtual CtResult createShader(const void* vsCode, size_t vsSize,
                                  const void* fsCode, size_t fsSize,
                                  CtShaderFormat format, IShader** out) = 0;
    virtual CtResult createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) = 0;
    virtual CtResult createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                             bool use3D, bool depthTest, IPipeline** out) = 0;
    virtual CtResult createTexture(uint32_t width, uint32_t height,
                                   const void* pixels, ITexture** out) = 0;
    virtual CtResult createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height,
                                        bool depth, IRenderTarget** out) = 0;
    virtual CtResult createBuffer(size_t size, const void* data, IBuffer** out) = 0;
    virtual void waitIdle() = 0;
};

#if defined(CETUS_HAS_VULKAN) && CETUS_HAS_VULKAN
namespace vk { CtResult createVulkanDevice(IDevice** out); }
using vk::createVulkanDevice;
#endif
#if defined(CETUS_HAS_D3D12) && CETUS_HAS_D3D12
namespace d3d12 { CtResult createD3D12Device(IDevice** out); }
using d3d12::createD3D12Device;
#endif
#if defined(CETUS_HAS_METAL) && CETUS_HAS_METAL
namespace metal { CtResult createMetalDevice(IDevice** out); }
using metal::createMetalDevice;
#endif
#if defined(CETUS_HAS_OPENGL) && CETUS_HAS_OPENGL
namespace gl { CtResult createGLDevice(IDevice** out, uint32_t version = 0); }
using gl::createGLDevice;
#endif

CtResult createDevice(CtBackend backend, IDevice** out);
CtResult createDevice(CtBackend backend, uint32_t config, IDevice** out);

} // namespace cetus
