#ifndef CDC_RENDER_PC_SHARED_TRANSIENTHEAPALLOCATOR_H
#define CDC_RENDER_PC_SHARED_TRANSIENTHEAPALLOCATOR_H

#include <cstddef>
#include <cstdint>

namespace cdc {

class TransientHeapAllocator {
public:
    TransientHeapAllocator();
    ~TransientHeapAllocator();

    bool Init(size_t capacityBytes);
    void Shutdown();
    void Reset();
    void* Alloc(size_t bytes, size_t align = 16);

private:
    uint8_t* m_buffer;
    size_t m_capacity;
    size_t m_offset;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_TRANSIENTHEAPALLOCATOR_H
