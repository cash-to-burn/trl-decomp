#ifndef CDC_RENDER_PC_FSFX_PCEFFECTMANAGER_H
#define CDC_RENDER_PC_FSFX_PCEFFECTMANAGER_H

#include "cdc/runtime/cdcRender/RenderFSEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"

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
class PCDeviceTexture;
class PCRenderContext;
class PCRenderTarget;
class PCDrawable;
class TransientHeapAllocator;
class PCBufferManager;

// PDB TI: 0x2f97 / size: 0x60 (96 bytes)
class PCEffectManager {
public:
    static constexpr uint32_t kMaxBlur = 4u; // PDB: 0x00efd940 / retail: 0x00efae30

    PCEffectManager();

    // Retail: 0x00618f60 (PDB: 0x0061ba70)
    PCEffectManager(
        bool enabled,
        TransientHeapAllocator* memPool,
        uint32_t width,
        uint32_t height,
        PCBufferManager* bufferManager);

    // Retail: 0x00619700 (PDB: 0x0061c210)
    ~PCEffectManager();

    // Retail: 0x0046d7e0 / ICF (PDB: 0x004702f0)
    void BeginFrame();

    // Retail: 0x00619150 (PDB: 0x0061bc60)
    void EndFrame(PCRenderContext* context);

    // Retail: 0x00617fa0 (PDB: 0x0061aab0)
    void BeginScene();

    // Retail: 0x006180c0 (PDB: 0x0061abd0)
    void EndScene(PCRenderContext* context);

    // Retail: 0x00617fe0 (PDB: 0x0061aaf0)
    void AddDrawable(PCDrawable* drawable);

    // Retail: 0x00618020 (PDB: 0x0061ab30)
    void AddParameters(RenderFSEffect* effect, float weight);

    // Retail: 0x00618090 (PDB: 0x0061aba0)
    void AddWaterParameters(const RenderFSEffect::WaterParams* params, float weight);

    // Retail: 0x00617f90 (PDB: 0x0061aaa0)
    void DrawWaterEffect(PCRenderContext* context);

    // Retail: 0x006180a0 (PDB: 0x0061abb0)
    bool PrepareDoFTexture(PCColorDOFDrawableList& drawables);

    // Retail: 0x00618110 (PDB: 0x0061ac20)
    void UpdateTime(float dt);

    // Retail: 0x006197c0 (PDB: 0x0061c2d0)
    void Resize(int width, int height);

    // Retail: 0x00618120 (PDB: 0x0061ac30)
    void Gaussian3x3(PCDeviceTexture* dst, PCDeviceTexture* src, uint32_t alpha);

    // Retail: 0x00618500 (PDB: 0x0061b010)
    void DownSample(PCDeviceTexture* dst, PCDeviceTexture* src);

    // Retail: 0x00616db0 (PDB: 0x006198c0) — 10-arg overload defined in PCBloomEffect.cpp
    void DrawQuad(
        PCDeviceTexture* tex0,
        PCDeviceTexture* tex1,
        float x0,
        float y0,
        float x1,
        float y1,
        uint32_t color0,
        uint32_t color1,
        uint32_t blendMode,
        uint32_t combiner);

    // Retail: 0x00618920 (PDB: 0x0061b430)
    void DrawQuad(
        PCDeviceTexture* tex0,
        PCDeviceTexture* tex1,
        float x0,
        float y0,
        float x1,
        float y1,
        float u0,
        float v0,
        float u1,
        float v1,
        uint32_t color0,
        uint32_t polyFlags,
        uint32_t blendMode,
        uint32_t combiner);

    // Retail: 0x00618cc0 (PDB: 0x0061b7d0)
    void DrawQuadNoSetup(
        float x0,
        float y0,
        float x1,
        float y1,
        float u0,
        float v0,
        float u1,
        float v1,
        uint32_t color);

    // Retail: 0x00619240 (PDB: 0x0061bd50)
    void ColorConvertTextureToTarget(
        PCRenderTarget* target,
        PCDeviceTexture* src,
        uint8_t (*redLut)[256],
        uint8_t (*greenLut)[256],
        uint8_t (*blueLut)[256]);

    // Retail: 0x00619650 (PDB: 0x0061c160)
    PCDeviceTexture* ColorConvertTexture(
        PCDeviceTexture* src,
        uint8_t (*redLut)[256],
        uint8_t (*greenLut)[256],
        uint8_t (*blueLut)[256]);

    // Retail: 0x00619800 (PDB: 0x0061c310)
    void ColorConvertBackBuffer(
        uint8_t (*redLut)[256],
        uint8_t (*greenLut)[256],
        uint8_t (*blueLut)[256],
        PCRenderContext* context);

    // Retail: 0x00619880 (PDB: 0x0061c390)
    PCDeviceTexture* Blur(PCDeviceTexture* src, float radius);

private:
    // Retail: 0x00618890 (PDB: 0x0061b3a0)
    void CreateBuffers(int width, int height);

    // Retail: 0x006196c0 (PDB: 0x0061c1d0)
    void DestroyBuffers();

    /* 0x00 */ bool m_enabled;
    /* 0x01 */ uint8_t m_pad01[3];
    /* 0x04 */ uint32_t m_width;
    /* 0x08 */ uint32_t m_height;
    /* 0x0c */ PCBloomEffect* m_bloomEffect;
    /* 0x10 */ PCColorDOFEffect* m_colorDofEffect;
    /* 0x14 */ PCFeedbackEffect* m_feedbackEffect;
    /* 0x18 */ PCFinishEffect* m_finishEffect;
    /* 0x1c */ PCNoiseEffect* m_noiseEffect;
    /* 0x20 */ PCWaterEffect* m_waterEffect;
    /* 0x24 */ uint32_t m_pad24;
    /* 0x28 */ PCDeviceTexture* m_blurBuffers[4];
    /* 0x38 */ void* m_blurShaderTable;
    /* 0x3c */ void* m_colorConvertPS;
    /* 0x40 */ void* m_ccLutRed;
    /* 0x44 */ void* m_ccLutGreen;
    /* 0x48 */ void* m_ccLutBlue;
    /* 0x4c */ PCDeviceTexture* m_motionBlurTexture;
    /* 0x50 */ bool m_hasMotionBlurFrame;
    /* 0x51 */ uint8_t m_pad51[3];
    /* 0x54 */ float m_motionBlurAlpha;
    /* 0x58 */ TransientHeapAllocator* m_memPool;
    /* 0x5c */ PCBufferManager* m_bufferManager;

    static void VerifyLayout()
    {
        static_assert(offsetof(PCEffectManager, m_enabled) == 0x00, "PCEffectManager::m_enabled offset mismatch");
        static_assert(offsetof(PCEffectManager, m_width) == 0x04, "PCEffectManager::m_width offset mismatch");
        static_assert(offsetof(PCEffectManager, m_height) == 0x08, "PCEffectManager::m_height offset mismatch");
        static_assert(offsetof(PCEffectManager, m_bloomEffect) == 0x0c, "PCEffectManager::m_bloomEffect offset mismatch");
        static_assert(offsetof(PCEffectManager, m_colorDofEffect) == 0x10, "PCEffectManager::m_colorDofEffect offset mismatch");
        static_assert(offsetof(PCEffectManager, m_feedbackEffect) == 0x14, "PCEffectManager::m_feedbackEffect offset mismatch");
        static_assert(offsetof(PCEffectManager, m_finishEffect) == 0x18, "PCEffectManager::m_finishEffect offset mismatch");
        static_assert(offsetof(PCEffectManager, m_noiseEffect) == 0x1c, "PCEffectManager::m_noiseEffect offset mismatch");
        static_assert(offsetof(PCEffectManager, m_waterEffect) == 0x20, "PCEffectManager::m_waterEffect offset mismatch");
        static_assert(offsetof(PCEffectManager, m_blurBuffers) == 0x28, "PCEffectManager::m_blurBuffers offset mismatch");
        static_assert(offsetof(PCEffectManager, m_blurShaderTable) == 0x38, "PCEffectManager::m_blurShaderTable offset mismatch");
        static_assert(offsetof(PCEffectManager, m_colorConvertPS) == 0x3c, "PCEffectManager::m_colorConvertPS offset mismatch");
        static_assert(offsetof(PCEffectManager, m_ccLutRed) == 0x40, "PCEffectManager::m_ccLutRed offset mismatch");
        static_assert(offsetof(PCEffectManager, m_ccLutGreen) == 0x44, "PCEffectManager::m_ccLutGreen offset mismatch");
        static_assert(offsetof(PCEffectManager, m_ccLutBlue) == 0x48, "PCEffectManager::m_ccLutBlue offset mismatch");
        static_assert(offsetof(PCEffectManager, m_motionBlurTexture) == 0x4c, "PCEffectManager::m_motionBlurTexture offset mismatch");
        static_assert(offsetof(PCEffectManager, m_hasMotionBlurFrame) == 0x50, "PCEffectManager::m_hasMotionBlurFrame offset mismatch");
        static_assert(offsetof(PCEffectManager, m_motionBlurAlpha) == 0x54, "PCEffectManager::m_motionBlurAlpha offset mismatch");
        static_assert(offsetof(PCEffectManager, m_memPool) == 0x58, "PCEffectManager::m_memPool offset mismatch");
        static_assert(offsetof(PCEffectManager, m_bufferManager) == 0x5c, "PCEffectManager::m_bufferManager offset mismatch");
    }
};

static_assert(sizeof(PCEffectManager) == 0x60, "cdc::PCEffectManager size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCEFFECTMANAGER_H
