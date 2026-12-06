/* Cetus CtColor. C++20, exception-safe across C ABI. */
#include "cetus/color.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

} // namespace

extern "C" {

CtColorRGBA ct_color_hsl_to_rgb(CtColorHSL c, float a) noexcept {
    float h = c.h; while (h < 0.f) h += 360.f; h = std::fmod(h, 360.f);
    const float s = clamp01(c.s), l = clamp01(c.l);
    const float C = (1.f - std::fabs(2.f * l - 1.f)) * s;
    const float X = C * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
    const float m = l - C / 2.f;
    float r = 0, g = 0, b = 0;
    if (h < 60) { r = C; g = X; } else if (h < 120) { r = X; g = C; }
    else if (h < 180) { g = C; b = X; } else if (h < 240) { g = X; b = C; }
    else if (h < 300) { r = X; b = C; } else { r = C; b = X; }
    return CtColorRGBA{ clamp01(r + m), clamp01(g + m), clamp01(b + m), clamp01(a) };
}

CtColorHSL ct_color_rgb_to_hsl(CtColorRGBA c) noexcept {
    const float r = clamp01(c.r), g = clamp01(c.g), b = clamp01(c.b);
    const float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b));
    const float d = mx - mn, l = (mx + mn) / 2.f;
    float h = 0, s = 0;
    if (d > 1e-6f) {
        s = d / (1.f - std::fabs(2.f * l - 1.f));
        if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
        else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
        else h = 60.f * ((r - g) / d + 4.f);
        if (h < 0) h += 360.f;
    }
    s = std::isfinite(s) ? clamp01(s) : 0.f;
    return CtColorHSL{ h, s, clamp01(l) };
}

CtColorRGBA ct_color_hsv_to_rgb(CtColorHSV c, float a) noexcept {
    float h = c.h; while (h < 0.f) h += 360.f; h = std::fmod(h, 360.f);
    const float s = clamp01(c.s), v = clamp01(c.v);
    const float C = v * s, X = C * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f)), m = v - C;
    float r = 0, g = 0, b = 0;
    if (h < 60) { r = C; g = X; } else if (h < 120) { r = X; g = C; }
    else if (h < 180) { g = C; b = X; } else if (h < 240) { g = X; b = C; }
    else if (h < 300) { r = X; b = C; } else { r = C; b = X; }
    return CtColorRGBA{ clamp01(r + m), clamp01(g + m), clamp01(b + m), clamp01(a) };
}

CtColorHSV ct_color_rgb_to_hsv(CtColorRGBA c) noexcept {
    const float r = clamp01(c.r), g = clamp01(c.g), b = clamp01(c.b);
    const float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b));
    const float d = mx - mn, v = mx, s = mx > 1e-6f ? d / mx : 0.f;
    float h = 0;
    if (d > 1e-6f) {
        if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
        else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
        else h = 60.f * ((r - g) / d + 4.f);
        if (h < 0) h += 360.f;
    }
    return CtColorHSV{ h, clamp01(s), clamp01(v) };
}

float ct_color_srgb_to_linear(float c) noexcept {
    c = clamp01(c); return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}
float ct_color_linear_to_srgb(float c) noexcept {
    c = clamp01(c); return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.f / 2.4f) - 0.055f;
}
CtColorRGBA ct_color_srgb_to_linear_rgba(CtColorRGBA c) noexcept {
    return CtColorRGBA{ ct_color_srgb_to_linear(c.r), ct_color_srgb_to_linear(c.g), ct_color_srgb_to_linear(c.b), clamp01(c.a) };
}
CtColorRGBA ct_color_linear_to_srgb_rgba(CtColorRGBA c) noexcept {
    return CtColorRGBA{ ct_color_linear_to_srgb(c.r), ct_color_linear_to_srgb(c.g), ct_color_linear_to_srgb(c.b), clamp01(c.a) };
}

