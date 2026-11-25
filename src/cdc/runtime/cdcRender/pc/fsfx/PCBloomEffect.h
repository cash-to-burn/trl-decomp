#ifndef CDC_RENDER_PC_FSFX_PCBLOOMEFFECT_H
#define CDC_RENDER_PC_FSFX_PCBLOOMEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x337a / size: 0x28 (40 bytes)
class PCBloomEffect : public PCRenderEffect {
public:
    explicit PCBloomEffect(PCEffectManager* manager); // PDB: 0x006199a0
    ~PCBloomEffect() override = default;

    void EndFrame() override;                         // PDB: 0x00619980
    void BeginScene() override;                       // PDB: 0x00619990
    void EndScene() override;                         // PDB: 0x00619a00
    void AddDrawable(void* drawable) override;        // PDB: 0x00619910
    void AddParameters(const void* params) override;  // PDB: 0x00619920

private:
    PCEffectManager* m_manager; // 0x04
    bool m_active;              // 0x08
    uint8_t m_pad09[3];         // 0x09
    float m_threshold;          // 0x0c
    float m_intensity;          // 0x10
    float m_blurScale;          // 0x14
    float m_r;                  // 0x18
    float m_g;                  // 0x1c
    float m_b;                  // 0x20
    uint32_t m_flags;           // 0x24
};
static_assert(sizeof(PCBloomEffect) == 0x28, "cdc::PCBloomEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCBLOOMEFFECT_H
