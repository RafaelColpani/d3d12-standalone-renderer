#include "Renderer/Geometry/TriangleGeometry.h"

#include "Core/D3D12Utils.h"
#include "Renderer/Geometry/Vertex.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace
{

#pragma region TriangleData

constexpr std::array<Vertex, TriangleGeometry::kVertexCount> kTriangleVertices{{
    {
        {  0.00f,  0.60f, 0.0f },
        {  1.00f,  0.00f, 0.00f, 1.0f }
    },
    {
        {  0.60f, -0.50f, 0.0f },
        {  0.00f,  1.00f, 0.00f, 1.0f }
    },
    {
        { -0.60f, -0.50f, 0.0f },
        {  0.00f,  0.00f, 1.00f, 1.0f }
    }
}};

#pragma endregion

} // namespace

#pragma region VertexBuffer

void TriangleGeometry::Initialize(ID3D12Device* device)
{
    if (device == nullptr)
    {
        throw std::invalid_argument(
            "TriangleGeometry requires a valid D3D12 device."
        );
    }

    const UINT64 bufferSize = sizeof(kTriangleVertices);

    // Upload heaps allow the CPU to initialize data that the GPU can read.
    D3D12_HEAP_PROPERTIES heapProperties{};
    heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
    heapProperties.CreationNodeMask = 1;
    heapProperties.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC bufferDesc{};
    bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDesc.Width = bufferSize;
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
            IID_PPV_ARGS(&m_vertexBuffer)
        ),
        "Create Vertex Buffer"
    );

    // The CPU writes to this resource but does not read from it.
    const D3D12_RANGE readRange{ 0, 0 };
    void* mappedData = nullptr;

    d3d12::utils::ThrowIfFailed(
        m_vertexBuffer->Map(0, &readRange, &mappedData),
        "Map Vertex Buffer"
    );

    std::memcpy(
        mappedData,
        kTriangleVertices.data(),
        static_cast<std::size_t>(bufferSize)
    );

    m_vertexBuffer->Unmap(0, nullptr);

    // Describe the buffer to the Input Assembler stage.
    m_vertexBufferView.BufferLocation =
        m_vertexBuffer->GetGPUVirtualAddress();

    m_vertexBufferView.SizeInBytes =
        static_cast<UINT>(bufferSize);

    m_vertexBufferView.StrideInBytes =
        static_cast<UINT>(sizeof(Vertex));
}

#pragma endregion
