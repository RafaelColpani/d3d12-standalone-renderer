#include "Renderer/D3D12Context.h"

#include "Core/D3D12Utils.h"

#include <d3d12sdklayers.h>

#include <limits>
#include <stdexcept>

D3D12Context::~D3D12Context()
{
    try
    {
        WaitForGpu();
    }
    catch (...)
    {
        // Destructors must not propagate exceptions.
        OutputDebugStringA("Failed to wait for the GPU during context shutdown.\n");
    }

    if (m_fenceEvent != nullptr)
    {
        CloseHandle(m_fenceEvent);
        m_fenceEvent = nullptr;
    }
}

#pragma region Initialization

void D3D12Context::Initialize(HWND hwnd, UINT width, UINT height)
{
    if (hwnd == nullptr || width == 0 || height == 0)
    {
        throw std::invalid_argument("Invalid D3D12 context initialization parameters.");
    }

    m_width = width;
    m_height = height;

    CreateDevice();
    CreateCommandQueue();
    CreateSwapChain(hwnd);
    CreateRenderTargets();
    CreateCommandAllocators();
    CreateCommandList();
    CreateSynchronization();

    // Map normalized device coordinates to the full client area.
    m_viewport = {
        0.0f,
        0.0f,
        static_cast<float>(m_width),
        static_cast<float>(m_height),
        0.0f,
        1.0f
    };

    m_scissorRect = {
        0,
        0,
        static_cast<LONG>(m_width),
        static_cast<LONG>(m_height)
    };
}

void D3D12Context::CreateDevice()
{
#if defined(_DEBUG)
    // The debug layer must be enabled before creating the D3D12 device.
    Microsoft::WRL::ComPtr<ID3D12Debug> debugController;

    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
    {
        debugController->EnableDebugLayer();
    }
#endif

    d3d12::utils::ThrowIfFailed(
        D3D12CreateDevice(
            nullptr,
            D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(&m_device)
        ),
        "Create Direct3D 12 Device"
    );
}

void D3D12Context::CreateCommandQueue()
{
    D3D12_COMMAND_QUEUE_DESC queueDesc{};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

    d3d12::utils::ThrowIfFailed(
        m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_commandQueue)),
        "Create Command Queue"
    );
}

void D3D12Context::CreateSwapChain(HWND hwnd)
{
    d3d12::utils::ThrowIfFailed(
        CreateDXGIFactory2(0, IID_PPV_ARGS(&m_factory)),
        "Create DXGI Factory"
    );

    DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};
    swapChainDesc.Width = m_width;
    swapChainDesc.Height = m_height;
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.BufferCount = kFrameCount;
    swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;

    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;

    d3d12::utils::ThrowIfFailed(
        m_factory->CreateSwapChainForHwnd(
            m_commandQueue.Get(),
            hwnd,
            &swapChainDesc,
            nullptr,
            nullptr,
            &swapChain
        ),
        "Create Swap Chain"
    );

    d3d12::utils::ThrowIfFailed(
        m_factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER),
        "Set Window Association"
    );

    d3d12::utils::ThrowIfFailed(
        swapChain.As(&m_swapChain),
        "Query Swap Chain 3 Interface"
    );
}

DXGI_SWAP_CHAIN_DESC1 D3D12Context::GetSwapChainDescription() const
{
    if (m_swapChain == nullptr)
    {
        throw std::logic_error("Swap chain is not initialized.");
    }

    DXGI_SWAP_CHAIN_DESC1 description{};
    d3d12::utils::ThrowIfFailed(
        m_swapChain->GetDesc1(&description),
        "Get Swap Chain Description"
    );

    return description;
}

void D3D12Context::CreateRenderTargets()
{
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
    heapDesc.NumDescriptors = kFrameCount;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;

    d3d12::utils::ThrowIfFailed(
        m_device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_rtvHeap)),
        "Create RTV Descriptor Heap"
    );

    m_rtvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV
    );

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle =
        m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

    for (UINT frameIndex = 0; frameIndex < kFrameCount; ++frameIndex)
    {
        d3d12::utils::ThrowIfFailed(
            m_swapChain->GetBuffer(
                frameIndex,
                IID_PPV_ARGS(&m_renderTargets[frameIndex])
            ),
            "Get Swap Chain Back Buffer"
        );

        m_device->CreateRenderTargetView(
            m_renderTargets[frameIndex].Get(),
            nullptr,
            rtvHandle
        );

        rtvHandle.ptr += m_rtvDescriptorSize;
    }
}

void D3D12Context::CreateCommandAllocators()
{
    for (UINT frameIndex = 0; frameIndex < kFrameCount; ++frameIndex)
    {
        d3d12::utils::ThrowIfFailed(
            m_device->CreateCommandAllocator(
                D3D12_COMMAND_LIST_TYPE_DIRECT,
                IID_PPV_ARGS(&m_commandAllocators[frameIndex])
            ),
            "Create Command Allocator"
        );
    }
}

void D3D12Context::CreateCommandList()
{
    d3d12::utils::ThrowIfFailed(
        m_device->CreateCommandList(
            0,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            m_commandAllocators[0].Get(),
            nullptr,
            IID_PPV_ARGS(&m_commandList)
        ),
        "Create Graphics Command List"
    );

    // Command lists are created in the recording state; close before the first Reset.
    d3d12::utils::ThrowIfFailed(
        m_commandList->Close(),
        "Close Initial Command List"
    );
}

void D3D12Context::CreateSynchronization()
{
    d3d12::utils::ThrowIfFailed(
        m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)),
        "Create GPU Fence"
    );

    m_fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    if (m_fenceEvent == nullptr)
    {
        d3d12::utils::ThrowIfFailed(
            HRESULT_FROM_WIN32(GetLastError()),
            "Create Fence Event"
        );
    }
}

#pragma endregion

#pragma region FrameLifecycle

void D3D12Context::BeginFrame(const float clearColor[4])
{
    if (m_commandList == nullptr || clearColor == nullptr)
    {
        throw std::logic_error("D3D12 context is not initialized.");
    }

    m_currentFrameIndex = m_swapChain->GetCurrentBackBufferIndex();
    WaitForFrame(m_currentFrameIndex);

    d3d12::utils::ThrowIfFailed(
        m_commandAllocators[m_currentFrameIndex]->Reset(),
        "Reset Command Allocator"
    );

    d3d12::utils::ThrowIfFailed(
        m_commandList->Reset(m_commandAllocators[m_currentFrameIndex].Get(), nullptr),
        "Reset Graphics Command List"
    );

    // Transition the current back buffer from presentation to render-target state.
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = m_renderTargets[m_currentFrameIndex].Get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    m_commandList->ResourceBarrier(1, &barrier);

    m_commandList->RSSetViewports(1, &m_viewport);
    m_commandList->RSSetScissorRects(1, &m_scissorRect);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle =
        m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtvHandle.ptr += static_cast<SIZE_T>(m_currentFrameIndex) * m_rtvDescriptorSize;

    m_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
    m_commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
}

void D3D12Context::EndFrame()
{
    // Return the back buffer to the state required by Present().
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = m_renderTargets[m_currentFrameIndex].Get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    m_commandList->ResourceBarrier(1, &barrier);

    d3d12::utils::ThrowIfFailed(
        m_commandList->Close(),
        "Close Graphics Command List"
    );

    ID3D12CommandList* commandLists[] = { m_commandList.Get() };
    m_commandQueue->ExecuteCommandLists(1, commandLists);

    d3d12::utils::ThrowIfFailed(
        m_swapChain->Present(1, 0),
        "Present Back Buffer"
    );

    // Signal after this frame's commands so its allocator can be safely reused.
    const UINT64 fenceValue = ++m_fenceValue;

    d3d12::utils::ThrowIfFailed(
        m_commandQueue->Signal(m_fence.Get(), fenceValue),
        "Signal Frame Fence"
    );

    m_frameFenceValues[m_currentFrameIndex] = fenceValue;
}

#pragma endregion

#pragma region Synchronization

void D3D12Context::WaitForFrame(UINT frameIndex)
{
    WaitForFenceValue(m_frameFenceValues[frameIndex]);
}

void D3D12Context::WaitForFenceValue(UINT64 fenceValue)
{
    if (fenceValue == 0)
    {
        return;
    }

    const UINT64 completedValue = m_fence->GetCompletedValue();

    if (completedValue == std::numeric_limits<UINT64>::max())
    {
        const HRESULT removalReason = m_device->GetDeviceRemovedReason();
        d3d12::utils::ThrowIfFailed(removalReason, "Get Device Removed Reason");
        throw std::runtime_error("The Direct3D 12 device was removed.");
    }

    if (completedValue >= fenceValue)
    {
        return;
    }

    d3d12::utils::ThrowIfFailed(
        m_fence->SetEventOnCompletion(fenceValue, m_fenceEvent),
        "Set Fence Completion Event"
    );

    const DWORD waitResult = WaitForSingleObject(m_fenceEvent, INFINITE);
    if (waitResult != WAIT_OBJECT_0)
    {
        throw std::runtime_error("GPU fence wait failed.");
    }
}

void D3D12Context::WaitForGpu()
{
    if (m_commandQueue == nullptr || m_fence == nullptr || m_fenceEvent == nullptr)
    {
        return;
    }

    const UINT64 fenceValue = ++m_fenceValue;

    d3d12::utils::ThrowIfFailed(
        m_commandQueue->Signal(m_fence.Get(), fenceValue),
        "Signal GPU Fence During Shutdown"
    );

    WaitForFenceValue(fenceValue);
}

#pragma endregion
