#undef NDEBUG
#include <cetus/canvas.h>
#include <cassert>
#include <cstdio>

int main() {
    CtCanvas c = ct_canvas_create();
    assert(c != nullptr);
    assert(ct_canvas_vertex_count(c) == 0);

    ct_canvas_rect(c, 0, 0, 1, 1, 1, 1, 1, 1);          // +6
    assert(ct_canvas_vertex_count(c) == 6);
    ct_canvas_triangle(c, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1); // +3
    assert(ct_canvas_vertex_count(c) == 9);
    ct_canvas_circle(c, 0, 0, 0.5f, 1, 1, 1, 1, 16);     // +14 tri
    assert(ct_canvas_vertex_count(c) == 9 + 14 * 3);
    uint32_t before = ct_canvas_vertex_count(c);
    ct_canvas_rounded_rect(c, 0, 0, 1, 1, 0.2f, 1, 1, 1, 1, 4); // perimeter 4*(4+1)=20 -> 18 tri
    assert(ct_canvas_vertex_count(c) > before);
    before = ct_canvas_vertex_count(c);
    ct_canvas_ring(c, 0, 0, 0.2f, 0.5f, 1, 1, 1, 1, 16);  // 16 quads *2 tri *3
    assert(ct_canvas_vertex_count(c) == before + 16 * 6);
    before = ct_canvas_vertex_count(c);
    ct_canvas_line(c, -1, -1, 1, 1, 0.05f, 1, 1, 1, 1);   // 2 tri
    assert(ct_canvas_vertex_count(c) == before + 6);
    before = ct_canvas_vertex_count(c);
    ct_canvas_gradient_v(c, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0); // 2 tri
    assert(ct_canvas_vertex_count(c) == before + 6);
    float quad[8] = { -1,-1, 1,-1, 1,1, -1,1 };
    before = ct_canvas_vertex_count(c);
    ct_canvas_polygon(c, quad, 4, 1, 1, 1, 1);             // 2 tri
    assert(ct_canvas_vertex_count(c) == before + 6);
    ct_canvas_ellipse(c, 0, 0, 0.5f, 0.25f, 1, 1, 1, 1, 16);

    // flush safe with nulls (no active render)
    ct_canvas_flush(c, nullptr, nullptr);
    ct_canvas_flush_target(c, nullptr, nullptr);

    ct_canvas_clear(c);
    assert(ct_canvas_vertex_count(c) == 0);

    // transform doesn't crash
    ct_canvas_translate(c, 1, 0); ct_canvas_scale(c, 2, 2);
    ct_canvas_rect(c, 0, 0, 1, 1, 1, 1, 1, 1);
    assert(ct_canvas_vertex_count(c) == 6);
    ct_canvas_reset_transform(c);

    // null safety
    ct_canvas_rect(nullptr, 0,0,1,1,1,1,1,1);
    ct_canvas_clear(nullptr);
    assert(ct_canvas_vertex_count(nullptr) == 0);
    ct_canvas_destroy(nullptr);
    ct_canvas_destroy(c);

    std::printf("test_canvas OK\n");
    return 0;
}
