#include "cdc/runtime/cdcRender/pc/shared/PCStaticIndexBuffer.h"

namespace cdc {

PCStaticIndexBuffer::PCStaticIndexBuffer(uint32_t indexCount)
    : m_d3dIB(nullptr)
    , m_indexCount(indexCount)
{
}

void PCStaticIndexBuffer::OnCreateDevice()
{
}

void PCStaticIndexBuffer::OnDestroyDevice()
{
    m_d3dIB = nullptr;
}

} // namespace cdc
