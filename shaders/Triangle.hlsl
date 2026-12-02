struct VSInput
{
    float3 position : POSITION;
    float4 color    : COLOR;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float4 color    : COLOR;
};

// Transforms vertex input into clip-space output and forwards vertex color.
PSInput VSMain(VSInput input)
{
    PSInput output;
    output.position = float4(input.position, 1.0f);
    output.color = input.color;
    return output;
}

// Returns the interpolated color for each pixel shader invocation.
float4 PSMain(PSInput input) : SV_TARGET
{
    return input.color;
}
