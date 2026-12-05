#include "cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include <cmath>

namespace cdc {

namespace {

struct WaterVertex {
    float x;
    float y;
    float z;
    float rhw;
    float u;
    float v;
};
static_assert(sizeof(WaterVertex) == 0x18, "WaterVertex size mismatch");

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
using StateSetDeviceTextureFn = void(__thiscall*)(void*, uint8_t, PCDeviceTexture*);
using StateSetTextureWrapFn = void(__thiscall*)(void*, uint8_t, uint32_t);
using StateSetBlendModeFn = void(__thiscall*)(void*, uint32_t);
using StateSetPolyFlagsFn = void(__thiscall*)(void*, uint32_t);
using StateSetCombinerFn = void(__thiscall*)(void*, uint32_t);
using StateSetVertexBufferFn = void(__thiscall*)(void*, void*, void*);
using StateSetIndexBufferFn = void(__thiscall*)(void*, void*);
using ShaderInvalidateFn = void(__thiscall*)(void*);
using D3DSetFVFFn = long(__stdcall*)(void*, uint32_t);
using D3DDrawIndexedPrimitiveUPFn = long(__stdcall*)(
    void*, uint32_t, uint32_t, uint32_t, uint32_t, const void*, uint32_t, const void*, uint32_t);

} // namespace

// Retail: 0x0061aab0 (PDB: 0x0061d5f0)
void PCWaterEffect::AddDrawable(PCDrawable* drawable)
{
    auto** vtbl = *reinterpret_cast<void***>(&m_drawables);
    if (vtbl && vtbl[0]) {
        reinterpret_cast<DrawableListAddFn>(vtbl[0])(&m_drawables, drawable);
    }
}

// Retail: 0x0061aac0 (PDB: 0x0061d600)
void PCWaterEffect::AddParameters(const RenderFSEffect::WaterParams& params, float weight)
{
    if (!params.m_isEnabled) {
        return;
    }

    m_params.m_isEnabled = true;
    m_totalWeight += weight;

    m_params.m_vBlur += weight * params.m_vBlur;
    if (m_params.m_vBlur > 4.0f) {
        m_params.m_vBlur = 4.0f;
    }

    m_params.m_vAmplitude += weight * params.m_vAmplitude;
    if (m_params.m_vAmplitude > 0.1f) {
        m_params.m_vAmplitude = 0.1f;
    }

    m_params.m_vSpeed += weight * params.m_vSpeed;
    if (m_params.m_vSpeed > 1.0f) {
        m_params.m_vSpeed = 1.0f;
    }

    BlendColor(m_params.m_nColour, params.m_nColour, weight);
}

// Retail: 0x0061ab60 (PDB: 0x0061d6a0)
void PCWaterEffect::BeginScene()
{
    m_params.m_isEnabled = false;
    m_params.m_vBlur = 0.0f;
    m_params.m_vAmplitude = 0.0f;
    m_params.m_vSpeed = 0.0f;
    m_params.m_nColour = 0u;
    m_totalWeight = 0.0f;
}

// Retail: 0x0061ab80 (PDB: 0x0061d6c0)
void PCWaterEffect::EndScene(PCRenderContext* context)
{
    if (m_params.m_isEnabled && m_drawables.m_count > 0 && context && m_manager) {
        m_currentSpeed = m_params.m_vSpeed;

        const float remainingWeight = 1.0f - m_totalWeight;
        if (remainingWeight > 0.0f) {
            BlendColor(m_params.m_nColour, 0xffffffffu, remainingWeight);
        }

        auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
        auto* backTarget = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c);

        const float targetW = static_cast<float>(*reinterpret_cast<uint32_t*>(backTarget + 0x10));
        const float targetH = static_cast<float>(*reinterpret_cast<uint32_t*>(backTarget + 0x14));

        // Clear back-buffer alpha channel with a full-screen quad
        m_manager->DrawQuad(nullptr, nullptr, 0.0f, 0.0f, targetW, targetH, 0.0f, 0.0f, 1.0f, 1.0f, 0u, 0x100u, 0u, 7u);

        // Force alpha-only write mask (0x300) during water mask pass (0x800)
        *reinterpret_cast<uint32_t*>(stateMgr + 0x46c) |= 0x300u;
        *reinterpret_cast<uint32_t*>(stateMgr + 0x468) |= 0x300u;

        reinterpret_cast<DrawableListSortFn>(0x00ec93f0)(&m_drawables, 0x800u);
        reinterpret_cast<DrawableListDrawFn>(0x00ec9000)(&m_drawables, 0x800u, nullptr);

        *reinterpret_cast<uint32_t*>(stateMgr + 0x468) &= 0xfffffcffu;
        *reinterpret_cast<uint32_t*>(stateMgr + 0x46c) &= 0xfffffcffu;

        // Allocate half-res buffer A and copy back buffer into it
        auto* bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
        const uint32_t halfW0 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
        const uint32_t halfH0 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
        PCDeviceTexture* texA = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW0, halfH0);

        void* dstSurfA = texA ? (reinterpret_cast<uint8_t*>(texA) + 0x10) : nullptr;
        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, backTarget + 0x0c, nullptr, dstSurfA, nullptr);

        // Allocate half-res buffer B and bind as render target (no depth)
        bufMgr = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(m_manager) + 0x5c);
        const uint32_t halfW1 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
        const uint32_t halfH1 = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
        PCDeviceTexture* texB = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW1, halfH1);

        auto* texBBytes = reinterpret_cast<uint8_t*>(texB);
        void* texBTarget = *reinterpret_cast<void**>(texBBytes + 0x38);
        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        reinterpret_cast<DeviceSetRenderTargetFn>(0x00ec54b0)(devMgr, texBTarget);
        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        reinterpret_cast<DeviceSetDepthSurfaceFn>(0x00ec5510)(devMgr, nullptr);

        // Build 17x17 distorted screen-space mesh
        const float cellW = static_cast<float>(*reinterpret_cast<uint32_t*>(texBBytes + 0x18)) * 0.0625f;
        const float cellH = static_cast<float>(*reinterpret_cast<uint32_t*>(texBBytes + 0x1c)) * 0.0625f;
        const float amplitude = m_params.m_vAmplitude;
        const float phaseRad = m_phase * 6.2831854820251465f;

        WaterVertex vertices[17 * 17];
        WaterVertex* vOut = vertices;
        float vCoord = 0.0f;
        for (uint32_t row = 0; row <= 16u; ++row) {
            vCoord += 0.0625f;
            const float yPos = static_cast<float>(row) * cellH;
            const float uWave = std::sin(vCoord * 8.0f + phaseRad) * amplitude;
            float uCoord = 0.0f;
            for (uint32_t col = 0; col <= 16u; ++col) {
                vOut->x = static_cast<float>(col) * cellW;
                vOut->y = yPos;
                vOut->z = 0.1f;
                vOut->rhw = 1.0f;
                vOut->u = uWave + uCoord;
                vOut->v = std::sin(uCoord * 5.0f + phaseRad) * amplitude + vCoord;
                ++vOut;
                uCoord += 0.0625f;
            }
        }

        uint16_t indices[16 * 16 * 6];
        uint16_t* iOut = indices;
        for (uint32_t rowBase = 17u; rowBase < 0x121u; rowBase += 17u) {
            uint32_t topIdx = rowBase - 16u;
            uint32_t botIdx = rowBase;
            for (uint32_t col = 0; col < 16u; ++col) {
                const uint16_t tl = static_cast<uint16_t>(topIdx - 1u);
                const uint16_t tr = static_cast<uint16_t>(topIdx);
                const uint16_t bl = static_cast<uint16_t>(botIdx);
                const uint16_t br = static_cast<uint16_t>(topIdx + 17u);
                *iOut++ = tl;
                *iOut++ = bl;
                *iOut++ = tr;
                *iOut++ = tr;
                *iOut++ = bl;
                *iOut++ = br;
                ++topIdx;
                ++botIdx;
            }
        }

        // Render distorted water mesh into texB
        reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, texA);
        reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 0u, 0u);
        reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 2u);
        reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);
        reinterpret_cast<StateSetCombinerFn>(0x00ecc0d0)(stateMgr, 7u);
        reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);
        reinterpret_cast<StateSetIndexBufferFn>(0x00ecb1c0)(stateMgr, nullptr);

        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        auto* shaderMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x1e4);
        if (shaderMgr[0x40]) {
            shaderMgr[0x40] = 0u;
            reinterpret_cast<ShaderInvalidateFn>(0x00eca470)(shaderMgr);
        }

        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
        auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);
        reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x104u);
        reinterpret_cast<D3DDrawIndexedPrimitiveUPFn>(d3dVtbl[0x150 / 4])(
            d3dDev,
            4u,
            0u,
            0x121u,
            0x200u,
            indices,
            0x65u,
            vertices,
            sizeof(WaterVertex));

        // Blur distorted buffer
        PCDeviceTexture* blurred = m_manager->Blur(texB, m_params.m_vBlur);

        // Restore back-buffer render target and depth surface
        devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        if (reinterpret_cast<DeviceRestoreTargetFn>(0x00ec5560)(devMgr)) {
            reinterpret_cast<DeviceRestoreDepthFn>(0x00ec5580)(devMgr);
        }

        // Composite blurred water texture onto back buffer using alpha-masked blend mode 5, polyFlags 0x200
        const uint32_t rawColor = m_params.m_nColour | 0xff000000u;
        const uint32_t d3dColor =
            (rawColor & 0xff00ff00u) |
            ((rawColor & 0x000000ffu) << 16) |
            ((rawColor >> 16) & 0x000000ffu);

        m_manager->DrawQuad(
            blurred,
            nullptr,
            0.0f,
            0.0f,
            targetW,
            targetH,
            0.0f,
            0.0f,
            1.0f,
            1.0f,
            d3dColor,
            0x200u,
            5u,
            7u);

        auto** vtblA = *reinterpret_cast<void***>(texA);
        reinterpret_cast<TextureReleaseFn>(vtblA[0x18 / 4])(texA);

        auto** vtblB = *reinterpret_cast<void***>(texB);
        reinterpret_cast<TextureReleaseFn>(vtblB[0x18 / 4])(texB);

        auto** vtblBlur = *reinterpret_cast<void***>(blurred);
        reinterpret_cast<TextureReleaseFn>(vtblBlur[0x18 / 4])(blurred);
    }

    m_drawables.m_count = 0u;
    m_drawables.m_head = nullptr;
}

// Retail: 0x0061b010 (PDB: 0x0061db50)
void PCWaterEffect::UpdateTime(float dt)
{
    m_phase += dt * m_currentSpeed;
    m_phase -= static_cast<float>(std::floor(static_cast<double>(m_phase)));
}

// Retail: 0x0061b040 (PDB: 0x0061db80)
PCWaterEffect::PCWaterEffect(PCEffectManager* manager)
{
    m_totalWeight = 0.0f;
    m_phase = 0.0f;
    m_currentSpeed = 0.0f;
    void* memPool = manager ? *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(manager) + 0x58) : nullptr;
    m_drawables.vtable = reinterpret_cast<void*>(0x00efe0c0);
    m_drawables.m_memPool = memPool;
    m_drawables.m_head = nullptr;
    m_drawables.m_count = 0u;
    m_manager = manager;
}

// Retail: 0x0061b080 (PDB: 0x0061dbc0)
PCWaterEffect::~PCWaterEffect()
{
    m_drawables.m_count = 0u;
    m_drawables.m_head = nullptr;
    m_drawables.vtable = reinterpret_cast<void*>(0x00efe0c0);
}

} // namespace cdc
