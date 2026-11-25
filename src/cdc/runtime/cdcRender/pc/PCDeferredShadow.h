#ifndef CDC_RENDER_PC_PCDEFERREDSHADOW_H
#define CDC_RENDER_PC_PCDEFERREDSHADOW_H

#include "cdc/runtime/cdcRender/pc/PCShadowMap.h"

namespace cdc {

class PCDeferredShadow {
public:
    PCDeferredShadow();
    ~PCDeferredShadow() = default;

    void BeginShadowPass();
    void EndShadowPass();
    void SetIntensity(float intensity) { m_intensity = intensity; }

private:
    float m_intensity;
    bool m_active;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCDEFERREDSHADOW_H
