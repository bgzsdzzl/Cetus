#include "cetus/cetus.h"
#include "core/cetus_internal.h"
#include "platform/window.h"
#include "rhi/rhi.h"
#include <cetus/shader_paths.h>
#include <cetus/opengl_shader_paths.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

struct CtInstanceImpl {
    cetus::IDevice* device = nullptr;
    CtBackend backend = CT_BACKEND_AUTO;
    uint32_t openglVersion = CT_OPENGL_AUTO;
};

struct CtDeviceImpl {
    cetus::IDevice* device = nullptr;
};

struct CtWindowImpl {
    cetus::IWindow* window = nullptr;
};

struct CtSwapchainImpl {
    cetus::IDevice* device = nullptr;
    cetus::ISwapchain* swapchain = nullptr;
};

struct CtShaderImpl {
    cetus::IDevice* device = nullptr;
    cetus::IShader* shader = nullptr;
};

struct CtPipelineImpl {
    cetus::IDevice* device = nullptr;
    cetus::IPipeline* pipeline = nullptr;
};

struct CtTextureImpl {
    cetus::ITexture* texture = nullptr;
};

struct CtRenderTargetImpl {
    cetus::IRenderTarget* target = nullptr;
    CtTextureImpl texture;
    cetus::IDevice* device = nullptr;
};

struct CtBufferImpl {
    cetus::IBuffer* buffer = nullptr;
};

namespace cetus::ui {
IWindow* getWindowInternal(CtWindow window) {
    return window ? window->window : nullptr;
}
} // namespace cetus::ui

namespace {

bool invalid(bool condition) {
    if (condition) cetus::setLastError("null argument passed to Cetus API");
    return condition;
}

} // namespace

