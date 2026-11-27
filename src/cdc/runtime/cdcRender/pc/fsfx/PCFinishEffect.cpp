#include "cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cstring>

namespace cdc {

namespace {

using AllocBufferFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t);
using DeviceCopyFn = void(__thiscall*)(void*, void*, const void*, void*, const void*);
using DeviceRestoreTargetFn = bool(__thiscall*)(void*);
using DeviceRestoreDepthFn = bool(__thiscall*)(void*);
using TextureAddRefFn = void(__thiscall*)(void*);
using TextureReleaseFn = void(__thiscall*)(void*);

} // namespace

// Retail: 0x0061a110 (PDB: 0x0061cc30)
PCFinishEffect::PCFinishEffect(PCEffectManager* manager)
{
    m_manager = manager;
    for (uint32_t i = 0; i < 256u; ++i) {
        m_identityLUT[i] = static_cast<uint8_t>(i);
    }
}

// Retail: 0x0061a150 (PDB: 0x0061cc70)
void PCFinishEffect::AddParameters(const RenderFSEffect::FinishParams& params, float weight)
{
    if (!params.m_isEnabled) {
        return;
    }

    m_params.m_isEnabled = true;

    m_params.m_vBlurStrength += weight * params.m_vBlurStrength;
    if (m_params.m_vBlurStrength > 4.0f) {
        m_params.m_vBlurStrength = 4.0f;
    }

    m_params.m_vBright += weight * params.m_vBright;
    if (m_params.m_vBright > 2.0f) {
        m_params.m_vBright = 2.0f;
    }

    m_totalWeight += weight;

    if (params.m_isColourConvert) {
        m_params.m_isColourConvert = true;
        BlendPalette(m_params.m_anSBRed[0], params.m_anSBRed[0], weight);
        BlendPalette(m_params.m_anSBRed[1], params.m_anSBRed[1], weight);
        BlendPalette(m_params.m_anSBRed[2], params.m_anSBRed[2], weight);
        BlendPalette(m_params.m_anSBGreen[0], params.m_anSBGreen[0], weight);
        BlendPalette(m_params.m_anSBGreen[1], params.m_anSBGreen[1], weight);
        BlendPalette(m_params.m_anSBGreen[2], params.m_anSBGreen[2], weight);
        BlendPalette(m_params.m_anSBBlue[0], params.m_anSBBlue[0], weight);
        BlendPalette(m_params.m_anSBBlue[1], params.m_anSBBlue[1], weight);
        BlendPalette(m_params.m_anSBBlue[2], params.m_anSBBlue[2], weight);
        m_paletteWeight += weight;
    }
}

// Retail: 0x0061a2b0 (PDB: 0x0061cdd0)
void PCFinishEffect::BeginScene()
{
    m_params.m_isEnabled = false;
    std::memset(m_params.m_anSBRed, 0, sizeof(m_params.m_anSBRed));
    std::memset(m_params.m_anSBGreen, 0, sizeof(m_params.m_anSBGreen));
    std::memset(m_params.m_anSBBlue, 0, sizeof(m_params.m_anSBBlue));
    m_params.m_vBlurStrength = 0.0f;
    m_params.m_vBright = 0.0f;
    m_params.m_isColourConvert = false;
    m_totalWeight = 0.0f;
    m_paletteWeight = 0.0f;
}

// Retail: 0x0061a300 (PDB: 0x0061ce40)
void PCFinishEffect::EndScene(PCRenderContext* context)
{
    if (!m_params.m_isEnabled) {
        return;
    }

    if (m_params.m_isColourConvert) {
        const float remainingWeight = 1.0f - m_paletteWeight;
        if (remainingWeight > 0.0f) {
            BlendPalette(m_params.m_anSBRed[0], m_identityLUT, remainingWeight);
            BlendPalette(m_params.m_anSBGreen[1], m_identityLUT, remainingWeight);
            BlendPalette(m_params.m_anSBBlue[2], m_identityLUT, remainingWeight);
        }
    }

    if (!m_manager || !context) {
        return;
    }

    auto* bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
    auto* backTarget = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c);

    const uint32_t halfW = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
    const uint32_t halfH = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
    PCDeviceTexture* downsampled = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW, halfH);

    void* dstSurf = downsampled ? (reinterpret_cast<uint8_t*>(downsampled) + 0x10) : nullptr;
    void* srcSurf = backTarget ? (backTarget + 0x0c) : nullptr;
    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, srcSurf, nullptr, dstSurf, nullptr);

    PCDeviceTexture* colorConverted = nullptr;
    if (m_params.m_isColourConvert) {
        colorConverted = m_manager->ColorConvertTexture(
            downsampled,
            m_params.m_anSBRed,
            m_params.m_anSBGreen,
            m_params.m_anSBBlue);
    } else {
        auto** vtblDown = *reinterpret_cast<void***>(downsampled);
        reinterpret_cast<TextureAddRefFn>(vtblDown[0x14 / 4])(downsampled);
        colorConverted = downsampled;
    }

    PCDeviceTexture* blurred = m_manager->Blur(colorConverted, m_params.m_vBlurStrength);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (reinterpret_cast<DeviceRestoreTargetFn>(0x00ec5560)(devMgr)) {
        reinterpret_cast<DeviceRestoreDepthFn>(0x00ec5580)(devMgr);
    }

    const uint32_t targetW = *reinterpret_cast<uint32_t*>(backTarget + 0x10);
    const uint32_t targetH = *reinterpret_cast<uint32_t*>(backTarget + 0x14);
    const float widthF = static_cast<float>(targetW);
    const float heightF = static_cast<float>(targetH);

    float bright = m_params.m_vBright;
    if (bright > 2.0f) {
        bright = 2.0f;
    } else if (bright < 0.0f) {
        bright = 0.0f;
    }
    const uint32_t alpha = static_cast<uint32_t>(bright * 127.5f);
    const uint32_t compositeColor = (alpha << 24) | 0x00ffffffu;

    m_manager->DrawQuad(
        blurred,
        nullptr,
        0.0f,
        0.0f,
        widthF,
        heightF,
        0.0f,
        0.0f,
        1.0f,
        1.0f,
        compositeColor,
        0u,
        3u,
        7u);

    auto** vtblDown = *reinterpret_cast<void***>(downsampled);
    reinterpret_cast<TextureReleaseFn>(vtblDown[0x18 / 4])(downsampled);

    auto** vtblConv = *reinterpret_cast<void***>(colorConverted);
    reinterpret_cast<TextureReleaseFn>(vtblConv[0x18 / 4])(colorConverted);

    auto** vtblBlur = *reinterpret_cast<void***>(blurred);
    reinterpret_cast<TextureReleaseFn>(vtblBlur[0x18 / 4])(blurred);
}

} // namespace cdc
