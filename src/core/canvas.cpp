/* Cetus CtCanvas immediate-mode 2D. C++20, exception-safe across C ABI. */
#include "cetus/canvas.h"
#include "core/cetus_internal.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <vector>

namespace {

constexpr float kTwoPi = 6.28318530717958647692f;

CtVertex mk(float x, float y, float r, float g, float b, float a) {
    return CtVertex{ x, y, r, g, b, a, 0.f, 0.f };
}

} // namespace

struct CtCanvasImpl {
    std::vector<CtVertex> verts;
    float tx = 0.f, ty = 0.f; // translate
    float sx = 1.f, sy = 1.f; // scale

    void push(float x, float y, float r, float g, float b, float a) {
        const float X = (x + tx) * sx;
        const float Y = (y + ty) * sy;
        verts.push_back(mk(X, Y, r, g, b, a));
    }

    void tri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) {
        push(x0, y0, r, g, b, a); push(x1, y1, r, g, b, a); push(x2, y2, r, g, b, a);
    }

    // convex fan
    void fan(const std::vector<std::pair<float, float>>& poly, float r, float g, float b, float a) {
        if (poly.size() < 3) return;
        for (size_t i = 1; i + 1 < poly.size(); ++i)
            tri(poly[0].first, poly[0].second, poly[i].first, poly[i].second, poly[i + 1].first, poly[i + 1].second, r, g, b, a);
    }
};

namespace {

std::vector<std::pair<float, float>> circlePts(float cx, float cy, float rx, float ry, uint32_t seg) {
    if (seg < 3) seg = 3;
    std::vector<std::pair<float, float>> p; p.reserve(seg);
    for (uint32_t i = 0; i < seg; ++i) {
        const float t = kTwoPi * (float)i / (float)seg;
        p.push_back({ cx + rx * std::cos(t), cy + ry * std::sin(t) });
    }
    return p;
}

std::vector<std::pair<float, float>> roundedPts(float x, float y, float w, float h, float corner, uint32_t seg) {
    if (seg < 1) seg = 1;
    float r = corner; const float maxR = 0.5f * std::min(w, h);
    r = std::max(0.f, std::min(r, maxR));
    struct C { float cx, cy, a0; };
    const C cs[4] = { {x + w - r, y + h - r, 0.f}, {x + r, y + h - r, kTwoPi * .25f}, {x + r, y + r, kTwoPi * .5f}, {x + w - r, y + r, kTwoPi * .75f} };
    std::vector<std::pair<float, float>> p; p.reserve(4 * (seg + 1));
    for (const C& c : cs)
        for (uint32_t i = 0; i <= seg; ++i) {
            const float a = c.a0 + kTwoPi * .25f * ((float)i / (float)seg);
            p.push_back({ c.cx + r * std::cos(a), c.cy + r * std::sin(a) });
        }
    return p;
}

} // namespace

extern "C" {

CtCanvas ct_canvas_create(void) noexcept { return new (std::nothrow) CtCanvasImpl(); }
void ct_canvas_destroy(CtCanvas c) noexcept { delete c; }
void ct_canvas_clear(CtCanvas c) noexcept { if (c) c->verts.clear(); }
uint32_t ct_canvas_vertex_count(CtCanvas c) noexcept { return c ? (uint32_t)c->verts.size() : 0u; }
void ct_canvas_translate(CtCanvas c, float dx, float dy) noexcept { if (c) { c->tx += dx; c->ty += dy; } }
void ct_canvas_scale(CtCanvas c, float sx, float sy) noexcept { if (c) { c->sx *= sx; c->sy *= sy; } }
void ct_canvas_reset_transform(CtCanvas c) noexcept { if (c) { c->tx = c->ty = 0.f; c->sx = c->sy = 1.f; } }

void ct_canvas_rect(CtCanvas c, float x, float y, float w, float h, float r, float g, float b, float a) noexcept {
    if (!c) return;
    try {
        c->tri(x, y, x + w, y, x + w, y + h, r, g, b, a);
        c->tri(x, y, x + w, y + h, x, y + h, r, g, b, a);
    } catch (...) {}
}

void ct_canvas_triangle(CtCanvas c, float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) noexcept {
    if (!c) return; try { c->tri(x0, y0, x1, y1, x2, y2, r, g, b, a); } catch (...) {}
}

void ct_canvas_circle(CtCanvas c, float cx, float cy, float radius, float r, float g, float b, float a, uint32_t segments) noexcept {
    if (!c) return; try { c->fan(circlePts(cx, cy, radius, radius, segments), r, g, b, a); } catch (...) {}
}

void ct_canvas_ellipse(CtCanvas c, float cx, float cy, float rx, float ry, float r, float g, float b, float a, uint32_t segments) noexcept {
    if (!c) return; try { c->fan(circlePts(cx, cy, rx, ry, segments), r, g, b, a); } catch (...) {}
}

void ct_canvas_rounded_rect(CtCanvas c, float x, float y, float w, float h, float corner, float r, float g, float b, float a, uint32_t segmentsPerCorner) noexcept {
    if (!c) return; try { c->fan(roundedPts(x, y, w, h, corner, segmentsPerCorner), r, g, b, a); } catch (...) {}
}

void ct_canvas_ring(CtCanvas c, float cx, float cy, float innerR, float outerR, float r, float g, float b, float a, uint32_t segments) noexcept {
    if (!c) return;
    try {
        if (segments < 3) segments = 3;
        const float inner = std::min(innerR, outerR), outer = std::max(innerR, outerR);
        for (uint32_t i = 0; i < segments; ++i) {
            const float a0 = kTwoPi * (float)i / (float)segments;
            const float a1 = kTwoPi * (float)(i + 1) / (float)segments;
            const float ox0 = cx + outer * std::cos(a0), oy0 = cy + outer * std::sin(a0);
            const float ox1 = cx + outer * std::cos(a1), oy1 = cy + outer * std::sin(a1);
            const float ix0 = cx + inner * std::cos(a0), iy0 = cy + inner * std::sin(a0);
            const float ix1 = cx + inner * std::cos(a1), iy1 = cy + inner * std::sin(a1);
            c->tri(ox0, oy0, ox1, oy1, ix1, iy1, r, g, b, a);
            c->tri(ox0, oy0, ix1, iy1, ix0, iy0, r, g, b, a);
        }
    } catch (...) {}
}

void ct_canvas_polygon(CtCanvas c, const float* xyPairs, uint32_t count, float r, float g, float b, float a) noexcept {
    if (!c || !xyPairs || count < 3) return;
    try {
        std::vector<std::pair<float, float>> p; p.reserve(count);
        for (uint32_t i = 0; i < count; ++i) p.push_back({ xyPairs[i * 2], xyPairs[i * 2 + 1] });
        c->fan(p, r, g, b, a);
    } catch (...) {}
}

void ct_canvas_line(CtCanvas c, float x0, float y0, float x1, float y1, float thickness, float r, float g, float b, float a) noexcept {
    if (!c) return;
    try {
        const float dx = x1 - x0, dy = y1 - y0;
        const float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1e-6f) return;
        const float nx = -dy / len * (thickness * 0.5f), ny = dx / len * (thickness * 0.5f);
        c->tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, r, g, b, a);
        c->tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, r, g, b, a);
    } catch (...) {}
}

void ct_canvas_gradient_v(CtCanvas c, float x, float y, float w, float h,
                          float r0, float g0, float b0, float a0, float r1, float g1, float b1, float a1) noexcept {
    if (!c) return;
    try {
        // two triangles; top color c0, bottom color c1
        c->push(x, y, r0, g0, b0, a0); c->push(x + w, y, r0, g0, b0, a0); c->push(x + w, y + h, r1, g1, b1, a1);
        c->push(x, y, r0, g0, b0, a0); c->push(x + w, y + h, r1, g1, b1, a1); c->push(x, y + h, r1, g1, b1, a1);
    } catch (...) {}
}

void ct_canvas_flush(CtCanvas c, CtSwapchain swapchain, CtPipeline pipeline) noexcept {
    if (!c || !swapchain || !pipeline || c->verts.empty()) return;
    try { ct_draw_vertices(swapchain, pipeline, c->verts.data(), (uint32_t)c->verts.size()); } catch (...) {}
}

void ct_canvas_flush_target(CtCanvas c, CtRenderTarget target, CtPipeline pipeline) noexcept {
    if (!c || !target || !pipeline || c->verts.empty()) return;
    try { ct_render_target_draw_vertices(target, pipeline, c->verts.data(), (uint32_t)c->verts.size()); } catch (...) {}
}

} /* extern "C" */