extern "C" {

CtResult ct_initialize(void) {
    cetus::setLastError("no error");
    cetus::logMessage(CT_LOG_INFO, "Cetus initialized");
    return CT_OK;
}

void ct_shutdown(void) {
    cetus::logMessage(CT_LOG_INFO, "Cetus shutdown");
}

uint32_t ct_version(void) {
    return ((CETUS_VERSION_MAJOR & 0xFFu) << 16) |
           ((CETUS_VERSION_MINOR & 0xFFu) << 8) |
           (CETUS_VERSION_PATCH & 0xFFu);
}

const char* ct_version_string(void) { return CETUS_VERSION_STRING; }

CtResult ct_instance_create(CtBackend backend, CtInstance* out_instance) {
    return ct_instance_create_with_opengl_version(backend, CT_OPENGL_AUTO, out_instance);
}

CtResult ct_instance_create_with_opengl_version(CtBackend backend, uint32_t version, CtInstance* out_instance) {
    if (invalid(!out_instance)) return CT_ERR_INVALID_ARGUMENT;
    *out_instance = nullptr;
    auto* impl = new CtInstanceImpl();
    CtResult r = cetus::createDevice(backend, version, &impl->device);
    if (r != CT_OK) { delete impl; return r; }
    impl->backend = impl->device->backend();
    impl->openglVersion = version;
    *out_instance = impl;
    return CT_OK;
}

uint32_t ct_opengl_version(CtInstance instance) {
    return instance && instance->device ? instance->device->apiVersion() : 0;
}

uint32_t ct_device_opengl_version(CtDevice device) {
    return device && device->device ? device->device->apiVersion() : 0;
}

void ct_instance_destroy(CtInstance instance) {
    if (!instance) return;
    delete instance->device;
    delete instance;
}

CtBackend ct_instance_backend(CtInstance instance) {
    return instance ? instance->backend : CT_BACKEND_COUNT;
}

const char* ct_instance_backend_name(CtInstance instance) {
    if (!instance) return "invalid";
    switch (instance->backend) {
    case CT_BACKEND_VULKAN: return "Vulkan";
    case CT_BACKEND_D3D12:  return "D3D12";
    case CT_BACKEND_METAL:  return "Metal";
    case CT_BACKEND_OPENGL: return "OpenGL";
    default:                return "Unknown";
    }
}

int ct_backend_available(CtBackend backend) {
#if defined(CETUS_HAS_VULKAN) && CETUS_HAS_VULKAN
    if (backend == CT_BACKEND_VULKAN || backend == CT_BACKEND_AUTO) return 1;
#endif
#if defined(CETUS_HAS_D3D12) && CETUS_HAS_D3D12
    if (backend == CT_BACKEND_D3D12 || backend == CT_BACKEND_AUTO) return 1;
#endif
#if defined(CETUS_HAS_METAL) && CETUS_HAS_METAL
    if (backend == CT_BACKEND_METAL || backend == CT_BACKEND_AUTO) return 1;
#endif
#if defined(CETUS_HAS_OPENGL) && CETUS_HAS_OPENGL
    if (backend == CT_BACKEND_OPENGL) return 1;
#endif
    return 0;
}

CtResult ct_window_create(const CtWindowDesc* desc, CtWindow* out_window) {
    return ct_window_create_with_flags(desc, CT_WINDOW_DEFAULT, out_window);
}

CtResult ct_window_create_with_flags(const CtWindowDesc* desc, uint32_t flags, CtWindow* out_window) {
    if (invalid(!desc || !out_window)) return CT_ERR_INVALID_ARGUMENT;
    *out_window = nullptr;
    auto* impl = new CtWindowImpl();
    impl->window = cetus::createPlatformWindow(desc->width, desc->height,
                                               desc->title ? desc->title : "Cetus", flags);
    if (!impl->window) { delete impl; return CT_ERR_PLATFORM; }
    *out_window = impl;
    return CT_OK;
}

void ct_window_set_frameless(CtWindow window, int frameless) {
    if (window && window->window) window->window->setFrameless(frameless != 0);
}

int ct_window_frameless(CtWindow window) {
    return window && window->window && window->window->frameless() ? 1 : 0;
}

void ct_window_set_fullscreen(CtWindow window, int fullscreen) {
    if (window && window->window) window->window->setFullscreen(fullscreen != 0);
}

int ct_window_fullscreen(CtWindow window) {
    return window && window->window && window->window->fullscreen() ? 1 : 0;
}

void ct_window_destroy(CtWindow window) {
    if (!window) return;
    cetus::destroyPlatformWindow(window->window);
    delete window;
}

void ct_window_poll_events(CtWindow window) {
    if (window && window->window) window->window->pollEvents();
}

int ct_window_should_close(CtWindow window) {
    return window && window->window && window->window->shouldClose() ? 1 : 0;
}

void* ct_window_native_handle(CtWindow window) {
    return window && window->window ? window->window->nativeHandle() : nullptr;
}

uint32_t ct_window_width(CtWindow window) {
    return window && window->window ? window->window->width() : 0;
}

uint32_t ct_window_height(CtWindow window) {
    return window && window->window ? window->window->height() : 0;
}

CtResult ct_device_create(CtInstance instance, CtDevice* out_device) {
    if (invalid(!instance || !instance->device || !out_device)) return CT_ERR_INVALID_ARGUMENT;
    *out_device = nullptr;
    auto* impl = new CtDeviceImpl();
    CtResult r = cetus::createDevice(instance->backend, instance->openglVersion, &impl->device);
    if (r != CT_OK) { delete impl; return r; }
    *out_device = impl;
    return CT_OK;
}

void ct_device_destroy(CtDevice device) {
    if (!device) return;
    delete device->device;
    delete device;
}

CtBackend ct_device_backend(CtDevice device) {
    return device && device->device ? device->device->backend() : CT_BACKEND_COUNT;
}

void ct_device_wait_idle(CtDevice device) {
    if (device && device->device) device->device->waitIdle();
}

CtResult ct_buffer_create(CtDevice device, size_t size, const void* data, CtBuffer* out_buffer) {
    if (invalid(!device || !device->device || !out_buffer || size == 0)) return CT_ERR_INVALID_ARGUMENT;
    *out_buffer = nullptr;
    auto* impl = new CtBufferImpl();
    CtResult r = device->device->createBuffer(size, data, &impl->buffer);
    if (r != CT_OK) { delete impl; return r; }
    *out_buffer = impl;
    return CT_OK;
}

void ct_buffer_destroy(CtBuffer buffer) {
    if (!buffer) return;
    delete buffer->buffer;
    delete buffer;
}

CtResult ct_buffer_update(CtBuffer buffer, size_t offset, const void* data, size_t size) {
    if (invalid(!buffer || !buffer->buffer || !data)) return CT_ERR_INVALID_ARGUMENT;
    return buffer->buffer->update(offset, data, size);
}

size_t ct_buffer_size(CtBuffer buffer) {
    return buffer && buffer->buffer ? buffer->buffer->size() : 0;
}

CtResult ct_swapchain_create(CtDevice device, CtWindow window, CtSwapchain* out_swapchain) {
    if (invalid(!device || !device->device || !window || !out_swapchain)) return CT_ERR_INVALID_ARGUMENT;
    *out_swapchain = nullptr;
    auto* impl = new CtSwapchainImpl();
    impl->device = device->device;
    CtResult r = impl->device->createSwapchain(window->window, &impl->swapchain);
    if (r != CT_OK) { delete impl; return r; }
    *out_swapchain = impl;
    return CT_OK;
}

void ct_swapchain_destroy(CtSwapchain swapchain) {
    if (!swapchain) return;
    delete swapchain->swapchain;
    delete swapchain;
}

void ct_swapchain_get_size(CtSwapchain swapchain, uint32_t* width, uint32_t* height) {
    if (!swapchain || !swapchain->swapchain) return;
    uint32_t w = 0, h = 0;
    swapchain->swapchain->getSize(w, h);
    if (width) *width = w;
    if (height) *height = h;
}

CtResult ct_shader_create(CtDevice device, const void* vs_code, size_t vs_size,
                          const void* fs_code, size_t fs_size,
                          CtShaderFormat format, CtShader* out_shader) {
    if (invalid(!device || !device->device || !vs_code || !fs_code || !out_shader)) return CT_ERR_INVALID_ARGUMENT;
    *out_shader = nullptr;
    auto* impl = new CtShaderImpl();
    impl->device = device->device;
    CtResult r = impl->device->createShader(vs_code, vs_size, fs_code, fs_size, format, &impl->shader);
    if (r != CT_OK) { delete impl; return r; }
    *out_shader = impl;
    return CT_OK;
}

void ct_shader_destroy(CtShader shader) {
    if (!shader) return;
    delete shader->shader;
    delete shader;
}

CtResult ct_pipeline_create(CtDevice device, CtSwapchain swapchain,
                            CtShader shader, CtPipeline* out_pipeline) {
    if (invalid(!device || !device->device || !swapchain || !swapchain->swapchain ||
                !shader || !shader->shader || !out_pipeline)) return CT_ERR_INVALID_ARGUMENT;
    *out_pipeline = nullptr;
    auto* impl = new CtPipelineImpl();
    impl->device = device->device;
    CtResult r = impl->device->createPipeline(swapchain->swapchain, shader->shader, &impl->pipeline);
    if (r != CT_OK) { delete impl; return r; }
    *out_pipeline = impl;
    return CT_OK;
}

CtResult ct_pipeline_create_for_target(CtDevice device, CtRenderTarget target,
                                       CtShader shader, int use3D, int depth_test,
                                       CtPipeline* out_pipeline) {
    if (invalid(!device || !device->device || !target || !target->target ||
                !shader || !shader->shader || !out_pipeline)) return CT_ERR_INVALID_ARGUMENT;
    *out_pipeline = nullptr;
    auto* impl = new CtPipelineImpl();
    impl->device = device->device;
    CtResult r = impl->device->createPipelineForTarget(target->target, shader->shader,
                                                       use3D != 0, depth_test != 0, &impl->pipeline);
    if (r != CT_OK) { delete impl; return r; }
    *out_pipeline = impl;
    return CT_OK;
}

void ct_pipeline_destroy(CtPipeline pipeline) {
    if (!pipeline) return;
    delete pipeline->pipeline;
    delete pipeline;
}

CtResult ct_texture_create(CtDevice device, uint32_t width, uint32_t height,
                           const void* pixels, CtTexture* out_texture) {
    if (invalid(!device || !device->device || !pixels || !out_texture)) return CT_ERR_INVALID_ARGUMENT;
    *out_texture = nullptr;
    auto* impl = new CtTextureImpl();
    CtResult r = device->device->createTexture(width, height, pixels, &impl->texture);
    if (r != CT_OK) { delete impl; return r; }
    *out_texture = impl;
    return CT_OK;
}

void ct_texture_destroy(CtTexture texture) {
    if (!texture) return;
    delete texture->texture;
    delete texture;
}

CtResult ct_texture_update(CtTexture texture, const void* pixels) {
    if (invalid(!texture || !texture->texture || !pixels)) return CT_ERR_INVALID_ARGUMENT;
    return texture->texture->update(pixels, texture->texture->width(), texture->texture->height());
}

void ct_bind_texture(CtSwapchain swapchain, CtTexture texture) {
    if (!swapchain || !swapchain->swapchain) return;
    swapchain->swapchain->bindTexture(texture ? texture->texture : nullptr);
}

void ct_set_scissor(CtSwapchain swapchain, float x, float y, float width, float height) {
    if (!swapchain || !swapchain->swapchain) return;
    swapchain->swapchain->setScissor(true, x, y, width, height);
}

void ct_clear_scissor(CtSwapchain swapchain) {
    if (!swapchain || !swapchain->swapchain) return;
    swapchain->swapchain->setScissor(false, 0.0f, 0.0f, 0.0f, 0.0f);
}

CtResult ct_render_target_create(CtDevice device, CtSwapchain swapchain, uint32_t width, uint32_t height, CtRenderTarget* out_target) {
    return ct_render_target_create_with_depth(device, swapchain, width, height, 0, out_target);
}

CtResult ct_render_target_create_with_depth(CtDevice device, CtSwapchain swapchain,
                                            uint32_t width, uint32_t height, int depth,
                                            CtRenderTarget* out_target) {
    if (invalid(!device || !device->device || !swapchain || !swapchain->swapchain ||
                !out_target || width == 0 || height == 0)) return CT_ERR_INVALID_ARGUMENT;
    *out_target = nullptr;
    auto* impl = new CtRenderTargetImpl();
    impl->device = device->device;
    CtResult r = impl->device->createRenderTarget(swapchain->swapchain, width, height, depth != 0, &impl->target);
    if (r != CT_OK) { delete impl; return r; }
    impl->texture.texture = impl->target->texture();
    *out_target = impl;
    return CT_OK;
}

void ct_render_target_destroy(CtRenderTarget target) {
    if (!target) return;
    delete target->target;
    delete target;
}

void ct_render_target_get_size(CtRenderTarget target, uint32_t* width, uint32_t* height) {
    if (!target || !target->target) return;
    uint32_t w = 0, h = 0;
    target->target->getSize(w, h);
    if (width) *width = w;
    if (height) *height = h;
}

CtResult ct_render_target_read_pixels(CtRenderTarget target, void* pixels) {
    if (invalid(!target || !target->target || !pixels)) return CT_ERR_INVALID_ARGUMENT;
    uint32_t width = 0, height = 0;
    target->target->getSize(width, height);
    return target->target->readPixels(pixels, static_cast<size_t>(width) * height * 4);
}

CtRenderTargetTexture ct_render_target_texture(CtRenderTarget target) {
    return target && target->texture.texture ? &target->texture : nullptr;
}

CtResult ct_render_target_begin(CtRenderTarget target, float r, float g, float b, float a) {
    if (invalid(!target || !target->target)) return CT_ERR_INVALID_ARGUMENT;
    return target->target->beginPass(r, g, b, a);
}

void ct_render_target_bind_pipeline(CtRenderTarget target, CtPipeline pipeline) {
    if (!target || !target->target || !pipeline || !pipeline->pipeline) return;
    target->target->bindPipeline(pipeline->pipeline);
}

void ct_render_target_bind_texture(CtRenderTarget target, CtTexture texture) {
    if (!target || !target->target) return;
    target->target->bindTexture(texture ? texture->texture : nullptr);
}

void ct_render_target_draw(CtRenderTarget target, uint32_t vertex_count, uint32_t instance_count) {
    if (!target || !target->target) return;
    target->target->draw(vertex_count, instance_count);
}

CtResult ct_render_target_draw_vertices(CtRenderTarget target, CtPipeline pipeline, const CtVertex* vertices, uint32_t vertex_count) {
    if (invalid(!target || !target->target || !pipeline || !pipeline->pipeline || !vertices))
        return CT_ERR_INVALID_ARGUMENT;
    target->target->bindPipeline(pipeline->pipeline);
    return target->target->drawVertices(vertices, sizeof(CtVertex) * vertex_count, vertex_count);
}

CtResult ct_render_target_draw_vertices3d(CtRenderTarget target, CtPipeline pipeline, const void* vertices, uint32_t vertex_count) {
    if (invalid(!target || !target->target || !pipeline || !pipeline->pipeline || !vertices))
        return CT_ERR_INVALID_ARGUMENT;
    target->target->bindPipeline(pipeline->pipeline);
    return target->target->drawVertices(vertices, sizeof(CtVertex3D) * vertex_count, vertex_count);
}

void ct_render_target_end(CtRenderTarget target) {
    if (!target || !target->target) return;
    target->target->endPass();
}

CtResult ct_post_process_builtin(CtDevice device, CtSwapchain swapchain,
                                  CtRenderTarget source, CtPostProcessEffect effect) {
    if (invalid(!device || !device->device || !swapchain || !swapchain->swapchain ||
                !source || !source->target)) return CT_ERR_INVALID_ARGUMENT;
    const CtBackend backend = device->device->backend();
    const bool dxil = backend == CT_BACKEND_D3D12;
    const bool gl = backend == CT_BACKEND_OPENGL;
    const char* vsPath = nullptr;
    const char* fsPath = nullptr;
    switch (effect) {
    case CT_POST_PROCESS_GRAYSCALE:
        vsPath = gl ? CETUS_OGL_POST_GRAY_VERT_A : (dxil ? CETUS_POST_GRAY_VS_DXIL_A : CETUS_POST_GRAY_VS_SPV_A);
        fsPath = gl ? CETUS_OGL_POST_GRAY_FRAG_A : (dxil ? CETUS_POST_GRAY_FS_DXIL_A : CETUS_POST_GRAY_FS_SPV_A);
        break;
    case CT_POST_PROCESS_INVERT:
        vsPath = gl ? CETUS_OGL_POST_INVERT_VERT_A : (dxil ? CETUS_POST_INVERT_VS_DXIL_A : CETUS_POST_INVERT_VS_SPV_A);
        fsPath = gl ? CETUS_OGL_POST_INVERT_FRAG_A : (dxil ? CETUS_POST_INVERT_FS_DXIL_A : CETUS_POST_INVERT_FS_SPV_A);
        break;
    case CT_POST_PROCESS_SEPIA:
        vsPath = gl ? CETUS_OGL_POST_SEPIA_VERT_A : (dxil ? CETUS_POST_SEPIA_VS_DXIL_A : CETUS_POST_SEPIA_VS_SPV_A);
        fsPath = gl ? CETUS_OGL_POST_SEPIA_FRAG_A : (dxil ? CETUS_POST_SEPIA_FS_DXIL_A : CETUS_POST_SEPIA_FS_SPV_A);
        break;
    case CT_POST_PROCESS_TONEMAP:
        vsPath = gl ? CETUS_OGL_POST_TONEMAP_VERT_A : (dxil ? CETUS_POST_TONEMAP_VS_DXIL_A : CETUS_POST_TONEMAP_VS_SPV_A);
        fsPath = gl ? CETUS_OGL_POST_TONEMAP_FRAG_A : (dxil ? CETUS_POST_TONEMAP_FS_DXIL_A : CETUS_POST_TONEMAP_FS_SPV_A);
        break;
    default:
        return CT_ERR_INVALID_ARGUMENT;
    }
    auto readShader = [](const char* path, std::vector<char>& out) {
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;
        out.assign(std::istreambuf_iterator<char>(file), {});
        return !out.empty();
    };
    std::vector<char> vs, fs;
    if (!readShader(vsPath, vs) || !readShader(fsPath, fs)) {
        cetus::setLastError("built-in post-process shader not found");
        return CT_ERR_SHADER;
    }
    const size_t index = static_cast<size_t>(effect);
    static CtShader shaders[4] = {};
    static CtPipeline pipelines[4] = {};
    if (!pipelines[index]) {
        const CtShaderFormat format = dxil ? CT_SHADER_DXIL : CT_SHADER_SPV;
        CtResult r = ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), format, &shaders[index]);
        if (r != CT_OK) return r;
        r = ct_pipeline_create(device, swapchain, shaders[index], &pipelines[index]);
        if (r != CT_OK) return r;
    }
    return ct_post_process(swapchain, pipelines[index], ct_render_target_texture(source));
}

