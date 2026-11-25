#ifndef CDC_RENDER_PC_FSFX_PCFEEDBACKEFFECT_H
#define CDC_RENDER_PC_FSFX_PCFEEDBACKEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x3364 / size: 0x44 (68 bytes)
class PCFeedbackEffect : public PCRenderEffect, public PCInternalResource {
public:
    explicit PCFeedbackEffect(PCEffectManager* manager); // PDB: 0x0061c510
    ~PCFeedbackEffect() override = default;

    void EndFrame() override;                            // PDB: 0x0061c6a0
    void BeginScene() override;                          // PDB: 0x0061c710
    void EndScene() override;                            // PDB: 0x0061c770
    void AddParameters(const void* params) override;     // PDB: 0x0061c560

    void OnCreateDevice() override;                      // PDB: 0x0061c550
    void OnDestroyDevice() override;                     // PDB: 0x0061c750

private:
    PCEffectManager* m_manager;  // 0x08
    void* m_feedbackTexture;     // 0x0c
    void* m_feedbackSurface;     // 0x10
    bool m_active;               // 0x14
    bool m_hasPrevFrame;         // 0x15
    uint8_t m_pad16[2];          // 0x16
    float m_alpha;               // 0x18
    float m_zoomX;               // 0x1c
    float m_zoomY;               // 0x20
    float m_offsetX;             // 0x24
    float m_offsetY;             // 0x28
    float m_r;                   // 0x2c
    float m_g;                   // 0x30
    float m_b;                   // 0x34
    uint32_t m_width;            // 0x38
    uint32_t m_height;           // 0x3c
    uint32_t m_flags;            // 0x40
};
static_assert(sizeof(PCFeedbackEffect) == 0x44, "cdc::PCFeedbackEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCFEEDBACKEFFECT_H
