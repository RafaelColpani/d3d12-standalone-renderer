#include "Renderer/D3D12Pipeline.h"

#include "Core/D3D12Utils.h"
#include "Renderer/Geometry/Vertex.h"
#include "Renderer/ShaderUtils.h"

#include <Windows.h>
#include <d3d12.h>

#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <string>

#pragma region Initialization

void D3D12Pipeline::Initialize(
    ID3D12Device* device,
    const std::filesystem::path& shaderDirectory
)
{
    if (device == nullptr)
    {
        throw std::invalid_argument(
            "D3D12Pipeline requires a valid device."
        );
    }

    CreateRootSignature(device);
    CreatePipelineState(device, shaderDirectory);
}

#pragma endregion

#pragma region RootSignature

void D3D12Pipeline::CreateRootSignature(ID3D12Device* device)
{
    // No root parameters are needed until shaders access external resources.
    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
    rootSignatureDesc.Flags =
        D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    Microsoft::WRL::ComPtr<ID3DBlob> signature;
    Microsoft::WRL::ComPtr<ID3DBlob> error;

    const HRESULT serializeResult = D3D12SerializeRootSignature(
        &rootSignatureDesc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &signature,
        &error
    );

    if (FAILED(serializeResult) && error)
    {
        const std::string errorMessage(
            static_cast<const char*>(error->GetBufferPointer()),
            error->GetBufferSize()
        );

        OutputDebugStringA(errorMessage.c_str());
    }

    d3d12::utils::ThrowIfFailed(
        serializeResult,
        "Serialize Root Signature"
    );

    d3d12::utils::ThrowIfFailed(
        device->CreateRootSignature(
            0,
            signature->GetBufferPointer(),
            signature->GetBufferSize(),
            IID_PPV_ARGS(&m_rootSignature)
        ),
        "Create Root Signature"
    );
}

#pragma endregion

#pragma region GraphicsPipeline

void D3D12Pipeline::CreatePipelineState(
    ID3D12Device* device,
    const std::filesystem::path& shaderDirectory
)
{
    const auto vertexShader = d3d12::utils::LoadShaderBytecode(
        shaderDirectory / L"TriangleVS.dxil"
    );

    const auto pixelShader = d3d12::utils::LoadShaderBytecode(
        shaderDirectory / L"TrianglePS.dxil"
    );

    // The input layout must match the semantics and types declared in HLSL.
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

    psoDesc.InputLayout =
    {
        inputElements,
        static_cast<UINT>(std::size(inputElements))
    };

    psoDesc.pRootSignature = m_rootSignature.Get();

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

    // Configure the default opaque blend operation.
    D3D12_RENDER_TARGET_BLEND_DESC renderTargetBlend{};
    renderTargetBlend.BlendEnable = FALSE;
    renderTargetBlend.LogicOpEnable = FALSE;
    renderTargetBlend.SrcBlend = D3D12_BLEND_ONE;
    renderTargetBlend.DestBlend = D3D12_BLEND_ZERO;
    renderTargetBlend.BlendOp = D3D12_BLEND_OP_ADD;
    renderTargetBlend.SrcBlendAlpha = D3D12_BLEND_ONE;
    renderTargetBlend.DestBlendAlpha = D3D12_BLEND_ZERO;
    renderTargetBlend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    renderTargetBlend.LogicOp = D3D12_LOGIC_OP_NOOP;
    renderTargetBlend.RenderTargetWriteMask =
        D3D12_COLOR_WRITE_ENABLE_ALL;

    psoDesc.BlendState.AlphaToCoverageEnable = FALSE;
    psoDesc.BlendState.IndependentBlendEnable = FALSE;
    psoDesc.BlendState.RenderTarget[0] = renderTargetBlend;

    // Keep both triangle faces visible for this geometry test.
    D3D12_RASTERIZER_DESC& rasterizer = psoDesc.RasterizerState;
    rasterizer.FillMode = D3D12_FILL_MODE_SOLID;
    rasterizer.CullMode = D3D12_CULL_MODE_NONE;
    rasterizer.FrontCounterClockwise = FALSE;
    rasterizer.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
    rasterizer.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
    rasterizer.SlopeScaledDepthBias =
        D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
    rasterizer.DepthClipEnable = TRUE;
    rasterizer.MultisampleEnable = FALSE;
    rasterizer.AntialiasedLineEnable = FALSE;
    rasterizer.ForcedSampleCount = 0;
    rasterizer.ConservativeRaster =
        D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;

    // Depth and stencil testing are not needed for a single triangle.
    D3D12_DEPTH_STENCIL_DESC& depthStencil =
        psoDesc.DepthStencilState;

    depthStencil.DepthEnable = FALSE;
    depthStencil.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    depthStencil.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    depthStencil.StencilEnable = FALSE;
    depthStencil.StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK;
    depthStencil.StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK;

    D3D12_DEPTH_STENCILOP_DESC defaultStencilOperation{};
    defaultStencilOperation.StencilFailOp = D3D12_STENCIL_OP_KEEP;
    defaultStencilOperation.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
    defaultStencilOperation.StencilPassOp = D3D12_STENCIL_OP_KEEP;
    defaultStencilOperation.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;

    depthStencil.FrontFace = defaultStencilOperation;
    depthStencil.BackFace = defaultStencilOperation;

    psoDesc.SampleMask = 0xFFFFFFFFu;
    psoDesc.PrimitiveTopologyType =
        D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.DSVFormat = DXGI_FORMAT_UNKNOWN;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleDesc.Quality = 0;

    d3d12::utils::ThrowIfFailed(
        device->CreateGraphicsPipelineState(
            &psoDesc,
            IID_PPV_ARGS(&m_pipelineState)
        ),
        "Create Graphics Pipeline State"
    );
}

#pragma endregion
