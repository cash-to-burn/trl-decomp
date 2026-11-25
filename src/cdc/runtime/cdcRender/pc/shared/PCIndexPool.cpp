#include "cdc/runtime/cdcRender/pc/shared/PCIndexPool.h"

namespace cdc {

PCIndexPool::PCIndexPool() = default;

void PCIndexPool::Init(uint32_t capacityIndices)
{
    m_allocator.Init(capacityIndices);
}

void PCIndexPool::Reset()
{
    m_allocator.Reset();
}

bool PCIndexPool::Alloc(uint32_t count, uint32_t* outStartIndex)
{
    return m_allocator.Allocate(count, 1u, outStartIndex);
}

} // namespace cdc
