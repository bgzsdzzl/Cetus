// External consumer: uses only the installed package (headers + imported target).
#include <cetus/cetus.h>
#include <cetus/shader_paths.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

static std::vector<char> readFile(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { std::printf("missing shader: %s\n", path); return {}; }
    return std::vector<char>(std::istreambuf_iterator<char>(file),
                             std::istreambuf_iterator<char>());
}

int main() {
    if (ct_initialize() != CT_OK) { std::printf("init failed: %s\n", ct_last_error()); return 1; }

    CtWindowDesc desc{ 640, 480, "Cetus external consumer" };
    CtWindow window = nullptr;
    CtInstance instance = nullptr;
    CtDevice device = nullptr;
    CtSwapchain swapchain = nullptr;
    CtShader shader = nullptr;
    CtPipeline pipeline = nullptr;
    int result = 1;

    if (ct_window_create(&desc, &window) != CT_OK ||
        ct_instance_create(CT_BACKEND_AUTO, &instance) != CT_OK ||
        ct_device_create(instance, &device) != CT_OK ||
        ct_swapchain_create(device, window, &swapchain) != CT_OK) {
        std::printf("setup failed: %s\n", ct_last_error());
        goto cleanup;
    }

    {
        const bool dxil = ct_instance_backend(instance) == CT_BACKEND_D3D12;
        const auto vs = readFile(dxil ? CETUS_TRIANGLE_VS_DXIL_A : CETUS_TRIANGLE_VS_SPV_A);
        const auto fs = readFile(dxil ? CETUS_TRIANGLE_FS_DXIL_A : CETUS_TRIANGLE_FS_SPV_A);
        if (vs.empty() || fs.empty()) goto cleanup;
        const CtShaderFormat format = dxil ? CT_SHADER_DXIL : CT_SHADER_SPV;
        if (ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), format, &shader) != CT_OK ||
            ct_pipeline_create(device, swapchain, shader, &pipeline) != CT_OK) {
            std::printf("shader/pipeline failed: %s\n", ct_last_error());
            goto cleanup;
        }
    }

    {
        const CtVertex triangle[3] = {
            {  0.0f, -0.55f, 1.0f, 0.25f, 0.20f, 1.0f, 0.0f, 0.0f },
            {  0.55f,  0.45f, 0.20f, 1.0f, 0.35f, 1.0f, 0.0f, 0.0f },
            { -0.55f,  0.45f, 0.20f, 0.45f, 1.0f, 1.0f, 0.0f, 0.0f },
        };
        for (int frame = 0; frame < 3; ++frame) {
            ct_window_poll_events(window);
            if (ct_begin_frame(swapchain) != CT_OK) break;
            ct_begin_render_pass(swapchain, 0.04f, 0.06f, 0.10f, 1.0f);
            ct_bind_pipeline(swapchain, pipeline);
            if (ct_draw_vertices(swapchain, pipeline, triangle, 3) != CT_OK) break;
            ct_end_render_pass(swapchain);
            ct_end_frame(swapchain, 1);
        }
    }

    std::printf("external consumer OK: backend=%s\n", ct_instance_backend_name(instance));
    result = 0;

cleanup:
    ct_pipeline_destroy(pipeline);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();
    return result;
}
