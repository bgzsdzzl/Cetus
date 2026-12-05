#include "rhi.h"
#include "core/cetus_internal.h"

namespace cetus {

CtResult createDevice(CtBackend backend, IDevice** out) {
    return createDevice(backend, 0, out);
}

CtResult createDevice(CtBackend backend, uint32_t config, IDevice** out) {
    if (!out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;

    if (backend == CT_BACKEND_AUTO) {
#if defined(CETUS_HAS_D3D12) && CETUS_HAS_D3D12
        backend = CT_BACKEND_D3D12;
#elif defined(CETUS_HAS_METAL) && CETUS_HAS_METAL
        backend = CT_BACKEND_METAL;
#elif defined(CETUS_HAS_VULKAN) && CETUS_HAS_VULKAN
        backend = CT_BACKEND_VULKAN;
#else
        return CT_ERR_BACKEND;
#endif
    }

    switch (backend) {
#if defined(CETUS_HAS_VULKAN) && CETUS_HAS_VULKAN
    case CT_BACKEND_VULKAN:
        return createVulkanDevice(out);
#endif
#if defined(CETUS_HAS_D3D12) && CETUS_HAS_D3D12
    case CT_BACKEND_D3D12:
        return createD3D12Device(out);
#endif
#if defined(CETUS_HAS_METAL) && CETUS_HAS_METAL
    case CT_BACKEND_METAL:
        return createMetalDevice(out);
#endif
#if defined(CETUS_HAS_OPENGL) && CETUS_HAS_OPENGL
    case CT_BACKEND_OPENGL:
        return createGLDevice(out, config);
#endif
    default:
        setLastError("requested RHI backend is not available in this build");
        return CT_ERR_NOT_SUPPORTED;
    }
}

} // namespace cetus
