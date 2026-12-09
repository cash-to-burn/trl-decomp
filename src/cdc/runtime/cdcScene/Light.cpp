#include "cdc/runtime/cdcScene/Light.h"

#include <cstring>

namespace cdc {

SceneLight::SceneLight(Scene* scene)
    : SceneEntity(scene)
    , m_lightIndex(-1)
    , m_pResource(nullptr)
    , m_pRenderLight(nullptr)
    , m_lightMask(0)
    , m_range(500.0f)
    , m_cellsContainingLight()
    , m_volume()
{
    std::memset(m_pad154, 0, sizeof(m_pad154));
    std::memset(m_pad1e0, 0, sizeof(m_pad1e0));
}

void SceneLight::SetColor(float r, float g, float b)
{
    (void)r;
    (void)g;
    (void)b;
}

} // namespace cdc
