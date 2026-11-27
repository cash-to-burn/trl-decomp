#include "cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cstdlib>

namespace cdc {

namespace {

struct NoiseVertex {
    float x;
    float y;
    float z;
    float rhw;
    uint32_t color;
    float u;
    float v;
};
static_assert(sizeof(NoiseVertex) == 0x1c, "NoiseVertex size mismatch");

using AllocInitFn = void(__cdecl*)();
using AllocAllocFn = void*(__thiscall*)(void*, uint32_t, uint32_t);
using AllocFreeFn = void(__thiscall*)(void*, void*);
using MakeColorFn = uint32_t(__cdecl*)(float, float, float, float);
using DeviceTextureCtorFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
using DeviceTextureSetDataFn = void(__thiscall*)(void*, void*);
using TextureReleaseFn = void(__thiscall*)(void*);
using StateSetDeviceTextureFn = void(__thiscall*)(void*, uint8_t, PCDeviceTexture*);
using StateSetBlendModeFn = void(__thiscall*)(void*, uint32_t);
using StateSetTextureWrapFn = void(__thiscall*)(void*, uint8_t, uint32_t);
using StateSetPolyFlagsFn = void(__thiscall*)(void*, uint32_t);
using StateSetCombinerFn = void(__thiscall*)(void*, uint32_t);
using StateSetVertexBufferFn = void(__thiscall*)(void*, void*, void*);
using D3DSetFVFFn = long(__stdcall*)(void*, uint32_t);
using D3DDrawPrimitiveUPFn = long(__stdcall*)(void*, uint32_t, uint32_t, const void*, uint32_t);

} // namespace

// Retail: 0x0061a500 (PDB: 0x0061d040)
void PCNoiseEffect::AddParameters(const RenderFSEffect::NoiseParams& params, float weight)
{
    if (!params.m_isEnabled) {
        return;
    }

    m_params.m_isEnabled = true;
    m_totalWeight += weight;

    uint32_t minAlpha = m_params.m_nMinAlpha + static_cast<uint32_t>(static_cast<float>(params.m_nMinAlpha) * weight);
    if (minAlpha > 0xffu) {
        minAlpha = 0xffu;
    }
    m_params.m_nMinAlpha = minAlpha;

    uint32_t maxAlpha = m_params.m_nMaxAlpha + static_cast<uint32_t>(static_cast<float>(params.m_nMaxAlpha) * weight);
    if (maxAlpha > 0xffu) {
        maxAlpha = 0xffu;
    }
    m_params.m_nMaxAlpha = maxAlpha;

    uint32_t texStep = m_params.m_nTexStep + static_cast<uint32_t>(static_cast<float>(params.m_nTexStep) * weight);
    if (texStep > 0x4000u) {
        texStep = 0x4000u;
    }
    m_params.m_nTexStep = texStep;

    BlendColor(m_params.m_nColour, params.m_nColour, weight);
}

// Retail: 0x0061a5d0 (PDB: 0x0061d110)
void PCNoiseEffect::BeginScene()
{
    m_params.m_isEnabled = false;
    m_params.m_nMinAlpha = 0u;
    m_params.m_nMaxAlpha = 0u;
    m_params.m_nTexStep = 0u;
    m_params.m_nColour = 0u;
    m_totalWeight = 0.0f;
}

// Retail: 0x0061a5f0 (PDB: 0x0061d130)
void PCNoiseEffect::EndScene(PCRenderContext* context)
{
    if (!m_params.m_isEnabled || !context) {
        return;
    }

    const float remainingWeight = 1.0f - m_totalWeight;
    if (remainingWeight > 0.0f) {
        uint32_t texStep = m_params.m_nTexStep + static_cast<uint32_t>(remainingWeight * 64.0f);
        if (texStep > 0x4000u) {
            texStep = 0x4000u;
        }
        m_params.m_nTexStep = texStep;
    }

    auto* backTarget = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c);
    const uint32_t targetW = *reinterpret_cast<uint32_t*>(backTarget + 0x10);
    const uint32_t targetH = *reinterpret_cast<uint32_t*>(backTarget + 0x14);

    const float cellW = static_cast<float>(targetW) * 0.1f;
    const float cellH = static_cast<float>(targetH) * 0.125f;

    const uint32_t rawColor = (m_params.m_nColour & 0x00ffffffu) | (m_params.m_nMinAlpha << 24);
    const uint32_t d3dColor =
        (rawColor & 0xff00ff00u) |
        ((rawColor & 0x000000ffu) << 16) |
        ((rawColor >> 16) & 0x000000ffu);

    const float uvStep = static_cast<float>(m_params.m_nTexStep) * 0.015625f;

