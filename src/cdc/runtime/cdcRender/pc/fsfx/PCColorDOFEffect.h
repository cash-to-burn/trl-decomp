#ifndef CDC_RENDER_PC_FSFX_PCCOLORDOFEFFECT_H
#define CDC_RENDER_PC_FSFX_PCCOLORDOFEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// Embedded PCDrawableList layout inside PCColorDOFEffect (+0x154c, size 0x10)
struct PCColorDOFDrawableList {
    void* vtable;        // +0x00 (retail vtable 0x00efe0c0)
    void* m_memPool;     // +0x04 (from PCEffectManager +0x58)
    void* m_head;        // +0x08
    uint32_t m_count;    // +0x0c
};
static_assert(sizeof(PCColorDOFDrawableList) == 0x10, "cdc::PCColorDOFDrawableList size mismatch");

// PDB TI: 0x32e8 / size: 0x1564 (5476 bytes)
// Retail vtable @ 0x00f087d4
class PCColorDOFEffect : public PCRenderEffect {
public:
    // Retail: 0x00617690 (PDB: 0x0061a1a0)
    explicit PCColorDOFEffect(PCEffectManager* manager);

    // Retail: 0x006177e0 (PDB: 0x0061a2f0)
    ~PCColorDOFEffect() override;

    // Retail: 0x006172d0 (PDB: 0x00619de0)
    void AddParameters(const RenderFSEffect::ColourDOFParams& params, float weight);

    // Retail: 0x00617550 (PDB: 0x0061a060)
    void BeginScene();

    // Retail: 0x006175f0 (PDB: 0x0061a100)
    void EndFrame();

    // Retail: 0x00617870 (PDB: 0x0061a380)
    void EndScene(PCRenderContext* context);

    // Retail: 0x00617b80 (PDB: 0x0061a690)
    bool PrepareDoFTexture(PCColorDOFDrawableList& drawables);

private:
    /* 0x0004 */ float m_totalWeight;
    /* 0x0008 */ float m_dofCurveWeight;
    /* 0x000c */ float m_bbColorWeight;
    /* 0x0010 */ RenderFSEffect::ColourDOFParams m_params;
    /* 0x1320 */ bool m_prepared;
    /* 0x1321 */ uint8_t m_pad1321[3];
    /* 0x1324 */ float m_blurScale;
    /* 0x1328 */ uint8_t m_fullLUT[256];
    /* 0x1428 */ uint8_t m_identityLUT[256];
    /* 0x1528 */ PCDeviceTexture* m_dofCurveTexture;
    /* 0x152c */ void* m_dofPixelShader;
    /* 0x1530 */ uint8_t m_psTable[0x1c];
    /* 0x154c */ PCColorDOFDrawableList m_drawables;
    /* 0x155c */ PCDeviceTexture* m_dofTexture;
    /* 0x1560 */ PCEffectManager* m_manager;

    static void VerifyLayout()
    {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
        static_assert(offsetof(PCColorDOFEffect, m_totalWeight) == 0x0004, "PCColorDOFEffect::m_totalWeight offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_dofCurveWeight) == 0x0008, "PCColorDOFEffect::m_dofCurveWeight offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_bbColorWeight) == 0x000c, "PCColorDOFEffect::m_bbColorWeight offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_params) == 0x0010, "PCColorDOFEffect::m_params offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_prepared) == 0x1320, "PCColorDOFEffect::m_prepared offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_blurScale) == 0x1324, "PCColorDOFEffect::m_blurScale offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_fullLUT) == 0x1328, "PCColorDOFEffect::m_fullLUT offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_identityLUT) == 0x1428, "PCColorDOFEffect::m_identityLUT offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_dofCurveTexture) == 0x1528, "PCColorDOFEffect::m_dofCurveTexture offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_dofPixelShader) == 0x152c, "PCColorDOFEffect::m_dofPixelShader offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_psTable) == 0x1530, "PCColorDOFEffect::m_psTable offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_drawables) == 0x154c, "PCColorDOFEffect::m_drawables offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_dofTexture) == 0x155c, "PCColorDOFEffect::m_dofTexture offset mismatch");
        static_assert(offsetof(PCColorDOFEffect, m_manager) == 0x1560, "PCColorDOFEffect::m_manager offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }
};

static_assert(sizeof(PCColorDOFEffect) == 0x1564, "cdc::PCColorDOFEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCCOLORDOFEFFECT_H
