#pragma once

#include <d3d12.h>
#include <wrl/client.h>

class TriangleGeometry
{
public:
    static constexpr UINT kVertexCount = 3;

    void Initialize(ID3D12Device* device);

    [[nodiscard]] const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const noexcept
    {
        return m_vertexBufferView;
    }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> m_vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView{};
};
