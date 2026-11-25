#include "cdc/runtime/cdcRender/pc/shared/PCVertexPool.h"

namespace cdc {

PCVertexPool::PCVertexPool() = default;

void PCVertexPool::Init(uint32_t capacityBytes)
{
    m_allocator.Init(capacityBytes);
}

void PCVertexPool::Reset()
{
    m_allocator.Reset();
}

bool PCVertexPool::Alloc(uint32_t bytes, uint32_t* outOffset)
{
    return m_allocator.Allocate(bytes, 16u, outOffset);
}

} // namespace cdc
