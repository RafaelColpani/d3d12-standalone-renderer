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

// Supplied by the CPU through root parameter 0 (b0).
cbuffer RotationConstants : register(b0)
{
    float angleRadians;
};

// Rotate each vertex around the Z axis and pass its color to the pixel shader.
PSInput VSMain(VSInput input)
{
    PSInput output;

    const float cosTheta = cos(angleRadians);
    const float sinTheta = sin(angleRadians);

    const float2 position = input.position.xy;

    const float2 rotatedPosition = float2(
        position.x * cosTheta - position.y * sinTheta,
        position.x * sinTheta + position.y * cosTheta
    );

    output.position = float4(
        rotatedPosition,
        input.position.z,
        1.0f
    );

    output.color = input.color;
    return output;
}

// Return the interpolated vertex color for each pixel shader invocation.
float4 PSMain(PSInput input) : SV_TARGET
{
    return input.color;
}
