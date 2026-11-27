#ifndef CDC_RENDER_RENDERFSEFFECT_H
#define CDC_RENDER_RENDERFSEFFECT_H

#include <cstddef>
#include <cstdint>

namespace cdc {

// 0x1664 in PDB / size: 0x1c78 (7288 bytes)
struct RenderFSEffect {
    // 0x1310 bytes
    struct ColourDOFParams {
        /* 0x0000 */ uint8_t m_anBBRed[3][256];
        /* 0x0300 */ uint8_t m_anBBGreen[3][256];
        /* 0x0600 */ uint8_t m_anBBBlue[3][256];
        /* 0x0900 */ uint8_t m_anSBRed[3][256];
        /* 0x0c00 */ uint8_t m_anSBGreen[3][256];
        /* 0x0f00 */ uint8_t m_anSBBlue[3][256];
        /* 0x1200 */ uint8_t m_anDOFCurve[256];
        /* 0x1300 */ float m_vBlur;
        /* 0x1304 */ float m_vAlpha;
        /* 0x1308 */ unsigned int m_nColour;
        /* 0x130c */ bool m_isUseZBuffer;
        /* 0x130d */ bool m_isColourConvertBackBuffer;
        /* 0x130e */ bool m_isEnabled;
        /* 0x130f */ bool m_isPad;
    };

    // 0x0910 bytes
    struct FinishParams {
        /* 0x000 */ uint8_t m_anSBRed[3][256];
        /* 0x300 */ uint8_t m_anSBGreen[3][256];
        /* 0x600 */ uint8_t m_anSBBlue[3][256];
        /* 0x900 */ float m_vBlurStrength;
        /* 0x904 */ float m_vBright;
        /* 0x908 */ bool m_isColourConvert;
        /* 0x909 */ bool m_isEnabled;
        /* 0x90a */ uint16_t m_pad1;
        /* 0x90c */ unsigned int m_pad2;
    };

    // 0x0014 bytes
    struct NoiseParams {
        /* 0x000 */ unsigned int m_nColour;
        /* 0x004 */ unsigned int m_nMinAlpha;
        /* 0x008 */ unsigned int m_nMaxAlpha;
        /* 0x00c */ unsigned int m_nTexStep;
        /* 0x010 */ bool m_isEnabled;
        /* 0x011 */ uint8_t pad011[3];
    };

    // 0x000c bytes
    struct BloomParams {
        /* 0x000 */ float m_vBlurStrength;
        /* 0x004 */ float m_vBright;
        /* 0x008 */ bool m_isEnabled;
        /* 0x009 */ uint8_t pad009[3];
    };

    // 0x0024 bytes
    struct FeedbackParams {
        /* 0x000 */ float m_vFrontAlpha;
        /* 0x004 */ float m_vBackAlpha;
        /* 0x008 */ float m_vBlurStrength;
        /* 0x00c */ float m_vScaleX;
        /* 0x010 */ float m_vScaleY;
        /* 0x014 */ float m_vShearX;
        /* 0x018 */ float m_vShearY;
        /* 0x01c */ unsigned int m_nColour;
        /* 0x020 */ bool m_isEnabled;
        /* 0x021 */ uint8_t pad021[3];
    };

    // 0x0014 bytes
    struct WaterParams {
        /* 0x000 */ float m_vBlur;
        /* 0x004 */ float m_vAmplitude;
        /* 0x008 */ float m_vSpeed;
        /* 0x00c */ unsigned int m_nColour;
        /* 0x010 */ bool m_isEnabled;
        /* 0x011 */ uint8_t pad011[3];
    };

    /* 0x0000 */ ColourDOFParams sColourDOF;
    /* 0x1310 */ FinishParams sFinish;
    /* 0x1c20 */ NoiseParams sNoise;
    /* 0x1c34 */ BloomParams sBloom;
    /* 0x1c40 */ FeedbackParams sFeedback;
    /* 0x1c64 */ WaterParams sWater;

    // 0x0042b9d0 (PDB: 0x0042c7b0 / ?Reset@RenderFSEffect@cdc@@QAEXXZ)
    void Reset();
};

static_assert(sizeof(RenderFSEffect::ColourDOFParams) == 0x1310, "ColourDOFParams size mismatch");
static_assert(sizeof(RenderFSEffect::FinishParams) == 0x910, "FinishParams size mismatch");
static_assert(sizeof(RenderFSEffect::NoiseParams) == 0x14, "NoiseParams size mismatch");
static_assert(sizeof(RenderFSEffect::BloomParams) == 0x0c, "BloomParams size mismatch");
static_assert(sizeof(RenderFSEffect::FeedbackParams) == 0x24, "FeedbackParams size mismatch");
static_assert(sizeof(RenderFSEffect::WaterParams) == 0x14, "WaterParams size mismatch");
static_assert(offsetof(RenderFSEffect, sFinish) == 0x1310, "RenderFSEffect::sFinish offset mismatch");
static_assert(offsetof(RenderFSEffect, sNoise) == 0x1c20, "RenderFSEffect::sNoise offset mismatch");
static_assert(offsetof(RenderFSEffect, sBloom) == 0x1c34, "RenderFSEffect::sBloom offset mismatch");
static_assert(offsetof(RenderFSEffect, sFeedback) == 0x1c40, "RenderFSEffect::sFeedback offset mismatch");
static_assert(offsetof(RenderFSEffect, sWater) == 0x1c64, "RenderFSEffect::sWater offset mismatch");
static_assert(sizeof(RenderFSEffect) == 0x1c78, "RenderFSEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_RENDERFSEFFECT_H
