#include <cetus/cetus.h>
#include <cetus/render3d.h>
#include <cetus/shader_paths.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

static std::vector<char> readFile(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}

int main() {
    if (ct_initialize() != CT_OK) return 0;
    CtWindowDesc wd{ 64, 64, "render3d test" };
    CtWindow window = nullptr;
    if (ct_window_create(&wd, &window) != CT_OK) { ct_shutdown(); return 0; }
    CtInstance instance = nullptr;
    if (ct_instance_create(CT_BACKEND_AUTO, &instance) != CT_OK) {
        ct_window_destroy(window); ct_shutdown(); return 0;
    }
    CtDevice device = nullptr;
    if (ct_device_create(instance, &device) != CT_OK) {
        ct_instance_destroy(instance); ct_window_destroy(window); ct_shutdown(); return 0;
    }
    CtSwapchain swapchain = nullptr;
    if (ct_swapchain_create(device, window, &swapchain) != CT_OK) {
        ct_device_destroy(device); ct_instance_destroy(instance); ct_window_destroy(window); ct_shutdown(); return 0;
    }

    const bool dxil = ct_instance_backend(instance) == CT_BACKEND_D3D12;
    const char* vsPath = dxil ? CETUS_MESH3D_VS_DXIL_A : CETUS_MESH3D_VS_SPV_A;
    const char* fsPath = dxil ? CETUS_MESH3D_FS_DXIL_A : CETUS_MESH3D_FS_SPV_A;
    auto vs = readFile(vsPath), fs = readFile(fsPath);
    if (vs.empty() || fs.empty()) return 1;
    CtShader shader = nullptr;
    if (ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(),
                         dxil ? CT_SHADER_DXIL : CT_SHADER_SPV, &shader) != CT_OK) return 1;

    CtRenderTarget target = nullptr;
    if (ct_render_target_create_with_depth(device, swapchain, 32, 32, 1, &target) != CT_OK) return 1;
    CtPipeline pipeline = nullptr;
    if (ct_pipeline_create_for_target(device, target, shader, 1, 1, &pipeline) != CT_OK) return 1;

    const unsigned char white[4] = { 255, 255, 255, 255 };
    CtTexture texture = nullptr;
    if (ct_texture_create(device, 1, 1, white, &texture) != CT_OK) return 1;

    CtCamera camera = ct_camera_create();
    ct_camera_set_perspective(camera, 1.0472f, 1.0f, 0.1f, 100.0f);
    ct_camera_look_at(camera, 0.f, 0.f, 3.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f);

    const CtVertex3D vertices[8] = {
        { -0.8f, -0.8f, -1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
        {  0.8f, -0.8f, -1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
        {  0.8f,  0.8f, -1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
        { -0.8f,  0.8f, -1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
        { -0.3f, -0.3f,  0.8f, 0.f, 1.f, 0.f, 1.f, 0.f, 0.f },
        {  0.3f, -0.3f,  0.8f, 0.f, 1.f, 0.f, 1.f, 0.f, 0.f },
        {  0.3f,  0.3f,  0.8f, 0.f, 1.f, 0.f, 1.f, 0.f, 0.f },
        { -0.3f,  0.3f,  0.8f, 0.f, 1.f, 0.f, 1.f, 0.f, 0.f },
    };
    const uint32_t indices[12] = {
        0, 1, 2, 0, 2, 3,
        4, 5, 6, 4, 6, 7,
    };
    CtMesh mesh = ct_mesh_create();
    ct_mesh_set_vertices(mesh, vertices, 8);
    ct_mesh_set_indices(mesh, indices, 12);

    if (ct_begin_frame(swapchain) != CT_OK) return 1;
    if (ct_render_target_begin(target, 0.f, 0.f, 0.f, 1.f) != CT_OK) return 1;
    ct_render_target_bind_pipeline(target, pipeline);
    ct_render_target_bind_texture(target, texture);
    if (ct_mesh_draw_indexed(mesh, target, pipeline, camera) != CT_OK) return 1;
    ct_render_target_end(target);

    unsigned char pixels[32 * 32 * 4] = {};
    if (ct_render_target_read_pixels(target, pixels) != CT_OK) return 1;
    const size_t center = (16 * 32 + 16) * 4;
    const bool greenVisible = pixels[center + 1] > 128 &&
                              pixels[center + 0] < 100 && pixels[center + 2] < 100;

    if (ct_begin_render_pass(swapchain, 0.f, 0.f, 0.f, 1.f) != CT_OK) return 1;
    if (ct_post_process_builtin(device, swapchain, target, CT_POST_PROCESS_GRAYSCALE) != CT_OK) return 1;
    ct_end_render_pass(swapchain);
    ct_end_frame(swapchain, 1);
    ct_end_post_process(swapchain);
    ct_device_wait_idle(device);

    ct_mesh_destroy(mesh);
    ct_camera_destroy(camera);
    ct_texture_destroy(texture);
    ct_pipeline_destroy(pipeline);
    ct_render_target_destroy(target);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();

    if (!greenVisible) {
        std::fprintf(stderr, "depth test failed: center RGBA=%u,%u,%u,%u\n",
                     pixels[center], pixels[center + 1], pixels[center + 2], pixels[center + 3]);
        return 1;
    }
    std::printf("indexed 3D mesh with depth and post-process passed\n");
    return 0;
}
