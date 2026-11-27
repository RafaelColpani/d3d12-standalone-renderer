
#include "D3D12Renderer.h"
#include "BuildConfig.h"

#include <d3d12sdklayers.h>

#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    // --------------------------------------------------
    // Vertex Structure
    // --------------------------------------------------

    struct Vertex
    {
        float position[3];
        float color[4];
    };

    // --------------------------------------------------
    // Triangle Geometry
    // --------------------------------------------------

    constexpr Vertex TriangleVertices[] =
    {
        {
            {  0.0f,  0.60f, 0.0f },
            {  1.0f,  0.0f, 0.0f, 1.0f }
        },

        {
            {  0.60f, -0.50f, 0.0f },
            {  0.0f,  1.0f, 0.0f, 1.0f }
        },

        {
            { -0.60f, -0.50f, 0.0f },
            {  0.0f,  0.0f, 1.0f, 1.0f }
        }
    };

    // --------------------------------------------------
    // Load Compiled Shader
    // --------------------------------------------------

    std::vector<std::uint8_t> LoadShaderBytecode(
        const std::filesystem::path& path
    )
    {
        std::ifstream file(
            path,
            std::ios::binary | std::ios::ate
        );

        if (!file)
        {
            throw std::runtime_error(
                "Failed to open shader: " + path.string()
            );
        }

        const std::streamsize fileSize = file.tellg();

        if (fileSize <= 0)
        {
            throw std::runtime_error(
                "Shader file is empty: " + path.string()
            );
        }

        std::vector<std::uint8_t> bytecode(
            static_cast<std::size_t>(fileSize)
        );

        file.seekg(0, std::ios::beg);

        if (!file.read(
            reinterpret_cast<char*>(bytecode.data()),
            fileSize
        ))
        {
            throw std::runtime_error(
                "Failed to read shader: " + path.string()
            );
        }

        return bytecode;
    }
}

// ==================================================
// Destructor
// ==================================================

D3D12Renderer::~D3D12Renderer()
{
    try
    {
        WaitForGpu();
    }
    catch (...)
    {
        // Avoid throwing from the destructor.
    }

    if (m_fenceEvent != nullptr)
    {
        CloseHandle(m_fenceEvent);
        m_fenceEvent = nullptr;
    }
}

// ==================================================
// HRESULT Validation
// ==================================================

void D3D12Renderer::CheckHR(
    HRESULT result,
    const char* operation
)
{
    if (FAILED(result))
    {
        std::ostringstream message;

        message
            << operation
            << " failed. HRESULT = 0x"
            << std::hex
            << std::uppercase
            << static_cast<unsigned long>(result);

        throw std::runtime_error(message.str());
    }
}

// ==================================================
// Initialization
// ==================================================

void D3D12Renderer::Initialize(
    HWND hwnd,
    UINT width,
    UINT height
)
{
    if (hwnd == nullptr)
    {
        throw std::runtime_error(
            "Invalid window handle."
        );
    }

    m_width = width;
    m_height = height;

#if defined(_DEBUG)

    Microsoft::WRL::ComPtr<ID3D12Debug> debugController;

    if (SUCCEEDED(
        D3D12GetDebugInterface(
            IID_PPV_ARGS(&debugController)
        )
    ))
    {
        debugController->EnableDebugLayer();
    }

#endif

    // Create Direct3D 12 Device.
    CheckHR(
        D3D12CreateDevice(
            nullptr,
            D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(&m_device)
        ),
        "D3D12CreateDevice"
    );

    // Initialize rendering infrastructure.
    CreateCommandQueue();

    CreateSwapChain(hwnd);

    CreateRenderTargets();

    CreateCommandAllocators();

    // Initialize graphics pipeline.
    CreateRootSignature();

    CreatePipelineState();

    // Load geometry.
    CreateVertexBuffer();

    // Create command infrastructure.
    CreateCommandList();

    CreateSynchronization();

    // Configure viewport.
    m_viewport.TopLeftX = 0.0f;
    m_viewport.TopLeftY = 0.0f;

    m_viewport.Width =
        static_cast<float>(m_width);

    m_viewport.Height =
        static_cast<float>(m_height);

    m_viewport.MinDepth = 0.0f;
    m_viewport.MaxDepth = 1.0f;

    // Configure scissor rectangle.
    m_scissorRect.left = 0;
    m_scissorRect.top = 0;

    m_scissorRect.right =
        static_cast<LONG>(m_width);

    m_scissorRect.bottom =
        static_cast<LONG>(m_height);
}

// ==================================================
// Command Queue
// ==================================================

void D3D12Renderer::CreateCommandQueue()
{
    D3D12_COMMAND_QUEUE_DESC queueDesc{};

    queueDesc.Type =
        D3D12_COMMAND_LIST_TYPE_DIRECT;

    queueDesc.Priority =
        D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;

    queueDesc.Flags =
        D3D12_COMMAND_QUEUE_FLAG_NONE;

    queueDesc.NodeMask = 0;

    CheckHR(
        m_device->CreateCommandQueue(
            &queueDesc,
            IID_PPV_ARGS(&m_commandQueue)
        ),
        "CreateCommandQueue"
    );
}

// ==================================================
// Swap Chain
// ==================================================

void D3D12Renderer::CreateSwapChain(HWND hwnd)
{
    CheckHR(
        CreateDXGIFactory2(
            0,
            IID_PPV_ARGS(&m_factory)
        ),
        "CreateDXGIFactory2"
    );

    DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};

    swapChainDesc.Width = m_width;
    swapChainDesc.Height = m_height;

    swapChainDesc.Format =
        DXGI_FORMAT_R8G8B8A8_UNORM;

    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.SampleDesc.Quality = 0;

    swapChainDesc.BufferUsage =
        DXGI_USAGE_RENDER_TARGET_OUTPUT;

    swapChainDesc.BufferCount = FrameCount;

    swapChainDesc.Scaling =
        DXGI_SCALING_STRETCH;

    swapChainDesc.SwapEffect =
        DXGI_SWAP_EFFECT_FLIP_DISCARD;

    swapChainDesc.AlphaMode =
        DXGI_ALPHA_MODE_UNSPECIFIED;

    swapChainDesc.Flags = 0;

    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;

    CheckHR(
        m_factory->CreateSwapChainForHwnd(
            m_commandQueue.Get(),
            hwnd,
            &swapChainDesc,
            nullptr,
            nullptr,
            &swapChain
        ),
        "CreateSwapChainForHwnd"
    );

    CheckHR(
        m_factory->MakeWindowAssociation(
            hwnd,
            DXGI_MWA_NO_ALT_ENTER
        ),
        "MakeWindowAssociation"
    );

    CheckHR(
        swapChain.As(&m_swapChain),
        "Query IDXGISwapChain3"
    );
}

// ==================================================
// Render Targets
// ==================================================

void D3D12Renderer::CreateRenderTargets()
{
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};

    heapDesc.NumDescriptors = FrameCount;

    heapDesc.Type =
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV;

    heapDesc.Flags =
        D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    CheckHR(
        m_device->CreateDescriptorHeap(
            &heapDesc,
            IID_PPV_ARGS(&m_rtvHeap)
        ),
        "CreateDescriptorHeap"
    );

    m_rtvDescriptorSize =
        m_device->GetDescriptorHandleIncrementSize(
            D3D12_DESCRIPTOR_HEAP_TYPE_RTV
        );

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle =
        m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

    for (UINT i = 0; i < FrameCount; ++i)
    {
        CheckHR(
            m_swapChain->GetBuffer(
                i,
                IID_PPV_ARGS(&m_renderTargets[i])
            ),
            "GetBuffer"
        );

        m_device->CreateRenderTargetView(
            m_renderTargets[i].Get(),
            nullptr,
            rtvHandle
        );

        rtvHandle.ptr += m_rtvDescriptorSize;
    }
}

// ==================================================
// Command Allocators
// ==================================================

void D3D12Renderer::CreateCommandAllocators()
{
    for (UINT i = 0; i < FrameCount; ++i)
    {
        CheckHR(
            m_device->CreateCommandAllocator(
                D3D12_COMMAND_LIST_TYPE_DIRECT,
                IID_PPV_ARGS(&m_commandAllocators[i])
            ),
            "CreateCommandAllocator"
        );
    }
}

// ==================================================
// Root Signature
// ==================================================

void D3D12Renderer::CreateRootSignature()
{
    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};

    rootSignatureDesc.NumParameters = 0;
    rootSignatureDesc.pParameters = nullptr;

    rootSignatureDesc.NumStaticSamplers = 0;
    rootSignatureDesc.pStaticSamplers = nullptr;

    rootSignatureDesc.Flags =
        D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    Microsoft::WRL::ComPtr<ID3DBlob> signature;

    Microsoft::WRL::ComPtr<ID3DBlob> error;

    const HRESULT result = D3D12SerializeRootSignature(
        &rootSignatureDesc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &signature,
        &error
    );

    if (FAILED(result) && error)
    {
        OutputDebugStringA(
            static_cast<const char*>(error->GetBufferPointer())
        );
    }

    CheckHR(
        result,
        "D3D12SerializeRootSignature"
    );

    CheckHR(
        m_device->CreateRootSignature(
            0,
            signature->GetBufferPointer(),
            signature->GetBufferSize(),
            IID_PPV_ARGS(&m_rootSignature)
        ),
        "CreateRootSignature"
    );
}

// ==================================================
// Graphics Pipeline State
// ==================================================

