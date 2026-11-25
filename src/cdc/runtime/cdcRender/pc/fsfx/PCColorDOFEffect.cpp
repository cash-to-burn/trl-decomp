#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cstring>

namespace cdc {

// PDB: 0x0061a1a0
PCColorDOFEffect::PCColorDOFEffect(PCEffectManager* manager)
    : m_manager(manager)
    , m_active(false)
    , m_dofEnabled(false)
    , m_colorCorrectEnabled(false)
    , m_pad0b(0)
    , m_nearFocus(0.0f)
    , m_farFocus(1000.0f)
    , m_blurRadius(1.0f)
    , m_saturation(1.0f)
    , m_dofTexture(nullptr)
{
    std::memset(m_colorLut, 0, sizeof(m_colorLut));
}

// PDB: 0x0061a2f0
PCColorDOFEffect::~PCColorDOFEffect()
{
    m_dofTexture = nullptr;
}

// PDB: 0x00619de0
void PCColorDOFEffect::AddParameters(const void* params)
{
    if (!params) {
        return;
    }
    const float* f = static_cast<const float*>(params);
    m_nearFocus = f[0];
    m_farFocus = f[1];
    m_blurRadius = f[2];
    m_saturation = f[3];
    m_dofEnabled = (m_blurRadius > 0.0f);
    m_active = true;
}

// PDB: 0x0061a060
void PCColorDOFEffect::BeginScene()
{
    m_active = false;
}

// PDB: 0x0061a100
void PCColorDOFEffect::EndFrame()
{
    m_active = false;
}

// PDB: 0x0061a690
void PCColorDOFEffect::PrepareDoFTexture()
{
    if (!m_dofEnabled || !m_manager) {
        return;
    }
    m_manager->DownSample(nullptr, nullptr);
    m_manager->Gaussian3x3(nullptr, nullptr);
}

// PDB: 0x0061a380
void PCColorDOFEffect::EndScene()
{
    if (!m_active || !m_manager) {
        return;
    }
    if (m_dofEnabled) {
        PrepareDoFTexture();
    }
    m_manager->DrawQuad(0.0f, 0.0f, 1.0f, 1.0f);
}

} // namespace cdc
