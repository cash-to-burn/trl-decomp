#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cstring>

namespace cdc {

namespace {

// Retail: 0x00617600
uint32_t PackColorBytes(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

using AllocInitFn = void(__cdecl*)();
using AllocAllocFn = void*(__thiscall*)(void*, uint32_t, uint32_t);
using DeviceTextureCtorFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
using DeviceTextureLockFn = uint8_t*(__thiscall*)(void*);
using DeviceTextureUnlockFn = void(__thiscall*)(void*);
using TextureReleaseFn = void(__thiscall*)(void*);
using ShaderTableCtorFn = void(__thiscall*)(void*, void*, bool, bool);
using ShaderTableDtorFn = void(__thiscall*)(void*);
using ShaderTableGetPSFn = void*(__thiscall*)(void*, uint32_t);
using ShaderMgrCreatePSFn = void*(__thiscall*)(void*, const uint32_t*, bool);
using ShaderMgrDestroyPSFn = void(__thiscall*)(void*, void*);
using AllocBufferFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t);
using DeviceCopyFn = void(__thiscall*)(void*, void*, const void*, void*, const void*);
using DeviceSetTargetFn = void(__thiscall*)(void*, void*);
using DeviceClearFn = void(__thiscall*)(void*, uint32_t, uint32_t, float, uint32_t);
using DeviceRestoreTargetFn = bool(__thiscall*)(void*);
using DeviceRestoreDepthFn = bool(__thiscall*)(void*);
using DeviceRestoreContextFn = void(__thiscall*)(void*);
using StateSetBlendModeFn = void(__thiscall*)(void*, uint32_t);
using StateSetDeviceTextureFn = void(__thiscall*)(void*, uint8_t, PCDeviceTexture*);
using StateSetTextureWrapFn = void(__thiscall*)(void*, uint8_t, uint32_t);
using StateSetPolyFlagsFn = void(__thiscall*)(void*, uint32_t);
using StateSetPixelShaderFn = void(__thiscall*)(void*, void*);
using StateSetRenderStateFn = void(__thiscall*)(void*, uint32_t, uint32_t);
using StateSetVertexConstantsFn = void(__thiscall*)(void*, uint16_t, const float*, uint16_t);
using DrawableListAddFn = void(__thiscall*)(void*, void*);
using DrawableListAddListFn = void(__thiscall*)(void*, PCColorDOFDrawableList&);
using DrawableListSortFn = void(__thiscall*)(void*, uint32_t);
using DrawableListDrawFn = void*(__thiscall*)(void*, uint32_t, void*);

} // namespace

// Retail: 0x006171b0 (PDB: 0x00619cc0 / ?BlendColor@PCRenderEffect@cdc@@KAXAAIIM@Z)
void PCRenderEffect::BlendColor(uint32_t& dst, uint32_t src, float weight)
{
    uint32_t r = ((dst >> 16) & 0xffu) + static_cast<uint32_t>(static_cast<float>((src >> 16) & 0xffu) * weight);
    if (r > 0xffu) {
        r = 0xffu;
    }

    uint32_t g = ((dst >> 8) & 0xffu) + static_cast<uint32_t>(static_cast<float>((src >> 8) & 0xffu) * weight);
    if (g > 0xffu) {
        g = 0xffu;
    }

    uint32_t b = (dst & 0xffu) + static_cast<uint32_t>(static_cast<float>(src & 0xffu) * weight);
    if (b > 0xffu) {
        b = 0xffu;
    }

    dst = (r << 16) | (g << 8) | b;
}

// Retail: 0x00617280 (PDB: 0x00619d90 / ?BlendPalette@PCRenderEffect@cdc@@KAXPAEPBEM@Z)
void PCRenderEffect::BlendPalette(uint8_t* dst, const uint8_t* src, float weight)
{
    for (uint32_t i = 0; i < 256u; ++i) {
        uint32_t v = dst[i] + static_cast<uint32_t>(static_cast<float>(src[i]) * weight);
        if (v > 0xffu) {
            v = 0xffu;
        }
        dst[i] = static_cast<uint8_t>(v);
    }
}

// Retail: 0x006172d0 (PDB: 0x00619de0)
void PCColorDOFEffect::AddParameters(const RenderFSEffect::ColourDOFParams& params, float weight)
{
    if (!params.m_isEnabled) {
        return;
    }

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (!devMgr || !devMgr[0x164] || !devMgr[0x163]) {
        return;
    }

    m_params.m_isEnabled = true;
    m_totalWeight += weight;

    m_params.m_vBlur += weight * params.m_vBlur;
    if (m_params.m_vBlur > 4.0f) {
        m_params.m_vBlur = 4.0f;
    }

    m_params.m_vAlpha += weight * params.m_vAlpha;
    if (m_params.m_vAlpha > 1.0f) {
        m_params.m_vAlpha = 1.0f;
    }

    BlendColor(m_params.m_nColour, params.m_nColour, weight);

    BlendPalette(m_params.m_anSBRed[0], params.m_anSBRed[0], weight);
    BlendPalette(m_params.m_anSBRed[1], params.m_anSBRed[1], weight);
    BlendPalette(m_params.m_anSBRed[2], params.m_anSBRed[2], weight);
    BlendPalette(m_params.m_anSBGreen[0], params.m_anSBGreen[0], weight);
    BlendPalette(m_params.m_anSBGreen[1], params.m_anSBGreen[1], weight);
    BlendPalette(m_params.m_anSBGreen[2], params.m_anSBGreen[2], weight);
    BlendPalette(m_params.m_anSBBlue[0], params.m_anSBBlue[0], weight);
    BlendPalette(m_params.m_anSBBlue[1], params.m_anSBBlue[1], weight);
    BlendPalette(m_params.m_anSBBlue[2], params.m_anSBBlue[2], weight);

    if (params.m_isUseZBuffer) {
        m_params.m_isUseZBuffer = true;
        BlendPalette(m_params.m_anDOFCurve, params.m_anDOFCurve, weight);
        m_dofCurveWeight += weight;
    }

    if (params.m_isColourConvertBackBuffer) {
        m_params.m_isColourConvertBackBuffer = true;
        BlendPalette(m_params.m_anBBBlue[0], params.m_anBBBlue[0], weight);
        BlendPalette(m_params.m_anBBBlue[1], params.m_anBBBlue[1], weight);
        BlendPalette(m_params.m_anBBBlue[2], params.m_anBBBlue[2], weight);
        BlendPalette(m_params.m_anBBRed[0], params.m_anBBRed[0], weight);
        BlendPalette(m_params.m_anBBRed[1], params.m_anBBRed[1], weight);
        BlendPalette(m_params.m_anBBRed[2], params.m_anBBRed[2], weight);
        BlendPalette(m_params.m_anBBGreen[0], params.m_anBBGreen[0], weight);
        BlendPalette(m_params.m_anBBGreen[1], params.m_anBBGreen[1], weight);
        BlendPalette(m_params.m_anBBGreen[2], params.m_anBBGreen[2], weight);
        m_bbColorWeight += weight;
    }
}

// Retail: 0x00617550 (PDB: 0x0061a060)
void PCColorDOFEffect::BeginScene()
{
    m_params.m_isEnabled = false;
    m_prepared = false;
    m_params.m_isUseZBuffer = false;
    m_params.m_isColourConvertBackBuffer = false;
    m_params.m_vBlur = 0.0f;
    m_params.m_nColour = 0u;
    m_params.m_vAlpha = 0.0f;

    std::memset(m_params.m_anBBRed, 0, sizeof(m_params.m_anBBRed));
    std::memset(m_params.m_anBBGreen, 0, sizeof(m_params.m_anBBGreen));
    std::memset(m_params.m_anBBBlue, 0, sizeof(m_params.m_anBBBlue));
    std::memset(m_params.m_anSBRed, 0, sizeof(m_params.m_anSBRed));
    std::memset(m_params.m_anSBGreen, 0, sizeof(m_params.m_anSBGreen));
    std::memset(m_params.m_anSBBlue, 0, sizeof(m_params.m_anSBBlue));
    std::memset(m_params.m_anDOFCurve, 0, sizeof(m_params.m_anDOFCurve));

    m_totalWeight = 0.0f;
    m_dofCurveWeight = 0.0f;
    m_bbColorWeight = 0.0f;
}

// Retail: 0x006175f0 (PDB: 0x0061a100)
void PCColorDOFEffect::EndFrame()
{
    m_drawables.m_count = 0u;
    m_drawables.m_head = nullptr;
}

// Retail: 0x00617690 (PDB: 0x0061a1a0)
PCColorDOFEffect::PCColorDOFEffect(PCEffectManager* manager)
{
    m_prepared = false;
    m_dofCurveTexture = nullptr;
    m_dofPixelShader = nullptr;

    reinterpret_cast<ShaderTableCtorFn>(0x00ecafb0)(m_psTable, reinterpret_cast<void*>(0x01413300), false, false);

    void* memPool = manager ? *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(manager) + 0x58) : nullptr;
    m_drawables.vtable = reinterpret_cast<void*>(0x00efe0c0);
    m_drawables.m_memPool = memPool;
    m_drawables.m_head = nullptr;
    m_drawables.m_count = 0u;

    m_manager = manager;
    m_dofTexture = nullptr;

    for (uint32_t i = 0; i < 256u; ++i) {
        m_identityLUT[i] = static_cast<uint8_t>(i);
        m_fullLUT[i] = 0xffu;
    }

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (devMgr && devMgr[0x164] && devMgr[0x163]) {
        if (!*reinterpret_cast<uint8_t*>(0x01159cf4)) {
            reinterpret_cast<AllocInitFn>(0x005d9a00)();
        }
        void* globalAlloc = *reinterpret_cast<void**>(0x01159cfc);
        auto** allocVtbl = *reinterpret_cast<void***>(globalAlloc);
        void* texMem = reinterpret_cast<AllocAllocFn>(allocVtbl[0x34 / 4])(globalAlloc, 0x40u, 0u);

        PCDeviceTexture* tex = nullptr;
        if (texMem) {
            // 256x1, D3DFMT_A8R8G8B8 (0x15), 0 mips, type 3, filter 0x12
            tex = reinterpret_cast<DeviceTextureCtorFn>(0x00ec8060)(texMem, 0x100u, 1u, 0x15u, 0u, 3u, 0x12u);
        }
        m_dofCurveTexture = tex;

        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        void* shaderMgr = *reinterpret_cast<void**>(devMgr + 0x210);
        m_dofPixelShader = reinterpret_cast<ShaderMgrCreatePSFn>(0x00ecaaf0)(
            shaderMgr,
            reinterpret_cast<const uint32_t*>(0x005ff490),
            false);
    }

    int extraWidth = 0;
    if (m_manager) {
        const uint32_t mgrWidth = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(m_manager) + 0x04);
        const int diff = static_cast<int>(static_cast<float>(mgrWidth)) - 0x280;
        if (diff >= 0) {
            extraWidth = diff;
        }
    }
    m_blurScale = static_cast<float>(extraWidth) * 0.0f + 0.1f;
}

// Retail: 0x006177e0 (PDB: 0x0061a2f0)
PCColorDOFEffect::~PCColorDOFEffect()
{
    if (m_dofCurveTexture) {
        auto** vtbl = *reinterpret_cast<void***>(m_dofCurveTexture);
        reinterpret_cast<TextureReleaseFn>(vtbl[0x18 / 4])(m_dofCurveTexture);
        m_dofCurveTexture = nullptr;
    }

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (devMgr) {
        void* shaderMgr = *reinterpret_cast<void**>(devMgr + 0x210);
        reinterpret_cast<ShaderMgrDestroyPSFn>(0x00ecab30)(shaderMgr, m_dofPixelShader);
    }
    m_dofPixelShader = nullptr;

    m_drawables.vtable = reinterpret_cast<void*>(0x00efe0c0);
    m_drawables.m_count = 0u;
    m_drawables.m_head = nullptr;

    reinterpret_cast<ShaderTableDtorFn>(0x00ecb080)(m_psTable);
}

