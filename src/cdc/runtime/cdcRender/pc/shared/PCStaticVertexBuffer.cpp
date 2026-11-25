#include "cdc/runtime/cdcRender/pc/shared/PCStaticVertexBuffer.h"

namespace cdc {

PCStaticVertexBuffer::PCStaticVertexBuffer(uint32_t stride, uint32_t count)
    : m_d3dVB(nullptr)
    , m_stride(stride)
    , m_count(count)
{
}

void PCStaticVertexBuffer::OnCreateDevice()
{
}

void PCStaticVertexBuffer::OnDestroyDevice()
{
    m_d3dVB = nullptr;
}

} // namespace cdc
