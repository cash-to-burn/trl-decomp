#ifndef CDC_RENDER_PC_SHARED_PCSTATICVERTEXBUFFER_H
#define CDC_RENDER_PC_SHARED_PCSTATICVERTEXBUFFER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCStaticVertexBuffer : public PCInternalResource {
public:
    PCStaticVertexBuffer(uint32_t stride, uint32_t count);
    ~PCStaticVertexBuffer() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetStride() const { return m_stride; }
    uint32_t GetCount() const { return m_count; }

private:
    void* m_d3dVB;
    uint32_t m_stride;
    uint32_t m_count;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSTATICVERTEXBUFFER_H
