#ifndef CDC_RENDER_PC_FSFX_PCNOISEEFFECT_H
#define CDC_RENDER_PC_FSFX_PCNOISEEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x333d / size: 0x28 (40 bytes)
// Retail vtable @ 0x00f08858
class PCNoiseEffect : public PCRenderEffect {
public:
    // Retail: 0x0061a980 (PDB: 0x0061d4c0)
    explicit PCNoiseEffect(PCEffectManager* manager);

    // Retail: 0x0061aa70 (PDB: 0x0061d5b0)
    ~PCNoiseEffect() override;

    // Retail: 0x0061a500 (PDB: 0x0061d040)
    void AddParameters(const RenderFSEffect::NoiseParams& params, float weight);

    // Retail: 0x0061a5d0 (PDB: 0x0061d110)
    void BeginScene();

    // Retail: 0x0061a5f0 (PDB: 0x0061d130)
    void EndScene(PCRenderContext* context);

private:
    /* 0x04 */ float m_totalWeight;
    /* 0x08 */ uint32_t m_pad08;
    /* 0x0c */ RenderFSEffect::NoiseParams m_params;
    /* 0x20 */ PCDeviceTexture* m_noiseTexture;
    /* 0x24 */ PCEffectManager* m_manager;

    static void VerifyLayout()
    {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
        static_assert(offsetof(PCNoiseEffect, m_totalWeight) == 0x04, "PCNoiseEffect::m_totalWeight offset mismatch");
        static_assert(offsetof(PCNoiseEffect, m_params) == 0x0c, "PCNoiseEffect::m_params offset mismatch");
        static_assert(offsetof(PCNoiseEffect, m_noiseTexture) == 0x20, "PCNoiseEffect::m_noiseTexture offset mismatch");
        static_assert(offsetof(PCNoiseEffect, m_manager) == 0x24, "PCNoiseEffect::m_manager offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }
};

static_assert(sizeof(PCNoiseEffect) == 0x28, "cdc::PCNoiseEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCNOISEEFFECT_H
