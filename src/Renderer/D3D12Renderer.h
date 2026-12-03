#pragma once

#include <d3d12.h>
#include <wrl/client.h>

#include <chrono>

#include "Renderer/D3D12Context.h"
#include "Renderer/Geometry/VertexBuffer.h"

class D3D12Renderer
{
public:
    D3D12Renderer() = default;
    ~D3D12Renderer() = default;

    D3D12Renderer(const D3D12Renderer&) = delete;
    D3D12Renderer& operator=(const D3D12Renderer&) = delete;

    void Initialize(HWND hwnd, UINT width, UINT height);
    void Render();

private:
    void CreateRootSignature();
    void CreatePipelineState();
    void CreateTriangleGeometry();
    void UpdateAnimation();

    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineState;

    VertexBuffer m_triangleVertexBuffer;

    float m_rotationAngleRadians = 0.0f;
    std::chrono::steady_clock::time_point m_lastFrameTime{};

    // Keep the context last: it waits for GPU work before other renderer resources are destroyed.
    D3D12Context m_context;
};
