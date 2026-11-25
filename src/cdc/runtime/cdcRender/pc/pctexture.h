#ifndef CDC_RENDER_PC_PCTEXTURE_H
#define CDC_RENDER_PC_PCTEXTURE_H

#include "cdc/runtime/cdcRender/pc/PCExternalResource.h"
#include "cdc/runtime/cdcRender/pc/shared/PCDeviceTexture.h"

namespace cdc {

class PCTexture : public PCExternalResource {
public:
    PCTexture(uint32_t width, uint32_t height, PCRenderFormat format);
    ~PCTexture() override;

    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }
    PCDeviceTexture* GetDeviceTexture() const { return m_deviceTexture; }

private:
    PCDeviceTexture* m_deviceTexture;
    uint32_t m_width;
    uint32_t m_height;
    PCRenderFormat m_format;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCTEXTURE_H
