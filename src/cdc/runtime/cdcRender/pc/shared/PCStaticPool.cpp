#include "cdc/runtime/cdcRender/pc/shared/PCStaticPool.h"

namespace cdc {

PCStaticPool::PCStaticPool() = default;

void PCStaticPool::Init(uint32_t capacityBytes)
{
    m_allocator.Init(capacityBytes);
}

void PCStaticPool::Reset()
{
    m_allocator.Reset();
}

bool PCStaticPool::Alloc(uint32_t bytes, uint32_t* outOffset)
{
    return m_allocator.Allocate(bytes, 16u, outOffset);
}

} // namespace cdc