void D3D12Renderer::CreatePipelineState()
{
    const std::filesystem::path shaderDirectory =
        D3D12_SHADER_DIR;

    // Load compiled HLSL bytecode.
    const auto vertexShader = LoadShaderBytecode(
        shaderDirectory / L"TriangleVS.dxil"
    );

    const auto pixelShader = LoadShaderBytecode(
        shaderDirectory / L"TrianglePS.dxil"
    );

    // Define the vertex input layout.
    const D3D12_INPUT_ELEMENT_DESC inputElements[] =
    {
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            static_cast<UINT>(offsetof(Vertex, position)),
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0
        },

        {
            "COLOR",
            0,
            DXGI_FORMAT_R32G32B32A32_FLOAT,
            0,
            static_cast<UINT>(offsetof(Vertex, color)),
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0
        }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};

    // Input layout.
    psoDesc.InputLayout =
    {
        inputElements,
        _countof(inputElements)
    };

    // Root signature.
    psoDesc.pRootSignature = m_rootSignature.Get();

    // Shader bytecode.
    psoDesc.VS =
    {
        vertexShader.data(),
        vertexShader.size()
    };

    psoDesc.PS =
    {
        pixelShader.data(),
        pixelShader.size()
    };

    // --------------------------------------------------
    // Blend State
    // --------------------------------------------------

    D3D12_RENDER_TARGET_BLEND_DESC blendDesc{};

    blendDesc.BlendEnable = FALSE;
    blendDesc.LogicOpEnable = FALSE;

    blendDesc.SrcBlend = D3D12_BLEND_ONE;
    blendDesc.DestBlend = D3D12_BLEND_ZERO;
    blendDesc.BlendOp = D3D12_BLEND_OP_ADD;

    blendDesc.SrcBlendAlpha = D3D12_BLEND_ONE;
    blendDesc.DestBlendAlpha = D3D12_BLEND_ZERO;
    blendDesc.BlendOpAlpha = D3D12_BLEND_OP_ADD;

    blendDesc.LogicOp = D3D12_LOGIC_OP_NOOP;

    blendDesc.RenderTargetWriteMask =
        D3D12_COLOR_WRITE_ENABLE_ALL;

    psoDesc.BlendState.AlphaToCoverageEnable = FALSE;
    psoDesc.BlendState.IndependentBlendEnable = FALSE;

    psoDesc.BlendState.RenderTarget[0] = blendDesc;

    // --------------------------------------------------
    // Rasterizer State
    // --------------------------------------------------

    auto& rasterizer = psoDesc.RasterizerState;

    rasterizer.FillMode =
        D3D12_FILL_MODE_SOLID;

    rasterizer.CullMode =
        D3D12_CULL_MODE_NONE;

    rasterizer.FrontCounterClockwise = FALSE;

    rasterizer.DepthBias =
        D3D12_DEFAULT_DEPTH_BIAS;

    rasterizer.DepthBiasClamp =
        D3D12_DEFAULT_DEPTH_BIAS_CLAMP;

    rasterizer.SlopeScaledDepthBias =
        D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;

    rasterizer.DepthClipEnable = TRUE;

    rasterizer.MultisampleEnable = FALSE;

    rasterizer.AntialiasedLineEnable = FALSE;

    rasterizer.ForcedSampleCount = 0;

    rasterizer.ConservativeRaster =
        D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;

    // --------------------------------------------------
    // Depth and Stencil
    // --------------------------------------------------

    auto& depthStencil = psoDesc.DepthStencilState;

    depthStencil.DepthEnable = FALSE;

    depthStencil.DepthWriteMask =
        D3D12_DEPTH_WRITE_MASK_ZERO;

    depthStencil.DepthFunc =
        D3D12_COMPARISON_FUNC_LESS;

    depthStencil.StencilEnable = FALSE;

    depthStencil.StencilReadMask =
        D3D12_DEFAULT_STENCIL_READ_MASK;

    depthStencil.StencilWriteMask =
        D3D12_DEFAULT_STENCIL_WRITE_MASK;

    D3D12_DEPTH_STENCILOP_DESC defaultStencilOp{};

    defaultStencilOp.StencilFailOp =
        D3D12_STENCIL_OP_KEEP;

    defaultStencilOp.StencilDepthFailOp =
        D3D12_STENCIL_OP_KEEP;

    defaultStencilOp.StencilPassOp =
        D3D12_STENCIL_OP_KEEP;

    defaultStencilOp.StencilFunc =
        D3D12_COMPARISON_FUNC_ALWAYS;

    depthStencil.FrontFace = defaultStencilOp;
    depthStencil.BackFace = defaultStencilOp;

    // --------------------------------------------------
    // Pipeline Configuration
    // --------------------------------------------------

    psoDesc.SampleMask = 0xFFFFFFFFu;

    psoDesc.PrimitiveTopologyType =
        D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    psoDesc.NumRenderTargets = 1;

    psoDesc.RTVFormats[0] =
        DXGI_FORMAT_R8G8B8A8_UNORM;

    psoDesc.DSVFormat =
        DXGI_FORMAT_UNKNOWN;

    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleDesc.Quality = 0;

    // Create the Graphics Pipeline State Object.
    CheckHR(
        m_device->CreateGraphicsPipelineState(
            &psoDesc,
            IID_PPV_ARGS(&m_pipelineState)
        ),
        "CreateGraphicsPipelineState"
    );
}

// ==================================================
// Vertex Buffer
// ==================================================

void D3D12Renderer::CreateVertexBuffer()
{
    const UINT64 bufferSize = sizeof(TriangleVertices);

    // Define upload heap properties.
    D3D12_HEAP_PROPERTIES heapProperties{};

    heapProperties.Type =
        D3D12_HEAP_TYPE_UPLOAD;

    heapProperties.CPUPageProperty =
        D3D12_CPU_PAGE_PROPERTY_UNKNOWN;

    heapProperties.MemoryPoolPreference =
        D3D12_MEMORY_POOL_UNKNOWN;

    heapProperties.CreationNodeMask = 1;
    heapProperties.VisibleNodeMask = 1;

    // Define buffer resource.
    D3D12_RESOURCE_DESC bufferDesc{};

    bufferDesc.Dimension =
        D3D12_RESOURCE_DIMENSION_BUFFER;

    bufferDesc.Alignment = 0;

    bufferDesc.Width = bufferSize;

    bufferDesc.Height = 1;

    bufferDesc.DepthOrArraySize = 1;

    bufferDesc.MipLevels = 1;

    bufferDesc.Format =
        DXGI_FORMAT_UNKNOWN;

    bufferDesc.SampleDesc.Count = 1;
    bufferDesc.SampleDesc.Quality = 0;

    bufferDesc.Layout =
        D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    bufferDesc.Flags =
        D3D12_RESOURCE_FLAG_NONE;

    // Create GPU resource.
    CheckHR(
        m_device->CreateCommittedResource(
            &heapProperties,
            D3D12_HEAP_FLAG_NONE,
            &bufferDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&m_vertexBuffer)
        ),
        "CreateVertexBuffer"
    );

    // Map resource into CPU-accessible memory.
    D3D12_RANGE readRange{ 0, 0 };

    void* mappedData = nullptr;

    CheckHR(
        m_vertexBuffer->Map(
            0,
            &readRange,
            &mappedData
        ),
        "VertexBuffer Map"
    );

    // Copy vertex data.
    std::memcpy(
        mappedData,
        TriangleVertices,
        sizeof(TriangleVertices)
    );

    // Unmap resource.
    m_vertexBuffer->Unmap(0, nullptr);

    // Describe the vertex buffer for the Input Assembler.
    m_vertexBufferView.BufferLocation =
        m_vertexBuffer->GetGPUVirtualAddress();

    m_vertexBufferView.SizeInBytes =
        static_cast<UINT>(bufferSize);

    m_vertexBufferView.StrideInBytes =
        static_cast<UINT>(sizeof(Vertex));
}

