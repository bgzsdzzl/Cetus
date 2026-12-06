/* Cetus easy — high-level C++ app layer ON TOP of Cetus.
 *
 * RHI (window/device/swapchain/shader/pipeline/rendering) is a base layer, not
 * the primary thing you touch. `cetus::easy::run` hides it: create a window,
 * pick a backend, load shaders, build the textured pipeline, set up the
 * retained UI + SDF font, and drive the event loop + animation clock. You write
 * a UI + per-frame callback. Core Cetus C ABI + `ct::` RAII remain available.
 */
#ifndef CETUS_EASY_HPP_INCLUDED
#define CETUS_EASY_HPP_INCLUDED

#include "cetus/cetus.h"
#include "cetus/ui.h"
#include "cetus/animation.h"
#include "cetus/shader_paths.h"

#include <cstdint>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace cetus::easy {

// Non-owning view over a running app. Raw Cetus handles stay reachable (RHI is underneath).
struct App {
    CtWindow window = nullptr;
    CtInstance instance = nullptr;
    CtDevice device = nullptr;
    CtSwapchain swapchain = nullptr;
    CtShader shader = nullptr;
    CtPipeline pipeline = nullptr;
    CtUiContext ui = nullptr;
    CtWidget root = nullptr;
    CtFont font = nullptr;
    std::string backend;

    CtWidget add(CtWidget parent, const std::string& name, CtWidgetType type = CT_WIDGET_PANEL) {
        CtWidget w = ct_widget_create(ui, name.c_str());
        ct_widget_set_parent(w, parent ? parent : root);
        ct_widget_set_type(w, type);
        return w;
    }
    void text(CtWidget w, const std::string& s, float r = 1, float g = 1, float b = 1, float a = 1) {
        ct_widget_set_text(w, s.c_str(), r, g, b, a);
    }
};

inline std::vector<char> readFile(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}

// High-level app runner. `onReady(app)` builds your UI; `onFrame(app, dtSeconds)` runs each frame.
inline int run(const std::string& title, uint32_t width, uint32_t height,
               const std::function<void(App&)>& onReady,
               const std::function<void(App&, float)>& onFrame = {},
               CtBackend backend = CT_BACKEND_AUTO) {
    if (ct_initialize() != CT_OK) throw std::runtime_error(ct_last_error());

    CtWindowDesc wd{ width, height, title.c_str() };
    CtWindow window = nullptr;
    if (ct_window_create(&wd, &window) != CT_OK) throw std::runtime_error("cetus::easy: window failed");
    CtInstance instance = nullptr;
    if (ct_instance_create(backend, &instance) != CT_OK) throw std::runtime_error("cetus::easy: instance failed");
    CtDevice device = nullptr;
    if (ct_device_create(instance, &device) != CT_OK) throw std::runtime_error("cetus::easy: device failed");
    CtSwapchain swapchain = nullptr;
    if (ct_swapchain_create(device, window, &swapchain) != CT_OK) throw std::runtime_error("cetus::easy: swapchain failed");

    const bool dxil = ct_instance_backend(instance) == CT_BACKEND_D3D12;
    const char* vsPath = dxil ? CETUS_TEXTURED_VS_DXIL_A : CETUS_TEXTURED_VS_SPV_A;
    const char* fsPath = dxil ? CETUS_TEXTURED_FS_DXIL_A : CETUS_TEXTURED_FS_SPV_A;
    auto vs = readFile(vsPath), fs = readFile(fsPath);
    if (vs.empty() || fs.empty()) throw std::runtime_error("cetus::easy: shader not found");
    CtShader shader = nullptr;
    if (ct_shader_create(device, vs.data(), vs.size(), fs.data(), fs.size(), dxil ? CT_SHADER_DXIL : CT_SHADER_SPV, &shader) != CT_OK)
        throw std::runtime_error("cetus::easy: shader failed");
    CtPipeline pipeline = nullptr;
    if (ct_pipeline_create(device, swapchain, shader, &pipeline) != CT_OK) throw std::runtime_error("cetus::easy: pipeline failed");

    CtUiContext ui = ct_ui_create(window, device);
    if (!ui) throw std::runtime_error("cetus::easy: ct_ui_create failed");
    CtWidget root = ct_ui_root(ui);
    const char* fonts[] = { "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf",
                            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf" };
    CtFont font = nullptr;
    for (const char* c : fonts) { font = ct_font_create(device, c, 22.0f); if (font) break; }
    if (font) ct_ui_set_font(ui, font);

    App app;
    app.window = window; app.instance = instance; app.device = device; app.swapchain = swapchain;
    app.shader = shader; app.pipeline = pipeline; app.ui = ui; app.root = root; app.font = font;
    const char* bn = ct_instance_backend_name(instance);
    app.backend = bn ? bn : "";

    if (onReady) onReady(app);

    while (!ct_window_should_close(window)) {
        ct_window_poll_events(window);
        ct_ui_process_events(ui);
        ct_ui_layout(ui);
        ct_animation_update_all(16); // drive CtAnimation
        if (onFrame) onFrame(app, 1.0f / 60.0f);

        ct_begin_frame(swapchain);
        ct_begin_render_pass(swapchain, 0.03f, 0.04f, 0.07f, 1.0f);
        ct_bind_pipeline(swapchain, pipeline);
        ct_ui_render(ui, swapchain, pipeline);
        ct_end_render_pass(swapchain);
        ct_end_frame(swapchain, 1);
    }

    if (font) ct_font_destroy(font);
    ct_ui_destroy(ui);
    ct_pipeline_destroy(pipeline);
    ct_shader_destroy(shader);
    ct_swapchain_destroy(swapchain);
    ct_device_destroy(device);
    ct_instance_destroy(instance);
    ct_window_destroy(window);
    ct_shutdown();
    return 0;
}

} // namespace cetus::easy

#endif // CETUS_EASY_HPP_INCLUDED
