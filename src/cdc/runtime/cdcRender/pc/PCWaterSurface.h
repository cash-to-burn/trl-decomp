#ifndef CDC_RENDER_PC_PCWATERSURFACE_H
#define CDC_RENDER_PC_PCWATERSURFACE_H

#include "cdc/runtime/cdcRender/pc/PCProjectedBase.h"

namespace cdc {

class PCWaterSurface : public PCProjectedBase {
public:
    PCWaterSurface();
    ~PCWaterSurface() override = default;

    void SetWaterHeight(float height) { m_waterHeight = height; }
    float GetWaterHeight() const { return m_waterHeight; }
    void DrawSurface();

private:
    float m_waterHeight;
    float m_waveAmplitude;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCWATERSURFACE_H
