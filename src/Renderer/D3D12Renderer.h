#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <array>

#include "Renderer/D3D12Pipeline.h"
#include "Renderer/Geometry/TriangleGeometry.h"

class D3D12Renderer
{
public:
    static constexpr UINT kFrameCount = 2;

    D3D12Renderer() = default;
    ~D3D12Renderer();

    D3D12Renderer(const D3D12Renderer&) = delete;
    D3D12Renderer& operator=(const D3D12Renderer&) = delete;

    void Initialize(HWND hwnd, UINT width, UINT height);
    void Render();

private:
    // Device and presentation setup.
    void CreateDevice();
    void CreateCommandQueue();
    void CreateSwapChain(HWND hwnd);
    void CreateRenderTargets();

    // Command submission setup.
    void CreateCommandAllocators();
    void CreateCommandList();
    void CreateSynchronization();

    // Frame rendering.
    void PopulateCommandList(UINT frameIndex);

    // GPU synchronization.
    void WaitForFrame(UINT frameIndex);
    void WaitForFenceValue(UINT64 fenceValue);
    void WaitForGpu();

    UINT m_width = 0;
    UINT m_height = 0;

    // Core Direct3D 12 objects.
    Microsoft::WRL::ComPtr<ID3D12Device> m_device;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;

    std::array<
        Microsoft::WRL::ComPtr<ID3D12CommandAllocator>,
        kFrameCount
    > m_commandAllocators;

    // DXGI presentation objects.
    Microsoft::WRL::ComPtr<IDXGIFactory4> m_factory;
    Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;

    // Back buffers and their RTV descriptors.
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;

    std::array<
        Microsoft::WRL::ComPtr<ID3D12Resource>,
        kFrameCount
    > m_renderTargets;

    UINT m_rtvDescriptorSize = 0;

    // Rendering modules.
    D3D12Pipeline m_pipeline;
    TriangleGeometry m_triangle;

    // Fence values track when each frame allocator can be reused.
    Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
    std::array<UINT64, kFrameCount> m_frameFenceValues{};
    UINT64 m_fenceValue = 0;
    HANDLE m_fenceEvent = nullptr;

    // Rasterization area for the current window size.
    D3D12_VIEWPORT m_viewport{};
    D3D12_RECT m_scissorRect{};
};
