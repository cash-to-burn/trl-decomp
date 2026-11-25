#ifndef CDC_RENDER_PC_SHARED_PCDYNAMICVERTEXBUFFER_H
#define CDC_RENDER_PC_SHARED_PCDYNAMICVERTEXBUFFER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCDynamicVertexBuffer : public PCInternalResource {
public:
    explicit PCDynamicVertexBuffer(uint32_t sizeBytes);
    ~PCDynamicVertexBuffer() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    void* Lock(uint32_t bytes, uint32_t* outOffset);
    void Unlock();

private:
    void* m_d3dVB;
    uint32_t m_sizeBytes;
    uint32_t m_writeOffset;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDYNAMICVERTEXBUFFER_H
