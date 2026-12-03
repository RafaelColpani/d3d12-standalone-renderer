#pragma once

#include <Windows.h>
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

    void UpdateAnimation(float deltaTimeSeconds);
    void UpdateFrameStatistics(
        double elapsedSeconds,
        std::chrono::steady_clock::time_point currentTime
    );
    void UpdateWindowTitle() const;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineState;

    VertexBuffer m_triangleVertexBuffer;

    HWND m_windowHandle = nullptr;

    float m_rotationAngleRadians = 0.0f;

    std::chrono::steady_clock::time_point m_lastFrameTime{};
    std::chrono::steady_clock::time_point m_lastStatsUpdateTime{};

    double m_accumulatedFrameTimeSeconds = 0.0;
    unsigned int m_framesSinceStatsUpdate = 0;

    float m_fps = 0.0f;
    float m_averageFrameTimeMs = 0.0f;

    // Keep the context last so it waits for GPU work before other resources are released.
    D3D12Context m_context;
};
