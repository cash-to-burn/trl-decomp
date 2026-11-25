#ifndef CDC_RENDER_PC_SHARED_PCINDEXPOOL_H
#define CDC_RENDER_PC_SHARED_PCINDEXPOOL_H

#include "cdc/runtime/cdcRender/pc/shared/RangeAllocator.h"

namespace cdc {

class PCIndexPool {
public:
    PCIndexPool();
    void Init(uint32_t capacityIndices);
    void Reset();
    bool Alloc(uint32_t count, uint32_t* outStartIndex);

private:
    RangeAllocator m_allocator;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCINDEXPOOL_H
