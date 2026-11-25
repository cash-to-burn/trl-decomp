#include "cdc/runtime/cdcRender/pc/PCWaterSurface.h"

namespace cdc {

PCWaterSurface::PCWaterSurface()
    : m_waterHeight(0.0f)
    , m_waveAmplitude(1.0f)
{
}

void PCWaterSurface::DrawSurface()
{
    (void)m_waveAmplitude;
}

} // namespace cdc
