#include "cdc/runtime/cdcRender/pc/shared/PCDepthSurface.h"

namespace cdc {

PCDepthSurface::PCDepthSurface(uint32_t width, uint32_t height)
    : m_d3dSurface(nullptr)
    , m_width(width)
    , m_height(height)
{
}

void PCDepthSurface::OnCreateDevice()
{
}

void PCDepthSurface::OnDestroyDevice()
{
    m_d3dSurface = nullptr;
}

} // namespace cdc
