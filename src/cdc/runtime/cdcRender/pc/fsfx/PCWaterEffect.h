#ifndef CDC_RENDER_PC_FSFX_PCWATEREFFECT_H
#define CDC_RENDER_PC_FSFX_PCWATEREFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// Embedded PCDrawableList layout inside PCWaterEffect (+0x24, size 0x10)
struct PCWaterDrawableList {
    void* vtable;        // +0x00 (retail vtable 0x00efe0c0)
    void* m_memPool;     // +0x04 (from PCEffectManager +0x58)
    void* m_head;        // +0x08
    uint32_t m_count;    // +0x0c
};
static_assert(sizeof(PCWaterDrawableList) == 0x10, "cdc::PCWaterDrawableList size mismatch");

// PDB TI: 0x30a8 / size: 0x38 (56 bytes)
// Retail vtable @ 0x00f08870
class PCWaterEffect : public PCRenderEffect {
public:
    // Retail: 0x0061b040 (PDB: 0x0061db80)
    explicit PCWaterEffect(PCEffectManager* manager);

    // Retail: 0x0061b080 (PDB: 0x0061dbc0)
    ~PCWaterEffect() override;

    // Retail: 0x0061aab0 (PDB: 0x0061d5f0)
    void AddDrawable(PCDrawable* drawable);

    // Retail: 0x0061aac0 (PDB: 0x0061d600)
    void AddParameters(const RenderFSEffect::WaterParams& params, float weight);

    // Retail: 0x0061ab60 (PDB: 0x0061d6a0)
    void BeginScene();

    // Retail: 0x0061ab80 (PDB: 0x0061d6c0)
    void EndScene(PCRenderContext* context);

    // Retail: 0x0061b010 (PDB: 0x0061db50)
    void UpdateTime(float dt);

private:
    /* 0x04 */ float m_totalWeight;
    /* 0x08 */ RenderFSEffect::WaterParams m_params;
    /* 0x1c */ float m_phase;
    /* 0x20 */ float m_currentSpeed;
    /* 0x24 */ PCWaterDrawableList m_drawables;
    /* 0x34 */ PCEffectManager* m_manager;

    static void VerifyLayout()
    {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
        static_assert(offsetof(PCWaterEffect, m_totalWeight) == 0x04, "PCWaterEffect::m_totalWeight offset mismatch");
        static_assert(offsetof(PCWaterEffect, m_params) == 0x08, "PCWaterEffect::m_params offset mismatch");
        static_assert(offsetof(PCWaterEffect, m_phase) == 0x1c, "PCWaterEffect::m_phase offset mismatch");
        static_assert(offsetof(PCWaterEffect, m_currentSpeed) == 0x20, "PCWaterEffect::m_currentSpeed offset mismatch");
        static_assert(offsetof(PCWaterEffect, m_drawables) == 0x24, "PCWaterEffect::m_drawables offset mismatch");
        static_assert(offsetof(PCWaterEffect, m_manager) == 0x34, "PCWaterEffect::m_manager offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }
};

static_assert(sizeof(PCWaterEffect) == 0x38, "cdc::PCWaterEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCWATEREFFECT_H
