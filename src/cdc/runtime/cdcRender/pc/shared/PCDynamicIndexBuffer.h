#ifndef CDC_RENDER_PC_SHARED_PCDYNAMICINDEXBUFFER_H
#define CDC_RENDER_PC_SHARED_PCDYNAMICINDEXBUFFER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCDynamicIndexBuffer : public PCInternalResource {
public:
    explicit PCDynamicIndexBuffer(uint32_t indexCount);
    ~PCDynamicIndexBuffer() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint16_t* Lock(uint32_t count, uint32_t* outStartIndex);
    void Unlock();

private:
    void* m_d3dIB;
    uint32_t m_indexCount;
    uint32_t m_writeIndex;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDYNAMICINDEXBUFFER_H
