#pragma once

#ifdef _WIN32
#  ifndef VK_USE_PLATFORM_WIN32_KHR
#    define VK_USE_PLATFORM_WIN32_KHR
#  endif
#elif defined(__linux__)
#  ifndef VK_USE_PLATFORM_XLIB_KHR
#    define VK_USE_PLATFORM_XLIB_KHR
#  endif
#  ifndef VK_USE_PLATFORM_WAYLAND_KHR
#    define VK_USE_PLATFORM_WAYLAND_KHR
#  endif
#endif

#include <vulkan/vulkan.h>

namespace cetus::vk {

#define CETUS_VK_GLOBAL_FUNCTIONS(X) \
    X(vkGetInstanceProcAddr) \
    X(vkCreateInstance)

#define CETUS_VK_INSTANCE_FUNCTIONS(X) \
    X(vkDestroyInstance) \
    X(vkEnumeratePhysicalDevices) \
    X(vkGetPhysicalDeviceProperties) \
    X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkEnumerateDeviceExtensionProperties) \
    X(vkCreateDevice) \
    X(vkGetDeviceProcAddr) \
    X(vkGetPhysicalDeviceSurfaceSupportKHR) \
    X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
    X(vkGetPhysicalDeviceSurfaceFormatsKHR) \
    X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
    X(vkDestroySurfaceKHR)

#ifdef _WIN32
#  define CETUS_VK_SURFACE_FUNCTIONS(X) X(vkCreateWin32SurfaceKHR)
#else
#  define CETUS_VK_SURFACE_FUNCTIONS(X) X(vkCreateXlibSurfaceKHR) X(vkCreateWaylandSurfaceKHR)
#endif

#define CETUS_VK_DEVICE_FUNCTIONS(X) \
    X(vkGetDeviceQueue) \
    X(vkDestroyDevice) \
    X(vkCreateSwapchainKHR) \
    X(vkDestroySwapchainKHR) \
    X(vkGetSwapchainImagesKHR) \
    X(vkAcquireNextImageKHR) \
    X(vkQueuePresentKHR) \
    X(vkCreateImageView) \
    X(vkDestroyImageView) \
    X(vkCreateRenderPass) \
    X(vkDestroyRenderPass) \
    X(vkCreateFramebuffer) \
    X(vkDestroyFramebuffer) \
    X(vkCreateShaderModule) \
    X(vkDestroyShaderModule) \
    X(vkCreatePipelineLayout) \
    X(vkDestroyPipelineLayout) \
    X(vkCreateGraphicsPipelines) \
    X(vkDestroyPipeline) \
    X(vkCreateCommandPool) \
    X(vkDestroyCommandPool) \
    X(vkAllocateCommandBuffers) \
    X(vkFreeCommandBuffers) \
    X(vkBeginCommandBuffer) \
    X(vkEndCommandBuffer) \
    X(vkQueueSubmit) \
    X(vkCreateSemaphore) \
    X(vkCreateFence) \
    X(vkWaitForFences) \
    X(vkResetFences) \
    X(vkDestroySemaphore) \
    X(vkDestroyFence) \
    X(vkCmdBeginRenderPass) \
    X(vkCmdEndRenderPass) \
    X(vkCmdBindPipeline) \
    X(vkCmdDraw) \
    X(vkCmdSetViewport) \
    X(vkCmdSetScissor) \
    X(vkCmdBindVertexBuffers) \
    X(vkCreateBuffer) \
    X(vkDestroyBuffer) \
    X(vkGetBufferMemoryRequirements) \
    X(vkAllocateMemory) \
    X(vkFreeMemory) \
    X(vkBindBufferMemory) \
    X(vkMapMemory) \
    X(vkUnmapMemory) \
    X(vkCreateImage) \
    X(vkDestroyImage) \
    X(vkGetImageMemoryRequirements) \
    X(vkBindImageMemory) \
    X(vkCreateSampler) \
    X(vkDestroySampler) \
    X(vkCreateDescriptorSetLayout) \
    X(vkDestroyDescriptorSetLayout) \
    X(vkCreateDescriptorPool) \
    X(vkDestroyDescriptorPool) \
    X(vkAllocateDescriptorSets) \
    X(vkUpdateDescriptorSets) \
    X(vkCmdBindDescriptorSets) \
    X(vkCmdCopyBufferToImage) \
    X(vkCmdCopyImageToBuffer) \
    X(vkCmdPipelineBarrier) \
    X(vkDeviceWaitIdle)

#define CETUS_VK_FN_DECL(name) PFN_##name name = nullptr;
struct Functions {
    CETUS_VK_GLOBAL_FUNCTIONS(CETUS_VK_FN_DECL)
    CETUS_VK_INSTANCE_FUNCTIONS(CETUS_VK_FN_DECL)
    CETUS_VK_SURFACE_FUNCTIONS(CETUS_VK_FN_DECL)
    CETUS_VK_DEVICE_FUNCTIONS(CETUS_VK_FN_DECL)
};
#undef CETUS_VK_FN_DECL

bool loadGlobal(Functions& out);
bool loadInstance(Functions& out, VkInstance instance);
bool loadDevice(Functions& out, VkDevice device);

} // namespace cetus::vk
