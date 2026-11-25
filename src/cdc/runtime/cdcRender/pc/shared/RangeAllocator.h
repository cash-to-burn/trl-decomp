#ifndef CDC_RENDER_PC_SHARED_RANGEALLOCATOR_H
#define CDC_RENDER_PC_SHARED_RANGEALLOCATOR_H

#include <cstdint>

namespace cdc {

class RangeAllocator {
public:
    RangeAllocator();
    void Init(uint32_t capacity);
    void Reset();
    bool Allocate(uint32_t size, uint32_t align, uint32_t* outOffset);
    uint32_t GetUsed() const { return m_offset; }
    uint32_t GetCapacity() const { return m_capacity; }

private:
    uint32_t m_capacity;
    uint32_t m_offset;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_RANGEALLOCATOR_H
