#include "cdc/runtime/cdcRender/pc/shared/PCImmediateIndexBuffer.h"

namespace cdc {

PCImmediateIndexBuffer::PCImmediateIndexBuffer(uint32_t maxIndices)
    : m_d3dIB(nullptr)
    , m_maxIndices(maxIndices)
{
}

void PCImmediateIndexBuffer::OnCreateDevice()
{
}

void PCImmediateIndexBuffer::OnDestroyDevice()
{
    m_d3dIB = nullptr;
}

} // namespace cdc
