#include "cdc/runtime/cdcRender/pc/PCImmediateDraw.h"

namespace cdc {

PCImmediateDraw::PCImmediateDraw()
    : m_active(false)
    , m_quadCount(0)
{
}

void PCImmediateDraw::Begin()
{
    m_active = true;
    m_quadCount = 0;
}

void PCImmediateDraw::End()
{
    m_active = false;
}

void PCImmediateDraw::DrawQuad2D(float x0, float y0, float x1, float y1, uint32_t color)
{
    (void)x0;
    (void)y0;
    (void)x1;
    (void)y1;
    (void)color;
    if (m_active) {
        ++m_quadCount;
    }
}

} // namespace cdc
