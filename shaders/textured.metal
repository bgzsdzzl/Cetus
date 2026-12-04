#include <metal_stdlib>
using namespace metal;

struct VSIn {
    float2 pos [[attribute(0)]];
    float4 color [[attribute(1)]];
    float2 uv [[attribute(2)]];
};

struct VSOut {
    float4 position [[position]];
    float4 color;
    float2 uv;
};

vertex VSOut vs_main(VSIn input [[stage_in]]) {
    VSOut o;
    o.position = float4(input.pos, 0.0, 1.0);
    o.color = input.color;
    o.uv = input.uv;
    return o;
}

fragment float4 fs_main(VSOut input [[stage_in]],
                        texture2d<float> atlas [[texture(0)]],
                        sampler atlasSampler [[sampler(0)]]) {
    float dist = atlas.sample(atlasSampler, input.uv).a;
    float w = 0.06f;
    float coverage = smoothstep(0.5f - w, 0.5f + w, dist);
    return float4(input.color.rgb, input.color.a * coverage);
}
