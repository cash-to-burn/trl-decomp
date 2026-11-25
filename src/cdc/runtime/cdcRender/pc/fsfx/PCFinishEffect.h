#ifndef CDC_RENDER_PC_FSFX_PCFINISHEFFECT_H
#define CDC_RENDER_PC_FSFX_PCFINISHEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x3352 / size: 0xa20 (2592 bytes)
class PCFinishEffect : public PCRenderEffect {
public:
    explicit PCFinishEffect(PCEffectManager* manager); // PDB: 0x0061cc30
    ~PCFinishEffect() override = default;

    void BeginScene() override;                        // PDB: 0x0061cdd0
    void EndScene() override;                          // PDB: 0x0061ce40
    void AddParameters(const void* params) override;   // PDB: 0x0061cc70

private:
    PCEffectManager* m_manager;  // 0x004
    bool m_active;               // 0x008
    uint8_t m_pad09[3];          // 0x009
    float m_fadeAlpha;           // 0x00c
    uint32_t m_fadeColor;        // 0x010
    float m_gamma;               // 0x014
    float m_brightness;          // 0x018
    float m_contrast;            // 0x01c
    uint8_t m_lutData[0xa00];    // 0x020
};
static_assert(sizeof(PCFinishEffect) == 0xa20, "cdc::PCFinishEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCFINISHEFFECT_H
