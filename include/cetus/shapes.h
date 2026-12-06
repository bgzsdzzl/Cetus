/* Cetus shaped (non-rectangular) drawing.
 *
 * Cetus RHI already renders arbitrary triangle geometry; these helpers build
 * triangulated CtVertex lists for common convex shapes and draw them, so you
 * are not limited to rectangles. Solid color uses the `triangle` shader
 * (per-vertex color, no texture). Positions are NDC (-1..1).
 */
#ifndef CETUS_SHAPES_H_INCLUDED
#define CETUS_SHAPES_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtShapePoint {
    float x, y; /* NDC */
} CtShapePoint;

#define CT_SHAPE_DEFAULT_SEGMENTS 32u

/* ---- pure triangle-list builders (capacity-checked) ----
 * Write a triangle list into `out`. Return number of CtVertex written.
 * If `capacity` is too small, return required count without writing. */
CT_API uint32_t ct_shape_circle_vertices(float cx, float cy, float radius,
                                         float r, float g, float b, float a,
                                         uint32_t segments, CtVertex* out, uint32_t capacity) CT_NOEXCEPT;
CT_API uint32_t ct_shape_ellipse_vertices(float cx, float cy, float rx, float ry,
                                          float r, float g, float b, float a,
                                          uint32_t segments, CtVertex* out, uint32_t capacity) CT_NOEXCEPT;
CT_API uint32_t ct_shape_rounded_rect_vertices(float x, float y, float w, float h,
                                               float cornerRadius, float r, float g, float b, float a,
                                               uint32_t segmentsPerCorner, CtVertex* out, uint32_t capacity) CT_NOEXCEPT;
CT_API uint32_t ct_shape_polygon_vertices(const CtShapePoint* points, uint32_t count,
                                          float r, float g, float b, float a,
                                          CtVertex* out, uint32_t capacity) CT_NOEXCEPT;

/* number of CtVertex a builder will produce */
CT_API uint32_t ct_shape_circle_vertex_count(uint32_t segments) CT_NOEXCEPT;
CT_API uint32_t ct_shape_rounded_rect_vertex_count(uint32_t segmentsPerCorner) CT_NOEXCEPT;
CT_API uint32_t ct_shape_polygon_vertex_count(uint32_t count) CT_NOEXCEPT;

/* ---- drawing conveniences (non-rectangular) ---- */
CT_API CtResult ct_draw_circle(CtSwapchain swapchain, CtPipeline pipeline,
                               float cx, float cy, float radius, float r, float g, float b, float a,
                               uint32_t segments) CT_NOEXCEPT;
CT_API CtResult ct_draw_ellipse(CtSwapchain swapchain, CtPipeline pipeline,
                                float cx, float cy, float rx, float ry, float r, float g, float b, float a,
                                uint32_t segments) CT_NOEXCEPT;
CT_API CtResult ct_draw_rounded_rect(CtSwapchain swapchain, CtPipeline pipeline,
                                     float x, float y, float w, float h, float cornerRadius,
                                     float r, float g, float b, float a, uint32_t segmentsPerCorner) CT_NOEXCEPT;
CT_API CtResult ct_draw_polygon(CtSwapchain swapchain, CtPipeline pipeline,
                                const CtShapePoint* points, uint32_t count,
                                float r, float g, float b, float a) CT_NOEXCEPT;

/* render-target variants */
CT_API CtResult ct_render_target_draw_circle(CtRenderTarget target, CtPipeline pipeline,
                                             float cx, float cy, float radius, float r, float g, float b, float a,
                                             uint32_t segments) CT_NOEXCEPT;
CT_API CtResult ct_render_target_draw_rounded_rect(CtRenderTarget target, CtPipeline pipeline,
                                                   float x, float y, float w, float h, float cornerRadius,
                                                   float r, float g, float b, float a, uint32_t segmentsPerCorner) CT_NOEXCEPT;
CT_API CtResult ct_render_target_draw_polygon(CtRenderTarget target, CtPipeline pipeline,
                                              const CtShapePoint* points, uint32_t count,
                                              float r, float g, float b, float a) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_SHAPES_H_INCLUDED */
