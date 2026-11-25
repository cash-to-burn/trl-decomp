#ifndef CDC_RENDER_PC_SHARED_PCRENDERCONTEXT_H
#define CDC_RENDER_PC_SHARED_PCRENDERCONTEXT_H

#include "cdc/runtime/cdcRender/pc/shared/PCDepthSurface.h"
#include "cdc/runtime/cdcRender/pc/shared/PCRenderTarget.h"

namespace cdc {

class PCRenderContext {
public:
    PCRenderContext(uint32_t width, uint32_t height);
    ~PCRenderContext() = default;

    void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height);
    void Present();
    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }

private:
    uint32_t m_vpX;
    uint32_t m_vpY;
    uint32_t m_width;
    uint32_t m_height;
    PCRenderTarget* m_colorTarget;
    PCDepthSurface* m_depthSurface;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCRENDERCONTEXT_H
