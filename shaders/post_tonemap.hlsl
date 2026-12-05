struct VSIn { float2 pos : POSITION; float4 color : COLOR0; float2 uv : TEXCOORD0; };
struct VSOut { float4 position : SV_Position; float4 color : COLOR0; float2 uv : TEXCOORD0; };
VSOut vs_main(VSIn input) {
    VSOut output;
    output.position = float4(input.pos, 0.0, 1.0);
#ifdef CETUS_VULKAN_FLIP_Y
    output.position.y = -output.position.y;
#endif
    output.color = input.color;
    output.uv = input.uv;
    return output;
}
Texture2D source : register(t0);
SamplerState sourceSampler : register(s0);
float4 fs_main(VSOut input) : SV_Target {
    float4 c = source.Sample(sourceSampler, input.uv);
    float3 mapped = c.rgb / (c.rgb + float3(1.0, 1.0, 1.0));
    mapped = pow(mapped, float3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));
    return float4(saturate(mapped), c.a);
}
