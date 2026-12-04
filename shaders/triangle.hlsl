// Vertex + color shader used by both the triangle and the UI rectangles.
struct VSIn
{
    float2 pos   : POSITION;
    float4 color : COLOR0;
};

struct VSOut
{
    float4 position : SV_Position;
    float4 color    : COLOR0;
};

VSOut vs_main(VSIn input)
{
    VSOut output;
    output.position = float4(input.pos, 0.0, 1.0);
#ifdef CETUS_VULKAN_FLIP_Y
    output.position.y = -output.position.y;
#endif
    output.color = input.color;
    return output;
}

float4 fs_main(VSOut input) : SV_Target
{
    return input.color;
}
