#include "cetus/framegraph.h"

struct CtFrameGraphImpl {
    CtRenderTarget targets[2] = { nullptr, nullptr };
    uint32_t source = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};

extern "C" {

CtResult ct_frame_graph_create(CtDevice device, CtSwapchain swapchain,
                               uint32_t width, uint32_t height, int depth,
                               CtFrameGraph* out_graph) {
    if (!out_graph) return CT_ERR_INVALID_ARGUMENT;
    *out_graph = nullptr;
    auto* graph = new CtFrameGraphImpl();
    CtResult a = ct_render_target_create_with_depth(device, swapchain, width, height, depth, &graph->targets[0]);
    CtResult b = ct_render_target_create_with_depth(device, swapchain, width, height, depth, &graph->targets[1]);
    if (a != CT_OK || b != CT_OK) {
        ct_render_target_destroy(graph->targets[0]);
        ct_render_target_destroy(graph->targets[1]);
        delete graph;
        return CT_ERR_BACKEND;
    }
    graph->width = width;
    graph->height = height;
    *out_graph = graph;
    return CT_OK;
}

void ct_frame_graph_destroy(CtFrameGraph graph) {
    if (!graph) return;
    ct_render_target_destroy(graph->targets[0]);
    ct_render_target_destroy(graph->targets[1]);
    delete graph;
}

CtRenderTarget ct_frame_graph_target(CtFrameGraph graph, CtFrameGraphTarget which) {
    if (!graph) return nullptr;
    const uint32_t index = which == CT_FRAME_GRAPH_DEST ? (1u - graph->source) : graph->source;
    return graph->targets[index];
}

CtTexture ct_frame_graph_texture(CtFrameGraph graph, CtFrameGraphTarget which) {
    return ct_render_target_texture(ct_frame_graph_target(graph, which));
}

CtResult ct_frame_graph_begin(CtFrameGraph graph, CtFrameGraphTarget which,
                              float r, float g, float b, float a) {
    return ct_render_target_begin(ct_frame_graph_target(graph, which), r, g, b, a);
}

void ct_frame_graph_end(CtFrameGraph graph, CtFrameGraphTarget which) {
    ct_render_target_end(ct_frame_graph_target(graph, which));
}

void ct_frame_graph_swap(CtFrameGraph graph) {
    if (graph) graph->source = 1u - graph->source;
}

uint32_t ct_frame_graph_width(CtFrameGraph graph) { return graph ? graph->width : 0; }
uint32_t ct_frame_graph_height(CtFrameGraph graph) { return graph ? graph->height : 0; }

} // extern "C"
