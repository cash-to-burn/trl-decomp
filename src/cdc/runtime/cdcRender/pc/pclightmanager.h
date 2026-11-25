#ifndef CDC_RENDER_PC_PCLIGHTMANAGER_H
#define CDC_RENDER_PC_PCLIGHTMANAGER_H

#include "cdc/runtime/cdcRender/pc/PCRenderLight.h"

namespace cdc {

class PCLightManager {
public:
    PCLightManager();
    void Reset();
    void AddLight(const PCRenderLight& light);
    uint32_t GetLightCount() const { return m_lightCount; }

private:
    static const uint32_t MAX_LIGHTS = 64;
    PCRenderLight m_lights[MAX_LIGHTS];
    uint32_t m_lightCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCLIGHTMANAGER_H
