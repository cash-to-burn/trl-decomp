#include "cdc/runtime/cdcRender/pc/PCRenderLight.h"

namespace cdc {

PCRenderLight::PCRenderLight()
    : m_r(1.0f)
    , m_g(1.0f)
    , m_b(1.0f)
    , m_radius(100.0f)
{
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_position.w = 1.0f;
}

void PCRenderLight::SetColor(float r, float g, float b)
{
    m_r = r;
    m_g = g;
    m_b = b;
}

} // namespace cdc
