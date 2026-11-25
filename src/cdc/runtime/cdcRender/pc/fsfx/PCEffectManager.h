#ifndef CDC_RENDER_PC_FSFX_PCEFFECTMANAGER_H
#define CDC_RENDER_PC_FSFX_PCEFFECTMANAGER_H

#include <cstddef>
#include <cstdint>

namespace cdc {

class PCRenderEffect;
class PCBloomEffect;
class PCFinishEffect;
class PCNoiseEffect;
class PCWaterEffect;
class PCFeedbackEffect;
class PCColorDOFEffect;

// PDB TI: 0x2f97 / size: 0x60 (96 bytes)
class PCEffectManager {
public:
    PCEffectManager();
    ~PCEffectManager();

    void BeginFrame();                                     // PDB: 0x004702f0
    void BeginScene();                                     // PDB: 0x0061aab0
    void AddDrawable(void* drawable);                      // PDB: 0x0061aaf0
    void AddParameters(int effectType, const void* params);// PDB: 0x0061ab30
    void AddWaterParameters(const void* params);           // PDB: 0x0061aba0
    void DrawWaterEffect();                                // PDB: 0x0061aaa0
    void PrepareDoFTexture();                              // PDB: 0x0061abb0
    void EndScene();                                       // PDB: 0x0061abd0
    void UpdateTime(float dt);                             // PDB: 0x0061ac20
    void Gaussian3x3(void* srcTex, void* dstSurf);         // PDB: 0x0061ac30
    void DownSample(void* srcTex, void* dstSurf);          // PDB: 0x0061b010
    void CreateBuffers(uint32_t width, uint32_t height);   // PDB: 0x0061b3a0
    void DrawQuad(float u0, float v0, float u1, float v1); // PDB: 0x0061b430

private:
    PCBloomEffect* m_bloomEffect;          // 0x00
    PCFinishEffect* m_finishEffect;        // 0x04
    PCNoiseEffect* m_noiseEffect;          // 0x08
    PCWaterEffect* m_waterEffect;          // 0x0c
    PCFeedbackEffect* m_feedbackEffect;    // 0x10
    PCColorDOFEffect* m_colorDofEffect;    // 0x14
    PCRenderEffect* m_effects[6];          // 0x18
    void* m_fullSceneTarget;               // 0x30
    void* m_halfSceneTarget;               // 0x34
    void* m_quarterSceneTargetA;           // 0x38
    void* m_quarterSceneTargetB;           // 0x3c
    void* m_quadVB;                        // 0x40
    uint32_t m_width;                      // 0x44
    uint32_t m_height;                     // 0x48
    bool m_enabled;                        // 0x4c
    bool m_buffersCreated;                 // 0x4d
    uint8_t m_pad4e[2];                    // 0x4e
    uint32_t m_reserved[4];                // 0x50
};
static_assert(sizeof(PCEffectManager) == 0x60, "cdc::PCEffectManager size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCEFFECTMANAGER_H