// ==================================================
// Command List
// ==================================================

void D3D12Renderer::CreateCommandList()
{
    CheckHR(
        m_device->CreateCommandList(
            0,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            m_commandAllocators[0].Get(),
            nullptr,
            IID_PPV_ARGS(&m_commandList)
        ),
        "CreateCommandList"
    );

    CheckHR(
        m_commandList->Close(),
        "Initial CommandList Close"
    );
}

// ==================================================
// GPU Synchronization
// ==================================================

void D3D12Renderer::CreateSynchronization()
{
    CheckHR(
        m_device->CreateFence(
            0,
            D3D12_FENCE_FLAG_NONE,
            IID_PPV_ARGS(&m_fence)
        ),
        "CreateFence"
    );

    m_fenceEvent = CreateEventW(
        nullptr,
        FALSE,
        FALSE,
        nullptr
    );

    if (m_fenceEvent == nullptr)
    {
        CheckHR(
            HRESULT_FROM_WIN32(GetLastError()),
            "CreateEvent"
        );
    }
}

void D3D12Renderer::WaitForFrame(UINT frameIndex)
{
    const UINT64 fenceValue =
        m_frameFenceValues[frameIndex];

    if (fenceValue == 0)
    {
        return;
    }

    if (m_fence->GetCompletedValue() < fenceValue)
    {
        CheckHR(
            m_fence->SetEventOnCompletion(
                fenceValue,
                m_fenceEvent
            ),
            "SetEventOnCompletion"
        );

        const DWORD result = WaitForSingleObject(
            m_fenceEvent,
            INFINITE
        );

        if (result != WAIT_OBJECT_0)
        {
            throw std::runtime_error(
                "GPU synchronization wait failed."
            );
        }
    }
}

void D3D12Renderer::WaitForGpu()
{
    if (
        !m_commandQueue ||
        !m_fence ||
        m_fenceEvent == nullptr
    )
    {
        return;
    }

    const UINT64 fenceValue = ++m_fenceValue;

    CheckHR(
        m_commandQueue->Signal(
            m_fence.Get(),
            fenceValue
        ),
        "CommandQueue Signal"
    );

    if (m_fence->GetCompletedValue() < fenceValue)
    {
        CheckHR(
            m_fence->SetEventOnCompletion(
                fenceValue,
                m_fenceEvent
            ),
            "SetEventOnCompletion"
        );

        const DWORD result = WaitForSingleObject(
            m_fenceEvent,
            INFINITE
        );

        if (result != WAIT_OBJECT_0)
        {
            throw std::runtime_error(
                "GPU synchronization wait failed."
            );
        }
    }
}

// ==================================================
// Populate Command List
// ==================================================