CtColorRGBA ct_color_mix(CtColorRGBA a, CtColorRGBA b, float t) noexcept {
    t = clamp01(t);
    return CtColorRGBA{ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t };
}
CtColorRGBA ct_color_with_alpha(CtColorRGBA c, float a) noexcept { c.a = clamp01(a); return c; }

float ct_color_luminance(CtColorRGBA c) noexcept {
    const float r = ct_color_srgb_to_linear(c.r), g = ct_color_srgb_to_linear(c.g), b = ct_color_srgb_to_linear(c.b);
    return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}
float ct_color_contrast(CtColorRGBA a, CtColorRGBA b) noexcept {
    const float la = ct_color_luminance(a) + 0.05f, lb = ct_color_luminance(b) + 0.05f;
    return la > lb ? la / lb : lb / la;
}

int ct_color_parse(const char* s, CtColorRGBA* out) noexcept {
    if (!s || !out) return 0;
    while (std::isspace((unsigned char)*s)) ++s;
    CtColorRGBA c{ 0, 0, 0, 1 };
    if (s[0] == '#') {
        const char* h = s + 1; const size_t n = std::strlen(h);
        auto hex = [](char ch) -> int { if (ch >= '0' && ch <= '9') return ch - '0'; if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10; if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10; return -1; };
        if (n == 3 || n == 4) {
            int r = hex(h[0]), g = hex(h[1]), b = hex(h[2]); if (r < 0 || g < 0 || b < 0) return 0;
            c.r = (r * 17) / 255.f; c.g = (g * 17) / 255.f; c.b = (b * 17) / 255.f;
            if (n == 4) { int a = hex(h[3]); if (a < 0) return 0; c.a = (a * 17) / 255.f; }
        } else if (n == 6 || n == 8) {
            int vals[4] = { 0, 0, 0, 255 };
            for (size_t i = 0; i < n / 2; ++i) { int hi = hex(h[i * 2]), lo = hex(h[i * 2 + 1]); if (hi < 0 || lo < 0) return 0; vals[i] = hi * 16 + lo; }
            c.r = vals[0] / 255.f; c.g = vals[1] / 255.f; c.b = vals[2] / 255.f; c.a = vals[3] / 255.f;
        } else return 0;
        *out = c; return 1;
    }
    // rgb()/rgba()
    if (std::strncmp(s, "rgb", 3) == 0) {
        const char* p = std::strchr(s, '('); if (!p) return 0; ++p;
        float vals[4] = { 0, 0, 0, 1 };
        for (int i = 0; i < 4; ++i) {
            while (std::isspace((unsigned char)*p)) ++p;
            char* end = nullptr; float v = std::strtof(p, &end); if (end == p) { if (i < 3) return 0; break; } vals[i] = v; p = end;
            // % handling
            if (*p == '%') { vals[i] /= 100.f; ++p; }
            else if (i < 3) vals[i] /= 255.f;
            while (std::isspace((unsigned char)*p)) ++p;
            if (*p == ',' || *p == '/') ++p;
            else if (*p == ')') break;
        }
        c = CtColorRGBA{ clamp01(vals[0]), clamp01(vals[1]), clamp01(vals[2]), clamp01(vals[3]) };
        *out = c; return 1;
    }
    return 0;
}

char* ct_color_to_hex(CtColorRGBA c, int includeAlpha) noexcept {
    char buf[12];
    int r = (int)std::lround(clamp01(c.r) * 255), g = (int)std::lround(clamp01(c.g) * 255), b = (int)std::lround(clamp01(c.b) * 255);
    if (includeAlpha) { int a = (int)std::lround(clamp01(c.a) * 255); std::snprintf(buf, sizeof buf, "#%02x%02x%02x%02x", r, g, b, a); }
    else std::snprintf(buf, sizeof buf, "#%02x%02x%02x", r, g, b);
    const size_t n = std::strlen(buf);
    char* out = (char*)std::malloc(n + 1); if (!out) return nullptr; std::memcpy(out, buf, n + 1); return out;
}

void ct_color_free_string(char* s) noexcept { std::free(s); }

} /* extern "C" */
