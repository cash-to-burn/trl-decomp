#include "cdc/runtime/cdcRender/pc/pclightmanager.h"

namespace cdc {

PCLightManager::PCLightManager()
    : m_lightCount(0)
{
}

void PCLightManager::Reset()
{
    m_lightCount = 0;
}

void PCLightManager::AddLight(const PCRenderLight& light)
{
    if (m_lightCount < MAX_LIGHTS) {
        m_lights[m_lightCount++] = light;
    }
}

} // namespace cdc
