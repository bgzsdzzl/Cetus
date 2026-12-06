// Cetus-powered offscreen renderer — a real app built on the Cetus C++/C ABI.
// Animates a triangle's color with CtAnimation, renders N frames into a
// CtRenderTarget, reads pixels back, writes a PPM screenshot, self-checks.
//
// C++20 (no scripting). Build target: cetus_example_animation.
#include <cetus/cetus.h>
#include <cetus/animation.h>
#include <cetus/shader_paths.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

std::vector<char> readFile(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}

void writePPM(const char* path, const std::vector<unsigned char>& rgba, uint32_t w, uint32_t h) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << w << ' ' << h << "\n255\n";
    for (uint32_t i = 0; i < w * h; ++i) {
        const unsigned char rgb[3] = { rgba[i * 4 + 0], rgba[i * 4 + 1], rgba[i * 4 + 2] };
        out.write(reinterpret_cast<const char*>(rgb), 3);
    }
}

// count pixels that differ from the clear color (black)
size_t nonBackground(const std::vector<unsigned char>& rgba, uint32_t w, uint32_t h) {
    size_t n = 0;
    for (uint32_t i = 0; i < w * h; ++i) {
        if (rgba[i * 4 + 0] > 8 || rgba[i * 4 + 1] > 8 || rgba[i * 4 + 2] > 8) ++n;
    }
    return n;
}

} // namespace

int main() {
    constexpr uint32_t kSize = 256;
    constexpr int kFrames = 90;
    const char* outPath = "animation_demo.ppm";

    if (ct_initialize() != CT_OK) { std::fprintf(stderr, "ct_initialize failed\n"); return 1; }

    CtWindow window = nullptr;
    CtWindowDesc wd{ kSize, kSize, "Cetus animation demo (offscreen)" };
    if (ct_window_create(&wd, &window) != CT_OK) { std::fprintf(stderr, "window unavailable\n"); ct_shutdown(); return 0; }

    CtInstance instance = nullptr;
    CtDevice device = nullptr;
    CtSwapchain swapchain = nullptr;
    if (ct_instance_create(CT_BACKEND_AUTO, &instance) != CT_OK) { std::fprintf(stderr, "instance failed\n"); return 1; }
    if (ct_device_create(instance, &device) != CT_OK) { std::fprintf(stderr, "device failed\n"); return 1; }
    if (ct_swapchain_create(device, window, &swapchain) != CT_OK) { std::fprintf(stderr, "swapchain failed\n"); return 1; }

    const bool dxil = ct_instance_backend(instance) == CT_BACKEND_D3D12;
    const char* vsPath = dxil ? CETUS_TRIANGLE_VS_DXIL_A : CETUS_TRIANGLE_VS_SPV_A;
    const char* fsPath = dxil ? CETUS_TRIANGLE_FS_DXIL_A : CETUS_TRIANGLE_FS_SPV_A;
    auto vs = readFile(vsPath), fs = readFile(fsPath);
    if (vs.empty() || fs.empty()) { std::fprintf(stderr, "shader load failed\n"); return 1; }
    const CtShaderFormat fmt = dxil ? CT_SHADER_DXIL : CT_SHADER_SPV;

    CtShader shader = nullptr;
    CtPipeline pipeline = nullptr;
    if (ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), fmt, &shader) != CT_OK) return 1;

    CtRenderTarget target = nullptr;
    // pipeline created against the render target (not swapchain) for offscreen rendering
    if (ct_render_target_create(device, swapchain, kSize, kSize, &target) != CT_OK) { std::fprintf(stderr, "render target failed\n"); return 1; }
    if (ct_pipeline_create_for_target(device, target, shader, /*use3D=*/0, /*depth_test=*/0, &pipeline) != CT_OK) {
        // fall back to swapchain pipeline
        if (ct_pipeline_create(device, swapchain, shader, &pipeline) != CT_OK) return 1;
    }

    // ---- CtAnimation drives the triangle color over time (our new feature, dogfooded) ----
    CtAnimation pulse = ct_animation_create(0.15f, 1.0f, /*durationMs=*/800, CT_EASING_EASE_IN_OUT_SINE, nullptr, nullptr);
    ct_animation_set_loop(pulse, 1);
    ct_animation_set_pingpong(pulse, 1);
    ct_animation_start(pulse);

    std::vector<unsigned char> pixels(static_cast<size_t>(kSize) * kSize * 4, 0);
    size_t lastLit = 0;
    float firstValue = -1.f, lastValue = -1.f;
    constexpr uint32_t kDtMs = 1000u / 60u;

    for (int frame = 0; frame < kFrames; ++frame) {
        ct_animation_tick(pulse, kDtMs);
        const float v = ct_animation_value(pulse);
        if (frame == 0) firstValue = v;
        lastValue = v;

        const CtVertex tri[3] = {
            { 0.f, -0.8f, v, 0.4f, 1.0f, 1.0f, 0.f, 0.f },
            { 0.8f, 0.8f, v, 0.4f, 1.0f, 1.0f, 0.f, 0.f },
            { -0.8f, 0.8f, v, 0.4f, 1.0f, 1.0f, 0.f, 0.f },
        };

        if (ct_begin_frame(swapchain) != CT_OK) return 1;
        if (ct_render_target_begin(target, 0.f, 0.f, 0.f, 1.f) != CT_OK) return 1;
        if (ct_render_target_draw_vertices(target, pipeline, tri, 3) != CT_OK) return 1;
        ct_render_target_end(target);
        // simple present pass (not strictly needed for offscreen readback)
        if (ct_begin_render_pass(swapchain, 0.f, 0.f, 0.f, 1.f) != CT_OK) return 1;
        ct_end_render_pass(swapchain);
        if (ct_end_frame(swapchain, /*vsync=*/1) != CT_OK) return 1;
    }

    // read back last frame
    if (ct_render_target_read_pixels(target, pixels.data()) == CT_OK) {
        lastLit = nonBackground(pixels, kSize, kSize);
        writePPM(outPath, pixels, kSize, kSize);
    }

    ct_device_wait_idle(device);

    std::printf("backend=%s size=%ux%u frames=%d\n", ct_instance_backend_name(instance), kSize, kSize, kFrames);
    std::printf("animation first=%.3f last=%.3f running=%d\n", firstValue, lastValue, ct_animation_is_running(pulse));
    std::printf("litPixels=%zu / %u screenshot=%s\n", lastLit, kSize * kSize, outPath);

    // ---- self-check ----
    const bool ok = lastLit > 0 && lastLit < static_cast<size_t>(kSize) * kSize && firstValue != lastValue;
    std::printf("self-check %s\n", ok ? "PASS" : "FAIL");

    ct_animation_destroy(pulse);
    ct_render_target_destroy(target);
    ct_pipeline_destroy(pipeline);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();
    return ok ? 0 : 2;
}
