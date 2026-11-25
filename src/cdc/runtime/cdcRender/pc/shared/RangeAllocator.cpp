#include "cdc/runtime/cdcRender/pc/shared/RangeAllocator.h"

namespace cdc {

RangeAllocator::RangeAllocator()
    : m_capacity(0)
    , m_offset(0)
{
}

void RangeAllocator::Init(uint32_t capacity)
{
    m_capacity = capacity;
    m_offset = 0;
}

void RangeAllocator::Reset()
{
    m_offset = 0;
}

bool RangeAllocator::Allocate(uint32_t size, uint32_t align, uint32_t* outOffset)
{
    if (align == 0) {
        align = 1;
    }
    uint32_t aligned = (m_offset + align - 1u) & ~(align - 1u);
    if (aligned + size > m_capacity) {
        return false;
    }
    if (outOffset) {
        *outOffset = aligned;
    }
    m_offset = aligned + size;
    return true;
}

} // namespace cdc
