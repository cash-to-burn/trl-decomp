#include "cdc/runtime/cdcScene/Light.h"

#include <cstring>

namespace cdc {

SceneLight::SceneLight(Scene* scene)
    : SceneEntity(scene)
    , m_colorR(1.0f)
    , m_colorG(1.0f)
    , m_colorB(1.0f)
    , m_radius(500.0f)
    , m_innerCone(0.0f)
    , m_outerCone(0.0f)
    , m_lightFlags(0)
{
    std::memset(m_pad150, 0, sizeof(m_pad150));
}

void SceneLight::SetColor(float r, float g, float b)
{
    m_colorR = r;
    m_colorG = g;
    m_colorB = b;
}

} // namespace cdc
