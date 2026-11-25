#ifndef CDC_RENDER_PC_FSFX_PCNOISEEFFECT_H
#define CDC_RENDER_PC_FSFX_PCNOISEEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x333d / size: 0x28 (40 bytes)
class PCNoiseEffect : public PCRenderEffect {
public:
    explicit PCNoiseEffect(PCEffectManager* manager); // PDB: 0x0061d4c0
    ~PCNoiseEffect() override = default;

    void BeginScene() override;                       // PDB: 0x0061d110
    void EndScene() override;                         // PDB: 0x0061d130
    void AddParameters(const void* params) override;  // PDB: 0x0061d040

private:
    PCEffectManager* m_manager;  // 0x04
    void* m_noiseTexture;        // 0x08
    bool m_active;               // 0x0c
    uint8_t m_pad0d[3];          // 0x0d
    float m_intensity;           // 0x10
    float m_scale;               // 0x14
    float m_offsetU;             // 0x18
    float m_offsetV;             // 0x1c
    uint32_t m_seed;             // 0x20
    uint32_t m_flags;            // 0x24
};
static_assert(sizeof(PCNoiseEffect) == 0x28, "cdc::PCNoiseEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCNOISEEFFECT_H
