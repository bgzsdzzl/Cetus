#pragma once

#include "rhi/rhi.h"
#include "vulkan_loader.h"
#include <vector>

namespace cetus::vk {

class VulkanDevice final : public IDevice {
public:
    ~VulkanDevice() override;
    CtResult init();
    CtBackend backend() const override { return CT_BACKEND_VULKAN; }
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
    void waitIdle() override { if (device) fn.vkDeviceWaitIdle(device); }

    Functions fn;
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    ::VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t queueFamily = 0;
    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    VkCommandPool uploadPool = VK_NULL_HANDLE;
};

class VulkanBuffer final : public IBuffer {
public:
    explicit VulkanBuffer(VulkanDevice* dev) : dev(dev) {}
    ~VulkanBuffer() override;
    CtResult init(size_t size, const void* data);
    CtResult update(size_t offset, const void* data, size_t size) override;
    size_t size() const override { return bufferSize; }

    VulkanDevice* dev;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
    size_t bufferSize = 0;
};

class VulkanTexture final : public ITexture {
public:
    explicit VulkanTexture(VulkanDevice* dev) : dev(dev) {}
    ~VulkanTexture() override;
    CtResult init(uint32_t width, uint32_t height, const void* pixels);
    CtResult update(const void* pixels, uint32_t width, uint32_t height) override;
    uint32_t width() const override { return texWidth; }
    uint32_t height() const override { return texHeight; }

    VulkanDevice* dev;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
};

class VulkanShader final : public IShader {
public:
    explicit VulkanShader(VulkanDevice* dev) : dev(dev) {}
    ~VulkanShader() override;
    VulkanDevice* dev;
    VkShaderModule vertex = VK_NULL_HANDLE;
    VkShaderModule fragment = VK_NULL_HANDLE;
};

class VulkanPipeline final : public IPipeline {
public:
    explicit VulkanPipeline(VulkanDevice* dev) : dev(dev) {}
    ~VulkanPipeline() override;
    VulkanDevice* dev;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    ::VkPipeline pipeline = VK_NULL_HANDLE;
};

class VulkanSwapchain;
class VulkanRenderTarget final : public IRenderTarget, public ITexture {
public:
    VulkanRenderTarget(VulkanDevice* dev, VulkanSwapchain* swapchain, uint32_t width, uint32_t height, bool depth)
        : dev(dev), swapchain(swapchain), texWidth(width), texHeight(height), hasDepth(depth) {}
    ~VulkanRenderTarget() override;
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

    VulkanDevice* dev;
    VulkanSwapchain* swapchain;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    VkImage depthImage = VK_NULL_HANDLE;
    VkDeviceMemory depthMemory = VK_NULL_HANDLE;
    VkImageView depthView = VK_NULL_HANDLE;
    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;
    bool hasDepth = false;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkCommandPool cmdPool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
    size_t vertexCapacity = 0;
    std::vector<VkBuffer> pendingVertexBuffers;
    std::vector<VkDeviceMemory> pendingVertexMemory;
    ::VkPipeline currentPipeline = VK_NULL_HANDLE;
    VkPipelineLayout currentLayout = VK_NULL_HANDLE;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
    bool rendering = false;
};

class VulkanSwapchain final : public ISwapchain {
public:
    VulkanSwapchain(VulkanDevice* dev, IWindowRHI* window) : dev(dev), window(window) {}
    ~VulkanSwapchain() override;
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

    VulkanDevice* dev;
    IWindowRHI* window;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> images;
    std::vector<VkImageView> views;
    std::vector<VkFramebuffer> framebuffers;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_B8G8R8A8_SRGB;
    VkCommandPool cmdPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commands;
    std::vector<VkSemaphore> imageAvailable;
    std::vector<VkSemaphore> renderFinished;
    std::vector<VkFence> inFlight;
    VkExtent2D extent{};
    uint32_t imageIndex = 0;
    ::VkPipeline currentPipeline = VK_NULL_HANDLE;
    VkPipelineLayout currentLayout = VK_NULL_HANDLE;
    bool textureBound = false;
    bool scissorEnabled = false;
    VkRect2D scissorRect{};
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
    size_t vertexCapacity = 0;
    size_t vertexOffset = 0;
    void* vertexMapped = nullptr;
};

} // namespace cetus::vk
