#pragma once

#include <d3d12.h>
#include <wrl/client.h>

#include <filesystem>

class D3D12Pipeline
{
public:
    void Initialize(
        ID3D12Device* device,
        const std::filesystem::path& shaderDirectory
    );

    [[nodiscard]] ID3D12RootSignature* GetRootSignature() const noexcept
    {
        return m_rootSignature.Get();
    }

    [[nodiscard]] ID3D12PipelineState* GetPipelineState() const noexcept
    {
        return m_pipelineState.Get();
    }

private:
    void CreateRootSignature(ID3D12Device* device);

    void CreatePipelineState(
        ID3D12Device* device,
        const std::filesystem::path& shaderDirectory
    );

    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineState;
};
