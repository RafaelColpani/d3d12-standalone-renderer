#pragma once

#include <d3d12.h>
#include <wrl/client.h>

#include <span>

#include "Renderer/Geometry/Vertex.h"

class VertexBuffer
{
public:
    void Initialize(ID3D12Device* device, std::span<const Vertex> vertices);

    [[nodiscard]] const D3D12_VERTEX_BUFFER_VIEW& GetView() const noexcept
    {
        return m_view;
    }

    [[nodiscard]] UINT GetVertexCount() const noexcept
    {
        return m_vertexCount;
    }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> m_resource;
    D3D12_VERTEX_BUFFER_VIEW m_view{};
    UINT m_vertexCount = 0;
};
