/*
 * Cetus - cross-platform RHI-first UI library
 * Public C ABI. Stable across C++, Rust and C#.
 */
#ifndef CETUS_H_INCLUDED
#define CETUS_H_INCLUDED

#include <stdint.h>
#include <stddef.h>

#if defined(CETUS_STATIC)
#  define CT_API
#elif defined(_WIN32)
#  if defined(CETUS_BUILD_SHARED)
#    define CT_API __declspec(dllexport)
#  else
#    define CT_API __declspec(dllimport)
#  endif
#else
#  define CT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t CtResult;
enum CtResults {
    CT_OK                    = 0u,
    CT_ERR_INVALID_ARGUMENT  = 1u,
    CT_ERR_NOT_SUPPORTED     = 2u,
    CT_ERR_OUT_OF_MEMORY     = 3u,
    CT_ERR_PLATFORM          = 4u,
    CT_ERR_BACKEND           = 5u,
    CT_ERR_SHADER            = 6u,
    CT_ERR_PRESENT           = 7u,
    CT_ERR_UNKNOWN           = 0xFFFFFFFFu
};

typedef enum CtBackend {
    CT_BACKEND_AUTO   = 0,
    CT_BACKEND_VULKAN = 1,
    CT_BACKEND_D3D12  = 2,
    CT_BACKEND_METAL  = 3,
    CT_BACKEND_OPENGL = 4,
    CT_BACKEND_COUNT  = 5
} CtBackend;

typedef enum CtShaderFormat {
    CT_SHADER_SPV  = 0,
    CT_SHADER_DXIL = 1
} CtShaderFormat;

typedef enum CtPostProcessEffect {
    CT_POST_PROCESS_GRAYSCALE = 0,
    CT_POST_PROCESS_INVERT = 1,
    CT_POST_PROCESS_SEPIA = 2,
    CT_POST_PROCESS_TONEMAP = 3
} CtPostProcessEffect;

typedef enum CtLogLevel {
    CT_LOG_DEBUG = 0,
    CT_LOG_INFO  = 1,
    CT_LOG_WARN  = 2,
    CT_LOG_ERROR = 3
} CtLogLevel;

typedef void (*CtLogCallback)(CtLogLevel level, const char* message, void* user);

typedef struct CtInstanceImpl*  CtInstance;
typedef struct CtDeviceImpl*    CtDevice;
typedef struct CtWindowImpl*    CtWindow;
typedef struct CtSwapchainImpl* CtSwapchain;
typedef struct CtShaderImpl*    CtShader;
typedef struct CtPipelineImpl*  CtPipeline;
typedef struct CtTextureImpl*   CtTexture;
typedef struct CtRenderTargetImpl* CtRenderTarget;
typedef struct CtTextureImpl*   CtRenderTargetTexture;
typedef struct CtBufferImpl*    CtBuffer;

typedef struct CtWindowDesc {
    uint32_t    width;
    uint32_t    height;
    const char* title;
} CtWindowDesc;

/* OpenGL context versions. AUTO prefers 4.6 and falls back to 3.3. */
#define CT_OPENGL_AUTO 0u
#define CT_OPENGL_33  33u
#define CT_OPENGL_46  46u

/* Window creation flags for ct_window_create_with_flags. */
#define CT_WINDOW_DEFAULT   0u
#define CT_WINDOW_FRAMELESS 1u
#define CT_WINDOW_FULLSCREEN 2u

/* Position is in NDC (-1..1), color is linear RGBA, u/v are atlas texture coords. */
typedef struct CtVertex {
    float x;
    float y;
    float r;
    float g;
    float b;
    float a;
    float u;
    float v;
} CtVertex;

/* ---- library ---- */
CT_API CtResult ct_initialize(void);
CT_API void     ct_shutdown(void);
CT_API uint32_t ct_version(void);
CT_API const char* ct_version_string(void);
CT_API const char* ct_last_error(void);
CT_API void ct_set_log_callback(CtLogCallback callback, void* user);

/* ---- instance ---- */
CT_API CtResult ct_instance_create(CtBackend backend, CtInstance* out_instance);
CT_API CtResult ct_instance_create_with_opengl_version(CtBackend backend, uint32_t version, CtInstance* out_instance);
CT_API uint32_t ct_opengl_version(CtInstance instance);
CT_API uint32_t ct_device_opengl_version(CtDevice device);
CT_API void     ct_instance_destroy(CtInstance instance);
CT_API CtBackend ct_instance_backend(CtInstance instance);
CT_API const char* ct_instance_backend_name(CtInstance instance);
CT_API int      ct_backend_available(CtBackend backend);

/* ---- window ---- */
CT_API CtResult ct_window_create(const CtWindowDesc* desc, CtWindow* out_window);
CT_API CtResult ct_window_create_with_flags(const CtWindowDesc* desc, uint32_t flags, CtWindow* out_window);
CT_API void     ct_window_destroy(CtWindow window);
CT_API void     ct_window_set_frameless(CtWindow window, int frameless);
CT_API int      ct_window_frameless(CtWindow window);
CT_API void     ct_window_set_fullscreen(CtWindow window, int fullscreen);
CT_API int      ct_window_fullscreen(CtWindow window);
CT_API void     ct_window_poll_events(CtWindow window);
CT_API int      ct_window_should_close(CtWindow window);
CT_API void*    ct_window_native_handle(CtWindow window);
CT_API uint32_t ct_window_width(CtWindow window);
CT_API uint32_t ct_window_height(CtWindow window);

