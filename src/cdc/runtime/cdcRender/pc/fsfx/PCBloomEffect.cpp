#include "cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

namespace cdc {

// PDB: 0x006199a0
PCBloomEffect::PCBloomEffect(PCEffectManager* manager)
    : m_manager(manager)
    , m_active(false)
    , m_pad09{0, 0, 0}
    , m_threshold(0.8f)
    , m_intensity(1.0f)
    , m_blurScale(1.0f)
    , m_r(1.0f)
    , m_g(1.0f)
    , m_b(1.0f)
    , m_flags(0)
{
}

// PDB: 0x00619910
void PCBloomEffect::AddDrawable(void* drawable)
{
    (void)drawable;
}

// PDB: 0x00619920
void PCBloomEffect::AddParameters(const void* params)
{
    if (!params) {
        return;
    }
    const float* f = static_cast<const float*>(params);
    m_threshold = f[0];
    m_intensity = f[1];
    m_active = (m_intensity > 0.0f);
}

// PDB: 0x00619980
void PCBloomEffect::EndFrame()
{
    m_active = false;
}

// PDB: 0x00619990
void PCBloomEffect::BeginScene()
{
}

// PDB: 0x00619a00
void PCBloomEffect::EndScene()
{
    if (!m_active || !m_manager) {
        return;
    }
    m_manager->DownSample(nullptr, nullptr);
    m_manager->Gaussian3x3(nullptr, nullptr);
    m_manager->DrawQuad(0.0f, 0.0f, 1.0f, 1.0f);
}

} // namespace cdc
