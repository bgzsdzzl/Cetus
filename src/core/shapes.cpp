/* Cetus shaped drawing. C++20, exception-safe across the C ABI. */
#include "cetus/shapes.h"
#include "core/cetus_internal.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <vector>

namespace {

constexpr float kTwoPi = 6.28318530717958647692f;

struct Pt { float x, y; };

CtVertex makeVert(float x, float y, float r, float g, float b, float a) {
    return CtVertex{ x, y, r, g, b, a, 0.0f, 0.0f };
}

/* triangulate a convex polygon (fan from vertex 0) into `out` triangle list */
uint32_t fanTriangulate(const std::vector<Pt>& poly, float r, float g, float b, float a,
                        CtVertex* out, uint32_t capacity) noexcept {
    if (poly.size() < 3) return 0;
    const uint32_t triCount = static_cast<uint32_t>(poly.size()) - 2u;
    const uint32_t need = triCount * 3u;
    if (!out || capacity < need) return need;
    uint32_t w = 0;
    const Pt& p0 = poly[0];
    for (uint32_t i = 1; i + 1 < poly.size(); ++i) {
        out[w++] = makeVert(p0.x, p0.y, r, g, b, a);
        out[w++] = makeVert(poly[i].x, poly[i].y, r, g, b, a);
        out[w++] = makeVert(poly[i + 1].x, poly[i + 1].y, r, g, b, a);
    }
    return w;
}

std::vector<Pt> circlePoly(float cx, float cy, float rx, float ry, uint32_t segments) {
    if (segments < 3) segments = 3;
    std::vector<Pt> poly;
    poly.reserve(segments);
    for (uint32_t i = 0; i < segments; ++i) {
        const float t = (kTwoPi * static_cast<float>(i)) / static_cast<float>(segments);
        poly.push_back(Pt{ cx + rx * std::cos(t), cy + ry * std::sin(t) });
    }
    return poly;
}

std::vector<Pt> roundedRectPoly(float x, float y, float w, float h, float cornerRadius, uint32_t seg) {
    if (seg < 1) seg = 1;
    float r = cornerRadius;
    const float maxR = 0.5f * std::min(w, h);
    if (r < 0.0f) r = 0.0f;
    if (r > maxR) r = maxR;
    // convex perimeter: 4 quarter-arcs
    struct Corner { float cx, cy, a0; };
    // rectangle spans [x,x+w]x[y,y+h]; rounded corners inset by r
    const Corner corners[4] = {
        { x + w - r, y + h - r, 0.0f },            // bottom-right
        { x + r,     y + h - r, kTwoPi * 0.25f },  // bottom-left
        { x + r,     y + r,     kTwoPi * 0.5f },   // top-left
        { x + w - r, y + r,     kTwoPi * 0.75f },  // top-right
    };
    std::vector<Pt> poly;
    poly.reserve(4 * (seg + 1));
    for (const Corner& c : corners) {
        for (uint32_t i = 0; i <= seg; ++i) {
            const float a = c.a0 + (kTwoPi * 0.25f) * (static_cast<float>(i) / static_cast<float>(seg));
            poly.push_back(Pt{ c.cx + r * std::cos(a), c.cy + r * std::sin(a) });
        }
    }
    return poly;
}

/* exception-safe core: build into a temp, then hand to fanTriangulate */
template <typename Build>
uint32_t safeBuild(Build&& build, CtVertex* out, uint32_t capacity,
                   float r, float g, float b, float a) noexcept {
    try {
        std::vector<Pt> poly = build();
        return fanTriangulate(poly, r, g, b, a, out, capacity);
    } catch (...) {
        return 0;
    }
}

CtResult drawSwapchain(CtSwapchain swapchain, CtPipeline pipeline,
                       const std::vector<CtVertex>& verts) noexcept {
    if (!swapchain || !pipeline || verts.empty()) return CT_ERR_INVALID_ARGUMENT;
    return ct_draw_vertices(swapchain, pipeline, verts.data(), static_cast<uint32_t>(verts.size()));
}

CtResult drawTarget(CtRenderTarget target, CtPipeline pipeline,
                    const std::vector<CtVertex>& verts) noexcept {
    if (!target || !pipeline || verts.empty()) return CT_ERR_INVALID_ARGUMENT;
    return ct_render_target_draw_vertices(target, pipeline, verts.data(), static_cast<uint32_t>(verts.size()));
}

std::vector<CtVertex> buildPolygon(const CtShapePoint* points, uint32_t count,
                                   float r, float g, float b, float a) {
    std::vector<CtVertex> out;
    if (!points || count < 3) return out;
    std::vector<Pt> poly;
    poly.reserve(count);
    for (uint32_t i = 0; i < count; ++i) poly.push_back(Pt{ points[i].x, points[i].y });
    const uint32_t need = (count - 2u) * 3u;
    out.resize(need);
    fanTriangulate(poly, r, g, b, a, out.data(), need);
    return out;
}

} // namespace

extern "C" {

uint32_t ct_shape_circle_vertex_count(uint32_t segments) noexcept {
    if (segments < 3) segments = 3;
    return (segments - 2u) * 3u;
}

uint32_t ct_shape_rounded_rect_vertex_count(uint32_t segmentsPerCorner) noexcept {
    if (segmentsPerCorner < 1) segmentsPerCorner = 1;
    const uint32_t perimeter = 4u * (segmentsPerCorner + 1u);
    return perimeter >= 3u ? (perimeter - 2u) * 3u : 0u;
}

uint32_t ct_shape_polygon_vertex_count(uint32_t count) noexcept {
    return count >= 3u ? (count - 2u) * 3u : 0u;
}

uint32_t ct_shape_circle_vertices(float cx, float cy, float radius,
                                  float r, float g, float b, float a,
                                  uint32_t segments, CtVertex* out, uint32_t capacity) noexcept {
    return safeBuild([&] { return circlePoly(cx, cy, radius, radius, segments); }, out, capacity, r, g, b, a);
}

uint32_t ct_shape_ellipse_vertices(float cx, float cy, float rx, float ry,
                                   float r, float g, float b, float a,
                                   uint32_t segments, CtVertex* out, uint32_t capacity) noexcept {
    return safeBuild([&] { return circlePoly(cx, cy, rx, ry, segments); }, out, capacity, r, g, b, a);
}

uint32_t ct_shape_rounded_rect_vertices(float x, float y, float w, float h,
                                        float cornerRadius, float r, float g, float b, float a,
                                        uint32_t segmentsPerCorner, CtVertex* out, uint32_t capacity) noexcept {
    return safeBuild([&] { return roundedRectPoly(x, y, w, h, cornerRadius, segmentsPerCorner); },
                     out, capacity, r, g, b, a);
}

uint32_t ct_shape_polygon_vertices(const CtShapePoint* points, uint32_t count,
                                   float r, float g, float b, float a,
                                   CtVertex* out, uint32_t capacity) noexcept {
    if (!points || count < 3) return 0;
    try {
        const uint32_t need = (count - 2u) * 3u;
        if (!out || capacity < need) return need;
        std::vector<Pt> poly;
        poly.reserve(count);
        for (uint32_t i = 0; i < count; ++i) poly.push_back(Pt{ points[i].x, points[i].y });
        return fanTriangulate(poly, r, g, b, a, out, capacity);
    } catch (...) {
        return 0;
    }
}

CtResult ct_draw_circle(CtSwapchain swapchain, CtPipeline pipeline,
                        float cx, float cy, float radius, float r, float g, float b, float a,
                        uint32_t segments) noexcept {
    try { return drawSwapchain(swapchain, pipeline, [&] {
        std::vector<CtVertex> v; auto poly = circlePoly(cx, cy, radius, radius, segments);
        v.resize((poly.size() - 2) * 3); fanTriangulate(poly, r, g, b, a, v.data(), (uint32_t)v.size()); return v; }()); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

CtResult ct_draw_ellipse(CtSwapchain swapchain, CtPipeline pipeline,
                         float cx, float cy, float rx, float ry, float r, float g, float b, float a,
                         uint32_t segments) noexcept {
    try { return drawSwapchain(swapchain, pipeline, [&] {
        std::vector<CtVertex> v; auto poly = circlePoly(cx, cy, rx, ry, segments);
        v.resize((poly.size() - 2) * 3); fanTriangulate(poly, r, g, b, a, v.data(), (uint32_t)v.size()); return v; }()); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

CtResult ct_draw_rounded_rect(CtSwapchain swapchain, CtPipeline pipeline,
                              float x, float y, float w, float h, float cornerRadius,
                              float r, float g, float b, float a, uint32_t segmentsPerCorner) noexcept {
    try { return drawSwapchain(swapchain, pipeline, [&] {
        std::vector<CtVertex> v; auto poly = roundedRectPoly(x, y, w, h, cornerRadius, segmentsPerCorner);
        v.resize((poly.size() - 2) * 3); fanTriangulate(poly, r, g, b, a, v.data(), (uint32_t)v.size()); return v; }()); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

CtResult ct_draw_polygon(CtSwapchain swapchain, CtPipeline pipeline,
                         const CtShapePoint* points, uint32_t count,
                         float r, float g, float b, float a) noexcept {
    try { return drawSwapchain(swapchain, pipeline, buildPolygon(points, count, r, g, b, a)); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

CtResult ct_render_target_draw_circle(CtRenderTarget target, CtPipeline pipeline,
                                      float cx, float cy, float radius, float r, float g, float b, float a,
                                      uint32_t segments) noexcept {
    try { return drawTarget(target, pipeline, [&] {
        std::vector<CtVertex> v; auto poly = circlePoly(cx, cy, radius, radius, segments);
        v.resize((poly.size() - 2) * 3); fanTriangulate(poly, r, g, b, a, v.data(), (uint32_t)v.size()); return v; }()); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

CtResult ct_render_target_draw_rounded_rect(CtRenderTarget target, CtPipeline pipeline,
                                            float x, float y, float w, float h, float cornerRadius,
                                            float r, float g, float b, float a, uint32_t segmentsPerCorner) noexcept {
    try { return drawTarget(target, pipeline, [&] {
        std::vector<CtVertex> v; auto poly = roundedRectPoly(x, y, w, h, cornerRadius, segmentsPerCorner);
        v.resize((poly.size() - 2) * 3); fanTriangulate(poly, r, g, b, a, v.data(), (uint32_t)v.size()); return v; }()); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

CtResult ct_render_target_draw_polygon(CtRenderTarget target, CtPipeline pipeline,
                                       const CtShapePoint* points, uint32_t count,
                                       float r, float g, float b, float a) noexcept {
    try { return drawTarget(target, pipeline, buildPolygon(points, count, r, g, b, a)); }
    catch (...) { return CT_ERR_UNKNOWN; }
}

} /* extern "C" */
