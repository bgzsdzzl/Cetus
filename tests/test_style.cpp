#include <cetus/style.h>
#include <cetus/ui.h>
#include <cassert>
#include <cstdio>

int main() {
    CtStyle dark = ct_style_create(CT_STYLE_DARK);
    CtStyle light = ct_style_create(CT_STYLE_LIGHT);
    assert(dark && light);

    float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
    assert(ct_style_color(dark, CT_COLOR_WINDOW, &r, &g, &b, &a) == 1);
    assert(r < 0.2f && a == 1.0f);
    ct_style_color(light, CT_COLOR_WINDOW, &r, &g, &b, &a);
    assert(r > 0.8f);

    ct_style_set_color(dark, CT_COLOR_HIGHLIGHT, 0.1f, 0.2f, 0.3f, 1.0f);
    ct_style_color(dark, CT_COLOR_HIGHLIGHT, &r, &g, &b, &a);
    assert(r > 0.09f && r < 0.11f);

    ct_style_set_metrics(dark, 12.0f, 6.0f, 8.0f);
    float padding = 0.0f, spacing = 0.0f, radius = 0.0f;
    ct_style_metrics(dark, &padding, &spacing, &radius);
    assert(padding == 12.0f && spacing == 6.0f && radius == 8.0f);

    ct_style_set_font_size(light, 20.0f);
    assert(ct_style_font_size(light) == 20.0f);

    CtUiContext ui = ct_ui_create(nullptr, nullptr);
    CtWidget widget = ct_widget_create(ui, "w");
    ct_widget_set_style(widget, light);
    assert(ct_widget_style(widget) == light);

    ct_style_destroy(dark);
    ct_style_destroy(light);
    ct_ui_destroy(ui);
    std::printf("Cetus style system test passed\n");
    return 0;
}
