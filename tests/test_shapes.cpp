#undef NDEBUG // keep assertions active even in Release; assertions perform calls
#include <cetus/cetus.h>
#include <cetus/shapes.h>
#include <cetus/shader_paths.h>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

static std::vector<char> readFile(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}

static bool lit(const std::vector<unsigned char>& px, uint32_t w, uint32_t h, uint32_t x, uint32_t y) {
    const size_t i = (static_cast<size_t>(y) * w + x) * 4;
    return px[i + 0] > 32 || px[i + 1] > 32 || px[i + 2] > 32;
}

int main() {
    // ---- pure triangle-list builders ----
    assert(ct_shape_circle_vertex_count(32) == 30 * 3);
    assert(ct_shape_circle_vertex_count(3) == 3);
    assert(ct_shape_circle_vertex_count(0) == 3); // clamps to 3 segments
    assert(ct_shape_polygon_vertex_count(4) == 6);
    assert(ct_shape_polygon_vertex_count(3) == 3);
    assert(ct_shape_polygon_vertex_count(2) == 0);

    // capacity check: returns required count, writes nothing
    std::vector<CtVertex> tmp(3);
    uint32_t req = ct_shape_circle_vertices(0.f, 0.f, 1.f, 1.f, 1.f, 1.f, 1.f, 32, tmp.data(), (uint32_t)tmp.size());
    assert(req == 30 * 3);

    // circle builder produces NDC points on radius
    std::vector<CtVertex> cv(ct_shape_circle_vertex_count(32));
    uint32_t n = ct_shape_circle_vertices(0.f, 0.f, 0.5f, 1.f, 0.f, 0.f, 1.f, 32, cv.data(), (uint32_t)cv.size());
    assert(n == cv.size());
    for (const CtVertex& v : cv) {
        const float d = std::sqrt(v.x * v.x + v.y * v.y);
        assert(d <= 0.5001f); // all triangle verts inside/on radius
        assert(std::fabs(v.r - 1.f) < 1e-3f && v.g < 1e-3f);
    }

    // polygon (convex quad) -> 2 triangles
    CtShapePoint quad[4] = {{-0.5f,-0.5f},{0.5f,-0.5f},{0.5f,0.5f},{-0.5f,0.5f}};
    std::vector<CtVertex> pv(ct_shape_polygon_vertex_count(4));
    uint32_t pn = ct_shape_polygon_vertices(quad, 4, 1.f, 1.f, 1.f, 1.f, pv.data(), (uint32_t)pv.size());
    assert(pn == 6);

    // rounded rect produces more verts than plain quad and stays inside rect
    std::vector<CtVertex> rv(ct_shape_rounded_rect_vertex_count(4));
    uint32_t rn = ct_shape_rounded_rect_vertices(-0.5f,-0.5f,1.f,1.f,0.2f, 1.f,1.f,1.f,1.f, 4, rv.data(), (uint32_t)rv.size());
    assert(rn == rv.size());
    for (const CtVertex& v : rv) {
        assert(v.x >= -0.5001f && v.x <= 0.5001f && v.y >= -0.5001f && v.y <= 0.5001f);
    }

    // ---- render a real CIRCLE offscreen + read pixels back (not a rectangle!) ----
    if (ct_initialize() != CT_OK) return 0;
    CtWindowDesc wd{ 64, 64, "shapes test" };
    CtWindow window = nullptr;
    if (ct_window_create(&wd, &window) != CT_OK) { ct_shutdown(); return 0; }
    CtInstance instance = nullptr;
    CtDevice device = nullptr;
    CtSwapchain swapchain = nullptr;
    if (ct_instance_create(CT_BACKEND_AUTO, &instance) != CT_OK) return 0;
    if (ct_device_create(instance, &device) != CT_OK) return 0;
    if (ct_swapchain_create(device, window, &swapchain) != CT_OK) return 0;

    const bool dxil = ct_instance_backend(instance) == CT_BACKEND_D3D12;
    const char* vsPath = dxil ? CETUS_TRIANGLE_VS_DXIL_A : CETUS_TRIANGLE_VS_SPV_A;
    const char* fsPath = dxil ? CETUS_TRIANGLE_FS_DXIL_A : CETUS_TRIANGLE_FS_SPV_A;
    auto vs = readFile(vsPath), fs = readFile(fsPath);
    assert(!vs.empty() && !fs.empty());
    CtShader shader = nullptr;
    assert(ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), dxil ? CT_SHADER_DXIL : CT_SHADER_SPV, &shader) == CT_OK);

    CtRenderTarget target = nullptr;
    assert(ct_render_target_create(device, swapchain, 64, 64, &target) == CT_OK);
    CtPipeline pipeline = nullptr;
    assert(ct_pipeline_create(device, swapchain, shader, &pipeline) == CT_OK); // render-target pipeline on Vulkan

    assert(ct_begin_frame(swapchain) == CT_OK);
    assert(ct_render_target_begin(target, 0.f, 0.f, 0.f, 1.f) == CT_OK);
    // shaped: circle (not rectangle)
    assert(ct_render_target_draw_circle(target, pipeline, 0.f, 0.f, 0.7f, 1.f, 1.f, 1.f, 1.f, 48) == CT_OK);
    ct_render_target_end(target);
    if (ct_begin_render_pass(swapchain, 0.f,0.f,0.f,1.f) == CT_OK) ct_end_render_pass(swapchain);
    ct_end_frame(swapchain, 1);

    std::vector<unsigned char> px(64 * 64 * 4, 0);
    assert(ct_render_target_read_pixels(target, px.data()) == CT_OK);
    ct_device_wait_idle(device);

    const uint32_t W = 64, H = 64;
    // center lit
    assert(lit(px, W, H, W/2, H/2));
    // 4 image corners NOT lit -> it's a circle, not a full rectangle
    assert(!lit(px, W, H, 0, 0));
    assert(!lit(px, W, H, W-1, 0));
    assert(!lit(px, W, H, 0, H-1));
    assert(!lit(px, W, H, W-1, H-1));
    // left-middle edge of circle region lit-ish: pixel just inside radius on x-axis
    assert(lit(px, W, H, W/2 - 18, H/2));

    // count lit -> circle coverage ~ pi r^2/4 ~ 0.196, NOT ~1.0 rectangle
    size_t litCount = 0;
    for (uint32_t i = 0; i < W*H; ++i) if (px[i*4] > 32 || px[i*4+1] > 32 || px[i*4+2] > 32) ++litCount;
    const double frac = static_cast<double>(litCount) / (W * H);
    assert(frac > 0.10 && frac < 0.40); // circle, not full rectangle

    ct_device_wait_idle(device);
    ct_render_target_destroy(target);
    ct_pipeline_destroy(pipeline);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();

    std::printf("test_shapes OK (circle lit=%zu/%u frac=%.3f)\n", litCount, W*H, frac);
    return 0;
}
