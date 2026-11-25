#ifndef CDC_RENDER_PC_SHARED_PCPRIMITIVEPOOL_H
#define CDC_RENDER_PC_SHARED_PCPRIMITIVEPOOL_H

#include "cdc/runtime/cdcRender/pc/shared/TransientHeapAllocator.h"

namespace cdc {

class PCPrimitivePool {
public:
    PCPrimitivePool();
    bool Init(size_t capacityBytes);
    void Reset();
    void* Alloc(size_t bytes);

private:
    TransientHeapAllocator m_heap;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCPRIMITIVEPOOL_H
