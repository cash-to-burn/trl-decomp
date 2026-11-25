#ifndef CDC_RENDER_PC_SHARED_PCVERTEXPOOL_H
#define CDC_RENDER_PC_SHARED_PCVERTEXPOOL_H

#include "cdc/runtime/cdcRender/pc/shared/RangeAllocator.h"

namespace cdc {

class PCVertexPool {
public:
    PCVertexPool();
    void Init(uint32_t capacityBytes);
    void Reset();
    bool Alloc(uint32_t bytes, uint32_t* outOffset);

private:
    RangeAllocator m_allocator;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCVERTEXPOOL_H
