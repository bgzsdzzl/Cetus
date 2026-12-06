// Textured shader for font atlas / sprites.
struct VSIn
{
    float2 pos   : POSITION;
    float4 color : COLOR0;
    float2 uv    : TEXCOORD0;
};

struct VSOut
{
    float4 position : SV_Position;
    float4 color    : COLOR0;
    float2 uv       : TEXCOORD0;
};

VSOut vs_main(VSIn input)
{
    VSOut output;
    output.position = float4(input.pos, 0.0, 1.0);
#ifdef CETUS_VULKAN_FLIP_Y
    output.position.y = -output.position.y;
#endif
    output.color = input.color;
    output.uv = input.uv;
    return output;
}

Texture2D atlas : register(t0);
SamplerState atlasSampler : register(s0);

float4 fs_main(VSOut input) : SV_Target
{
    // UV (0,0) marks untextured rectangles: use vertex color directly.
    if (input.uv.x < 0.0001 && input.uv.y < 0.0001) return input.color;
    float dist = atlas.Sample(atlasSampler, input.uv).a;
#ifndef CETUS_SDF_SMOOTHING
#define CETUS_SDF_SMOOTHING 0.5f
#endif
    // sharper SDF edges: narrower AA band, lower floor
    float w = max(fwidth(dist) * CETUS_SDF_SMOOTHING, 0.001f);
    float coverage = smoothstep(0.5f - w, 0.5f + w, dist);
    return float4(input.color.rgb, input.color.a * coverage);
}
