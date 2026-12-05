#include "cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cmath>

namespace cdc {

namespace {

struct FeedbackVertex {
    float x;
    float y;
    float z;
    float rhw;
    uint32_t color;
    float u;
    float v;
};
static_assert(sizeof(FeedbackVertex) == 0x1c, "FeedbackVertex size mismatch");

using AllocBufferFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t);
using DeviceCopyFn = void(__thiscall*)(void*, void*, const void*, void*, const void*);
using DeviceRestoreTargetFn = bool(__thiscall*)(void*);
using DeviceRestoreDepthFn = bool(__thiscall*)(void*);
using TextureReleaseFn = void(__thiscall*)(void*);
using StateSetDeviceTextureFn = void(__thiscall*)(void*, uint8_t, PCDeviceTexture*);
using StateSetBlendModeFn = void(__thiscall*)(void*, uint32_t);
using StateSetPolyFlagsFn = void(__thiscall*)(void*, uint32_t);
using StateSetCombinerFn = void(__thiscall*)(void*, uint32_t);
using StateSetVertexBufferFn = void(__thiscall*)(void*, void*, void*);
using D3DSetFVFFn = long(__stdcall*)(void*, uint32_t);
using D3DDrawPrimitiveUPFn = long(__stdcall*)(void*, uint32_t, uint32_t, const void*, uint32_t);

} // namespace

// Retail: 0x00619a00 (PDB: 0x0061c510)
PCFeedbackEffect::PCFeedbackEffect(PCEffectManager* manager)
{
    m_internalResourceLinks[0] = 0u;
    m_internalResourceLinks[1] = 0u;
    m_feedbackTexture = nullptr;
    m_captureRequested = false;
    m_hasPrevFrame = false;
    m_pad3e[0] = 0u;
    m_pad3e[1] = 0u;
    m_manager = manager;
}

// Retail: 0x0061a0c0 (PDB: 0x0061cbe0)
PCFeedbackEffect::~PCFeedbackEffect()
{
    OnDestroyDevice();
}

// Retail: 0x0040fb80 / ICF (PDB: 0x0061c550)
void PCFeedbackEffect::OnCreateDevice()
{
}

// Retail: 0x00619c30 (PDB: 0x0061c750)
void PCFeedbackEffect::OnDestroyDevice()
{
    if (m_feedbackTexture) {
        auto** vtbl = *reinterpret_cast<void***>(m_feedbackTexture);
        reinterpret_cast<TextureReleaseFn>(vtbl[0x18 / 4])(m_feedbackTexture);
        m_feedbackTexture = nullptr;
    }
    m_hasPrevFrame = false;
}

// Retail: 0x00619a40 (PDB: 0x0061c560)
void PCFeedbackEffect::AddParameters(const RenderFSEffect::FeedbackParams& params, float weight)
{
    if (!params.m_isEnabled) {
        return;
    }

    m_totalWeight += weight;
    m_params.m_isEnabled = true;
    m_captureRequested = true;

    m_params.m_vFrontAlpha += weight * params.m_vFrontAlpha;
    if (m_params.m_vFrontAlpha > 1.0f) {
        m_params.m_vFrontAlpha = 1.0f;
    }

    m_params.m_vBackAlpha += weight * params.m_vBackAlpha;
    if (m_params.m_vBackAlpha > 1.0f) {
        m_params.m_vBackAlpha = 1.0f;
    }

    m_params.m_vBlurStrength += weight * params.m_vBlurStrength;
    if (m_params.m_vBlurStrength > 4.0f) {
        m_params.m_vBlurStrength = 4.0f;
    }

    m_params.m_vScaleX += weight * params.m_vScaleX;
    if (m_params.m_vScaleX > 4.0f) {
        m_params.m_vScaleX = 4.0f;
    }

    m_params.m_vScaleY += weight * params.m_vScaleY;
    if (m_params.m_vScaleY > 4.0f) {
        m_params.m_vScaleY = 4.0f;
    }

    m_params.m_vShearX += weight * params.m_vShearX;
    if (m_params.m_vShearX > 1.0f) {
        m_params.m_vShearX = 1.0f;
    }

    m_params.m_vShearY += weight * params.m_vShearY;
    if (m_params.m_vShearY > 1.0f) {
        m_params.m_vShearY = 1.0f;
    }

    BlendColor(m_params.m_nColour, params.m_nColour, weight);

    if (m_params.m_vShearX < -1.0f) {
        m_params.m_vShearX = -1.0f;
    }
    if (m_params.m_vShearY < -1.0f) {
        m_params.m_vShearY = -1.0f;
    }
}

