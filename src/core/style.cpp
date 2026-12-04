#include "core/style.h"
#include "core/application.h"
#include "ui/ui_internal.h"
#include <algorithm>

namespace {
CtStyleImpl g_dark;
CtStyleImpl g_light;
bool g_initialized = false;

void set(CtStyleImpl& style, CtColorRole role, float r, float g, float b, float a) {
    style.colors[role][0] = r;
    style.colors[role][1] = g;
    style.colors[role][2] = b;
    style.colors[role][3] = a;
}

void initPresets() {
    if (g_initialized) return;
    g_initialized = true;

    set(g_dark, CT_COLOR_WINDOW, 0.07f, 0.08f, 0.12f, 1.0f);
    set(g_dark, CT_COLOR_WINDOW_TEXT, 0.92f, 0.95f, 1.0f, 1.0f);
    set(g_dark, CT_COLOR_BASE, 0.12f, 0.14f, 0.19f, 1.0f);
    set(g_dark, CT_COLOR_TEXT, 0.90f, 0.94f, 1.0f, 1.0f);
    set(g_dark, CT_COLOR_BUTTON, 0.18f, 0.22f, 0.30f, 1.0f);
    set(g_dark, CT_COLOR_BUTTON_TEXT, 1.0f, 1.0f, 1.0f, 1.0f);
    set(g_dark, CT_COLOR_HIGHLIGHT, 0.20f, 0.52f, 0.85f, 1.0f);
    set(g_dark, CT_COLOR_HIGHLIGHT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f);
    set(g_dark, CT_COLOR_BORDER, 0.25f, 0.28f, 0.36f, 1.0f);
    set(g_dark, CT_COLOR_DISABLED, 0.35f, 0.37f, 0.42f, 1.0f);

    set(g_light, CT_COLOR_WINDOW, 0.94f, 0.95f, 0.97f, 1.0f);
    set(g_light, CT_COLOR_WINDOW_TEXT, 0.10f, 0.12f, 0.16f, 1.0f);
    set(g_light, CT_COLOR_BASE, 1.0f, 1.0f, 1.0f, 1.0f);
    set(g_light, CT_COLOR_TEXT, 0.08f, 0.10f, 0.14f, 1.0f);
    set(g_light, CT_COLOR_BUTTON, 0.86f, 0.88f, 0.92f, 1.0f);
    set(g_light, CT_COLOR_BUTTON_TEXT, 0.05f, 0.07f, 0.10f, 1.0f);
    set(g_light, CT_COLOR_HIGHLIGHT, 0.20f, 0.48f, 0.85f, 1.0f);
    set(g_light, CT_COLOR_HIGHLIGHT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f);
    set(g_light, CT_COLOR_BORDER, 0.72f, 0.75f, 0.80f, 1.0f);
    set(g_light, CT_COLOR_DISABLED, 0.60f, 0.62f, 0.66f, 1.0f);
}
} // namespace

CtStyle ct_default_style() {
    initPresets();
    return &g_dark;
}

extern "C" {

CtStyle ct_style_create(CtStyleTheme theme) {
    initPresets();
    return theme == CT_STYLE_LIGHT ? &g_light : &g_dark;
}

void ct_style_destroy(CtStyle) {
    // built-in styles are static singletons
}

void ct_style_set_color(CtStyle style, CtColorRole role, float r, float g, float b, float a) {
    if (!style || role < 0 || role >= CT_COLOR_COUNT) return;
    set(*style, role, r, g, b, a);
}

int ct_style_color(CtStyle style, CtColorRole role, float* r, float* g, float* b, float* a) {
    if (!style || role < 0 || role >= CT_COLOR_COUNT) return 0;
    if (r) *r = style->colors[role][0];
    if (g) *g = style->colors[role][1];
    if (b) *b = style->colors[role][2];
    if (a) *a = style->colors[role][3];
    return 1;
}

void ct_style_set_metrics(CtStyle style, float padding, float spacing, float radius) {
    if (!style) return;
    style->padding = padding;
    style->spacing = spacing;
    style->radius = radius;
}

void ct_style_metrics(CtStyle style, float* padding, float* spacing, float* radius) {
    if (!style) return;
    if (padding) *padding = style->padding;
    if (spacing) *spacing = style->spacing;
    if (radius) *radius = style->radius;
}

void ct_style_set_font_size(CtStyle style, float size) {
    if (style) style->fontSize = size;
}

float ct_style_font_size(CtStyle style) {
    return style ? style->fontSize : 14.0f;
}

void ct_app_set_style(CtApplication app, CtStyle style) {
    if (app) app->style = style;
}

CtStyle ct_app_style(CtApplication app) {
    return app && app->style ? app->style : ct_default_style();
}

void ct_widget_set_style(CtWidget widget, CtStyle style) {
    auto* object = widget ? objectPtr(widget) : nullptr;
    if (!object || object->kind != CtObjectKind::Widget) return;
    auto* w = static_cast<cetus::ui::Widget*>(object->data);
    w->style = style;
}

CtStyle ct_widget_style(CtWidget widget) {
    auto* object = widget ? objectPtr(widget) : nullptr;
    if (!object || object->kind != CtObjectKind::Widget) return nullptr;
    auto* w = static_cast<cetus::ui::Widget*>(object->data);
    if (w->style) return w->style;
    return w->context ? w->context->style : nullptr;
}

} // extern "C"
