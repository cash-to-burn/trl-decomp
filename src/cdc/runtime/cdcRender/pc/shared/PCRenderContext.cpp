#include "cdc/runtime/cdcRender/pc/shared/PCRenderContext.h"

namespace cdc {

PCRenderContext::PCRenderContext(uint32_t width, uint32_t height)
    : m_vpX(0)
    , m_vpY(0)
    , m_width(width)
    , m_height(height)
    , m_colorTarget(nullptr)
    , m_depthSurface(nullptr)
{
}

void PCRenderContext::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    m_vpX = x;
    m_vpY = y;
    m_width = width;
    m_height = height;
}

void PCRenderContext::Present()
{
    (void)m_vpX;
    (void)m_vpY;
    (void)m_colorTarget;
    (void)m_depthSurface;
}

} // namespace cdc
