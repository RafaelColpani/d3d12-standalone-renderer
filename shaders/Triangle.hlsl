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

// Vertex Shader
PSInput VSMain(VSInput input)
{
    PSInput output;

    //Convert the 3D position into clip-space position.
    output.position = float4(input.position, 1.0f);

    //Pass vertex color to the next stage.
    output.color = input.color;

    return output;
}

//Pixel Shader
float4 PSMain(PSInput input) : SV_TARGET
{
    return input.color;
}