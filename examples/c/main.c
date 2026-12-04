#include <cetus/cetus.h>
#include <cetus/shader_paths.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char* read_file(const char* path, size_t* out_size) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char* data = (unsigned char*)malloc((size_t)size ? (size_t)size : 1);
    if (data && size > 0) fread(data, 1, (size_t)size, f);
    fclose(f);
    *out_size = (size_t)size;
    return data;
}

#define CT_CHECK(expr) do { CtResult r_ = (expr); if (r_ != CT_OK) { \
    fprintf(stderr, "Cetus error: %s\n", ct_last_error() ? ct_last_error() : "unknown"); goto cleanup; } } while (0)

int main(int argc, char** argv) {
    CtBackend backend = CT_BACKEND_AUTO;
    if (argc > 1) {
        if (strcmp(argv[1], "vulkan") == 0) backend = CT_BACKEND_VULKAN;
        else if (strcmp(argv[1], "d3d12") == 0) backend = CT_BACKEND_D3D12;
        else if (strcmp(argv[1], "metal") == 0) backend = CT_BACKEND_METAL;
    }
    CtInstance instance = NULL;
    CtWindow window = NULL;
    CtDevice device = NULL;
    CtSwapchain swapchain = NULL;
    CtShader shader = NULL;
    CtPipeline pipeline = NULL;
    unsigned char* vs = NULL;
    unsigned char* fs = NULL;
    size_t vsSize = 0, fsSize = 0;
    int exitCode = 1;

    CT_CHECK(ct_initialize());

    CtWindowDesc desc = { 1280, 720, "Cetus - C API Triangle" };
    CT_CHECK(ct_window_create(&desc, &window));
    CT_CHECK(ct_instance_create(backend, &instance));
    printf("Cetus backend: %s\n", ct_instance_backend_name(instance));

    CtShaderFormat format = CT_SHADER_SPV;
    const char *vsPath = CETUS_TRIANGLE_VS_SPV_A, *fsPath = CETUS_TRIANGLE_FS_SPV_A;
    char metalPath[1024];
    if (ct_instance_backend(instance) == CT_BACKEND_D3D12) {
        format = CT_SHADER_DXIL;
        vsPath = CETUS_TRIANGLE_VS_DXIL_A;
        fsPath = CETUS_TRIANGLE_FS_DXIL_A;
    } else if (ct_instance_backend(instance) == CT_BACKEND_METAL) {
        snprintf(metalPath, sizeof(metalPath), "%s/shaders/triangle.metal", CETUS_SOURCE_DIR_A);
        vsPath = metalPath;
        fsPath = metalPath;
    }
    vs = read_file(vsPath, &vsSize);
    fs = read_file(fsPath, &fsSize);
    if (!vs || !fs) { fprintf(stderr, "failed to load shaders\n"); goto cleanup; }

    CT_CHECK(ct_device_create(instance, &device));
    CT_CHECK(ct_shader_create(device, vs, vsSize, fs, fsSize, format, &shader));
    CT_CHECK(ct_swapchain_create(device, window, &swapchain));
    CT_CHECK(ct_pipeline_create(device, swapchain, shader, &pipeline));

    const CtVertex triangle[3] = {
        {  0.00f, -0.55f, 1.00f, 0.25f, 0.20f, 1.0f, 0.0f, 0.0f },
        {  0.55f,  0.45f, 0.20f, 1.00f, 0.35f, 1.0f, 0.0f, 0.0f },
        { -0.55f,  0.45f, 0.20f, 0.45f, 1.00f, 1.0f, 0.0f, 0.0f }
    };
    while (!ct_window_should_close(window)) {
        ct_window_poll_events(window);
        CT_CHECK(ct_begin_frame(swapchain));
        CT_CHECK(ct_begin_render_pass(swapchain, 0.04f, 0.06f, 0.10f, 1.0f));
        ct_bind_pipeline(swapchain, pipeline);
        CT_CHECK(ct_draw_vertices(swapchain, pipeline, triangle, 3));
        ct_end_render_pass(swapchain);
        CT_CHECK(ct_end_frame(swapchain, 1));
    }
    exitCode = 0;

cleanup:
    ct_pipeline_destroy(pipeline);
    ct_swapchain_destroy(swapchain);
    ct_shader_destroy(shader);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    free(vs);
    free(fs);
    ct_shutdown();
    return exitCode;
}
