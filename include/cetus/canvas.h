/* Cetus CtCanvas — immediate-mode 2D drawing on top of Cetus RHI.
 *
 * Accumulate shapes into a vertex buffer; flush to swapchain/render target
 * (triangle shader). NDC coordinates. Rects, circles, ellipses, rounded rects,
 * polygons, lines, triangles, rings, gradients, alpha. Real geometry. C ABI.
 */
#ifndef CETUS_CANVAS_H_INCLUDED
#define CETUS_CANVAS_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtCanvasImpl* CtCanvas;

CT_API CtCanvas ct_canvas_create(void) CT_NOEXCEPT;
CT_API void     ct_canvas_destroy(CtCanvas canvas) CT_NOEXCEPT;
CT_API void     ct_canvas_clear(CtCanvas canvas) CT_NOEXCEPT;
CT_API uint32_t ct_canvas_vertex_count(CtCanvas canvas) CT_NOEXCEPT;

/* transform (applied to subsequent ops) */
CT_API void ct_canvas_translate(CtCanvas canvas, float dx, float dy) CT_NOEXCEPT;
CT_API void ct_canvas_scale(CtCanvas canvas, float sx, float sy) CT_NOEXCEPT;
CT_API void ct_canvas_reset_transform(CtCanvas canvas) CT_NOEXCEPT;

/* filled primitives (NDC); color rgba. */
CT_API void ct_canvas_rect(CtCanvas, float x, float y, float w, float h, float r, float g, float b, float a) CT_NOEXCEPT;
CT_API void ct_canvas_triangle(CtCanvas, float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) CT_NOEXCEPT;
CT_API void ct_canvas_circle(CtCanvas, float cx, float cy, float radius, float r, float g, float b, float a, uint32_t segments) CT_NOEXCEPT;
CT_API void ct_canvas_ellipse(CtCanvas, float cx, float cy, float rx, float ry, float r, float g, float b, float a, uint32_t segments) CT_NOEXCEPT;
CT_API void ct_canvas_rounded_rect(CtCanvas, float x, float y, float w, float h, float corner, float r, float g, float b, float a, uint32_t segmentsPerCorner) CT_NOEXCEPT;
CT_API void ct_canvas_ring(CtCanvas, float cx, float cy, float innerR, float outerR, float r, float g, float b, float a, uint32_t segments) CT_NOEXCEPT;
CT_API void ct_canvas_polygon(CtCanvas, const float* xyPairs, uint32_t count, float r, float g, float b, float a) CT_NOEXCEPT; /* count = number of points */
CT_API void ct_canvas_line(CtCanvas, float x0, float y0, float x1, float y1, float thickness, float r, float g, float b, float a) CT_NOEXCEPT;
/* vertical gradient rect */
CT_API void ct_canvas_gradient_v(CtCanvas, float x, float y, float w, float h,
                                 float r0, float g0, float b0, float a0, float r1, float g1, float b1, float a1) CT_NOEXCEPT;

/* flush accumulated geometry. */
CT_API void ct_canvas_flush(CtCanvas canvas, CtSwapchain swapchain, CtPipeline pipeline) CT_NOEXCEPT;
CT_API void ct_canvas_flush_target(CtCanvas canvas, CtRenderTarget target, CtPipeline pipeline) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_CANVAS_H_INCLUDED */
