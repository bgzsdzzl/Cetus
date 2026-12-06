#undef NDEBUG
#include <cetus/cetus.h>
#include <cetus/ui.h>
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

// ---- custom render ----
static int g_custom_called = 0;
static int g_sink_added = 0;
static CtWidgetRenderInfo g_lastInfo{};
static CtWidgetType g_lastType = CT_WIDGET_PANEL;

static int customRender(CtWidget, const CtWidgetRenderInfo* info, CtVertexSink* sink, void*) {
    ++g_custom_called;
    g_lastInfo = *info;
    g_lastType = info->type;
    if (sink) {
        CtVertex v{ 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f };
        ct_vertex_sink_add(sink, v);
        ++g_sink_added;
    }
    return 1; // fully handled -> suppress default
}

static bool near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

int main() {
    // ================= hot zones (headless) =================
    CtUiContext ctx = ct_ui_create(nullptr, nullptr);
    assert(ctx != nullptr);
    CtWidget root = ct_ui_root(ctx);
    CtWidget btn = ct_widget_create(ctx, "btn");
    ct_widget_set_parent(btn, root);
    ct_widget_set_type(btn, CT_WIDGET_PUSH_BUTTON);
    ct_widget_set_bounds(btn, 100.f, 100.f, 50.f, 20.f); // visual rect

    // default hit area == bounds
    float hx, hy, hw, hh;
    ct_widget_hit_area(btn, &hx, &hy, &hw, &hh);
    assert(near(hx,0.f) && near(hy,0.f) && near(hw,50.f) && near(hh,20.f));
    assert(ct_widget_contains(btn, 110.f, 105.f) == 1);   // inside visual
    assert(ct_widget_contains(btn, 160.f, 105.f) == 0);   // outside
    assert(ct_widget_hit_test(root, 110.f, 105.f) == btn);
    assert(ct_widget_hit_test(root, 500.f, 500.f) != btn);

    // hot zone decoupled from visual bounds: move + resize hit area
    ct_widget_set_hit_area(btn, -10.f, -10.f, 100.f, 60.f); // relative, bigger
    ct_widget_hit_area(btn, &hx, &hy, &hw, &hh);
    assert(near(hx,-10.f) && near(hy,-10.f) && near(hw,100.f) && near(hh,60.f));
    // visual bounds unchanged
    float bx, by, bw, bh; ct_widget_get_bounds(btn, &bx, &by, &bw, &bh);
    assert(near(bx,100.f) && near(bw,50.f));
    // now a point OUTSIDE visual rect is inside the hot zone
    assert(ct_widget_contains(btn, 155.f, 115.f) == 1);   // inside hit area, outside visual
    assert(ct_widget_hit_test(root, 155.f, 115.f) == btn);
    // point inside visual but outside hit area?
    assert(ct_widget_contains(btn, 105.f, 95.f) == 1);    // (95>=90 hitY=90) inside
    // a custom small hit zone inside visual
    ct_widget_set_hit_area(btn, 10.f, 5.f, 10.f, 10.f);
    assert(ct_widget_contains(btn, 105.f, 105.f) == 0);   // visual but not in tiny hot zone
    assert(ct_widget_contains(btn, 115.f, 108.f) == 1);   // inside tiny hot zone
    assert(ct_widget_hit_test(root, 105.f, 105.f) != btn);

    // inflate
    ct_widget_clear_hit_area(btn);
    ct_widget_set_hit_area_inflate(btn, 10.f);
    ct_widget_hit_area(btn, &hx, &hy, &hw, &hh);
    assert(near(hx,-10.f) && near(hy,-10.f) && near(hw,70.f) && near(hh,40.f));
    assert(ct_widget_contains(btn, 95.f, 95.f) == 1);     // inflated outside visual
    ct_widget_set_hit_area_inflate(btn, 0.f);
    ct_widget_clear_hit_area(btn);
    assert(ct_widget_contains(btn, 95.f, 95.f) == 0);

    // null safety
    ct_widget_set_hit_area(nullptr, 0,0,0,0);
    ct_widget_set_hit_area_inflate(nullptr, 5.f);
    ct_widget_clear_hit_area(nullptr);
    assert(ct_widget_contains(nullptr, 0,0) == 0);
    assert(ct_widget_hit_test(nullptr, 0,0) == nullptr);
    ct_widget_set_render(nullptr, customRender, nullptr);

    // ================= custom rendering =================
    if (ct_initialize() != CT_OK) { std::printf("no render backend; hot-zones verified\n"); return 0; }
    CtWindowDesc wd{ 128, 128, "ui features test" };
    CtWindow window = nullptr;
    if (ct_window_create(&wd, &window) != CT_OK) { ct_shutdown(); return 0; }
    CtInstance instance = nullptr; CtDevice device = nullptr; CtSwapchain swapchain = nullptr;
    if (ct_instance_create(CT_BACKEND_AUTO, &instance) != CT_OK) return 0;
    if (ct_device_create(instance, &device) != CT_OK) return 0;
    if (ct_swapchain_create(device, window, &swapchain) != CT_OK) return 0;

    const bool dxil = ct_instance_backend(instance) == CT_BACKEND_D3D12;
    const char* vsPath = dxil ? CETUS_TEXTURED_VS_DXIL_A : CETUS_TEXTURED_VS_SPV_A;
    const char* fsPath = dxil ? CETUS_TEXTURED_FS_DXIL_A : CETUS_TEXTURED_FS_SPV_A;
    auto vs = readFile(vsPath), fs = readFile(fsPath);
    CtShader shader = nullptr;
    assert(ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), dxil ? CT_SHADER_DXIL : CT_SHADER_SPV, &shader) == CT_OK);
    CtPipeline pipeline = nullptr;
    assert(ct_pipeline_create(device, swapchain, shader, &pipeline) == CT_OK);

    // put our button under this render-capable UI context
    ct_widget_set_parent(btn, nullptr); // detach from headless root
    CtUiContext ui = ct_ui_create(window, device);
    assert(ui != nullptr);
    CtWidget rbtn = ct_widget_create(ui, "rbtn");
    ct_widget_set_parent(rbtn, ct_ui_root(ui));
    ct_widget_set_type(rbtn, CT_WIDGET_PUSH_BUTTON);
    ct_widget_set_bounds(rbtn, 10.f, 10.f, 100.f, 40.f);
    ct_widget_set_color(rbtn, 0.2f, 0.4f, 0.8f, 1.f);
    ct_widget_set_text(rbtn, "Custom", 1,1,1,1);
    ct_widget_set_render(rbtn, customRender, nullptr);

    assert(ct_begin_frame(swapchain) == CT_OK);
    if (ct_begin_render_pass(swapchain, 0,0,0,1) == CT_OK) {
        // render; our callback should fire for rbtn (and others)
        ct_ui_layout(ui);
        CtResult rr = ct_ui_render(ui, swapchain, pipeline);
        (void)rr;
        ct_end_render_pass(swapchain);
    }
    ct_end_frame(swapchain, 1);
    ct_device_wait_idle(device);

    assert(g_custom_called > 0);          // custom render callback invoked
    assert(g_sink_added > 0);             // we added geometry via sink
    assert(near(g_lastInfo.w, 100.f));    // info has bounds
    assert(g_lastType == CT_WIDGET_PUSH_BUTTON);

    // hot zone on render-capable widget still works
    ct_widget_set_hit_area(rbtn, 0.f, 0.f, 200.f, 200.f);
    assert(ct_widget_contains(rbtn, 150.f, 150.f) == 1);

    ct_ui_destroy(ui);
    ct_widget_destroy(btn);
    ct_ui_destroy(ctx);
    ct_pipeline_destroy(pipeline);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();

    std::printf("test_ui_features OK (custom_called=%d sink_added=%d)\n", g_custom_called, g_sink_added);
    return 0;
}
