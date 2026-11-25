#ifndef CDC_RENDER_PC_SHARED_PCDEVICECUBETEXTURE_H
#define CDC_RENDER_PC_SHARED_PCDEVICECUBETEXTURE_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"
#include "cdc/runtime/cdcRender/pc/shared/PCShared.h"

namespace cdc {

class PCDeviceCubeTexture : public PCInternalResource {
public:
    PCDeviceCubeTexture(uint32_t edgeLength, uint32_t mipLevels, PCRenderFormat format);
    ~PCDeviceCubeTexture() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetEdgeLength() const { return m_edgeLength; }
    void* GetD3DCubeTexture() const { return m_d3dCubeTexture; }

private:
    void* m_d3dCubeTexture;
    uint32_t m_edgeLength;
    uint32_t m_mipLevels;
    PCRenderFormat m_format;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDEVICECUBETEXTURE_H
