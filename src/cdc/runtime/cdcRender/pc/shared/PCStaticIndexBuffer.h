#ifndef CDC_RENDER_PC_SHARED_PCSTATICINDEXBUFFER_H
#define CDC_RENDER_PC_SHARED_PCSTATICINDEXBUFFER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCStaticIndexBuffer : public PCInternalResource {
public:
    explicit PCStaticIndexBuffer(uint32_t indexCount);
    ~PCStaticIndexBuffer() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetIndexCount() const { return m_indexCount; }

private:
    void* m_d3dIB;
    uint32_t m_indexCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSTATICINDEXBUFFER_H
