#include "cdc/runtime/cdcRender/pc/shared/PCDynamicIndexBuffer.h"

namespace cdc {

PCDynamicIndexBuffer::PCDynamicIndexBuffer(uint32_t indexCount)
    : m_d3dIB(nullptr)
    , m_indexCount(indexCount)
    , m_writeIndex(0)
{
}

void PCDynamicIndexBuffer::OnCreateDevice()
{
    m_writeIndex = 0;
}

void PCDynamicIndexBuffer::OnDestroyDevice()
{
    m_d3dIB = nullptr;
    m_writeIndex = 0;
}

uint16_t* PCDynamicIndexBuffer::Lock(uint32_t count, uint32_t* outStartIndex)
{
    if (m_writeIndex + count > m_indexCount) {
        m_writeIndex = 0;
    }
    if (outStartIndex) {
        *outStartIndex = m_writeIndex;
    }
    m_writeIndex += count;
    return nullptr;
}

void PCDynamicIndexBuffer::Unlock()
{
}

} // namespace cdc
