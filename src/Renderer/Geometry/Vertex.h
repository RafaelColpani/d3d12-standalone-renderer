#pragma once

// Vertex layout shared by the CPU geometry data and the HLSL input layout.
struct Vertex
{
    float position[3];
    float color[4];
};

static_assert(sizeof(Vertex) == sizeof(float) * 7);
