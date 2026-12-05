struct VSIn3D
{
    float3 pos   : POSITION;
    float4 color : COLOR0;
    float2 uv    : TEXCOORD0;
};

struct VSOut
{
    float4 position : SV_Position;
    float4 color    : COLOR0;
    float2 uv       : TEXCOORD0;
};

VSOut vs_main(VSIn3D input)
{
    VSOut output;
#ifdef CETUS_VULKAN_FLIP_Y
    output.position = float4(input.pos.x, -input.pos.y, input.pos.z, 1.0);
#else
    output.position = float4(input.pos, 1.0);
#endif
    output.color = input.color;
    output.uv = input.uv;
    return output;
}

Texture2D atlas : register(t0);
SamplerState atlasSampler : register(s0);

float4 fs_main(VSOut input) : SV_Target
{
    if (input.uv.x < 0.0001 && input.uv.y < 0.0001) return input.color;
    float dist = atlas.Sample(atlasSampler, input.uv).a;
    return float4(input.color.rgb, input.color.a * dist);
}
