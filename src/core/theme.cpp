/* Cetus CtTheme. C++20, exception-safe across the C ABI. */
#include "cetus/theme.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <new>
#include <string>

namespace {

CtColor4 C(float r, float g, float b, float a = 1.f) { return CtColor4{ r, g, b, a }; }

// dark/light built-in roles
CtColor4 defaultColor(CtThemeMode mode, const std::string& role) {
    const bool dark = mode == CT_THEME_DARK;
    if (role == "window") return dark ? C(0.07f,0.08f,0.12f) : C(0.96f,0.97f,0.99f);
    if (role == "base") return dark ? C(0.12f,0.14f,0.19f) : C(1.f,1.f,1.f);
    if (role == "window_text" || role == "text") return dark ? C(0.92f,0.94f,0.98f) : C(0.10f,0.12f,0.16f);
    if (role == "button") return dark ? C(0.20f,0.24f,0.32f) : C(0.88f,0.90f,0.94f);
    if (role == "button_text") return dark ? C(0.95f,0.97f,1.f) : C(0.08f,0.10f,0.14f);
    if (role == "accent" || role == "primary") return dark ? C(0.20f,0.58f,0.90f) : C(0.12f,0.45f,0.85f);
    if (role == "surface" || role == "panel") return dark ? C(0.16f,0.18f,0.24f) : C(0.98f,0.98f,1.f);
    if (role == "border") return dark ? C(0.30f,0.34f,0.42f) : C(0.75f,0.78f,0.82f);
    if (role == "muted") return dark ? C(0.55f,0.58f,0.65f) : C(0.45f,0.48f,0.55f);
    if (role == "success") return C(0.25f,0.70f,0.42f);
    if (role == "warning") return C(0.95f,0.75f,0.20f);
    if (role == "error" || role == "danger") return C(0.88f,0.45f,0.30f);
    if (role == "selection") return dark ? C(0.25f,0.52f,0.85f) : C(0.70f,0.85f,1.f);
    if (role == "scroll") return dark ? C(0.30f,0.32f,0.40f) : C(0.80f,0.82f,0.86f);
    return dark ? C(0.5f,0.5f,0.5f) : C(0.5f,0.5f,0.5f);
}

float defaultMetric(const std::string& name) {
    if (name == "padding") return 12.f;
    if (name == "spacing") return 8.f;
    if (name == "radius" || name == "cornerRadius") return 8.f;
    if (name == "fontSize") return 16.f;
    if (name == "borderWidth") return 1.f;
    if (name == "handleSize") return 6.f;
    if (name == "scrollbarSize") return 12.f;
    return 0.f;
}

} // namespace

struct CtThemeImpl {
    CtThemeMode mode = CT_THEME_DARK;
    std::map<std::string, CtColor4> colors;
    std::map<std::string, float> metrics;
};

extern "C" {

CtTheme ct_theme_create(CtThemeMode mode) noexcept {
    CtTheme t = new (std::nothrow) CtThemeImpl();
    if (t) t->mode = mode;
    return t;
}
void ct_theme_destroy(CtTheme theme) noexcept { delete theme; }
void ct_theme_set_mode(CtTheme theme, CtThemeMode mode) noexcept { if (theme) theme->mode = mode; }
CtThemeMode ct_theme_mode(CtTheme theme) noexcept { return theme ? theme->mode : CT_THEME_DARK; }
void ct_theme_toggle(CtTheme theme) noexcept { if (theme) theme->mode = theme->mode == CT_THEME_DARK ? CT_THEME_LIGHT : CT_THEME_DARK; }

CtColor4 ct_theme_color(CtTheme theme, const char* role) noexcept {
    if (!role) return C(0.5f,0.5f,0.5f);
    if (theme) { auto it = theme->colors.find(role); if (it != theme->colors.end()) return it->second; }
    return defaultColor(theme ? theme->mode : CT_THEME_DARK, role);
}

void ct_theme_set_color(CtTheme theme, const char* role, CtColor4 color) noexcept {
    if (!theme || !role) return; try { theme->colors[role] = color; } catch (...) {}
}

float ct_theme_metric(CtTheme theme, const char* name) noexcept {
    if (!name) return 0.f;
    if (theme) { auto it = theme->metrics.find(name); if (it != theme->metrics.end()) return it->second; }
    return defaultMetric(name);
}

void ct_theme_set_metric(CtTheme theme, const char* name, float value) noexcept {
    if (!theme || !name) return; try { theme->metrics[name] = value; } catch (...) {}
}

CtColor4 ct_theme_default_color(CtThemeMode mode, const char* role) noexcept {
    return defaultColor(mode, role ? role : "");
}

void ct_theme_apply(CtTheme theme, CtWidget root) noexcept {
    if (!root) return;
    // root background + propagate accent text on children
    const CtColor4 win = ct_theme_color(theme, "window");
    const CtColor4 text = ct_theme_color(theme, "text");
    const float pad = ct_theme_metric(theme, "padding");
    const float spacing = ct_theme_metric(theme, "spacing");
    (void)text; // widget text color is set at creation; theme applies backgrounds + layout
    ct_widget_set_color(root, win.r, win.g, win.b, win.a);
    ct_widget_set_layout(root, CT_LAYOUT_VBOX, pad, spacing);
    // recurse
    const uint32_t n = ct_widget_child_count(root);
    for (uint32_t i = 0; i < n; ++i) {
        CtWidget child = ct_widget_child_at(root, i);
        if (!child) continue;
        const CtColor4 base = ct_theme_color(theme, "base");
        ct_widget_set_color(child, base.r, base.g, base.b, base.a);
    }
}

} /* extern "C" */