void D3D12Renderer::PopulateCommandList(UINT frameIndex)
{
    // Reset current frame allocator.
    CheckHR(
        m_commandAllocators[frameIndex]->Reset(),
        "CommandAllocator Reset"
    );

    // Begin recording.
    CheckHR(
        m_commandList->Reset(
            m_commandAllocators[frameIndex].Get(),
            nullptr
        ),
        "CommandList Reset"
    );

    // ----------------------------------------------
    // Resource Transition: PRESENT -> RENDER_TARGET
    // ----------------------------------------------

    D3D12_RESOURCE_BARRIER barrier{};

    barrier.Type =
        D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;

    barrier.Flags =
        D3D12_RESOURCE_BARRIER_FLAG_NONE;

    barrier.Transition.pResource =
        m_renderTargets[frameIndex].Get();

    barrier.Transition.StateBefore =
        D3D12_RESOURCE_STATE_PRESENT;

    barrier.Transition.StateAfter =
        D3D12_RESOURCE_STATE_RENDER_TARGET;

    barrier.Transition.Subresource =
        D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    m_commandList->ResourceBarrier(
        1,
        &barrier
    );

    // ----------------------------------------------
    // Viewport and Scissor
    // ----------------------------------------------

    m_commandList->RSSetViewports(
        1,
        &m_viewport
    );

    m_commandList->RSSetScissorRects(
        1,
        &m_scissorRect
    );

    // ----------------------------------------------
    // Render Target
    // ----------------------------------------------

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle =
        m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

    rtvHandle.ptr +=
        static_cast<SIZE_T>(frameIndex) *
        m_rtvDescriptorSize;

    m_commandList->OMSetRenderTargets(
        1,
        &rtvHandle,
        FALSE,
        nullptr
    );

    // ----------------------------------------------
    // Clear Screen
    // ----------------------------------------------

    const float clearColor[] =
    {
        0.055f,
        0.075f,
        0.110f,
        1.0f
    };

    m_commandList->ClearRenderTargetView(
        rtvHandle,
        clearColor,
        0,
        nullptr
    );

    // ----------------------------------------------
    // Graphics Pipeline
    // ----------------------------------------------

    m_commandList->SetGraphicsRootSignature(
        m_rootSignature.Get()
    );

    m_commandList->SetPipelineState(
        m_pipelineState.Get()
    );

    // ----------------------------------------------
    // Input Assembler
    // ----------------------------------------------

    m_commandList->IASetPrimitiveTopology(
        D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    m_commandList->IASetVertexBuffers(
        0,
        1,
        &m_vertexBufferView
    );

    // ----------------------------------------------
    // Draw Triangle
    // ----------------------------------------------

    m_commandList->DrawInstanced(
        3,
        1,
        0,
        0
    );

    // ----------------------------------------------
    // Resource Transition:
    // RENDER_TARGET -> PRESENT
    // ----------------------------------------------

    barrier.Transition.StateBefore =
        D3D12_RESOURCE_STATE_RENDER_TARGET;

    barrier.Transition.StateAfter =
        D3D12_RESOURCE_STATE_PRESENT;

    m_commandList->ResourceBarrier(
        1,
        &barrier
    );

    // Finish recording.
    CheckHR(
        m_commandList->Close(),
        "CommandList Close"
    );
}

// ==================================================
// Render
// ==================================================

void D3D12Renderer::Render()
{
    const UINT frameIndex =
        m_swapChain->GetCurrentBackBufferIndex();

    // Wait before reusing frame resources.
    WaitForFrame(frameIndex);

    // Record commands.
    PopulateCommandList(frameIndex);

    // Submit commands to GPU.
    ID3D12CommandList* commandLists[] =
    {
        m_commandList.Get()
    };

    m_commandQueue->ExecuteCommandLists(
        1,
        commandLists
    );

    // Present frame.
    CheckHR(
        m_swapChain->Present(1, 0),
        "Present"
    );

    // Signal GPU completion.
    const UINT64 fenceValue = ++m_fenceValue;

    CheckHR(
        m_commandQueue->Signal(
            m_fence.Get(),
            fenceValue
        ),
        "CommandQueue Signal"
    );

    m_frameFenceValues[frameIndex] = fenceValue;
}
