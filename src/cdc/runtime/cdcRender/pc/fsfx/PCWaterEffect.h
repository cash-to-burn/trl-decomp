#ifndef CDC_RENDER_PC_FSFX_PCWATEREFFECT_H
#define CDC_RENDER_PC_FSFX_PCWATEREFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x30a8 / size: 0x38 (56 bytes)
class PCWaterEffect : public PCRenderEffect {
public:
    explicit PCWaterEffect(PCEffectManager* manager); // PDB: 0x0061db80
    ~PCWaterEffect() override = default;

    void BeginScene();                                // PDB: 0x0061d6a0
    void EndScene();                                  // PDB: 0x0061d6c0
    void AddDrawable(void* drawable);                 // PDB: 0x0061d5f0
    void AddParameters(const void* params);           // PDB: 0x0061d600
    void UpdateTime(float dt);                        // PDB: 0x0061db50

private:
    PCEffectManager* m_manager; // 0x04
    bool m_active;              // 0x08
    uint8_t m_pad09[3];         // 0x09
    float m_time;               // 0x0c
    float m_refractionScale;    // 0x10
    float m_reflectionScale;    // 0x14
    float m_waveSpeed;          // 0x18
    float m_waveFreq;           // 0x1c
    float m_tintR;              // 0x20
    float m_tintG;              // 0x24
    float m_tintB;              // 0x28
    float m_tintA;              // 0x2c
    void* m_rippleTexture;      // 0x30
    uint32_t m_flags;           // 0x34
};
static_assert(sizeof(PCWaterEffect) == 0x38, "cdc::PCWaterEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCWATEREFFECT_H