/* ---- device ---- */
CT_API CtResult ct_device_create(CtInstance instance, CtDevice* out_device);
CT_API void     ct_device_destroy(CtDevice device);
CT_API CtBackend ct_device_backend(CtDevice device);
CT_API void     ct_device_wait_idle(CtDevice device);

/* ---- buffers ---- */
CT_API CtResult ct_buffer_create(CtDevice device, size_t size, const void* data, CtBuffer* out_buffer);
CT_API void     ct_buffer_destroy(CtBuffer buffer);
CT_API CtResult ct_buffer_update(CtBuffer buffer, size_t offset, const void* data, size_t size);
CT_API size_t   ct_buffer_size(CtBuffer buffer);

/* ---- swapchain ---- */
CT_API CtResult ct_swapchain_create(CtDevice device, CtWindow window, CtSwapchain* out_swapchain);
CT_API void     ct_swapchain_destroy(CtSwapchain swapchain);
CT_API void     ct_swapchain_get_size(CtSwapchain swapchain, uint32_t* width, uint32_t* height);

/* ---- shaders & pipelines ---- */
CT_API CtResult ct_shader_create(CtDevice device,
                                 const void* vs_code, size_t vs_size,
                                 const void* fs_code, size_t fs_size,
                                 CtShaderFormat format, CtShader* out_shader);
CT_API void     ct_shader_destroy(CtShader shader);
CT_API CtResult ct_pipeline_create(CtDevice device, CtSwapchain swapchain,
                                   CtShader shader, CtPipeline* out_pipeline);
CT_API CtResult ct_pipeline_create_for_target(CtDevice device, CtRenderTarget target,
                                              CtShader shader, int use3D, int depth_test,
                                              CtPipeline* out_pipeline);
CT_API void     ct_pipeline_destroy(CtPipeline pipeline);

/* ---- textures ---- */
CT_API CtResult ct_texture_create(CtDevice device, uint32_t width, uint32_t height,
                                  const void* pixels, CtTexture* out_texture);
CT_API void     ct_texture_destroy(CtTexture texture);
CT_API CtResult ct_texture_update(CtTexture texture, const void* pixels);
CT_API void     ct_bind_texture(CtSwapchain swapchain, CtTexture texture);

/* ---- render targets / post-processing ---- */
CT_API CtResult ct_render_target_create(CtDevice device, CtSwapchain swapchain, uint32_t width, uint32_t height, CtRenderTarget* out_target);
CT_API CtResult ct_render_target_create_with_depth(CtDevice device, CtSwapchain swapchain, uint32_t width, uint32_t height, int depth, CtRenderTarget* out_target);
CT_API void     ct_render_target_destroy(CtRenderTarget target);
CT_API void     ct_render_target_get_size(CtRenderTarget target, uint32_t* width, uint32_t* height);
CT_API CtResult ct_render_target_read_pixels(CtRenderTarget target, void* pixels);
CT_API CtRenderTargetTexture ct_render_target_texture(CtRenderTarget target);
CT_API CtResult ct_render_target_begin(CtRenderTarget target, float r, float g, float b, float a);
CT_API void     ct_render_target_bind_pipeline(CtRenderTarget target, CtPipeline pipeline);
CT_API void     ct_render_target_bind_texture(CtRenderTarget target, CtTexture texture);
CT_API void     ct_render_target_draw(CtRenderTarget target, uint32_t vertex_count, uint32_t instance_count);
CT_API CtResult ct_render_target_draw_vertices(CtRenderTarget target, CtPipeline pipeline, const CtVertex* vertices, uint32_t vertex_count);
CT_API CtResult ct_render_target_draw_vertices3d(CtRenderTarget target, CtPipeline pipeline, const void* vertices, uint32_t vertex_count);
CT_API void     ct_render_target_end(CtRenderTarget target);
CT_API CtResult ct_end_post_process(CtSwapchain swapchain);

/* ---- frame ---- */
CT_API CtResult ct_begin_frame(CtSwapchain swapchain);
CT_API CtResult ct_begin_render_pass(CtSwapchain swapchain, float r, float g, float b, float a);
CT_API void     ct_bind_pipeline(CtSwapchain swapchain, CtPipeline pipeline);
CT_API void     ct_set_scissor(CtSwapchain swapchain, float x, float y, float width, float height);
CT_API void     ct_clear_scissor(CtSwapchain swapchain);
CT_API void     ct_draw(CtSwapchain swapchain, uint32_t vertex_count, uint32_t instance_count);
CT_API CtResult ct_draw_vertices(CtSwapchain swapchain, CtPipeline pipeline,
                                 const CtVertex* vertices, uint32_t vertex_count);
CT_API CtResult ct_post_process(CtSwapchain swapchain, CtPipeline pipeline, CtTexture source);
CT_API CtResult ct_post_process_builtin(CtDevice device, CtSwapchain swapchain,
                                        CtRenderTarget source, CtPostProcessEffect effect);
CT_API void     ct_end_render_pass(CtSwapchain swapchain);
CT_API CtResult ct_end_frame(CtSwapchain swapchain, int vsync);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_H_INCLUDED */
