#ifndef CDC_RENDER_PC_FSFX_PCCOLORDOFEFFECT_H
#define CDC_RENDER_PC_FSFX_PCCOLORDOFEFFECT_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCRenderEffect.h"

namespace cdc {

// PDB TI: 0x32e8 / size: 0x1564 (5476 bytes)
class PCColorDOFEffect : public PCRenderEffect {
public:
    explicit PCColorDOFEffect(PCEffectManager* manager); // PDB: 0x0061a1a0
    ~PCColorDOFEffect() override;                        // PDB: 0x0061a2f0

    void EndFrame();                                     // PDB: 0x0061a100
    void BeginScene();                                   // PDB: 0x0061a060
    void EndScene();                                     // PDB: 0x0061a380
    void AddParameters(const void* params);              // PDB: 0x00619de0
    void PrepareDoFTexture();                            // PDB: 0x0061a690

private:
    PCEffectManager* m_manager;    // 0x0004
    bool m_active;                 // 0x0008
    bool m_dofEnabled;             // 0x0009
    bool m_colorCorrectEnabled;    // 0x000a
    uint8_t m_pad0b;               // 0x000b
    float m_nearFocus;             // 0x000c
    float m_farFocus;              // 0x0010
    float m_blurRadius;            // 0x0014
    float m_saturation;            // 0x0018
    void* m_dofTexture;            // 0x001c
    uint8_t m_colorLut[0x1544];    // 0x0020
};
static_assert(sizeof(PCColorDOFEffect) == 0x1564, "cdc::PCColorDOFEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCCOLORDOFEFFECT_H
