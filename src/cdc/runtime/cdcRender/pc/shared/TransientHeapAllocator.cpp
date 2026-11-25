#include "cdc/runtime/cdcRender/pc/shared/TransientHeapAllocator.h"

#include <cstdlib>

namespace cdc {

TransientHeapAllocator::TransientHeapAllocator()
    : m_buffer(nullptr)
    , m_capacity(0)
    , m_offset(0)
{
}

TransientHeapAllocator::~TransientHeapAllocator()
{
    Shutdown();
}

bool TransientHeapAllocator::Init(size_t capacityBytes)
{
    Shutdown();
    m_buffer = static_cast<uint8_t*>(std::malloc(capacityBytes));
    if (!m_buffer) {
        return false;
    }
    m_capacity = capacityBytes;
    m_offset = 0;
    return true;
}

void TransientHeapAllocator::Shutdown()
{
    std::free(m_buffer);
    m_buffer = nullptr;
    m_capacity = 0;
    m_offset = 0;
}

void TransientHeapAllocator::Reset()
{
    m_offset = 0;
}

void* TransientHeapAllocator::Alloc(size_t bytes, size_t align)
{
    if (!m_buffer) {
        return nullptr;
    }
    if (align == 0) {
        align = 1;
    }
    size_t aligned = (m_offset + align - 1u) & ~(align - 1u);
    if (aligned + bytes > m_capacity) {
        return nullptr;
    }
    void* ptr = m_buffer + aligned;
    m_offset = aligned + bytes;
    return ptr;
}

} // namespace cdc