    NoiseVertex v0{};
    NoiseVertex v1{};
    NoiseVertex v2{};
    NoiseVertex v3{};
    v0.z = 0.1f; v0.rhw = 1.0f; v0.color = d3dColor;
    v1.z = 0.1f; v1.rhw = 1.0f; v1.color = d3dColor;
    v2.z = 0.1f; v2.rhw = 1.0f; v2.color = d3dColor;
    v3.z = 0.1f; v3.rhw = 1.0f; v3.color = d3dColor;

    NoiseVertex vertices[8 * 10 * 6];
    uint32_t vertCount = 0;

    for (uint32_t row = 0; row < 8u; ++row) {
        const float y0 = static_cast<float>(row) * cellH;
        const float y1 = y0 + cellH;
        v0.y = y0;
        v1.y = y0;
        v2.y = y1;
        v3.y = y1;

        for (uint32_t col = 0; col < 10u; ++col) {
            const float x0 = static_cast<float>(col) * cellW;
            const float x1 = x0 + cellW;

            const float u0 = static_cast<float>(std::rand()) * (1.0f / 32767.0f);
            const float u1 = u0 + uvStep;
            const float tv0 = static_cast<float>(std::rand()) * (1.0f / 32767.0f);
            const float tv1 = tv0 + uvStep;

            v0.x = x1; v0.u = u1; v0.v = tv0;
            v1.x = x0; v1.u = u0; v1.v = tv0;
            v2.x = x1; v2.u = u1; v2.v = tv1;
            v3.x = x0; v3.u = u0; v3.v = tv1;

            vertices[vertCount++] = v0;
            vertices[vertCount++] = v1;
            vertices[vertCount++] = v2;
            vertices[vertCount++] = v1;
            vertices[vertCount++] = v3;
            vertices[vertCount++] = v2;
        }
    }

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);

    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, m_noiseTexture);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, nullptr);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 2u);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 0u, 3u);
    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);
    reinterpret_cast<StateSetCombinerFn>(0x00ecc0d0)(stateMgr, 7u);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);

    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x144u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 4u, 160u, vertices, sizeof(NoiseVertex));
}

// Retail: 0x0061a980 (PDB: 0x0061d4c0)
PCNoiseEffect::PCNoiseEffect(PCEffectManager* manager)
{
    m_noiseTexture = nullptr;
    m_manager = manager;

    if (!*reinterpret_cast<uint8_t*>(0x01159cf4)) {
        reinterpret_cast<AllocInitFn>(0x005d9a00)();
    }
    void* globalAlloc = *reinterpret_cast<void**>(0x01159cfc);
    auto** allocVtbl = *reinterpret_cast<void***>(globalAlloc);
    auto* pixels = static_cast<uint32_t*>(reinterpret_cast<AllocAllocFn>(allocVtbl[0x34 / 4])(globalAlloc, 0x4000u, 0u));

    for (uint32_t i = 0; i < 0x1000u; ++i) {
        const float alpha = static_cast<float>(std::rand()) * (1.0f / 32767.0f);
        pixels[i] = reinterpret_cast<MakeColorFn>(0x00601170)(1.0f, 1.0f, 1.0f, alpha);
    }

    if (!*reinterpret_cast<uint8_t*>(0x01159cf4)) {
        reinterpret_cast<AllocInitFn>(0x005d9a00)();
    }
    globalAlloc = *reinterpret_cast<void**>(0x01159cfc);
    allocVtbl = *reinterpret_cast<void***>(globalAlloc);
    void* texMem = reinterpret_cast<AllocAllocFn>(allocVtbl[0x34 / 4])(globalAlloc, 0x40u, 0u);

    PCDeviceTexture* tex = nullptr;
    if (texMem) {
        // 64x64, D3DFMT_A8R8G8B8 (0x15), 1 mip, type 0, filter 0x12
        tex = reinterpret_cast<DeviceTextureCtorFn>(0x00ec8060)(texMem, 64u, 64u, 0x15u, 1u, 0u, 0x12u);
    }
    m_noiseTexture = tex;
    reinterpret_cast<DeviceTextureSetDataFn>(0x00ec8e70)(tex, pixels);

    if (!*reinterpret_cast<uint8_t*>(0x01159cf4)) {
        reinterpret_cast<AllocInitFn>(0x005d9a00)();
    }
    globalAlloc = *reinterpret_cast<void**>(0x01159cfc);
    allocVtbl = *reinterpret_cast<void***>(globalAlloc);
    reinterpret_cast<AllocFreeFn>(allocVtbl[0x38 / 4])(globalAlloc, pixels);
}

// Retail: 0x0061aa70 (PDB: 0x0061d5b0)
PCNoiseEffect::~PCNoiseEffect()
{
    if (m_noiseTexture) {
        auto** vtbl = *reinterpret_cast<void***>(m_noiseTexture);
        reinterpret_cast<TextureReleaseFn>(vtbl[0x18 / 4])(m_noiseTexture);
        m_noiseTexture = nullptr;
    }
}

} // namespace cdc