// Retail: 0x00619b80 (PDB: 0x0061c6a0)
void PCFeedbackEffect::EndFrame(PCRenderContext* context)
{
    if (!m_captureRequested) {
        m_hasPrevFrame = false;
        return;
    }

    if (!m_feedbackTexture && m_manager) {
        auto* bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
        const uint32_t halfW = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
        const uint32_t halfH = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
        m_feedbackTexture = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW, halfH);
    }

    void* dstSurf = m_feedbackTexture ? (reinterpret_cast<uint8_t*>(m_feedbackTexture) + 0x10) : nullptr;
    auto* backTarget = context ? *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c) : nullptr;
    void* srcSurf = backTarget ? (backTarget + 0x0c) : nullptr;

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, srcSurf, nullptr, dstSurf, nullptr);

    m_hasPrevFrame = true;
    m_captureRequested = false;
}

// Retail: 0x00619bf0 (PDB: 0x0061c710)
void PCFeedbackEffect::BeginScene()
{
    m_params.m_isEnabled = false;
    m_params.m_vFrontAlpha = 0.0f;
    m_params.m_vBackAlpha = 0.0f;
    m_params.m_vBlurStrength = 0.0f;
    m_params.m_vScaleX = 0.0f;
    m_params.m_vScaleY = 0.0f;
    m_params.m_vShearX = 0.0f;
    m_params.m_vShearY = 0.0f;
    m_params.m_nColour = 0u;
    m_totalWeight = 0.0f;
}

