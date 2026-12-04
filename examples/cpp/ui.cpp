#include <cetus/cetus.h>
#include <cetus/ui.h>
#include <cetus/cetus.hpp>
#include <cetus/shader_paths.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
std::vector<char> readFile(const char* path) {
    std::ifstream file(std::filesystem::path(path), std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("shader file not found");
    const auto size = file.tellg();
    file.seekg(0);
    std::vector<char> data(static_cast<size_t>(size));
    file.read(data.data(), size);
    return data;
}

void onButton(CtWidget widget, const CtEvent* event, void*) {
    if (event->type == CT_EVENT_MOUSE_UP) {
        std::cout << "clicked: " << ct_widget_name(widget) << "\n";
    }
}

void onSlider(CtWidget widget, const CtEvent* event, void*) {
    if (event->type == CT_EVENT_MOUSE_UP) {
        std::cout << "slider: " << ct_slider_value(widget) << "\n";
    }
}

void onSignal(CtObject sender, CtSignal signal, void*) {
    std::cout << "signal " << static_cast<int>(signal) << " from " << ct_object_name(sender) << "\n";
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (ct_initialize() != CT_OK) throw std::runtime_error(ct_last_error());

        CtBackend backend = CT_BACKEND_AUTO;
        if (argc > 1) {
            const std::string requested = argv[1];
            if (requested == "vulkan") backend = CT_BACKEND_VULKAN;
            else if (requested == "d3d12") backend = CT_BACKEND_D3D12;
            else if (requested == "metal") backend = CT_BACKEND_METAL;
        }

        ct::Window window(1100, 700, "Cetus UI - Text & Widgets");
        ct::Instance instance(backend);
        std::cout << "Cetus backend: " << instance.backendName() << "\n";

        CtShaderFormat format = CT_SHADER_SPV;
        const char *vsPath = CETUS_TEXTURED_VS_SPV_A, *fsPath = CETUS_TEXTURED_FS_SPV_A;
        if (instance.backend() == CT_BACKEND_D3D12) {
            format = CT_SHADER_DXIL;
            vsPath = CETUS_TEXTURED_VS_DXIL_A;
            fsPath = CETUS_TEXTURED_FS_DXIL_A;
        }
        std::vector<char> vs = readFile(vsPath);
        std::vector<char> fs = readFile(fsPath);

        ct::Device device(instance);
        ct::Shader shader(device, vs.data(), vs.size(), fs.data(), fs.size(), format);
        ct::Swapchain swapchain(device, window);
        ct::Pipeline pipeline(device, swapchain, shader);

        CtUiContext ui = ct_ui_create(window.handle(), device.handle());
        if (!ui) throw std::runtime_error("ct_ui_create failed");

        const char* fontCandidates[] = {
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
        };
        CtFont font = nullptr;
        for (const char* candidate : fontCandidates) {
            font = ct_font_create(device.handle(), candidate, 26.0f);
            if (font) { std::cout << "Font: " << candidate << "\n"; break; }
        }
        if (font) ct_ui_set_font(ui, font);

        CtWidget root = ct_ui_root(ui);
        ct_widget_set_layout(root, CT_LAYOUT_VBOX, 24.0f, 14.0f);
        ct_widget_set_color(root, 0.07f, 0.08f, 0.12f, 1.0f);

        CtWidget header = ct_widget_create(ui, "header");
        ct_widget_set_parent(header, root);
        ct_widget_set_flex(header, 1.0f);
        ct_widget_set_color(header, 0.13f, 0.28f, 0.52f, 1.0f);
        ct_widget_set_text(header, "Cetus UI - SDF Font Atlas Test", 0.95f, 0.97f, 1.0f, 1.0f);
        ct_widget_set_text_layout(header, CT_TEXT_CENTER, 1);

        CtWidget row = ct_widget_create(ui, "button-row");
        ct_widget_set_parent(row, root);
        ct_widget_set_layout(row, CT_LAYOUT_HBOX, 0.0f, 14.0f);
        ct_widget_set_flex(row, 1.5f);
        ct_widget_set_color(row, 0.0f, 0.0f, 0.0f, 0.0f);

        const float colors[3][3] = {
            { 0.20f, 0.58f, 0.90f },
            { 0.25f, 0.70f, 0.42f },
            { 0.88f, 0.45f, 0.30f }
        };
        const char* names[3] = { "Alpha", "Beta", "Gamma" };
        for (int i = 0; i < 3; ++i) {
            CtWidget button = ct_widget_create(ui, names[i]);
            ct_widget_set_parent(button, row);
            ct_widget_set_flex(button, 1.0f);
            ct_widget_set_color(button, colors[i][0], colors[i][1], colors[i][2], 1.0f);
            ct_widget_set_text(button, names[i], 1.0f, 1.0f, 1.0f, 1.0f);
            ct_widget_set_handler(button, &onButton, nullptr);
            ct_widget_connect(button, CT_SIGNAL_CLICKED, &onSignal, nullptr);
        }

        CtWidget slider = ct_widget_create(ui, "slider");
        ct_widget_set_parent(slider, root);
        ct_widget_set_type(slider, CT_WIDGET_SLIDER);
        ct_widget_set_flex(slider, 0.35f);
        ct_widget_set_color(slider, 0.22f, 0.26f, 0.34f, 1.0f);
        ct_slider_set_value(slider, 0.4f);
        ct_widget_set_handler(slider, &onSlider, nullptr);

        CtWidget textbox = ct_widget_create(ui, "textbox");
        ct_widget_set_parent(textbox, root);
        ct_widget_set_type(textbox, CT_WIDGET_TEXTBOX);
        ct_widget_set_flex(textbox, 0.35f);
        ct_widget_set_color(textbox, 0.12f, 0.14f, 0.19f, 1.0f);
        ct_textbox_set_text(textbox, "type here...");
        ct_widget_set_text(textbox, "type here...", 0.90f, 0.94f, 1.0f, 1.0f);

        CtWidget controls = ct_widget_create(ui, "controls");
        ct_widget_set_parent(controls, root);
        ct_widget_set_layout(controls, CT_LAYOUT_HBOX, 0.0f, 12.0f);
        ct_widget_set_flex(controls, 0.35f);
        ct_widget_set_color(controls, 0.0f, 0.0f, 0.0f, 0.0f);

        CtWidget checkbox = ct_widget_create(ui, "checkbox");
        ct_widget_set_parent(checkbox, controls);
        ct_widget_set_type(checkbox, CT_WIDGET_CHECKBOX);
        ct_widget_set_flex(checkbox, 1.0f);
        ct_widget_set_color(checkbox, 0.18f, 0.22f, 0.30f, 1.0f);
        ct_widget_set_text(checkbox, "Enable", 0.92f, 0.95f, 1.0f, 1.0f);
        ct_checkbox_set_checked(checkbox, 1);

        CtWidget progress = ct_widget_create(ui, "progress");
        ct_widget_set_parent(progress, controls);
        ct_widget_set_type(progress, CT_WIDGET_PROGRESS);
        ct_widget_set_flex(progress, 1.0f);
        ct_widget_set_color(progress, 0.10f, 0.12f, 0.17f, 1.0f);
        ct_progress_set_value(progress, 0.65f);

        CtWidget combo = ct_widget_create(ui, "combo");
        ct_widget_set_parent(combo, controls);
        ct_widget_set_type(combo, CT_WIDGET_COMBO);
        ct_widget_set_flex(combo, 1.0f);
        ct_widget_set_color(combo, 0.20f, 0.24f, 0.32f, 1.0f);
        ct_combo_add_item(combo, "Alpha");
        ct_combo_add_item(combo, "Beta");
        ct_combo_add_item(combo, "Gamma");
        ct_combo_set_selected(combo, 0);

        CtWidget scroll = ct_widget_create(ui, "scroll");
        ct_widget_set_parent(scroll, root);
        ct_widget_set_type(scroll, CT_WIDGET_SCROLL);
        ct_widget_set_layout(scroll, CT_LAYOUT_NONE, 0.0f, 0.0f);
        ct_widget_set_flex(scroll, 1.2f);
        ct_widget_set_color(scroll, 0.16f, 0.18f, 0.24f, 1.0f);

        CtWidget content = ct_widget_create(ui, "scroll-content");
        ct_widget_set_parent(content, scroll);
        ct_widget_set_color(content, 0.30f, 0.38f, 0.50f, 1.0f);
        ct_widget_set_text(content,
            "Scroll with the mouse wheel. This content is taller than the container, "
            "so the scroll container offsets its children. Cetus SDF fonts stay sharp "
            "at any scale, and long text wraps automatically inside its widget.",
            0.92f, 0.95f, 1.0f, 1.0f);
        ct_widget_set_text_layout(content, CT_TEXT_LEFT, 1);

        std::cout << "Rendering text. Close the window to exit.\n";
        while (!window.shouldClose()) {
            window.poll();
            ct_ui_process_events(ui);
            ct_ui_layout(ui);
            float sx = 0.0f, sy = 0.0f, sw = 0.0f, sh = 0.0f;
            ct_widget_get_bounds(scroll, &sx, &sy, &sw, &sh);
            if (sw > 0.0f) {
                ct_widget_set_bounds(content, sx + 8.0f, sy + 8.0f, sw - 16.0f, sh + 220.0f);
                ct_ui_layout(ui);
            }

            swapchain.begin();
            swapchain.pass(0.03f, 0.04f, 0.07f, 1.0f);
            ct_bind_pipeline(swapchain.handle(), pipeline.handle());
            ct_ui_render(ui, swapchain.handle(), pipeline.handle());
            swapchain.endPass();
            swapchain.present(true);
        }

        ct_ui_destroy(ui);
        ct_font_destroy(font);
        ct_shutdown();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Cetus error: " << e.what() << "\n";
        return 1;
    }
}
