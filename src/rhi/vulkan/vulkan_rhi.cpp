#include "vulkan_rhi.h"
#include "core/cetus_internal.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#ifdef _WIN32
#  include <windows.h>
#else
#  include <X11/Xlib.h>
#  include <wayland-client.h>
#  include "platform/window_event.h"
#endif

namespace cetus::vk {
namespace {

const char* vkErrorName(VkResult r) {
    switch (r) {
    case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
    case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
    case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
    case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
    default: return "Vulkan error";
    }
}

CtResult check(VkResult r, const char* what) {
    if (r == VK_SUCCESS) return CT_OK;
    std::string msg = std::string(what) + ": " + vkErrorName(r);
    setLastError(msg);
    logMessage(CT_LOG_ERROR, msg.c_str());
    return CT_ERR_BACKEND;
}

const char* instanceExtensions[] = {
    VK_KHR_SURFACE_EXTENSION_NAME,
#ifdef _WIN32
    VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
#else
    VK_KHR_XLIB_SURFACE_EXTENSION_NAME,
    VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME,
#endif
};
const char* deviceExtensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;
    }
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_R8G8B8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;
    }
    return formats.empty() ? VkSurfaceFormatKHR{ VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR } : formats[0];
}

VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes) {
    for (auto m : modes) if (m == VK_PRESENT_MODE_MAILBOX_KHR) return m;
    for (auto m : modes) if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) return m;
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& caps, IWindowRHI* window) {
    if (caps.currentExtent.width != UINT32_MAX) return caps.currentExtent;
    VkExtent2D e{ window->width(), window->height() };
    e.width = std::clamp(e.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    e.height = std::clamp(e.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    return e;
}

} // namespace

// ---------------- VulkanDevice ----------------

VulkanDevice::~VulkanDevice() {
    if (uploadPool) fn.vkDestroyCommandPool(device, uploadPool, nullptr);
    if (descriptorPool) fn.vkDestroyDescriptorPool(device, descriptorPool, nullptr);
    if (descriptorSetLayout) fn.vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
    if (device != VK_NULL_HANDLE) fn.vkDestroyDevice(device, nullptr);
    if (instance != VK_NULL_HANDLE) fn.vkDestroyInstance(instance, nullptr);
}

CtResult VulkanDevice::init() {
    if (!loadGlobal(fn)) return CT_ERR_BACKEND;

    VkApplicationInfo app{ VK_STRUCTURE_TYPE_APPLICATION_INFO };
    app.pApplicationName = "Cetus";
    app.applicationVersion = 1;
    app.pEngineName = "Cetus RHI";
    app.engineVersion = 1;
    app.apiVersion = VK_API_VERSION_1_2;

    VkInstanceCreateInfo ici{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = static_cast<uint32_t>(std::size(instanceExtensions));
    ici.ppEnabledExtensionNames = instanceExtensions;

    CtResult r = check(fn.vkCreateInstance(&ici, nullptr, &instance), "vkCreateInstance");
    if (r != CT_OK) return r;
    if (!loadInstance(fn, instance)) return CT_ERR_BACKEND;

    uint32_t count = 0;
    fn.vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (count == 0) { setLastError("no Vulkan physical device found"); return CT_ERR_BACKEND; }
    std::vector<VkPhysicalDevice> devices(count);
    fn.vkEnumeratePhysicalDevices(instance, &count, devices.data());
    physical = devices[0];
    for (auto d : devices) {
        VkPhysicalDeviceProperties props{};
        fn.vkGetPhysicalDeviceProperties(d, &props);
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) { physical = d; break; }
    }

    uint32_t families = 0;
    fn.vkGetPhysicalDeviceQueueFamilyProperties(physical, &families, nullptr);
    std::vector<VkQueueFamilyProperties> props(families);
    fn.vkGetPhysicalDeviceQueueFamilyProperties(physical, &families, props.data());
    queueFamily = UINT32_MAX;
    for (uint32_t i = 0; i < families; ++i) {
        if (props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { queueFamily = i; break; }
    }
    if (queueFamily == UINT32_MAX) { setLastError("no graphics queue family"); return CT_ERR_BACKEND; }

    float priority = 1.0f;
    VkDeviceQueueCreateInfo qci{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
    qci.queueFamilyIndex = queueFamily;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;

    VkDeviceCreateInfo dci{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = static_cast<uint32_t>(std::size(deviceExtensions));
    dci.ppEnabledExtensionNames = deviceExtensions;

    r = check(fn.vkCreateDevice(physical, &dci, nullptr, &device), "vkCreateDevice");
    if (r != CT_OK) return r;
    if (!loadDevice(fn, device)) return CT_ERR_BACKEND;
    fn.vkGetDeviceQueue(device, queueFamily, 0, &queue);

    VkDescriptorSetLayoutBinding texBinding{};
    texBinding.binding = 0;
    texBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    texBinding.descriptorCount = 1;
    texBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo dsl{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    dsl.bindingCount = 1;
    dsl.pBindings = &texBinding;
    r = check(fn.vkCreateDescriptorSetLayout(device, &dsl, nullptr, &descriptorSetLayout),
              "vkCreateDescriptorSetLayout");
    if (r != CT_OK) return r;

    VkDescriptorPoolSize poolSize{};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = 4;
    VkDescriptorPoolCreateInfo pool{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    pool.maxSets = 4;
    pool.poolSizeCount = 1;
    pool.pPoolSizes = &poolSize;
    r = check(fn.vkCreateDescriptorPool(device, &pool, nullptr, &descriptorPool), "vkCreateDescriptorPool");
    if (r != CT_OK) return r;

    VkDescriptorSetAllocateInfo alloc{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    alloc.descriptorPool = descriptorPool;
    alloc.descriptorSetCount = 1;
    alloc.pSetLayouts = &descriptorSetLayout;
    r = check(fn.vkAllocateDescriptorSets(device, &alloc, &descriptorSet), "vkAllocateDescriptorSets");
    if (r != CT_OK) return r;

    VkCommandPoolCreateInfo upool{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    upool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    upool.queueFamilyIndex = queueFamily;
    r = check(fn.vkCreateCommandPool(device, &upool, nullptr, &uploadPool), "vkCreateCommandPool (upload)");
    if (r != CT_OK) return r;

    VkPhysicalDeviceProperties props2{};
    fn.vkGetPhysicalDeviceProperties(physical, &props2);
    logMessage(CT_LOG_INFO, (std::string("Vulkan device: ") + props2.deviceName).c_str());
    return CT_OK;
}

CtResult VulkanDevice::createSwapchain(IWindowRHI* window, ISwapchain** out) {
    if (!window || !out) return CT_ERR_INVALID_ARGUMENT;
    auto* sw = new VulkanSwapchain(this, window);
    CtResult r = sw->init();
    if (r != CT_OK) { delete sw; return r; }
    *out = sw;
    return CT_OK;
}

CtResult VulkanDevice::createShader(const void* vsCode, size_t vsSize,
                                    const void* fsCode, size_t fsSize,
                                    CtShaderFormat format, IShader** out) {
    if (!vsCode || !fsCode || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    if (format != CT_SHADER_SPV) {
        setLastError("Vulkan backend requires SPIR-V shaders (use -spirv with DXC)");
        return CT_ERR_NOT_SUPPORTED;
    }
    if (vsSize % 4 != 0 || fsSize % 4 != 0) {
        setLastError("SPIR-V blob size must be a multiple of 4 bytes");
        return CT_ERR_SHADER;
    }

    auto* shader = new VulkanShader(this);
    VkShaderModuleCreateInfo smci{ VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    smci.codeSize = vsSize;
    smci.pCode = reinterpret_cast<const uint32_t*>(vsCode);
    CtResult r = check(fn.vkCreateShaderModule(device, &smci, nullptr, &shader->vertex), "vkCreateShaderModule (vertex)");
    if (r != CT_OK) { delete shader; return r; }
    smci.codeSize = fsSize;
    smci.pCode = reinterpret_cast<const uint32_t*>(fsCode);
    r = check(fn.vkCreateShaderModule(device, &smci, nullptr, &shader->fragment), "vkCreateShaderModule (fragment)");
    if (r != CT_OK) { delete shader; return r; }
    *out = shader;
    return CT_OK;
}

CtResult VulkanDevice::createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) {
    if (!swapchain || !shader || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* vkSwap = static_cast<VulkanSwapchain*>(swapchain);
    auto* vkShader = static_cast<VulkanShader*>(shader);

    auto* pipeline = new VulkanPipeline(this);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vkShader->vertex;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = vkShader->fragment;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(CtVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0].location = 0;
    attrs[0].binding = 0;
    attrs[0].format = VK_FORMAT_R32G32_SFLOAT;
    attrs[0].offset = 0;
    attrs[1].location = 1;
    attrs[1].binding = 0;
    attrs[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attrs[1].offset = 8;
    attrs[2].location = 2;
    attrs[2].binding = 0;
    attrs[2].format = VK_FORMAT_R32G32_SFLOAT;
    attrs[2].offset = 24;

    VkPipelineVertexInputStateCreateInfo vi{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &binding;
    vi.vertexAttributeDescriptionCount = 3;
    vi.pVertexAttributeDescriptions = attrs;

    VkPipelineInputAssemblyStateCreateInfo ia{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo vp{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    vp.viewportCount = 1;
    vp.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rs{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rs.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState ba{};
    ba.blendEnable = VK_TRUE;
    ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    ba.colorBlendOp = VK_BLEND_OP_ADD;
    ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    ba.alphaBlendOp = VK_BLEND_OP_ADD;
    ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blend.attachmentCount = 1;
    blend.pAttachments = &ba;

    VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo ds{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    ds.dynamicStateCount = 2;
    ds.pDynamicStates = dyn;

    VkPipelineLayoutCreateInfo pl{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pl.setLayoutCount = 1;
    pl.pSetLayouts = &descriptorSetLayout;
    CtResult r = check(fn.vkCreatePipelineLayout(device, &pl, nullptr, &pipeline->layout), "vkCreatePipelineLayout");
    if (r != CT_OK) { delete pipeline; return r; }

    VkGraphicsPipelineCreateInfo gp{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    gp.stageCount = 2;
    gp.pStages = stages;
    gp.pVertexInputState = &vi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pColorBlendState = &blend;
    gp.pDynamicState = &ds;
    gp.layout = pipeline->layout;
    gp.renderPass = vkSwap->renderPass;
    gp.subpass = 0;

    r = check(fn.vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gp, nullptr, &pipeline->pipeline),
              "vkCreateGraphicsPipelines");
    if (r != CT_OK) { delete pipeline; return r; }
    *out = pipeline;
    return CT_OK;
}

CtResult VulkanDevice::createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                               bool use3D, bool depthTest, IPipeline** out) {
    if (!target || !shader || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* vkTarget = static_cast<VulkanRenderTarget*>(target);
    auto* vkShader = static_cast<VulkanShader*>(shader);
    if (depthTest && !vkTarget->hasDepth) {
        setLastError("Vulkan: depth test requires a depth render target");
        return CT_ERR_INVALID_ARGUMENT;
    }

    auto* pipeline = new VulkanPipeline(this);
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vkShader->vertex;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = vkShader->fragment;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = use3D ? sizeof(CtVertex3D) : sizeof(CtVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0].location = 0;
    attrs[0].binding = 0;
    attrs[0].format = use3D ? VK_FORMAT_R32G32B32_SFLOAT : VK_FORMAT_R32G32_SFLOAT;
    attrs[0].offset = 0;
    attrs[1].location = 1;
    attrs[1].binding = 0;
    attrs[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attrs[1].offset = 12;
    attrs[2].location = 2;
    attrs[2].binding = 0;
    attrs[2].format = VK_FORMAT_R32G32_SFLOAT;
    attrs[2].offset = 28;

    VkPipelineVertexInputStateCreateInfo vi{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &binding;
    vi.vertexAttributeDescriptionCount = 3;
    vi.pVertexAttributeDescriptions = attrs;
    VkPipelineInputAssemblyStateCreateInfo ia{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    vp.viewportCount = 1;
    vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState ba{};
    ba.blendEnable = VK_TRUE;
    ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    ba.colorBlendOp = VK_BLEND_OP_ADD;
    ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    ba.alphaBlendOp = VK_BLEND_OP_ADD;
    ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blend.attachmentCount = 1;
    blend.pAttachments = &ba;
    VkPipelineDepthStencilStateCreateInfo depth{ VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    depth.depthTestEnable = depthTest ? VK_TRUE : VK_FALSE;
    depth.depthWriteEnable = depthTest ? VK_TRUE : VK_FALSE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS;
    depth.minDepthBounds = 0.0f;
    depth.maxDepthBounds = 1.0f;
    VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo ds{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    ds.dynamicStateCount = 2;
    ds.pDynamicStates = dyn;
    VkPipelineLayoutCreateInfo pl{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pl.setLayoutCount = 1;
    pl.pSetLayouts = &descriptorSetLayout;
    CtResult r = check(fn.vkCreatePipelineLayout(device, &pl, nullptr, &pipeline->layout), "vkCreatePipelineLayout (target)");
    if (r != CT_OK) { delete pipeline; return r; }

    VkGraphicsPipelineCreateInfo gp{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    gp.stageCount = 2;
    gp.pStages = stages;
    gp.pVertexInputState = &vi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pColorBlendState = &blend;
    if (depthTest) gp.pDepthStencilState = &depth;
    gp.pDynamicState = &ds;
    gp.layout = pipeline->layout;
    gp.renderPass = vkTarget->renderPass;
    gp.subpass = 0;
    r = check(fn.vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gp, nullptr, &pipeline->pipeline),
              "vkCreateGraphicsPipelines (target)");
    if (r != CT_OK) { delete pipeline; return r; }
    *out = pipeline;
    return CT_OK;
}

CtResult VulkanDevice::createTexture(uint32_t width, uint32_t height,
                                     const void* pixels, ITexture** out) {
    if (!out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* texture = new VulkanTexture(this);
    CtResult r = texture->init(width, height, pixels);
    if (r != CT_OK) { delete texture; return r; }
    *out = texture;
    return CT_OK;
}

CtResult VulkanDevice::createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height, bool depth, IRenderTarget** out) {
    if (!swapchain || !out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* target = new VulkanRenderTarget(this, static_cast<VulkanSwapchain*>(swapchain), width, height, depth);
    CtResult r = target->init();
    if (r != CT_OK) { delete target; return r; }
    *out = target;
    return CT_OK;
}

CtResult VulkanDevice::createBuffer(size_t size, const void* data, IBuffer** out) {
    if (!out || size == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* buffer = new VulkanBuffer(this);
    CtResult r = buffer->init(size, data);
    if (r != CT_OK) { delete buffer; return r; }
    *out = buffer;
    return CT_OK;
}

// ---------------- VulkanBuffer ----------------

VulkanBuffer::~VulkanBuffer() {
    if (mapped) dev->fn.vkUnmapMemory(dev->device, memory);
    if (buffer) dev->fn.vkDestroyBuffer(dev->device, buffer, nullptr);
    if (memory) dev->fn.vkFreeMemory(dev->device, memory, nullptr);
}

CtResult VulkanBuffer::init(size_t size, const void* data) {
    auto& fn = dev->fn;
    VkBufferCreateInfo bc{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bc.size = size;
    bc.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
               VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    CtResult r = check(fn.vkCreateBuffer(dev->device, &bc, nullptr, &buffer), "vkCreateBuffer (resource)");
    if (r != CT_OK) return r;

    VkMemoryRequirements req{};
    fn.vkGetBufferMemoryRequirements(dev->device, buffer, &req);
    VkPhysicalDeviceMemoryProperties props{};
    fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &props);
    uint32_t index = 0;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            index = i;
            break;
        }
    }
    VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = index;
    r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &memory), "vkAllocateMemory (resource)");
    if (r != CT_OK) return r;
    r = check(fn.vkBindBufferMemory(dev->device, buffer, memory, 0), "vkBindBufferMemory (resource)");
    if (r != CT_OK) return r;
    r = check(fn.vkMapMemory(dev->device, memory, 0, size, 0, &mapped), "vkMapMemory (resource)");
    if (r != CT_OK) return r;
    bufferSize = size;
    return data ? update(0, data, size) : CT_OK;
}

CtResult VulkanBuffer::update(size_t offset, const void* data, size_t size) {
    if (!data || offset + size > bufferSize) return CT_ERR_INVALID_ARGUMENT;
    std::memcpy(static_cast<char*>(mapped) + offset, data, size);
    return CT_OK;
}

// ---------------- VulkanTexture ----------------

VulkanTexture::~VulkanTexture() {
    if (sampler) dev->fn.vkDestroySampler(dev->device, sampler, nullptr);
    if (view) dev->fn.vkDestroyImageView(dev->device, view, nullptr);
    if (image) dev->fn.vkDestroyImage(dev->device, image, nullptr);
    if (memory) dev->fn.vkFreeMemory(dev->device, memory, nullptr);
}

CtResult VulkanTexture::init(uint32_t width, uint32_t height, const void* pixels) {
    auto& fn = dev->fn;
    texWidth = width;
    texHeight = height;

    VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    imageInfo.extent = { width, height, 1 };
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    CtResult r = check(fn.vkCreateImage(dev->device, &imageInfo, nullptr, &image), "vkCreateImage");
    if (r != CT_OK) return r;

    VkMemoryRequirements req{};
    fn.vkGetImageMemoryRequirements(dev->device, image, &req);
    VkPhysicalDeviceMemoryProperties props{};
    fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &props);
    uint32_t memoryIndex = 0;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
            memoryIndex = i;
            break;
        }
    }
    VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memoryIndex;
    r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &memory), "vkAllocateMemory (texture)");
    if (r != CT_OK) return r;
    r = check(fn.vkBindImageMemory(dev->device, image, memory, 0), "vkBindImageMemory");
    if (r != CT_OK) return r;

    VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    r = check(fn.vkCreateImageView(dev->device, &viewInfo, nullptr, &view), "vkCreateImageView (texture)");
    if (r != CT_OK) return r;

    VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    r = check(fn.vkCreateSampler(dev->device, &samplerInfo, nullptr, &sampler), "vkCreateSampler");
    if (r != CT_OK) return r;

    return update(pixels, width, height);
}

CtResult VulkanTexture::update(const void* pixels, uint32_t width, uint32_t height) {
    if (!pixels) return CT_ERR_INVALID_ARGUMENT;
    auto& fn = dev->fn;
    const size_t size = static_cast<size_t>(width) * height * 4;

    VkBufferCreateInfo bc{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bc.size = size;
    bc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VkBuffer staging = VK_NULL_HANDLE;
    CtResult r = check(fn.vkCreateBuffer(dev->device, &bc, nullptr, &staging), "vkCreateBuffer (staging)");
    if (r != CT_OK) return r;

    VkMemoryRequirements req{};
    fn.vkGetBufferMemoryRequirements(dev->device, staging, &req);
    VkPhysicalDeviceMemoryProperties props{};
    fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &props);
    uint32_t memoryIndex = 0;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            memoryIndex = i;
            break;
        }
    }
    VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memoryIndex;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &stagingMemory), "vkAllocateMemory (staging)");
    if (r != CT_OK) { fn.vkDestroyBuffer(dev->device, staging, nullptr); return r; }
    fn.vkBindBufferMemory(dev->device, staging, stagingMemory, 0);
    void* mapped = nullptr;
    r = check(fn.vkMapMemory(dev->device, stagingMemory, 0, size, 0, &mapped), "vkMapMemory (staging)");
    if (r != CT_OK) {
        fn.vkFreeMemory(dev->device, stagingMemory, nullptr);
        fn.vkDestroyBuffer(dev->device, staging, nullptr);
        return r;
    }
    std::memcpy(mapped, pixels, size);
    fn.vkUnmapMemory(dev->device, stagingMemory);

    VkCommandBufferAllocateInfo cai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    cai.commandPool = dev->uploadPool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    r = check(fn.vkAllocateCommandBuffers(dev->device, &cai, &cmd), "vkAllocateCommandBuffers (upload)");
    if (r != CT_OK) {
        fn.vkFreeMemory(dev->device, stagingMemory, nullptr);
        fn.vkDestroyBuffer(dev->device, staging, nullptr);
        return r;
    }
    VkCommandBufferBeginInfo bi{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    fn.vkBeginCommandBuffer(cmd, &bi);

    VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    fn.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                            0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkBufferImageCopy copy{};
    copy.bufferRowLength = width;
    copy.bufferImageHeight = height;
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent = { width, height, 1 };
    fn.vkCmdCopyBufferToImage(cmd, staging, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    fn.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                            0, 0, nullptr, 0, nullptr, 1, &barrier);

    fn.vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    r = check(fn.vkQueueSubmit(dev->queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit (upload)");
    if (r != CT_OK) return r;
    fn.vkDeviceWaitIdle(dev->device);

    fn.vkFreeCommandBuffers(dev->device, dev->uploadPool, 1, &cmd);
    fn.vkFreeMemory(dev->device, stagingMemory, nullptr);
    fn.vkDestroyBuffer(dev->device, staging, nullptr);
    texWidth = width;
    texHeight = height;
    return CT_OK;
}

// ---------------- VulkanShader / VulkanPipeline ----------------

VulkanShader::~VulkanShader() {
    if (vertex != VK_NULL_HANDLE) dev->fn.vkDestroyShaderModule(dev->device, vertex, nullptr);
    if (fragment != VK_NULL_HANDLE) dev->fn.vkDestroyShaderModule(dev->device, fragment, nullptr);
}

VulkanPipeline::~VulkanPipeline() {
    if (pipeline != VK_NULL_HANDLE) dev->fn.vkDestroyPipeline(dev->device, pipeline, nullptr);
    if (layout != VK_NULL_HANDLE) dev->fn.vkDestroyPipelineLayout(dev->device, layout, nullptr);
}

// ---------------- VulkanRenderTarget ----------------

CtResult VulkanRenderTarget::init() {
    auto& fn = dev->fn;
    const VkFormat format = swapchain->format;

    VkImageCreateInfo imageInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = format;
    imageInfo.extent = { texWidth, texHeight, 1 };
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    CtResult r = check(fn.vkCreateImage(dev->device, &imageInfo, nullptr, &image), "vkCreateImage (render target)");
    if (r != CT_OK) return r;

    VkMemoryRequirements req{};
    fn.vkGetImageMemoryRequirements(dev->device, image, &req);
    VkPhysicalDeviceMemoryProperties props{};
    fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &props);
    uint32_t memoryIndex = 0;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) && (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
            memoryIndex = i; break;
        }
    }
    VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memoryIndex;
    r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &memory), "vkAllocateMemory (render target)");
    if (r != CT_OK) return r;
    r = check(fn.vkBindImageMemory(dev->device, image, memory, 0), "vkBindImageMemory (render target)");
    if (r != CT_OK) return r;

    VkImageViewCreateInfo viewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    r = check(fn.vkCreateImageView(dev->device, &viewInfo, nullptr, &view), "vkCreateImageView (render target)");
    if (r != CT_OK) return r;

    VkSamplerCreateInfo samplerInfo{ VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    r = check(fn.vkCreateSampler(dev->device, &samplerInfo, nullptr, &sampler), "vkCreateSampler (render target)");
    if (r != CT_OK) return r;

    if (hasDepth) {
        VkImageCreateInfo depthInfo{ VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        depthInfo.imageType = VK_IMAGE_TYPE_2D;
        depthInfo.format = depthFormat;
        depthInfo.extent = { texWidth, texHeight, 1 };
        depthInfo.mipLevels = 1;
        depthInfo.arrayLayers = 1;
        depthInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        depthInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        depthInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        depthInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        r = check(fn.vkCreateImage(dev->device, &depthInfo, nullptr, &depthImage), "vkCreateImage (depth target)");
        if (r != CT_OK) return r;
        VkMemoryRequirements depthReq{};
        fn.vkGetImageMemoryRequirements(dev->device, depthImage, &depthReq);
        VkPhysicalDeviceMemoryProperties depthProps{};
        fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &depthProps);
        uint32_t depthIndex = 0;
        for (uint32_t i = 0; i < depthProps.memoryTypeCount; ++i) {
            if ((depthReq.memoryTypeBits & (1u << i)) &&
                (depthProps.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) { depthIndex = i; break; }
        }
        VkMemoryAllocateInfo depthAlloc{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        depthAlloc.allocationSize = depthReq.size;
        depthAlloc.memoryTypeIndex = depthIndex;
        r = check(fn.vkAllocateMemory(dev->device, &depthAlloc, nullptr, &depthMemory), "vkAllocateMemory (depth target)");
        if (r != CT_OK) return r;
        r = check(fn.vkBindImageMemory(dev->device, depthImage, depthMemory, 0), "vkBindImageMemory (depth target)");
        if (r != CT_OK) return r;
        VkImageViewCreateInfo depthViewInfo{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        depthViewInfo.image = depthImage;
        depthViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        depthViewInfo.format = depthFormat;
        depthViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        depthViewInfo.subresourceRange.levelCount = 1;
        depthViewInfo.subresourceRange.layerCount = 1;
        r = check(fn.vkCreateImageView(dev->device, &depthViewInfo, nullptr, &depthView), "vkCreateImageView (depth target)");
        if (r != CT_OK) return r;
    }

    VkAttachmentDescription attachments[2]{};
    attachments[0].format = format;
    attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    VkAttachmentReference colorRef{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkAttachmentReference depthRef{ 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    if (hasDepth) {
        attachments[1].format = depthFormat;
        attachments[1].samples = VK_SAMPLE_COUNT_1_BIT;
        attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    }
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    if (hasDepth) subpass.pDepthStencilAttachment = &depthRef;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                               VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rp{ VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
    rp.attachmentCount = hasDepth ? 2u : 1u;
    rp.pAttachments = attachments;
    rp.subpassCount = 1;
    rp.pSubpasses = &subpass;
    rp.dependencyCount = 1;
    rp.pDependencies = &dependency;
    r = check(fn.vkCreateRenderPass(dev->device, &rp, nullptr, &renderPass), "vkCreateRenderPass (render target)");
    if (r != CT_OK) return r;

    VkImageView framebufferViews[2] = { view, depthView };
    VkFramebufferCreateInfo fb{ VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
    fb.renderPass = renderPass;
    fb.attachmentCount = hasDepth ? 2u : 1u;
    fb.pAttachments = framebufferViews;
    fb.width = texWidth;
    fb.height = texHeight;
    fb.layers = 1;
    r = check(fn.vkCreateFramebuffer(dev->device, &fb, nullptr, &framebuffer), "vkCreateFramebuffer (render target)");
    if (r != CT_OK) return r;

    VkCommandPoolCreateInfo pool{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.queueFamilyIndex = dev->queueFamily;
    r = check(fn.vkCreateCommandPool(dev->device, &pool, nullptr, &cmdPool), "vkCreateCommandPool (render target)");
    if (r != CT_OK) return r;
    VkCommandBufferAllocateInfo cai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    cai.commandPool = cmdPool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    r = check(fn.vkAllocateCommandBuffers(dev->device, &cai, &cmd), "vkAllocateCommandBuffers (render target)");
    if (r != CT_OK) return r;
    VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    r = check(fn.vkCreateFence(dev->device, &fenceInfo, nullptr, &fence), "vkCreateFence (render target)");
    return r;
}

VulkanRenderTarget::~VulkanRenderTarget() {
    auto& fn = dev->fn;
    fn.vkDeviceWaitIdle(dev->device);
    for (size_t i = 0; i < pendingVertexBuffers.size(); ++i) {
        fn.vkDestroyBuffer(dev->device, pendingVertexBuffers[i], nullptr);
        fn.vkFreeMemory(dev->device, pendingVertexMemory[i], nullptr);
    }
    if (vertexBuffer) fn.vkDestroyBuffer(dev->device, vertexBuffer, nullptr);
    if (vertexMemory) fn.vkFreeMemory(dev->device, vertexMemory, nullptr);
    if (fence) fn.vkDestroyFence(dev->device, fence, nullptr);
    if (cmdPool) fn.vkDestroyCommandPool(dev->device, cmdPool, nullptr);
    if (framebuffer) fn.vkDestroyFramebuffer(dev->device, framebuffer, nullptr);
    if (renderPass) fn.vkDestroyRenderPass(dev->device, renderPass, nullptr);
    if (sampler) fn.vkDestroySampler(dev->device, sampler, nullptr);
    if (depthView) fn.vkDestroyImageView(dev->device, depthView, nullptr);
    if (depthImage) fn.vkDestroyImage(dev->device, depthImage, nullptr);
    if (depthMemory) fn.vkFreeMemory(dev->device, depthMemory, nullptr);
    if (view) fn.vkDestroyImageView(dev->device, view, nullptr);
    if (image) fn.vkDestroyImage(dev->device, image, nullptr);
    if (memory) fn.vkFreeMemory(dev->device, memory, nullptr);
}

CtResult VulkanRenderTarget::beginPass(float r, float g, float b, float a) {
    auto& fn = dev->fn;
    fn.vkResetFences(dev->device, 1, &fence);
    // vkBeginCommandBuffer resets the command buffer; the pool uses VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT.
    VkCommandBufferBeginInfo bi{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    CtResult result = check(fn.vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer (render target)");
    if (result != CT_OK) return result;

    VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    barrier.oldLayout = layout;
    barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    fn.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                            0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkClearValue clear[2]{};
    clear[0].color.float32[0] = r; clear[0].color.float32[1] = g;
    clear[0].color.float32[2] = b; clear[0].color.float32[3] = a;
    if (hasDepth) {
        clear[1].depthStencil.depth = 1.0f;
        clear[1].depthStencil.stencil = 0;
    }
    VkRenderPassBeginInfo rp{ VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
    rp.renderPass = renderPass;
    rp.framebuffer = framebuffer;
    rp.renderArea.offset = { 0, 0 };
    rp.renderArea.extent = { texWidth, texHeight };
    rp.clearValueCount = hasDepth ? 2u : 1u;
    rp.pClearValues = clear;
    fn.vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp{ 0.0f, 0.0f, static_cast<float>(texWidth), static_cast<float>(texHeight), 0.0f, 1.0f };
    VkRect2D sc{ { 0, 0 }, { texWidth, texHeight } };
    fn.vkCmdSetViewport(cmd, 0, 1, &vp);
    fn.vkCmdSetScissor(cmd, 0, 1, &sc);
    currentPipeline = VK_NULL_HANDLE;
    currentLayout = VK_NULL_HANDLE;
    rendering = true;
    layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    return CT_OK;
}

void VulkanRenderTarget::bindPipeline(IPipeline* pipeline) {
    auto* p = static_cast<VulkanPipeline*>(pipeline);
    if (!p || !cmd) return;
    currentPipeline = p->pipeline;
    currentLayout = p->layout;
    dev->fn.vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, currentPipeline);
    if (currentLayout) {
        dev->fn.vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, currentLayout, 0, 1, &dev->descriptorSet, 0, nullptr);
    }
}

void VulkanRenderTarget::bindTexture(ITexture* texture) {
    if (!texture || !cmd || !currentLayout) return;
    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    if (auto* vt = dynamic_cast<VulkanTexture*>(texture)) { view = vt->view; sampler = vt->sampler; }
    else if (auto* rt = dynamic_cast<VulkanRenderTarget*>(texture)) { view = rt->view; sampler = rt->sampler; }
    if (!view || !sampler) return;
    VkDescriptorImageInfo info{};
    info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    info.imageView = view;
    info.sampler = sampler;
    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.dstSet = dev->descriptorSet;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &info;
    dev->fn.vkUpdateDescriptorSets(dev->device, 1, &write, 0, nullptr);
    dev->fn.vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, currentLayout, 0, 1, &dev->descriptorSet, 0, nullptr);
}

void VulkanRenderTarget::draw(uint32_t vertexCount, uint32_t instanceCount) {
    if (currentPipeline && rendering) dev->fn.vkCmdDraw(cmd, vertexCount, instanceCount, 0, 0);
}

CtResult VulkanRenderTarget::drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) {
    if (!vertices || vertexCount == 0 || dataSize == 0) return CT_OK;
    auto& fn = dev->fn;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkBufferCreateInfo bc{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bc.size = dataSize;
    bc.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    CtResult r = check(fn.vkCreateBuffer(dev->device, &bc, nullptr, &buffer), "vkCreateBuffer (render target vertex)");
    if (r != CT_OK) return r;
    VkMemoryRequirements req{};
    fn.vkGetBufferMemoryRequirements(dev->device, buffer, &req);
    VkPhysicalDeviceMemoryProperties props{};
    fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &props);
    uint32_t memoryIndex = 0;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) { memoryIndex = i; break; }
    }
    VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memoryIndex;
    r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &memory), "vkAllocateMemory (render target vertex)");
    if (r != CT_OK) { fn.vkDestroyBuffer(dev->device, buffer, nullptr); return r; }
    fn.vkBindBufferMemory(dev->device, buffer, memory, 0);
    void* mapped = nullptr;
    r = check(fn.vkMapMemory(dev->device, memory, 0, dataSize, 0, &mapped), "vkMapMemory (render target vertex)");
    if (r != CT_OK) { fn.vkDestroyBuffer(dev->device, buffer, nullptr); fn.vkFreeMemory(dev->device, memory, nullptr); return r; }
    std::memcpy(mapped, vertices, dataSize);
    fn.vkUnmapMemory(dev->device, memory);
    VkDeviceSize offset = 0;
    fn.vkCmdBindVertexBuffers(cmd, 0, 1, &buffer, &offset);
    draw(vertexCount, 1);
    pendingVertexBuffers.push_back(buffer);
    pendingVertexMemory.push_back(memory);
    return CT_OK;
}

void VulkanRenderTarget::endPass() {
    if (!rendering || !cmd) return;
    auto& fn = dev->fn;
    fn.vkCmdEndRenderPass(cmd);
    VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    fn.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                            0, 0, nullptr, 0, nullptr, 1, &barrier);
    fn.vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    fn.vkQueueSubmit(dev->queue, 1, &submit, fence);
    fn.vkWaitForFences(dev->device, 1, &fence, VK_TRUE, UINT64_MAX);
    for (size_t i = 0; i < pendingVertexBuffers.size(); ++i) {
        fn.vkDestroyBuffer(dev->device, pendingVertexBuffers[i], nullptr);
        fn.vkFreeMemory(dev->device, pendingVertexMemory[i], nullptr);
    }
    pendingVertexBuffers.clear();
    pendingVertexMemory.clear();
    rendering = false;
    layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    currentPipeline = VK_NULL_HANDLE;
    currentLayout = VK_NULL_HANDLE;
}

void VulkanRenderTarget::getSize(uint32_t& width, uint32_t& height) const {
    width = texWidth; height = texHeight;
}

CtResult VulkanRenderTarget::readPixels(void* outPixels, size_t size) {
    if (!outPixels || size < static_cast<size_t>(texWidth) * texHeight * 4) return CT_ERR_INVALID_ARGUMENT;
    auto& fn = dev->fn;
    const size_t bufferSize = static_cast<size_t>(texWidth) * texHeight * 4;

    VkBufferCreateInfo bc{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    bc.size = bufferSize;
    bc.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VkBuffer staging = VK_NULL_HANDLE;
    CtResult r = check(fn.vkCreateBuffer(dev->device, &bc, nullptr, &staging), "vkCreateBuffer (readback)");
    if (r != CT_OK) return r;
    VkMemoryRequirements req{};
    fn.vkGetBufferMemoryRequirements(dev->device, staging, &req);
    VkPhysicalDeviceMemoryProperties props{};
    fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &props);
    uint32_t memoryIndex = 0;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) { memoryIndex = i; break; }
    }
    VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = memoryIndex;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &stagingMemory), "vkAllocateMemory (readback)");
    if (r != CT_OK) { fn.vkDestroyBuffer(dev->device, staging, nullptr); return r; }
    fn.vkBindBufferMemory(dev->device, staging, stagingMemory, 0);

    VkCommandBufferAllocateInfo cai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    cai.commandPool = dev->uploadPool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    r = check(fn.vkAllocateCommandBuffers(dev->device, &cai, &cmd), "vkAllocateCommandBuffers (readback)");
    if (r != CT_OK) {
        fn.vkFreeMemory(dev->device, stagingMemory, nullptr);
        fn.vkDestroyBuffer(dev->device, staging, nullptr);
        return r;
    }
    VkCommandBufferBeginInfo bi{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    fn.vkBeginCommandBuffer(cmd, &bi);
    VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    barrier.oldLayout = layout;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    fn.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                            0, 0, nullptr, 0, nullptr, 1, &barrier);
    VkBufferImageCopy copy{};
    copy.bufferRowLength = texWidth;
    copy.bufferImageHeight = texHeight;
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent = { texWidth, texHeight, 1 };
    fn.vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging, 1, &copy);
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.newLayout = layout;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    fn.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                            0, 0, nullptr, 0, nullptr, 1, &barrier);
    fn.vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    r = check(fn.vkQueueSubmit(dev->queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit (readback)");
    if (r == CT_OK) fn.vkDeviceWaitIdle(dev->device);
    if (r == CT_OK) {
        void* mapped = nullptr;
        r = check(fn.vkMapMemory(dev->device, stagingMemory, 0, bufferSize, 0, &mapped), "vkMapMemory (readback)");
        if (r == CT_OK) {
            std::memcpy(outPixels, mapped, bufferSize);
            fn.vkUnmapMemory(dev->device, stagingMemory);
        }
    }
    fn.vkFreeCommandBuffers(dev->device, dev->uploadPool, 1, &cmd);
    fn.vkFreeMemory(dev->device, stagingMemory, nullptr);
    fn.vkDestroyBuffer(dev->device, staging, nullptr);
    return r;
}

// ---------------- VulkanSwapchain ----------------

CtResult VulkanSwapchain::init() {
    auto& fn = dev->fn;
#ifdef _WIN32
    VkWin32SurfaceCreateInfoKHR sci{ VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
    sci.hinstance = GetModuleHandleW(nullptr);
    sci.hwnd = static_cast<HWND>(window->nativeHandle());
    CtResult r = check(fn.vkCreateWin32SurfaceKHR(dev->instance, &sci, nullptr, &surface), "vkCreateWin32SurfaceKHR");
#else
    auto* header = static_cast<NativeHandleHeader*>(window->nativeHandle());
    CtResult r = CT_ERR_PLATFORM;
    if (header->type == NativeHandleType::Wayland) {
        auto* wayland = reinterpret_cast<WaylandNativeHandle*>(header);
        VkWaylandSurfaceCreateInfoKHR sci{ VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR };
        sci.display = static_cast<wl_display*>(wayland->display);
        sci.surface = static_cast<wl_surface*>(wayland->surface);
        r = check(fn.vkCreateWaylandSurfaceKHR(dev->instance, &sci, nullptr, &surface),
                  "vkCreateWaylandSurfaceKHR");
    } else {
        auto* handle = reinterpret_cast<X11NativeHandle*>(header);
        VkXlibSurfaceCreateInfoKHR sci{ VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR };
        sci.dpy = static_cast<Display*>(handle->display);
        sci.window = handle->window;
        r = check(fn.vkCreateXlibSurfaceKHR(dev->instance, &sci, nullptr, &surface),
                  "vkCreateXlibSurfaceKHR");
    }
#endif
    if (r != CT_OK) return r;

    VkBool32 supported = VK_FALSE;
    fn.vkGetPhysicalDeviceSurfaceSupportKHR(dev->physical, dev->queueFamily, surface, &supported);
    if (!supported) { setLastError("graphics queue does not support presentation on this surface"); return CT_ERR_BACKEND; }

    uint32_t formatCount = 0;
    fn.vkGetPhysicalDeviceSurfaceFormatsKHR(dev->physical, surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    fn.vkGetPhysicalDeviceSurfaceFormatsKHR(dev->physical, surface, &formatCount, formats.data());

    VkSurfaceCapabilitiesKHR caps{};
    fn.vkGetPhysicalDeviceSurfaceCapabilitiesKHR(dev->physical, surface, &caps);

    uint32_t modeCount = 0;
    fn.vkGetPhysicalDeviceSurfacePresentModesKHR(dev->physical, surface, &modeCount, nullptr);
    std::vector<VkPresentModeKHR> modes(modeCount);
    fn.vkGetPhysicalDeviceSurfacePresentModesKHR(dev->physical, surface, &modeCount, modes.data());

    VkSurfaceFormatKHR format = chooseSurfaceFormat(formats);
    this->format = format.format;
    VkPresentModeKHR mode = choosePresentMode(modes);
    extent = chooseExtent(caps, window);

    uint32_t imageCount = std::max(caps.minImageCount, 2u);
    if (caps.maxImageCount > 0) imageCount = std::min(imageCount, caps.maxImageCount);

    VkSwapchainCreateInfoKHR sw{ VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    sw.surface = surface;
    sw.minImageCount = imageCount;
    sw.imageFormat = format.format;
    sw.imageColorSpace = format.colorSpace;
    sw.imageExtent = extent;
    sw.imageArrayLayers = 1;
    sw.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sw.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sw.preTransform = caps.currentTransform;
    sw.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sw.presentMode = mode;
    sw.clipped = VK_TRUE;
    r = check(fn.vkCreateSwapchainKHR(dev->device, &sw, nullptr, &swapchain), "vkCreateSwapchainKHR");
    if (r != CT_OK) return r;

    fn.vkGetSwapchainImagesKHR(dev->device, swapchain, &imageCount, nullptr);
    images.resize(imageCount);
    fn.vkGetSwapchainImagesKHR(dev->device, swapchain, &imageCount, images.data());

    views.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; ++i) {
        VkImageViewCreateInfo iv{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        iv.image = images[i];
        iv.viewType = VK_IMAGE_VIEW_TYPE_2D;
        iv.format = format.format;
        iv.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        iv.subresourceRange.levelCount = 1;
        iv.subresourceRange.layerCount = 1;
        r = check(fn.vkCreateImageView(dev->device, &iv, nullptr, &views[i]), "vkCreateImageView");
        if (r != CT_OK) return r;
    }

    VkAttachmentDescription color{};
    color.format = format.format;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference ref{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ref;

    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo rp{ VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
    rp.attachmentCount = 1;
    rp.pAttachments = &color;
    rp.subpassCount = 1;
    rp.pSubpasses = &sub;
    rp.dependencyCount = 1;
    rp.pDependencies = &dep;
    r = check(fn.vkCreateRenderPass(dev->device, &rp, nullptr, &renderPass), "vkCreateRenderPass");
    if (r != CT_OK) return r;

    framebuffers.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; ++i) {
        VkFramebufferCreateInfo fbi{ VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
        fbi.renderPass = renderPass;
        fbi.attachmentCount = 1;
        fbi.pAttachments = &views[i];
        fbi.width = extent.width;
        fbi.height = extent.height;
        fbi.layers = 1;
        r = check(fn.vkCreateFramebuffer(dev->device, &fbi, nullptr, &framebuffers[i]), "vkCreateFramebuffer");
        if (r != CT_OK) return r;
    }

    VkCommandPoolCreateInfo cp{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cp.queueFamilyIndex = dev->queueFamily;
    r = check(fn.vkCreateCommandPool(dev->device, &cp, nullptr, &cmdPool), "vkCreateCommandPool");
    if (r != CT_OK) return r;

    commands.resize(imageCount);
    VkCommandBufferAllocateInfo ai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    ai.commandPool = cmdPool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = imageCount;
    r = check(fn.vkAllocateCommandBuffers(dev->device, &ai, commands.data()), "vkAllocateCommandBuffers");
    if (r != CT_OK) return r;

    imageAvailable.resize(imageCount);
    renderFinished.resize(imageCount);
    inFlight.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; ++i) {
        VkSemaphoreCreateInfo s{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
        r = check(fn.vkCreateSemaphore(dev->device, &s, nullptr, &imageAvailable[i]), "vkCreateSemaphore");
        if (r != CT_OK) return r;
        r = check(fn.vkCreateSemaphore(dev->device, &s, nullptr, &renderFinished[i]), "vkCreateSemaphore");
        if (r != CT_OK) return r;
        VkFenceCreateInfo f{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
        f.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        r = check(fn.vkCreateFence(dev->device, &f, nullptr, &inFlight[i]), "vkCreateFence");
        if (r != CT_OK) return r;
    }
    return CT_OK;
}

VulkanSwapchain::~VulkanSwapchain() {
    auto& fn = dev->fn;
    if (dev->device != VK_NULL_HANDLE) fn.vkDeviceWaitIdle(dev->device);
    if (vertexMapped && vertexMemory) fn.vkUnmapMemory(dev->device, vertexMemory);
    if (vertexBuffer) fn.vkDestroyBuffer(dev->device, vertexBuffer, nullptr);
    if (vertexMemory) fn.vkFreeMemory(dev->device, vertexMemory, nullptr);
    for (auto f : inFlight) if (f) fn.vkDestroyFence(dev->device, f, nullptr);
    for (auto s : imageAvailable) if (s) fn.vkDestroySemaphore(dev->device, s, nullptr);
    for (auto s : renderFinished) if (s) fn.vkDestroySemaphore(dev->device, s, nullptr);
    if (cmdPool) fn.vkDestroyCommandPool(dev->device, cmdPool, nullptr);
    for (auto fb : framebuffers) if (fb) fn.vkDestroyFramebuffer(dev->device, fb, nullptr);
    if (renderPass) fn.vkDestroyRenderPass(dev->device, renderPass, nullptr);
    for (auto v : views) if (v) fn.vkDestroyImageView(dev->device, v, nullptr);
    if (swapchain) fn.vkDestroySwapchainKHR(dev->device, swapchain, nullptr);
    if (surface) fn.vkDestroySurfaceKHR(dev->instance, surface, nullptr);
}

CtResult VulkanSwapchain::beginFrame() {
    auto& fn = dev->fn;
    vertexOffset = 0;
    VkResult r = fn.vkAcquireNextImageKHR(dev->device, swapchain, UINT64_MAX,
                                         imageAvailable[imageIndex], VK_NULL_HANDLE, &imageIndex);
    if (r != VK_SUCCESS && r != VK_ERROR_OUT_OF_DATE_KHR) return check(r, "vkAcquireNextImageKHR");

    r = fn.vkWaitForFences(dev->device, 1, &inFlight[imageIndex], VK_TRUE, UINT64_MAX);
    if (r != VK_SUCCESS) return check(r, "vkWaitForFences");
    fn.vkResetFences(dev->device, 1, &inFlight[imageIndex]);

    VkCommandBufferBeginInfo bi{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    return check(fn.vkBeginCommandBuffer(commands[imageIndex], &bi), "vkBeginCommandBuffer");
}

CtResult VulkanSwapchain::beginPass(float r, float g, float b, float a) {
    auto& fn = dev->fn;
    VkRenderPassBeginInfo bi{ VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
    bi.renderPass = renderPass;
    bi.framebuffer = framebuffers[imageIndex];
    bi.renderArea.offset = { 0, 0 };
    bi.renderArea.extent = extent;
    bi.clearValueCount = 1;
    VkClearValue clear{};
    clear.color.float32[0] = r;
    clear.color.float32[1] = g;
    clear.color.float32[2] = b;
    clear.color.float32[3] = a;
    bi.pClearValues = &clear;
    fn.vkCmdBeginRenderPass(commands[imageIndex], &bi, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp{ 0.0f, 0.0f, static_cast<float>(extent.width), static_cast<float>(extent.height), 0.0f, 1.0f };
    if (!scissorEnabled) scissorRect = { { 0, 0 }, extent };
    fn.vkCmdSetViewport(commands[imageIndex], 0, 1, &vp);
    fn.vkCmdSetScissor(commands[imageIndex], 0, 1, &scissorRect);
    currentPipeline = VK_NULL_HANDLE;
    return CT_OK;
}

void VulkanSwapchain::bindPipeline(IPipeline* pipeline) {
    auto* p = static_cast<VulkanPipeline*>(pipeline);
    currentPipeline = p ? p->pipeline : VK_NULL_HANDLE;
    currentLayout = p ? p->layout : VK_NULL_HANDLE;
    if (currentPipeline) dev->fn.vkCmdBindPipeline(commands[imageIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, currentPipeline);
}

void VulkanSwapchain::bindTexture(ITexture* texture) {
    if (!texture) { textureBound = false; return; }
    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    if (auto* tex = dynamic_cast<VulkanTexture*>(texture)) { view = tex->view; sampler = tex->sampler; }
    else if (auto* target = dynamic_cast<VulkanRenderTarget*>(texture)) { view = target->view; sampler = target->sampler; }
    if (!view || !sampler) { textureBound = false; return; }
    VkDescriptorImageInfo info{};
    info.sampler = sampler;
    info.imageView = view;
    info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
    write.dstSet = dev->descriptorSet;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &info;
    dev->fn.vkUpdateDescriptorSets(dev->device, 1, &write, 0, nullptr);
    textureBound = true;
}

void VulkanSwapchain::setScissor(bool enable, float x, float y, float width, float height) {
    scissorEnabled = enable;
    if (!enable) scissorRect = { { 0, 0 }, extent };
    else {
        scissorRect.offset = { static_cast<int32_t>(x), static_cast<int32_t>(y) };
        scissorRect.extent = { static_cast<uint32_t>(std::max(0.0f, width)),
                               static_cast<uint32_t>(std::max(0.0f, height)) };
    }
    dev->fn.vkCmdSetScissor(commands[imageIndex], 0, 1, &scissorRect);
}

void VulkanSwapchain::draw(uint32_t vertexCount, uint32_t instanceCount) {
    if (currentPipeline) dev->fn.vkCmdDraw(commands[imageIndex], vertexCount, instanceCount, 0, 0);
}

CtResult VulkanSwapchain::drawVertices(const void* data, size_t size, uint32_t vertexCount) {
    if (!data || vertexCount == 0) return CT_OK;
    auto& fn = dev->fn;
    if (vertexOffset + size > vertexCapacity) {
        const size_t newCapacity = std::max(vertexCapacity * 2, vertexOffset + size);
        if (vertexBuffer != VK_NULL_HANDLE) {
            if (vertexMapped) fn.vkUnmapMemory(dev->device, vertexMemory);
            fn.vkDestroyBuffer(dev->device, vertexBuffer, nullptr);
            fn.vkFreeMemory(dev->device, vertexMemory, nullptr);
        }
        VkBufferCreateInfo bc{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bc.size = newCapacity;
        bc.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        bc.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        CtResult r = check(fn.vkCreateBuffer(dev->device, &bc, nullptr, &vertexBuffer), "vkCreateBuffer");
        if (r != CT_OK) return r;

        VkMemoryRequirements req{};
        fn.vkGetBufferMemoryRequirements(dev->device, vertexBuffer, &req);
        VkMemoryAllocateInfo ai{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = 0;
        VkPhysicalDeviceMemoryProperties memProps{};
        // Find a host-visible, coherent memory type.
        uint32_t types = 0;
        fn.vkGetPhysicalDeviceMemoryProperties(dev->physical, &memProps);
        for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i) {
            if ((req.memoryTypeBits & (1u << i)) &&
                (memProps.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
                (memProps.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
                types = i;
                break;
            }
        }
        ai.memoryTypeIndex = types;
        r = check(fn.vkAllocateMemory(dev->device, &ai, nullptr, &vertexMemory), "vkAllocateMemory");
        if (r != CT_OK) return r;
        r = check(fn.vkBindBufferMemory(dev->device, vertexBuffer, vertexMemory, 0), "vkBindBufferMemory");
        if (r != CT_OK) return r;
        r = check(fn.vkMapMemory(dev->device, vertexMemory, 0, newCapacity, 0, &vertexMapped), "vkMapMemory");
        if (r != CT_OK) return r;
        vertexCapacity = newCapacity;
    }
    std::memcpy(static_cast<char*>(vertexMapped) + vertexOffset, data, size);
    if (textureBound && currentLayout) {
        fn.vkCmdBindDescriptorSets(commands[imageIndex], VK_PIPELINE_BIND_POINT_GRAPHICS,
                                   currentLayout, 0, 1, &dev->descriptorSet, 0, nullptr);
    }
    VkBuffer buffers[] = { vertexBuffer };
    VkDeviceSize offsets[] = { static_cast<VkDeviceSize>(vertexOffset) };
    fn.vkCmdBindVertexBuffers(commands[imageIndex], 0, 1, buffers, offsets);
    fn.vkCmdDraw(commands[imageIndex], vertexCount, 1, 0, 0);
    vertexOffset += size;
    return CT_OK;
}

void VulkanSwapchain::endPass() {
    auto& fn = dev->fn;
    fn.vkCmdEndRenderPass(commands[imageIndex]);
    fn.vkEndCommandBuffer(commands[imageIndex]);
}

CtResult VulkanSwapchain::present(bool) {
    auto& fn = dev->fn;
    VkSubmitInfo submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &imageAvailable[imageIndex];
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commands[imageIndex];
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &renderFinished[imageIndex];
    CtResult r = check(fn.vkQueueSubmit(dev->queue, 1, &submit, inFlight[imageIndex]), "vkQueueSubmit");
    if (r != CT_OK) return r;

    VkPresentInfoKHR pi{ VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &renderFinished[imageIndex];
    pi.swapchainCount = 1;
    pi.pSwapchains = &swapchain;
    pi.pImageIndices = &imageIndex;
    return check(fn.vkQueuePresentKHR(dev->queue, &pi), "vkQueuePresentKHR");
}

void VulkanSwapchain::getSize(uint32_t& width, uint32_t& height) const {
    width = extent.width;
    height = extent.height;
}

CtResult createVulkanDevice(IDevice** out) {
    if (!out) return CT_ERR_INVALID_ARGUMENT;
    auto* dev = new VulkanDevice();
    CtResult r = dev->init();
    if (r != CT_OK) { delete dev; return r; }
    *out = dev;
    return CT_OK;
}

} // namespace cetus::vk
