#ifndef CDC_RENDER_PC_FSFX_PCFINISHEFFECT_H
#define CDC_RENDER_PC_FSFX_PCFINISHEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x3352 / size: 0xa20 (2592 bytes)
// Retail vtable @ 0x00f08840 (inherits PCRenderEffect vtable directly)
class PCFinishEffect : public PCRenderEffect {
public:
    // Retail: 0x0061a110 (PDB: 0x0061cc30)
    explicit PCFinishEffect(PCEffectManager* manager);

    // Retail: 0x0061a150 (PDB: 0x0061cc70)
    void AddParameters(const RenderFSEffect::FinishParams& params, float weight);

    // Retail: 0x0061a2b0 (PDB: 0x0061cdd0)
    void BeginScene();

    // Retail: 0x0061a300 (PDB: 0x0061ce40)
    void EndScene(PCRenderContext* context);

private:
    /* 0x004 */ float m_totalWeight;
    /* 0x008 */ float m_paletteWeight;
    /* 0x00c */ RenderFSEffect::FinishParams m_params;
    /* 0x91c */ uint8_t m_identityLUT[256];
    /* 0xa1c */ PCEffectManager* m_manager;

    static void VerifyLayout()
    {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
        static_assert(offsetof(PCFinishEffect, m_totalWeight) == 0x004, "PCFinishEffect::m_totalWeight offset mismatch");
        static_assert(offsetof(PCFinishEffect, m_paletteWeight) == 0x008, "PCFinishEffect::m_paletteWeight offset mismatch");
        static_assert(offsetof(PCFinishEffect, m_params) == 0x00c, "PCFinishEffect::m_params offset mismatch");
        static_assert(offsetof(PCFinishEffect, m_identityLUT) == 0x91c, "PCFinishEffect::m_identityLUT offset mismatch");
        static_assert(offsetof(PCFinishEffect, m_manager) == 0xa1c, "PCFinishEffect::m_manager offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }
};

static_assert(sizeof(PCFinishEffect) == 0xa20, "cdc::PCFinishEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCFINISHEFFECT_H
