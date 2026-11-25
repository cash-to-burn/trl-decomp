#ifndef CDC_RENDER_PC_SHARED_PCIMMEDIATEINDEXBUFFER_H
#define CDC_RENDER_PC_SHARED_PCIMMEDIATEINDEXBUFFER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCImmediateIndexBuffer : public PCInternalResource {
public:
    explicit PCImmediateIndexBuffer(uint32_t maxIndices);
    ~PCImmediateIndexBuffer() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetMaxIndices() const { return m_maxIndices; }

private:
    void* m_d3dIB;
    uint32_t m_maxIndices;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCIMMEDIATEINDEXBUFFER_H
