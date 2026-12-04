#include <metal_stdlib>
using namespace metal;

struct VSIn {
    float2 pos [[attribute(0)]];
    float4 color [[attribute(1)]];
};

struct VSOut {
    float4 position [[position]];
    float4 color;
};

vertex VSOut vs_main(VSIn input [[stage_in]]) {
    VSOut o;
    o.position = float4(input.pos, 0.0, 1.0);
    o.color = input.color;
    return o;
}

fragment float4 fs_main(VSOut input [[stage_in]]) {
    return input.color;
}
