#include <cetus/cetus.h>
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
    CtWindowDesc wd{ 64, 64, "render target test" };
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
    const char* vsPath = dxil ? CETUS_TRIANGLE_VS_DXIL_A : CETUS_TRIANGLE_VS_SPV_A;
    const char* fsPath = dxil ? CETUS_TRIANGLE_FS_DXIL_A : CETUS_TRIANGLE_FS_SPV_A;
    const char* pfsPath = dxil ? CETUS_TEXTURED_FS_DXIL_A : CETUS_TEXTURED_FS_SPV_A;
    const char* pvsPath = dxil ? CETUS_TEXTURED_VS_DXIL_A : CETUS_TEXTURED_VS_SPV_A;
    auto vs = readFile(vsPath), fs = readFile(fsPath), pvs = readFile(pvsPath), pfs = readFile(pfsPath);
    assert(!vs.empty() && !fs.empty() && !pvs.empty() && !pfs.empty());
    const CtShaderFormat fmt = dxil ? CT_SHADER_DXIL : CT_SHADER_SPV;
    CtShader sceneShader = nullptr, postShader = nullptr;
    CtPipeline scenePipeline = nullptr, postPipeline = nullptr;
    if (ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), fmt, &sceneShader) != CT_OK) return 1;
    if (ct_shader_create(device, pvs.data(), pvs.size(), pfs.data(), pfs.size(), fmt, &postShader) != CT_OK) return 1;
    if (ct_pipeline_create(device, swapchain, sceneShader, &scenePipeline) != CT_OK) return 1;
    if (ct_pipeline_create(device, swapchain, postShader, &postPipeline) != CT_OK) return 1;

    if (ct_begin_frame(swapchain) != CT_OK) return 1;
    CtRenderTarget target = nullptr;
    const CtResult targetCreated = ct_render_target_create(device, swapchain, 32, 32, &target);
    assert(targetCreated == CT_OK);
    if (targetCreated != CT_OK) return 1;
    uint32_t w = 0, h = 0;
    ct_render_target_get_size(target, &w, &h);
    assert(w == 32 && h == 32);
    assert(ct_render_target_texture(target) != nullptr);
    const CtResult targetBegun = ct_render_target_begin(target, 0.f, 0.f, 0.f, 1.f);
    assert(targetBegun == CT_OK);
    if (targetBegun != CT_OK) return 1;
    const CtVertex tri[3] = {
        { 0.f, -1.f, 1.f, 1.f, 1.f, 1.f, 0.f, 0.f },
        { 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.f, 0.f },
        { -1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.f, 0.f },
    };
    const CtResult drawn = ct_render_target_draw_vertices(target, scenePipeline, tri, 3);
    assert(drawn == CT_OK);
    if (drawn != CT_OK) return 1;
    ct_render_target_end(target);
    unsigned char pixels[32 * 32 * 4] = {};
    const CtResult read = ct_render_target_read_pixels(target, pixels);
    assert(read == CT_OK);
    if (read != CT_OK) return 1;

    if (ct_begin_render_pass(swapchain, 0.f, 0.f, 0.f, 1.f) != CT_OK) return 1;
    const CtResult posted = ct_post_process(swapchain, postPipeline, ct_render_target_texture(target));
    assert(posted == CT_OK);
    if (posted != CT_OK) return 1;
    ct_end_render_pass(swapchain);
    const CtResult frameEnded = ct_end_frame(swapchain, 1);
    assert(frameEnded == CT_OK);
    if (frameEnded != CT_OK) return 1;
    if (ct_end_post_process(swapchain) != CT_OK) return 1;
    ct_device_wait_idle(device);

    ct_render_target_destroy(target);
    ct_pipeline_destroy(postPipeline); ct_pipeline_destroy(scenePipeline);
    ct_shader_destroy(postShader); ct_shader_destroy(sceneShader);
    ct_swapchain_destroy(swapchain); ct_device_destroy(device); ct_instance_destroy(instance); ct_window_destroy(window); ct_shutdown();
    std::printf("render target + fullscreen post-process test passed\n");
    return 0;
}
