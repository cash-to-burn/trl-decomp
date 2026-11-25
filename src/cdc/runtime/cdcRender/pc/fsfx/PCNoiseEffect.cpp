#include "cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

namespace cdc {

// PDB: 0x0061d4c0
PCNoiseEffect::PCNoiseEffect(PCEffectManager* manager)
    : m_manager(manager)
    , m_noiseTexture(nullptr)
    , m_active(false)
    , m_pad0d{0, 0, 0}
    , m_intensity(0.0f)
    , m_scale(1.0f)
    , m_offsetU(0.0f)
    , m_offsetV(0.0f)
    , m_seed(0x12345678u)
    , m_flags(0)
{
}

// PDB: 0x0061d040
void PCNoiseEffect::AddParameters(const void* params)
{
    if (!params) {
        return;
    }
    const float* f = static_cast<const float*>(params);
    m_intensity = f[0];
    m_scale = f[1];
    m_active = (m_intensity > 0.0f);
}

// PDB: 0x0061d110
void PCNoiseEffect::BeginScene()
{
    m_seed = m_seed * 1664525u + 1013904223u;
    m_offsetU = static_cast<float>(m_seed & 0xFFu) * (1.0f / 256.0f);
    m_offsetV = static_cast<float>((m_seed >> 8) & 0xFFu) * (1.0f / 256.0f);
}

// PDB: 0x0061d130
void PCNoiseEffect::EndScene()
{
    if (!m_active || !m_manager) {
        return;
    }
    m_manager->DrawQuad(0.0f, 0.0f, 1.0f, 1.0f);
}

} // namespace cdc
