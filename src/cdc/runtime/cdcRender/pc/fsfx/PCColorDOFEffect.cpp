#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cstring>

namespace cdc {

// Retail: 0x006171b0 (PDB: 0x00619cc0 / ?BlendColor@PCRenderEffect@cdc@@KAXAAIIM@Z)
void PCRenderEffect::BlendColor(uint32_t& dst, uint32_t src, float weight)
{
    uint32_t r = ((dst >> 16) & 0xffu) + static_cast<uint32_t>(static_cast<float>((src >> 16) & 0xffu) * weight);
    if (r > 0xffu) {
        r = 0xffu;
    }

    uint32_t g = ((dst >> 8) & 0xffu) + static_cast<uint32_t>(static_cast<float>((src >> 8) & 0xffu) * weight);
    if (g > 0xffu) {
        g = 0xffu;
    }

    uint32_t b = (dst & 0xffu) + static_cast<uint32_t>(static_cast<float>(src & 0xffu) * weight);
    if (b > 0xffu) {
        b = 0xffu;
    }

    dst = (r << 16) | (g << 8) | b;
}

// Retail: 0x00617280 (PDB: 0x00619d90 / ?BlendPalette@PCRenderEffect@cdc@@KAXPAEPBEM@Z)
void PCRenderEffect::BlendPalette(uint8_t* dst, const uint8_t* src, float weight)
{
    for (uint32_t i = 0; i < 256u; ++i) {
        uint32_t v = dst[i] + static_cast<uint32_t>(static_cast<float>(src[i]) * weight);
        if (v > 0xffu) {
            v = 0xffu;
        }
        dst[i] = static_cast<uint8_t>(v);
    }
}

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
