#ifndef CDC_RENDER_PC_FSFX_PCFEEDBACKEFFECT_H
#define CDC_RENDER_PC_FSFX_PCFEEDBACKEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x3364 / size: 0x44 (68 bytes)
// Retail vtables: primary @ 0x00f08814, PCInternalResource @ 0x00f08818
class PCFeedbackEffect : public PCRenderEffect, public PCInternalResource {
public:
    // Retail: 0x00619a00 (PDB: 0x0061c510)
    explicit PCFeedbackEffect(PCEffectManager* manager);

    // Retail: 0x0061a0c0 (PDB: 0x0061cbe0)
    ~PCFeedbackEffect() override;

    // Retail: 0x00619a40 (PDB: 0x0061c550)
    void OnCreateDevice() override;

    // Retail: 0x00619c30 (PDB: 0x0061c750)
    void OnDestroyDevice() override;

    // Retail: 0x00619a40 (PDB: 0x0061c560)
    void AddParameters(const RenderFSEffect::FeedbackParams& params, float weight);

    // Retail: 0x00619b80 (PDB: 0x0061c6a0)
    void EndFrame(PCRenderContext* context);

    // Retail: 0x00619bf0 (PDB: 0x0061c710)
    void BeginScene();

    // Retail: 0x00619c50 (PDB: 0x0061c770)
    void EndScene(PCRenderContext* context);

private:
    // Retail PCInternalResource is 0x0c bytes (vtable + prev/next links); stub base is 0x04 bytes.
    /* 0x08 */ uint32_t m_internalResourceLinks[2];
    /* 0x10 */ float m_totalWeight;
    /* 0x14 */ RenderFSEffect::FeedbackParams m_params;
    /* 0x38 */ PCDeviceTexture* m_feedbackTexture;
    /* 0x3c */ bool m_captureRequested;
    /* 0x3d */ bool m_hasPrevFrame;
    /* 0x3e */ uint8_t m_pad3e[2];
    /* 0x40 */ PCEffectManager* m_manager;

    static void VerifyLayout()
    {
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
        static_assert(offsetof(PCFeedbackEffect, m_totalWeight) == 0x10, "PCFeedbackEffect::m_totalWeight offset mismatch");
        static_assert(offsetof(PCFeedbackEffect, m_params) == 0x14, "PCFeedbackEffect::m_params offset mismatch");
        static_assert(offsetof(PCFeedbackEffect, m_feedbackTexture) == 0x38, "PCFeedbackEffect::m_feedbackTexture offset mismatch");
        static_assert(offsetof(PCFeedbackEffect, m_captureRequested) == 0x3c, "PCFeedbackEffect::m_captureRequested offset mismatch");
        static_assert(offsetof(PCFeedbackEffect, m_hasPrevFrame) == 0x3d, "PCFeedbackEffect::m_hasPrevFrame offset mismatch");
        static_assert(offsetof(PCFeedbackEffect, m_manager) == 0x40, "PCFeedbackEffect::m_manager offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }
};

static_assert(sizeof(PCFeedbackEffect) == 0x44, "cdc::PCFeedbackEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCFEEDBACKEFFECT_H
