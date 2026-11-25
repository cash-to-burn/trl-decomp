#include "cdc/runtime/cdcRender/pc/shared/PCDynamicVertexBuffer.h"

namespace cdc {

PCDynamicVertexBuffer::PCDynamicVertexBuffer(uint32_t sizeBytes)
    : m_d3dVB(nullptr)
    , m_sizeBytes(sizeBytes)
    , m_writeOffset(0)
{
}

void PCDynamicVertexBuffer::OnCreateDevice()
{
    m_writeOffset = 0;
}

void PCDynamicVertexBuffer::OnDestroyDevice()
{
    m_d3dVB = nullptr;
    m_writeOffset = 0;
}

void* PCDynamicVertexBuffer::Lock(uint32_t bytes, uint32_t* outOffset)
{
    if (m_writeOffset + bytes > m_sizeBytes) {
        m_writeOffset = 0;
    }
    if (outOffset) {
        *outOffset = m_writeOffset;
    }
    m_writeOffset += bytes;
    return nullptr;
}

void PCDynamicVertexBuffer::Unlock()
{
}

} // namespace cdc