CtResult ct_end_post_process(CtSwapchain swapchain) {
    if (invalid(!swapchain || !swapchain->swapchain)) return CT_ERR_INVALID_ARGUMENT;
    return CT_OK;
}

CtResult ct_begin_frame(CtSwapchain swapchain) {
    if (invalid(!swapchain || !swapchain->swapchain)) return CT_ERR_INVALID_ARGUMENT;
    return swapchain->swapchain->beginFrame();
}

CtResult ct_begin_render_pass(CtSwapchain swapchain, float r, float g, float b, float a) {
    if (invalid(!swapchain || !swapchain->swapchain)) return CT_ERR_INVALID_ARGUMENT;
    return swapchain->swapchain->beginPass(r, g, b, a);
}

void ct_bind_pipeline(CtSwapchain swapchain, CtPipeline pipeline) {
    if (!swapchain || !swapchain->swapchain || !pipeline || !pipeline->pipeline) return;
    swapchain->swapchain->bindPipeline(pipeline->pipeline);
}

void ct_draw(CtSwapchain swapchain, uint32_t vertex_count, uint32_t instance_count) {
    if (!swapchain || !swapchain->swapchain) return;
    swapchain->swapchain->draw(vertex_count, instance_count);
}

CtResult ct_draw_vertices(CtSwapchain swapchain, CtPipeline pipeline,
                          const CtVertex* vertices, uint32_t vertex_count) {
    if (invalid(!swapchain || !swapchain->swapchain || !pipeline || !pipeline->pipeline || !vertices))
        return CT_ERR_INVALID_ARGUMENT;
    // ensure a pipeline is bound (Vulkan requires vkCmdBindPipeline before vkCmdDraw)
    swapchain->swapchain->bindPipeline(pipeline->pipeline);
    return swapchain->swapchain->drawVertices(vertices, sizeof(CtVertex) * vertex_count, vertex_count);
}

CtResult ct_post_process(CtSwapchain swapchain, CtPipeline pipeline, CtTexture source) {
    if (invalid(!swapchain || !swapchain->swapchain || !pipeline || !pipeline->pipeline ||
                !source || !source->texture)) return CT_ERR_INVALID_ARGUMENT;
    const CtVertex fullscreen[3] = {
        { -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
        {  3.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 2.0f, 0.0f },
        { -1.0f,  3.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 2.0f },
    };
    swapchain->swapchain->bindPipeline(pipeline->pipeline);
    swapchain->swapchain->bindTexture(source->texture);
    return swapchain->swapchain->drawVertices(fullscreen, sizeof(fullscreen), 3);
}

void ct_end_render_pass(CtSwapchain swapchain) {
    if (!swapchain || !swapchain->swapchain) return;
    swapchain->swapchain->endPass();
}

CtResult ct_end_frame(CtSwapchain swapchain, int vsync) {
    if (invalid(!swapchain || !swapchain->swapchain)) return CT_ERR_INVALID_ARGUMENT;
    return swapchain->swapchain->present(vsync != 0);
}

} // extern "C"
