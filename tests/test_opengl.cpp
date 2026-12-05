#include <cetus/cetus.h>
#include <cetus/opengl_shader_paths.h>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

static std::vector<char> readFile(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}

#define CHECK(expr) do { \
    const CtResult rr_ = (expr); \
    if (rr_ != CT_OK) { \
        std::fprintf(stderr, "%s failed: %s\n", #expr, ct_last_error()); \
        return 1; \
    } \
} while (0)

int main() {
    if (ct_initialize() != CT_OK) return 0;
    CtWindowDesc desc{ 32, 32, "OpenGL test" };
    CtWindow window = nullptr;
    CHECK(ct_window_create(&desc, &window));
    CtInstance instance = nullptr;
    if (ct_instance_create(CT_BACKEND_OPENGL, &instance) != CT_OK) {
        std::printf("OpenGL backend unavailable; skipped\n");
        ct_window_destroy(window);
        ct_shutdown();
        return 0;
    }
    CtDevice device = nullptr;
    CHECK(ct_device_create(instance, &device));
    CtSwapchain swapchain = nullptr;
    CHECK(ct_swapchain_create(device, window, &swapchain));

    auto vs = readFile(CETUS_OGL_TRIANGLE_VERT_A);
    auto fs = readFile(CETUS_OGL_TRIANGLE_FRAG_A);
    if (vs.empty() || fs.empty()) { std::fprintf(stderr, "GLSL files missing\n"); return 1; }
    CtShader shader = nullptr;
    CHECK(ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), CT_SHADER_SPV, &shader));
    CtRenderTarget target = nullptr;
    CHECK(ct_render_target_create(device, swapchain, 16, 16, &target));
    CtPipeline pipeline = nullptr;
    CHECK(ct_pipeline_create_for_target(device, target, shader, 0, 0, &pipeline));
    const unsigned char white[4] = { 255, 255, 255, 255 };
    CtTexture texture = nullptr;
    CHECK(ct_texture_create(device, 1, 1, white, &texture));
    const CtVertex tri[3] = {
        { 0.f, -0.8f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
        { 0.8f, 0.8f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
        { -0.8f, 0.8f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f },
    };
    CHECK(ct_render_target_begin(target, 0.f, 0.f, 0.f, 1.f));
    ct_render_target_bind_pipeline(target, pipeline);
    ct_render_target_bind_texture(target, texture);
    CHECK(ct_render_target_draw_vertices(target, pipeline, tri, 3));
    ct_render_target_end(target);
    unsigned char pixels[16 * 16 * 4] = {};
    CHECK(ct_render_target_read_pixels(target, pixels));
    const size_t center = (8 * 16 + 8) * 4;
    const bool redVisible = pixels[center] > 128 && pixels[center + 1] < 100;

    ct_texture_destroy(texture);
    ct_pipeline_destroy(pipeline);
    ct_render_target_destroy(target);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();
    if (!redVisible) {
        std::fprintf(stderr, "OpenGL test failed: center RGBA=%u,%u,%u,%u\n",
                     pixels[center], pixels[center + 1], pixels[center + 2], pixels[center + 3]);
        return 1;
    }
    std::printf("OpenGL supplementary backend passed\n");
    return 0;
}
