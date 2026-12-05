#pragma once

#include "rhi/rhi.h"

#ifdef _WIN32

#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <windows.h>
#include <vector>

namespace cetus::d3d12 {

template <class T>
class ComPtr {
public:
    ComPtr() = default;
    explicit ComPtr(T* p) : ptr_(p) {}
    ~ComPtr() { if (ptr_) ptr_->Release(); }
    ComPtr(const ComPtr& other) : ptr_(other.ptr_) { if (ptr_) ptr_->AddRef(); }
    ComPtr& operator=(const ComPtr& other) {
        if (this != &other) {
            if (ptr_) ptr_->Release();
            ptr_ = other.ptr_;
            if (ptr_) ptr_->AddRef();
        }
        return *this;
    }
    ComPtr(ComPtr&& other) noexcept : ptr_(other.ptr_) { other.ptr_ = nullptr; }
    ComPtr& operator=(ComPtr&& other) noexcept {
        if (this != &other) { if (ptr_) ptr_->Release(); ptr_ = other.ptr_; other.ptr_ = nullptr; }
        return *this;
    }
    T** addressOf() { return &ptr_; }
    T* operator->() const { return ptr_; }
    T* get() const { return ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }

private:
    T* ptr_ = nullptr;
};

class D3D12Device;

class D3D12Buffer final : public IBuffer {
public:
    explicit D3D12Buffer(D3D12Device* dev) : dev(dev) {}
    ~D3D12Buffer() override;
    CtResult init(size_t size, const void* data);
    CtResult update(size_t offset, const void* data, size_t size) override;
    size_t size() const override { return bufferSize; }

    D3D12Device* dev;
    ComPtr<ID3D12Resource> resource;
    void* mapped = nullptr;
    size_t bufferSize = 0;
};

class D3D12Texture final : public ITexture {
public:
    explicit D3D12Texture(D3D12Device* dev) : dev(dev) {}
    ~D3D12Texture() override;
    CtResult init(uint32_t width, uint32_t height, const void* pixels);
    CtResult update(const void* pixels, uint32_t width, uint32_t height) override;
    uint32_t width() const override { return texWidth; }
    uint32_t height() const override { return texHeight; }

    D3D12Device* dev;
    ComPtr<ID3D12Resource> resource;
    ComPtr<ID3D12Resource> upload;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
};

class D3D12Shader final : public IShader {
public:
    explicit D3D12Shader(D3D12Device* dev) : dev(dev) {}
    ~D3D12Shader() override = default;
    D3D12Device* dev;
    ComPtr<ID3DBlob> vertex;
    ComPtr<ID3DBlob> fragment;
};

class D3D12Pipeline final : public IPipeline {
public:
    explicit D3D12Pipeline(D3D12Device* dev) : dev(dev) {}
    ~D3D12Pipeline() override = default;
    D3D12Device* dev;
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;
};

class D3D12Swapchain;
class D3D12RenderTarget final : public IRenderTarget, public ITexture {
public:
    D3D12RenderTarget(D3D12Device* dev, D3D12Swapchain* swapchain, uint32_t width, uint32_t height, bool depth)
        : dev(dev), swapchain(swapchain), texWidth(width), texHeight(height), hasDepth(depth) {}
    ~D3D12RenderTarget() override;
    CtResult init();

    CtResult beginPass(float r, float g, float b, float a) override;
    void bindPipeline(IPipeline* pipeline) override;
    void bindTexture(ITexture* texture) override;
    void draw(uint32_t vertexCount, uint32_t instanceCount) override;
    CtResult drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) override;
    void endPass() override;
    void getSize(uint32_t& width, uint32_t& height) const override;
    CtResult readPixels(void* pixels, size_t size) override;
    ITexture* texture() override { return this; }

    CtResult update(const void* pixels, uint32_t width, uint32_t height) override { return CT_ERR_NOT_SUPPORTED; }
    uint32_t width() const override { return texWidth; }
    uint32_t height() const override { return texHeight; }

    D3D12Device* dev;
    D3D12Swapchain* swapchain;
    ComPtr<ID3D12Resource> resource;
    ComPtr<ID3D12Resource> vertex;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12Resource> depth;
    ComPtr<ID3D12DescriptorHeap> dsvHeap;
    D3D12_RESOURCE_STATES depthState = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    bool hasDepth = false;
    void* vertexMapped = nullptr;
    size_t vertexCapacity = 0;
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
    D3D12Pipeline* currentPipeline = nullptr;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    bool rendering = false;
};

class D3D12Swapchain final : public ISwapchain {
public:
    D3D12Swapchain(D3D12Device* dev, IWindowRHI* window) : dev(dev), window(window) {}
    ~D3D12Swapchain() override;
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

    D3D12Device* dev;
    IWindowRHI* window;
    ComPtr<IDXGISwapChain3> swapchain;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    std::vector<ComPtr<ID3D12Resource>> backBuffers;
    std::vector<ID3D12CommandAllocator*> allocators;
    ComPtr<ID3D12GraphicsCommandList> commandList;
    ComPtr<ID3D12Fence> fence;
    HANDLE fenceEvent = nullptr;
    UINT64 fenceValue = 0;
    uint32_t rtvDescriptorSize = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
    D3D12Pipeline* currentPipeline = nullptr;
    bool recording = false;
    float clearColor[4]{ 0.f, 0.f, 0.f, 1.f };
    ComPtr<ID3D12Resource> vertexBuffer;
    void* vertexMapped = nullptr;
    size_t vertexCapacity = 0;
    size_t vertexOffset = 0;
};

class D3D12Device final : public IDevice {
public:
    ~D3D12Device() override;
    CtResult init();
    CtBackend backend() const override { return CT_BACKEND_D3D12; }
    CtResult createSwapchain(IWindowRHI* window, ISwapchain** out) override;
    CtResult createShader(const void* vsCode, size_t vsSize,
                          const void* fsCode, size_t fsSize,
                          CtShaderFormat format, IShader** out) override;
    CtResult createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) override;
    CtResult createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                     bool use3D, bool depthTest, IPipeline** out) override;
    CtResult createTexture(uint32_t width, uint32_t height,
                           const void* pixels, ITexture** out) override;
    CtResult createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height, bool depth, IRenderTarget** out) override;
    CtResult createBuffer(size_t size, const void* data, IBuffer** out) override;
    void waitIdle() override;

    ComPtr<IDXGIFactory4> factory;
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;

    ComPtr<ID3D12CommandAllocator> uploadAllocator;
    ComPtr<ID3D12GraphicsCommandList> uploadList;
    ComPtr<ID3D12Fence> uploadFence;
    HANDLE uploadEvent = nullptr;
    UINT64 uploadFenceValue = 0;
};

} // namespace cetus::d3d12

#endif // _WIN32
