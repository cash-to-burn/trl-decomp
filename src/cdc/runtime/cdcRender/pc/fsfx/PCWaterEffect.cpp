#include "cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

namespace cdc {

// PDB: 0x0061db80
PCWaterEffect::PCWaterEffect(PCEffectManager* manager)
    : m_manager(manager)
    , m_active(false)
    , m_pad09{0, 0, 0}
    , m_time(0.0f)
    , m_refractionScale(0.02f)
    , m_reflectionScale(0.5f)
    , m_waveSpeed(1.0f)
    , m_waveFreq(1.0f)
    , m_tintR(0.2f)
    , m_tintG(0.5f)
    , m_tintB(0.6f)
    , m_tintA(1.0f)
    , m_rippleTexture(nullptr)
    , m_flags(0)
{
}

// PDB: 0x0061d5f0
void PCWaterEffect::AddDrawable(void* drawable)
{
    (void)drawable;
}

// PDB: 0x0061d600
void PCWaterEffect::AddParameters(const void* params)
{
    if (!params) {
        return;
    }
    const float* f = static_cast<const float*>(params);
    m_refractionScale = f[0];
    m_waveSpeed = f[1];
    m_active = true;
}

// PDB: 0x0061d6a0
void PCWaterEffect::BeginScene()
{
    m_active = false;
}

// PDB: 0x0061d6c0
void PCWaterEffect::EndScene()
{
    if (!m_active || !m_manager) {
        return;
    }
    m_manager->DrawQuad(0.0f, 0.0f, 1.0f, 1.0f);
}

// PDB: 0x0061db50
void PCWaterEffect::UpdateTime(float dt)
{
    m_time += dt * m_waveSpeed;
}

} // namespace cdc