// Retail: 0x00619c50 (PDB: 0x0061c770)
void PCFeedbackEffect::EndScene(PCRenderContext* context)
{
    if (!m_params.m_isEnabled) {
        return;
    }

    const float remainingWeight = 1.0f - m_totalWeight;
    if (remainingWeight > 0.0f) {
        m_params.m_vBackAlpha += remainingWeight;
        if (m_params.m_vBackAlpha > 1.0f) {
            m_params.m_vBackAlpha = 1.0f;
        }

        m_params.m_vScaleX += remainingWeight;
        if (m_params.m_vScaleX > 1.0f) {
            m_params.m_vScaleX = 1.0f;
        }

        m_params.m_vScaleY += remainingWeight;
        if (m_params.m_vScaleY > 1.0f) {
            m_params.m_vScaleY = 1.0f;
        }

        BlendColor(m_params.m_nColour, 0x00ffffffu, remainingWeight);
    }

    if (!m_hasPrevFrame || !context || !m_manager) {
        return;
    }

    auto* backTarget = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c);
    const float widthF = static_cast<float>(*reinterpret_cast<uint32_t*>(backTarget + 0x10));
    const float heightF = static_cast<float>(*reinterpret_cast<uint32_t*>(backTarget + 0x14));

    float backAlpha = m_params.m_vBackAlpha;
    if (backAlpha > 1.0f) {
        backAlpha = 1.0f;
    } else if (backAlpha < 0.0f) {
        backAlpha = 0.0f;
    }

    const float darkenAlpha = 1.0f - backAlpha;
    if (darkenAlpha != 0.0f) {
        const uint32_t darkenColor = static_cast<uint32_t>(darkenAlpha * 255.0f) << 24;
        m_manager->DrawQuad(
            nullptr,
            nullptr,
            0.0f,
            0.0f,
            widthF,
            heightF,
            0.0f,
            0.0f,
            1.0f,
            1.0f,
            darkenColor,
            0u,
            2u,
            7u);
    }

    PCDeviceTexture* blurred = m_manager->Blur(m_feedbackTexture, m_params.m_vBlurStrength);
    auto* blurredBytes = reinterpret_cast<uint8_t*>(blurred);
    const float halfInvW = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(blurredBytes + 0x18));
    const float halfInvH = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(blurredBytes + 0x1c));

    const float invScaleX = 1.0f / m_params.m_vScaleX;
    const float invScaleY = 1.0f / m_params.m_vScaleY;

    const float angleX = m_params.m_vShearX * 3.14159274f;
    const float cosX = std::cos(angleX) * invScaleX;
    const float sinX = std::sin(angleX) * invScaleX;

    const float angleY = m_params.m_vShearY * 3.14159274f;
    const float cosY = std::cos(angleY) * invScaleY;
    const float sinY = std::sin(angleY) * invScaleY;

    const uint32_t frontAlpha = static_cast<uint32_t>(m_params.m_vFrontAlpha * 255.0f);
    const uint32_t rawColor = (m_params.m_nColour & 0x00ffffffu) | (frontAlpha << 24);
    const uint32_t d3dColor =
        (rawColor & 0xff00ff00u) |
        ((rawColor & 0x000000ffu) << 16) |
        ((rawColor >> 16) & 0x000000ffu);

    const float halfCosX = cosX * 0.5f;
    const float negHalfCosX = cosX * -0.5f;
    const float negAspectSinX = sinX * -0.375f;
    const float posAspectSinX = sinX * 0.375f;

    const float halfCosY = cosY * 0.5f;
    const float negHalfCosY = cosY * -0.5f;
    const float posAspectSinY = sinY * 0.6666666865348816f;
    const float negAspectSinY = sinY * -0.6666666865348816f;

    FeedbackVertex vertices[4];
    vertices[0].x = widthF;
    vertices[0].y = 0.0f;
    vertices[0].z = 0.1f;
    vertices[0].rhw = 1.0f;
    vertices[0].color = d3dColor;
    vertices[0].u = halfCosX + negAspectSinX + 0.5f + halfInvW;
    vertices[0].v = negHalfCosY + posAspectSinY + 0.5f + halfInvH;

    vertices[1].x = 0.0f;
    vertices[1].y = 0.0f;
    vertices[1].z = 0.1f;
    vertices[1].rhw = 1.0f;
    vertices[1].color = d3dColor;
    vertices[1].u = negHalfCosX + negAspectSinX + 0.5f + halfInvW;
    vertices[1].v = negHalfCosY + negAspectSinY + 0.5f + halfInvH;

    vertices[2].x = widthF;
    vertices[2].y = heightF;
    vertices[2].z = 0.1f;
    vertices[2].rhw = 1.0f;
    vertices[2].color = d3dColor;
    vertices[2].u = halfCosX + posAspectSinX + 0.5f + halfInvW;
    vertices[2].v = halfCosY + posAspectSinY + 0.5f + halfInvH;

    vertices[3].x = 0.0f;
    vertices[3].y = heightF;
    vertices[3].z = 0.1f;
    vertices[3].rhw = 1.0f;
    vertices[3].color = d3dColor;
    vertices[3].u = negHalfCosX + posAspectSinX + 0.5f + halfInvW;
    vertices[3].v = halfCosY + negAspectSinY + 0.5f + halfInvH;

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (reinterpret_cast<DeviceRestoreTargetFn>(0x00ec5560)(devMgr)) {
        reinterpret_cast<DeviceRestoreDepthFn>(0x00ec5580)(devMgr);
    }

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, blurred);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, nullptr);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 3u);
    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);
    reinterpret_cast<StateSetCombinerFn>(0x00ecc0d0)(stateMgr, 7u);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);
    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x144u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 5u, 2u, vertices, sizeof(FeedbackVertex));

    auto** vtblBlur = *reinterpret_cast<void***>(blurred);
    reinterpret_cast<TextureReleaseFn>(vtblBlur[0x18 / 4])(blurred);
}

} // namespace cdc