// Retail: 0x00617870 (PDB: 0x0061a380)
void PCColorDOFEffect::EndScene(PCRenderContext* context)
{
    if (m_params.m_isEnabled && m_prepared && context && m_manager) {
        float scaledAlpha = m_params.m_vAlpha * 255.0f;
        if (scaledAlpha > 255.0f) {
            scaledAlpha = 255.0f;
        } else if (scaledAlpha < 0.0f) {
            scaledAlpha = 0.0f;
        }
        const uint32_t alphaByte = static_cast<uint32_t>(scaledAlpha);

        auto* backTarget = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c);
        PCDeviceTexture* downsampled = nullptr;

        if (alphaByte != 0u) {
            auto* bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
            const uint32_t halfW = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
            const uint32_t halfH = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
            downsampled = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW, halfH);

            void* dstSurf = downsampled ? (reinterpret_cast<uint8_t*>(downsampled) + 0x10) : nullptr;
            void* srcSurf = backTarget ? (backTarget + 0x0c) : nullptr;
            auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
            reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, srcSurf, nullptr, dstSurf, nullptr);
        }

        if (m_params.m_isColourConvertBackBuffer && (*reinterpret_cast<uint32_t*>(0x01392d14) == 0u)) {
            m_manager->ColorConvertBackBuffer(
                m_params.m_anBBRed,
                m_params.m_anBBGreen,
                m_params.m_anBBBlue,
                context);
        }

        if (alphaByte != 0u) {
            PCDeviceTexture* colorConverted = m_manager->ColorConvertTexture(
                downsampled,
                m_params.m_anSBRed,
                m_params.m_anSBGreen,
                m_params.m_anSBBlue);

            PCDeviceTexture* blurred = m_manager->Blur(colorConverted, m_blurScale * m_params.m_vBlur);

            auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
            if (reinterpret_cast<DeviceRestoreTargetFn>(0x00ec5560)(devMgr)) {
                reinterpret_cast<DeviceRestoreDepthFn>(0x00ec5580)(devMgr);
            }

            const float widthF = static_cast<float>(*reinterpret_cast<uint32_t*>(backTarget + 0x10));
            const float heightF = static_cast<float>(*reinterpret_cast<uint32_t*>(backTarget + 0x14));

            const uint32_t rawColor = (m_params.m_nColour & 0x00ffffffu) | (alphaByte << 24);
            const uint32_t d3dColor =
                (rawColor & 0xff00ff00u) |
                ((rawColor & 0x000000ffu) << 16) |
                ((rawColor >> 16) & 0x000000ffu);

            if (m_params.m_isUseZBuffer) {
                devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
                auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);

                reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 2u);
                reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, blurred);
                reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 0u, 0u);
                reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, m_dofTexture);
                reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 1u, 0u);
                reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);

                void* ps = reinterpret_cast<ShaderTableGetPSFn>(0x00ecae10)(m_psTable, 0u);
                reinterpret_cast<StateSetPixelShaderFn>(0x00ecb200)(stateMgr, ps);

                m_manager->DrawQuadNoSetup(0.0f, 0.0f, widthF, heightF, 0.0f, 0.0f, 1.0f, 1.0f, d3dColor);

                reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, nullptr);
                reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, nullptr);

                auto** vtblDof = *reinterpret_cast<void***>(m_dofTexture);
                reinterpret_cast<TextureReleaseFn>(vtblDof[0x18 / 4])(m_dofTexture);
                m_dofTexture = nullptr;
            } else {
                m_manager->DrawQuad(blurred, nullptr, 0.0f, 0.0f, widthF, heightF, d3dColor, 0u, 2u, 7u);
            }

            if (blurred) {
                auto** vtblBlur = *reinterpret_cast<void***>(blurred);
                reinterpret_cast<TextureReleaseFn>(vtblBlur[0x18 / 4])(blurred);
            }
            if (colorConverted) {
                auto** vtblConv = *reinterpret_cast<void***>(colorConverted);
                reinterpret_cast<TextureReleaseFn>(vtblConv[0x18 / 4])(colorConverted);
            }
        }

        if (downsampled) {
            auto** vtblDown = *reinterpret_cast<void***>(downsampled);
            reinterpret_cast<TextureReleaseFn>(vtblDown[0x18 / 4])(downsampled);
        }
    }

    if (m_dofTexture) {
        auto** vtblDof = *reinterpret_cast<void***>(m_dofTexture);
        reinterpret_cast<TextureReleaseFn>(vtblDof[0x18 / 4])(m_dofTexture);
        m_dofTexture = nullptr;
    }
}

// Retail: 0x00617b80 (PDB: 0x0061a690)
bool PCColorDOFEffect::PrepareDoFTexture(PCColorDOFDrawableList& drawables)
{
    if (m_prepared || !m_params.m_isEnabled) {
        if (&m_drawables != &drawables) {
            for (void* node = drawables.m_head; node != nullptr; node = *reinterpret_cast<void**>(node)) {
                void* drawable = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(node) + 0x04);
                auto** vtbl = *reinterpret_cast<void***>(&m_drawables);
                reinterpret_cast<DrawableListAddFn>(vtbl[0])(&m_drawables, drawable);
            }
        }
        return false;
    }

    m_prepared = true;

    const float remTotal = 1.0f - m_totalWeight;
    if (remTotal > 0.0f) {
        BlendColor(m_params.m_nColour, 0x00ffffffu, remTotal);
        BlendPalette(m_params.m_anSBRed[0], m_identityLUT, remTotal);
        BlendPalette(m_params.m_anSBGreen[1], m_identityLUT, remTotal);
        BlendPalette(m_params.m_anSBBlue[2], m_identityLUT, remTotal);
    }

    const float remBB = 1.0f - m_bbColorWeight;
    if (remBB > 0.0f) {
        BlendPalette(m_params.m_anBBRed[0], m_identityLUT, remBB);
        BlendPalette(m_params.m_anBBGreen[1], m_identityLUT, remBB);
        BlendPalette(m_params.m_anBBBlue[2], m_identityLUT, remBB);
    }

    const float remCurve = 1.0f - m_dofCurveWeight;
    if (remCurve > 0.0f) {
        BlendPalette(m_params.m_anDOFCurve, m_fullLUT, remCurve);
    }

    float scaledAlpha = m_params.m_vAlpha * 255.0f;
    if (scaledAlpha > 255.0f) {
        scaledAlpha = 255.0f;
    } else if (scaledAlpha < 0.0f) {
        scaledAlpha = 0.0f;
    }
    const uint32_t alphaByte = static_cast<uint32_t>(scaledAlpha);

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (alphaByte == 0u || !m_params.m_isUseZBuffer || !devMgr || !devMgr[0x164] || !devMgr[0x163]) {
        m_params.m_isUseZBuffer = false;
        return false;
    }

    auto* curvePixels = reinterpret_cast<uint32_t*>(reinterpret_cast<DeviceTextureLockFn>(0x00ec7900)(m_dofCurveTexture));
    for (int i = 255; i >= 0; --i) {
        const uint8_t v = m_params.m_anDOFCurve[i];
        *curvePixels++ = PackColorBytes(v, v, v, v);
    }
    reinterpret_cast<DeviceTextureUnlockFn>(0x00ec7980)(m_dofCurveTexture);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
    uint32_t bufW = *reinterpret_cast<uint32_t*>(bufMgr + 0x00);
    uint32_t bufH = *reinterpret_cast<uint32_t*>(bufMgr + 0x04);
    if (devMgr[0x165]) {
        bufW >>= 1;
        bufH >>= 1;
    }
    m_dofTexture = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, bufW, bufH);

    void* dofTarget = nullptr;
    if (devMgr[0x162]) {
        bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
        dofTarget = *reinterpret_cast<void**>(bufMgr + 0x08);
    } else {
        dofTarget = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(m_dofTexture) + 0x38);
    }

    reinterpret_cast<DeviceSetTargetFn>(0x006008f0)(devMgr, dofTarget);

    bool clearDepth = true;
    if (devMgr[0x173]) {
        auto* devMgr2 = *reinterpret_cast<uint8_t**>(0x01392d58);
        if (devMgr2[0x198]) {
            clearDepth = false;
        }
    }

    const uint8_t farVal = m_params.m_anDOFCurve[255];
    const uint32_t clearColor = PackColorBytes(farVal, farVal, farVal, farVal);
    const uint32_t clearFlags = clearDepth ? 7u : 1u;
    reinterpret_cast<DeviceClearFn>(0x00ec5b40)(devMgr, clearFlags, clearColor, 1.0f, 0u);

    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    reinterpret_cast<StateSetPixelShaderFn>(0x00ecb200)(stateMgr, m_dofPixelShader);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 2u, m_dofCurveTexture);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 2u, 0u);

    uint32_t polyFlags = 0x10u;
    if (clearDepth) {
        reinterpret_cast<StateSetRenderStateFn>(0x0040e0d0)(stateMgr, 0x17u, 4u);
    } else {
        polyFlags = 0x210u;
        reinterpret_cast<StateSetRenderStateFn>(0x0040e0d0)(stateMgr, 0x17u, 3u);
    }
    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, polyFlags);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 0u);

    static const float kDofVertexConst[4] = { -128.0f, 128.0f, 0.0f, 0.0f };
    auto* devMgrCur = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgrCur = *reinterpret_cast<uint8_t**>(devMgrCur + 0x214);
    reinterpret_cast<StateSetVertexConstantsFn>(0x00ecb6f0)(stateMgrCur, 0x26u, kDofVertexConst, 1u);

    if (m_drawables.m_count > 0u) {
        reinterpret_cast<DrawableListAddListFn>(0x00607890)(&m_drawables, drawables);
        reinterpret_cast<DrawableListSortFn>(0x00ec93f0)(&m_drawables, 0x1000u);
        reinterpret_cast<DrawableListDrawFn>(0x00ec9000)(&m_drawables, 0x1000u, nullptr);
        m_drawables.m_count = 0u;
        m_drawables.m_head = nullptr;
    } else {
        reinterpret_cast<DrawableListSortFn>(0x00ec93f0)(&drawables, 0x1000u);
        reinterpret_cast<DrawableListDrawFn>(0x00ec9000)(&drawables, 0x1000u, nullptr);
    }

    reinterpret_cast<DeviceRestoreContextFn>(0x00415e60)(devMgr);

    if (devMgr[0x162]) {
        void* dstSurf = m_dofTexture ? (reinterpret_cast<uint8_t*>(m_dofTexture) + 0x10) : nullptr;
        void* srcSurf = dofTarget ? (reinterpret_cast<uint8_t*>(dofTarget) + 0x0c) : nullptr;
        reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, srcSurf, nullptr, dstSurf, nullptr);
    }

    return true;
}

} // namespace cdc
