/* Original Cetus frame-graph / render-target ping-pong. */
#ifndef CETUS_FRAMEGRAPH_H_INCLUDED
#define CETUS_FRAMEGRAPH_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtFrameGraphImpl* CtFrameGraph;
typedef enum CtFrameGraphTarget {
    CT_FRAME_GRAPH_SOURCE = 0,
    CT_FRAME_GRAPH_DEST = 1
} CtFrameGraphTarget;

CT_API CtResult ct_frame_graph_create(CtDevice device, CtSwapchain swapchain,
                                      uint32_t width, uint32_t height, int depth,
                                      CtFrameGraph* out_graph);
CT_API void     ct_frame_graph_destroy(CtFrameGraph graph);
CT_API CtRenderTarget ct_frame_graph_target(CtFrameGraph graph, CtFrameGraphTarget which);
CT_API CtTexture    ct_frame_graph_texture(CtFrameGraph graph, CtFrameGraphTarget which);
CT_API CtResult     ct_frame_graph_begin(CtFrameGraph graph, CtFrameGraphTarget which,
                                         float r, float g, float b, float a);
CT_API void         ct_frame_graph_end(CtFrameGraph graph, CtFrameGraphTarget which);
CT_API void         ct_frame_graph_swap(CtFrameGraph graph);
CT_API uint32_t     ct_frame_graph_width(CtFrameGraph graph);
CT_API uint32_t     ct_frame_graph_height(CtFrameGraph graph);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_FRAMEGRAPH_H_INCLUDED */
