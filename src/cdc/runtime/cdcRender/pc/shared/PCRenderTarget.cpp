#include "cdc/runtime/cdcRender/pc/shared/PCRenderTarget.h"

namespace cdc {

PCRenderTarget::PCRenderTarget(uint32_t width, uint32_t height, PCRenderFormat format)
    : m_d3dTexture(nullptr)
    , m_d3dSurface(nullptr)
    , m_width(width)
    , m_height(height)
    , m_format(format)
{
}

void PCRenderTarget::OnCreateDevice()
{
}

void PCRenderTarget::OnDestroyDevice()
{
    m_d3dTexture = nullptr;
    m_d3dSurface = nullptr;
}

} // namespace cdc
