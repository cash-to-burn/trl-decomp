#ifndef CDC_RENDER_PC_SHARED_PCVERTEXFORMAT_H
#define CDC_RENDER_PC_SHARED_PCVERTEXFORMAT_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCVertexFormat : public PCInternalResource {
public:
    PCVertexFormat(uint32_t fvf, uint32_t stride);
    ~PCVertexFormat() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetFVF() const { return m_fvf; }
    uint32_t GetStride() const { return m_stride; }

private:
    void* m_d3dDecl;
    uint32_t m_fvf;
    uint32_t m_stride;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCVERTEXFORMAT_H
