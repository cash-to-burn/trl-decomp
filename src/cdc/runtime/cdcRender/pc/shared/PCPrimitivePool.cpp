#include "cdc/runtime/cdcRender/pc/shared/PCPrimitivePool.h"

namespace cdc {

PCPrimitivePool::PCPrimitivePool() = default;

bool PCPrimitivePool::Init(size_t capacityBytes)
{
    return m_heap.Init(capacityBytes);
}

void PCPrimitivePool::Reset()
{
    m_heap.Reset();
}

void* PCPrimitivePool::Alloc(size_t bytes)
{
    return m_heap.Alloc(bytes, 16u);
}

} // namespace cdc
