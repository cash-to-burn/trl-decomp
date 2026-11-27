#include "cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"
#include "cdc/runtime/cdcRender/pc/shared/PCDeviceManager.h"

namespace cdc {

namespace {

using DrawableListAddFn = void(__thiscall*)(void*, PCDrawable*);
using DrawableListSortFn = void(__thiscall*)(void*, uint32_t);
using DrawableListDrawFn = void*(__thiscall*)(void*, uint32_t, void*);
using AllocBufferFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t);
using DeviceCopyFn = void(__thiscall*)(void*, void*, const void*, void*, const void*);
using DeviceSetRenderTargetFn = bool(__thiscall*)(void*, void*);
using DeviceSetDepthSurfaceFn = bool(__thiscall*)(void*, void*);
using DeviceRestoreTargetFn = bool(__thiscall*)(void*);
using DeviceRestoreDepthFn = bool(__thiscall*)(void*);
using TextureReleaseFn = void(__thiscall*)(void*);
using D3DDeviceClearFn = long(__stdcall*)(void*, uint32_t, const void*, uint32_t, uint32_t, float, uint32_t);

} // namespace

// Retail: 0x00616db0 (PDB: 0x006198c0)
// 10-arg DrawQuad overload forwarding to 14-arg DrawQuad (0x00618920) with default UVs [0, 0]..[1, 1]
void PCEffectManager::DrawQuad(
    PCDeviceTexture* tex0,
    PCDeviceTexture* tex1,
    float x0,
    float y0,
    float x1,
    float y1,
    uint32_t color0,
    uint32_t color1,
    uint32_t blendMode,
    uint32_t combiner)
{
    DrawQuad(tex0, tex1, x0, y0, x1, y1, 0.0f, 0.0f, 1.0f, 1.0f, color0, color1, blendMode, combiner);
}

// Retail: 0x00616e00 (PDB: 0x00619910)
void PCBloomEffect::AddDrawable(PCDrawable* drawable)
{
    auto** vtbl = *reinterpret_cast<void***>(&m_drawables);
    if (vtbl && vtbl[0]) {
        reinterpret_cast<DrawableListAddFn>(vtbl[0])(&m_drawables, drawable);
    }
}

// Retail: 0x00616e10 (PDB: 0x00619920)
void PCBloomEffect::AddParameters(const RenderFSEffect::BloomParams& params, float weight)
{
    if (!params.m_isEnabled) {
        return;
    }
    m_params.m_isEnabled = true;
    m_totalWeight += weight;

    m_params.m_vBlurStrength += weight * params.m_vBlurStrength;
    if (m_params.m_vBlurStrength > 4.0f) {
        m_params.m_vBlurStrength = 4.0f;
    }

    m_params.m_vBright += weight * params.m_vBright;
    if (m_params.m_vBright > 2.0f) {
        m_params.m_vBright = 2.0f;
    }
}

// Retail: 0x00616e70 (PDB: 0x00619980)
void PCBloomEffect::EndFrame()
{
    m_drawables.m_count = 0;
    m_drawables.m_head = nullptr;
}

// Retail: 0x00616e80 (PDB: 0x00619990)
void PCBloomEffect::BeginScene()
{
    m_params.m_isEnabled = false;
    m_params.m_vBlurStrength = 0.0f;
    m_params.m_vBright = 0.0f;
    m_totalWeight = 0.0f;
}

// Retail: 0x00616e90 (PDB: 0x006199a0)
PCBloomEffect::PCBloomEffect(PCEffectManager* manager)
{
    void* memPool = nullptr;
    if (manager) {
        memPool = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(manager) + 0x58);
    }
    m_drawables.vtable = reinterpret_cast<void*>(0x00efe0c0);
    m_drawables.m_memPool = memPool;
    m_drawables.m_head = nullptr;
    m_drawables.m_count = 0;
    m_manager = manager;
}

// Retail: 0x00616ec0 (PDB: 0x006199d0)
PCBloomEffect::~PCBloomEffect()
{
    m_drawables.m_count = 0;
    m_drawables.m_head = nullptr;
    m_drawables.vtable = reinterpret_cast<void*>(0x00efe0c0);
}

