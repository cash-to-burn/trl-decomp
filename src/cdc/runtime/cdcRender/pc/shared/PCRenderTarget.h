#ifndef CDC_RENDER_PC_SHARED_PCRENDERTARGET_H
#define CDC_RENDER_PC_SHARED_PCRENDERTARGET_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"
#include "cdc/runtime/cdcRender/pc/shared/PCShared.h"

namespace cdc {

class PCRenderTarget : public PCInternalResource {
public:
    PCRenderTarget(uint32_t width, uint32_t height, PCRenderFormat format);
    ~PCRenderTarget() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }
    PCRenderFormat GetFormat() const { return m_format; }

private:
    void* m_d3dTexture;
    void* m_d3dSurface;
    uint32_t m_width;
    uint32_t m_height;
    PCRenderFormat m_format;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCRENDERTARGET_H
