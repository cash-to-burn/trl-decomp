#ifndef CDC_RENDER_PC_FSFX_PCBLOOMEFFECT_H
#define CDC_RENDER_PC_FSFX_PCBLOOMEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// Embedded PCDrawableList layout inside PCBloomEffect (+0x14, size 0x10)
struct PCBloomDrawableList {
    void* vtable;        // +0x00 (retail vtable 0x00efe0c0)
    void* m_memPool;     // +0x04 (from PCEffectManager +0x58)
    void* m_head;        // +0x08
    uint32_t m_count;    // +0x0c
};
static_assert(sizeof(PCBloomDrawableList) == 0x10, "cdc::PCBloomDrawableList size mismatch");

// PDB TI: 0x337a / size: 0x28 (40 bytes)
// Retail vtable @ 0x00f087bc
class PCBloomEffect : public PCRenderEffect {
public:
    // Retail: 0x00616e90 (PDB: 0x006199a0)
    explicit PCBloomEffect(PCEffectManager* manager);

    // Retail: 0x00616ec0 (PDB: 0x006199d0)
    ~PCBloomEffect() override;

    // Retail: 0x00616e00 (PDB: 0x00619910)
    void AddDrawable(PCDrawable* drawable);

    // Retail: 0x00616e10 (PDB: 0x00619920)
    void AddParameters(const RenderFSEffect::BloomParams& params, float weight);

    // Retail: 0x00616e70 (PDB: 0x00619980)
    void EndFrame();

    // Retail: 0x00616e80 (PDB: 0x00619990)
    void BeginScene();

    // Retail: 0x00616ef0 (PDB: 0x00619a00)
    void EndScene(PCRenderContext* context);

private:
    /* 0x04 */ float m_totalWeight;
    /* 0x08 */ RenderFSEffect::BloomParams m_params;
    /* 0x14 */ PCBloomDrawableList m_drawables;
    /* 0x24 */ PCEffectManager* m_manager;

    static void VerifyLayout()
    {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
        static_assert(offsetof(PCBloomEffect, m_totalWeight) == 0x04, "PCBloomEffect::m_totalWeight offset mismatch");
        static_assert(offsetof(PCBloomEffect, m_params) == 0x08, "PCBloomEffect::m_params offset mismatch");
        static_assert(offsetof(PCBloomEffect, m_drawables) == 0x14, "PCBloomEffect::m_drawables offset mismatch");
        static_assert(offsetof(PCBloomEffect, m_manager) == 0x24, "PCBloomEffect::m_manager offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }
};

static_assert(sizeof(PCBloomEffect) == 0x28, "cdc::PCBloomEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCBLOOMEFFECT_H
