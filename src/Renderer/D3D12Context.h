#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <array>

// Owns the Direct3D 12 device, presentation resources, and frame synchronization.
class D3D12Context
{
public:
    static constexpr UINT kFrameCount = 2;

    D3D12Context() = default;
    ~D3D12Context();

    D3D12Context(const D3D12Context&) = delete;
    D3D12Context& operator=(const D3D12Context&) = delete;

    void Initialize(HWND hwnd, UINT width, UINT height);
    void BeginFrame(const float clearColor[4]);
    void EndFrame();

    [[nodiscard]] DXGI_SWAP_CHAIN_DESC1 GetSwapChainDescription() const;

    [[nodiscard]] ID3D12Device* GetDevice() const noexcept
    {
        return m_device.Get();
    }

    [[nodiscard]] ID3D12GraphicsCommandList* GetCommandList() const noexcept
    {
        return m_commandList.Get();
    }

private:
    void CreateDevice();
    void CreateCommandQueue();
    void CreateSwapChain(HWND hwnd);
    void CreateRenderTargets();
    void CreateCommandAllocators();
    void CreateCommandList();
    void CreateSynchronization();

    void WaitForFrame(UINT frameIndex);
    void WaitForFenceValue(UINT64 fenceValue);
    void WaitForGpu();

    UINT m_width = 0;
    UINT m_height = 0;
    UINT m_currentFrameIndex = 0;
    UINT m_rtvDescriptorSize = 0;

    Microsoft::WRL::ComPtr<ID3D12Device> m_device;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;
    std::array<Microsoft::WRL::ComPtr<ID3D12CommandAllocator>, kFrameCount> m_commandAllocators;

    Microsoft::WRL::ComPtr<IDXGIFactory4> m_factory;
    Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;

    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
    std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, kFrameCount> m_renderTargets;

    Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
    std::array<UINT64, kFrameCount> m_frameFenceValues{};
    UINT64 m_fenceValue = 0;
    HANDLE m_fenceEvent = nullptr;

    D3D12_VIEWPORT m_viewport{};
    D3D12_RECT m_scissorRect{};
};