// Retail: 0x00616ef0 (PDB: 0x00619a00)
void PCBloomEffect::EndScene(PCRenderContext* context)
{
    if (!m_params.m_isEnabled || m_drawables.m_count == 0) {
        return;
    }

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (!devMgr || !context || !m_manager) {
        return;
    }

    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    auto* backTarget = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c);

    const uint32_t targetW = *reinterpret_cast<uint32_t*>(backTarget + 0x10);
    const uint32_t targetH = *reinterpret_cast<uint32_t*>(backTarget + 0x14);
    const float widthF = static_cast<float>(targetW);
    const float heightF = static_cast<float>(targetH);

    // Clear back-buffer alpha channel with a full-screen quad (polyFlags = 0x100, blend = 0, combiner = 7)
    m_manager->DrawQuad(nullptr, nullptr, 0.0f, 0.0f, widthF, heightF, 0.0f, 0.0f, 1.0f, 1.0f, 0x00000000u, 0x00000100u, 0u, 7u);

    // Force alpha-only write mask (0x300) on PCStateManager during bloom emitter pass (0x400)
    *reinterpret_cast<uint32_t*>(stateMgr + 0x46c) |= 0x300u;
    *reinterpret_cast<uint32_t*>(stateMgr + 0x468) |= 0x300u;

    reinterpret_cast<DrawableListSortFn>(0x00ec93f0)(&m_drawables, 0x400u);
    reinterpret_cast<DrawableListDrawFn>(0x00ec9000)(&m_drawables, 0x400u, nullptr);

    *reinterpret_cast<uint32_t*>(stateMgr + 0x468) &= 0xfffffcffu;
    *reinterpret_cast<uint32_t*>(stateMgr + 0x46c) &= 0xfffffcffu;

    // Allocate half-resolution buffer A and copy back buffer into it
    auto* bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
    const uint32_t halfW0 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
    const uint32_t halfH0 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
    PCDeviceTexture* texA = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW0, halfH0);

    void* dstSurfA = texA ? (reinterpret_cast<uint8_t*>(texA) + 0x10) : nullptr;
    reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, backTarget + 0x0c, nullptr, dstSurfA, nullptr);

    // Allocate half-resolution buffer B and clear it to opaque black
    bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
    const uint32_t halfW1 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
    const uint32_t halfH1 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
    PCDeviceTexture* texB = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW1, halfH1);

    auto* texBBytes = reinterpret_cast<uint8_t*>(texB);
    const uint32_t texBW = *reinterpret_cast<uint32_t*>(texBBytes + 0x18);
    const uint32_t texBH = *reinterpret_cast<uint32_t*>(texBBytes + 0x1c);
    void* texBTarget = *reinterpret_cast<void**>(texBBytes + 0x38);

    reinterpret_cast<DeviceSetRenderTargetFn>(0x00ec54b0)(devMgr, texBTarget);
    reinterpret_cast<DeviceSetDepthSurfaceFn>(0x00ec5510)(devMgr, nullptr);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);
    reinterpret_cast<D3DDeviceClearFn>(d3dVtbl[0xac / 4])(d3dDev, 0u, nullptr, 1u, 0xff000000u, 1.0f, 0u);

    // Draw masked scene from texA into texB (blend = 3, combiner = 7)
    m_manager->DrawQuad(
        texA,
        nullptr,
        0.0f,
        0.0f,
        static_cast<float>(texBW),
        static_cast<float>(texBH),
        0.0f,
        0.0f,
        1.0f,
        1.0f,
        0xffffffffu,
        0u,
        3u,
        7u);

    if (texA) {
        auto** vtblA = *reinterpret_cast<void***>(texA);
        reinterpret_cast<TextureReleaseFn>(vtblA[0x18 / 4])(texA);
    }

    // Blur texB and release texB
    PCDeviceTexture* blurred = m_manager->Blur(texB, m_params.m_vBlurStrength);
    if (texB) {
        auto** vtblB = *reinterpret_cast<void***>(texB);
        reinterpret_cast<TextureReleaseFn>(vtblB[0x18 / 4])(texB);
    }

    // Clamp brightness to [0.0f, 2.0f], scale by 127.5f into alpha byte
    float bright = m_params.m_vBright;
    if (bright > 2.0f) {
        bright = 2.0f;
    } else if (bright < 0.0f) {
        bright = 0.0f;
    }
    const uint32_t alpha = static_cast<uint32_t>(bright * 127.5f);
    const uint32_t compositeColor = (alpha << 24) | 0x00ffffffu;

    // Restore back-buffer render target and depth surface
    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (reinterpret_cast<DeviceRestoreTargetFn>(0x00ec5560)(devMgr)) {
        reinterpret_cast<DeviceRestoreDepthFn>(0x00ec5580)(devMgr);
    }

    // Additively composite blurred bloom texture onto the back buffer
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

    if (blurred) {
        auto** vtblBlur = *reinterpret_cast<void***>(blurred);
        reinterpret_cast<TextureReleaseFn>(vtblBlur[0x18 / 4])(blurred);
    }
}

} // namespace cdc
