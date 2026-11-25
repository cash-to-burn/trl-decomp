#ifndef CDC_RENDER_PC_SHARED_PCDEVICETEXTURE_H
#define CDC_RENDER_PC_SHARED_PCDEVICETEXTURE_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"
#include "cdc/runtime/cdcRender/pc/shared/PCShared.h"

namespace cdc {

class PCDeviceTexture : public PCInternalResource {
public:
    PCDeviceTexture(uint32_t width, uint32_t height, uint32_t mipLevels, PCRenderFormat format);
    ~PCDeviceTexture() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }
    uint32_t GetMipLevels() const { return m_mipLevels; }
    PCRenderFormat GetFormat() const { return m_format; }
    void* GetD3DTexture() const { return m_d3dTexture; }

private:
    void* m_d3dTexture;
    uint32_t m_width;
    uint32_t m_height;
    uint32_t m_mipLevels;
    PCRenderFormat m_format;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDEVICETEXTURE_H
