#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>

#include <wrl/client.h>

#include <array>
#include <cstdint>

class D3D12Renderer
{
    public:
        static constexpr UINT FrameCount = 2;

        D3D12Renderer() = default;
        ~D3D12Renderer();

        D3D12Renderer(const D3D12Renderer &) = delete;
        D3D12Renderer &operator=(const D3D12Renderer &) = delete;

        void Initialize(
            HWND hwnd,
            UINT width,
            UINT height);

        void Render();

    private:
        void CreateCommandQueue();
        void CreateSwapChain(HWND hwnd);
        void CreateRenderTargets();
        void CreateCommandAllocators();
        void CreateCommandList();
        void CreateSynchronization();

        void PopulateCommandList(UINT frameIndex);

        void WaitForFrame(UINT frameIndex);
        void WaitForGpu();

        static void CheckHR(
            HRESULT result,
            const char *operation);

        UINT m_width = 0;
        UINT m_height = 0;

        // Direct3D 12 objects.
        Microsoft::WRL::ComPtr<ID3D12Device> m_device;
        Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;
        Microsoft::WRL::ComPtr<IDXGIFactory4> m_factory;
        Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;
        
        // Render targets.
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;

        std::array<
            Microsoft::WRL::ComPtr<ID3D12Resource>,
            FrameCount>
            m_renderTargets;

        UINT m_rtvDescriptorSize = 0;

        // Frame resources.
        std::array<
            Microsoft::WRL::ComPtr<ID3D12CommandAllocator>,
            FrameCount>
            m_commandAllocators;

        // Synchronization.
        Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;

        std::array<UINT64, FrameCount> m_frameFenceValues{};

        UINT64 m_fenceValue = 0;
        HANDLE m_fenceEvent = nullptr;

        // Rendering configuration.
        D3D12_VIEWPORT m_viewport{};
        D3D12_RECT m_scissorRect{};
};