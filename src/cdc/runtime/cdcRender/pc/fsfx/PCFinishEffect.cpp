#include "cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cstring>

namespace cdc {

// PDB: 0x0061cc30
PCFinishEffect::PCFinishEffect(PCEffectManager* manager)
    : m_manager(manager)
    , m_active(false)
    , m_pad09{0, 0, 0}
    , m_fadeAlpha(0.0f)
    , m_fadeColor(0)
    , m_gamma(1.0f)
    , m_brightness(0.0f)
    , m_contrast(1.0f)
{
    std::memset(m_lutData, 0, sizeof(m_lutData));
}

// PDB: 0x0061cc70
void PCFinishEffect::AddParameters(const void* params)
{
    if (!params) {
        return;
    }
    const float* f = static_cast<const float*>(params);
    m_fadeAlpha = f[0];
    m_brightness = f[1];
    m_contrast = f[2];
    m_active = true;
}

// PDB: 0x0061cdd0
void PCFinishEffect::BeginScene()
{
    m_active = false;
}

// PDB: 0x0061ce40
void PCFinishEffect::EndScene()
{
    if (!m_active || !m_manager) {
        return;
    }
    m_manager->DrawQuad(0.0f, 0.0f, 1.0f, 1.0f);
}

} // namespace cdc
