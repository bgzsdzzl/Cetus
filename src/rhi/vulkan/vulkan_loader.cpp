// volk owns the function pointers; Vulkan headers must not declare real prototypes.
#ifndef VK_NO_PROTOTYPES
#  define VK_NO_PROTOTYPES
#endif

#include "vulkan_loader.h"
#include "core/cetus_internal.h"

#ifdef _WIN32
#  ifndef VK_USE_PLATFORM_WIN32_KHR
#    define VK_USE_PLATFORM_WIN32_KHR
#  endif
#else
#  ifndef VK_USE_PLATFORM_XLIB_KHR
#    define VK_USE_PLATFORM_XLIB_KHR
#  endif
#  ifndef VK_USE_PLATFORM_WAYLAND_KHR
#    define VK_USE_PLATFORM_WAYLAND_KHR
#  endif
#endif

// Single translation unit owns the volk implementation and the platform surface macros.
#define VOLK_IMPLEMENTATION
#include "volk.h"

namespace cetus::vk {

bool loadGlobal(Functions& out) {
    if (volkInitialize() != VK_SUCCESS) {
        cetus::setLastError("volkInitialize failed (Vulkan loader not found)");
        return false;
    }
    out.vkGetInstanceProcAddr = ::vkGetInstanceProcAddr;
    out.vkCreateInstance = ::vkCreateInstance;
    if (!out.vkGetInstanceProcAddr || !out.vkCreateInstance) {
        cetus::setLastError("volk: missing global Vulkan functions");
        return false;
    }
    return true;
}

bool loadInstance(Functions& out, VkInstance instance) {
    volkLoadInstance(instance);
#define CETUS_VK_LOAD_INSTANCE_FN(name) \
    out.name = ::name; \
    if (!out.name) { cetus::setLastError("volk: missing instance function: " #name); return false; }
    CETUS_VK_INSTANCE_FUNCTIONS(CETUS_VK_LOAD_INSTANCE_FN)
    CETUS_VK_SURFACE_FUNCTIONS(CETUS_VK_LOAD_INSTANCE_FN)
#undef CETUS_VK_LOAD_INSTANCE_FN
    return true;
}

bool loadDevice(Functions& out, VkDevice device) {
    volkLoadDevice(device);
#define CETUS_VK_LOAD_DEVICE_FN(name) \
    out.name = ::name; \
    if (!out.name) { cetus::setLastError("volk: missing device function: " #name); return false; }
    CETUS_VK_DEVICE_FUNCTIONS(CETUS_VK_LOAD_DEVICE_FN)
#undef CETUS_VK_LOAD_DEVICE_FN
    return true;
}

} // namespace cetus::vk
