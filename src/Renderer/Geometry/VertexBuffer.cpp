#include "Renderer/Geometry/VertexBuffer.h"

#include "Core/D3D12Utils.h"
#include "Renderer/Geometry/Vertex.h"

#include <cstring>
#include <limits>
#include <stdexcept>

void VertexBuffer::Initialize(
    ID3D12Device* device,
    std::span<const Vertex> vertices
)
{
    if (device == nullptr || vertices.empty())
    {
        throw std::invalid_argument("VertexBuffer requires a device and vertex data.");
    }

    const std::size_t bufferSize = vertices.size_bytes();
    if (bufferSize > std::numeric_limits<UINT>::max())
    {
        throw std::length_error("Vertex buffer exceeds the D3D12 view size limit.");
    }

    // Upload heaps allow the CPU to initialize data that the GPU can read.
    D3D12_HEAP_PROPERTIES heapProperties{};
    heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
    heapProperties.CreationNodeMask = 1;
    heapProperties.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC bufferDesc{};
    bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDesc.Width = static_cast<UINT64>(bufferSize);
    bufferDesc.Height = 1;
    bufferDesc.DepthOrArraySize = 1;
    bufferDesc.MipLevels = 1;
    bufferDesc.SampleDesc.Count = 1;
    bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    d3d12::utils::ThrowIfFailed(
        device->CreateCommittedResource(
            &heapProperties,
            D3D12_HEAP_FLAG_NONE,
            &bufferDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&m_resource)
        ),
        "Create Vertex Buffer"
    );

    // The CPU writes to this upload resource but does not read from it.
    const D3D12_RANGE readRange{ 0, 0 };
    void* mappedData = nullptr;

    d3d12::utils::ThrowIfFailed(
        m_resource->Map(0, &readRange, &mappedData),
        "Map Vertex Buffer"
    );

    std::memcpy(mappedData, vertices.data(), bufferSize);
    m_resource->Unmap(0, nullptr);

    m_view.BufferLocation = m_resource->GetGPUVirtualAddress();
    m_view.SizeInBytes = static_cast<UINT>(bufferSize);
    m_view.StrideInBytes = static_cast<UINT>(sizeof(Vertex));
    m_vertexCount = static_cast<UINT>(vertices.size());
}
