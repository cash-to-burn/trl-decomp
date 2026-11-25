#ifndef CDC_RENDER_PC_SHARED_PCDEPTHSURFACE_H
#define CDC_RENDER_PC_SHARED_PCDEPTHSURFACE_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

namespace cdc {

class PCDepthSurface : public PCInternalResource {
public:
    PCDepthSurface(uint32_t width, uint32_t height);
    ~PCDepthSurface() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    uint32_t GetWidth() const { return m_width; }
    uint32_t GetHeight() const { return m_height; }

private:
    void* m_d3dSurface;
    uint32_t m_width;
    uint32_t m_height;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDEPTHSURFACE_H
