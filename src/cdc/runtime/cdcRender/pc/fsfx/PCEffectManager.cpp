#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.h"

#include <cmath>
#include <cstring>

namespace cdc {

namespace {

struct BlurQuadVertex {
    float x;
    float y;
    float z;
    float rhw;
    uint32_t color;
    float u0, v0;
    float u1, v1;
    float u2, v2;
    float u3, v3;
};
static_assert(sizeof(BlurQuadVertex) == 0x34, "BlurQuadVertex size mismatch");

struct TwoTexQuadVertex {
    float x;
    float y;
    float z;
    float rhw;
    uint32_t color;
    float u0, v0;
    float u1, v1;
};
static_assert(sizeof(TwoTexQuadVertex) == 0x24, "TwoTexQuadVertex size mismatch");

struct OneTexQuadVertex {
    float x;
    float y;
    float z;
    float rhw;
    float u;
    float v;
};
static_assert(sizeof(OneTexQuadVertex) == 0x18, "OneTexQuadVertex size mismatch");

struct D3DViewportRaw {
    uint32_t X;
    uint32_t Y;
    uint32_t Width;
    uint32_t Height;
    float MinZ;
    float MaxZ;
};

// Retail: 0x00618ef0
uint32_t PackRGBOpaque(uint8_t r, uint8_t g, uint8_t b)
{
    return 0xff000000u |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

using DrawableGetPassMaskFn = uint32_t(__thiscall*)(void*);
using AllocInitFn = void(__cdecl*)();
using AllocAllocFn = void*(__thiscall*)(void*, uint32_t, uint32_t);
using GlobalNewFn = void*(__cdecl*)(uint32_t);
using DeviceTextureCtorFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
using MultiTextureCtorFn = void*(__thiscall*)(void*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
using ShaderTableCtorFn = void(__thiscall*)(void*, void*, bool, bool);
using ShaderTableGetPSFn = void*(__thiscall*)(void*, uint32_t);
using ShaderMgrCreatePSFn = void*(__thiscall*)(void*, const uint32_t*, bool);
using ScalarDeletingDtorFn = void*(__thiscall*)(void*, uint32_t);
using AllocBufferFn = PCDeviceTexture*(__thiscall*)(void*, uint32_t, uint32_t);
using DeviceCopyFn = void(__thiscall*)(void*, void*, const void*, void*, const void*);
using DeviceSetRenderTargetFn = bool(__thiscall*)(void*, void*);
using DeviceSetDepthSurfaceFn = bool(__thiscall*)(void*, void*);
using TextureLockFn = uint8_t*(__thiscall*)(void*);
using TextureUnlockFn = void(__thiscall*)(void*);
using TextureAddRefFn = void(__thiscall*)(void*);
using TextureReleaseFn = void(__thiscall*)(void*);
using InternalResOnDestroyFn = void(__thiscall*)(void*);
using StateSetDeviceTextureFn = void(__thiscall*)(void*, uint8_t, void*);
using StateSetTextureWrapFn = void(__thiscall*)(void*, uint8_t, uint32_t);
using StateSetPolyFlagsFn = void(__thiscall*)(void*, uint32_t);
using StateSetBlendModeFn = void(__thiscall*)(void*, uint32_t);
using StateSetCombinerFn = void(__thiscall*)(void*, uint32_t);
using StateSetVertexBufferFn = void(__thiscall*)(void*, void*, void*);
using StateSetVertexShaderFn = void(__thiscall*)(void*, void*);
using StateSetPixelShaderFn = void(__thiscall*)(void*, void*);
using D3DGetViewportFn = long(__stdcall*)(void*, D3DViewportRaw*);
using D3DSetFVFFn = long(__stdcall*)(void*, uint32_t);
using D3DDrawPrimitiveUPFn = long(__stdcall*)(void*, uint32_t, uint32_t, const void*, uint32_t);

} // namespace

PCEffectManager::PCEffectManager()
    : m_enabled(false)
    , m_pad01{0, 0, 0}
    , m_width(0u)
    , m_height(0u)
    , m_bloomEffect(nullptr)
    , m_colorDofEffect(nullptr)
    , m_feedbackEffect(nullptr)
    , m_finishEffect(nullptr)
    , m_noiseEffect(nullptr)
    , m_waterEffect(nullptr)
    , m_pad24(0u)
    , m_blurBuffers{nullptr, nullptr, nullptr, nullptr}
    , m_blurShaderTable(nullptr)
    , m_colorConvertPS(nullptr)
    , m_ccLutRed(nullptr)
    , m_ccLutGreen(nullptr)
    , m_ccLutBlue(nullptr)
    , m_motionBlurTexture(nullptr)
    , m_hasMotionBlurFrame(false)
    , m_pad51{0, 0, 0}
    , m_motionBlurAlpha(0.0f)
    , m_memPool(nullptr)
    , m_bufferManager(nullptr)
{
}

// Retail: 0x00618f60 (PDB: 0x0061ba70)
PCEffectManager::PCEffectManager(
    bool enabled,
    TransientHeapAllocator* memPool,
    uint32_t width,
    uint32_t height,
    PCBufferManager* bufferManager)
{
    m_enabled = enabled;
    m_pad01[0] = 0u;
    m_pad01[1] = 0u;
    m_pad01[2] = 0u;
    m_bloomEffect = nullptr;
    m_colorDofEffect = nullptr;
    m_feedbackEffect = nullptr;
    m_finishEffect = nullptr;
    m_noiseEffect = nullptr;
    m_waterEffect = nullptr;
    m_pad24 = 0u;
    m_blurShaderTable = nullptr;
    m_colorConvertPS = nullptr;
    m_ccLutRed = nullptr;
    m_ccLutGreen = nullptr;
    m_ccLutBlue = nullptr;
    m_motionBlurTexture = nullptr;
    m_hasMotionBlurFrame = false;
    m_pad51[0] = 0u;
    m_pad51[1] = 0u;
    m_pad51[2] = 0u;
    m_motionBlurAlpha = 0.0f;
    m_memPool = memPool;
    m_bufferManager = bufferManager;

    CreateBuffers(static_cast<int>(width), static_cast<int>(height));

    if (m_enabled) {
        if (!*reinterpret_cast<uint8_t*>(0x01159cf4)) {
            reinterpret_cast<AllocInitFn>(0x005d9a00)();
        }
        void* globalAlloc = *reinterpret_cast<void**>(0x01159cfc);
        auto** allocVtbl = *reinterpret_cast<void***>(globalAlloc);
        void* tableMem = reinterpret_cast<AllocAllocFn>(allocVtbl[0x34 / 4])(globalAlloc, 0x1cu, 0u);
        if (tableMem) {
            reinterpret_cast<ShaderTableCtorFn>(0x00ecafb0)(tableMem, reinterpret_cast<void*>(0x01413180), false, false);
        }
        m_blurShaderTable = tableMem;

        auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        void* shaderMgr = *reinterpret_cast<void**>(devMgr + 0x210);
        m_colorConvertPS = reinterpret_cast<ShaderMgrCreatePSFn>(0x00ecaaf0)(
            shaderMgr,
            reinterpret_cast<const uint32_t*>(0x005ff430),
            false);

        void* redMem = reinterpret_cast<GlobalNewFn>(0x0040eea0)(0x28u);
        m_ccLutRed = redMem ? reinterpret_cast<MultiTextureCtorFn>(0x00ec8010)(redMem, 1u, 0x100u, 0x15u, 0u, 0x10u) : nullptr;

        void* greenMem = reinterpret_cast<GlobalNewFn>(0x0040eea0)(0x28u);
        m_ccLutGreen = greenMem ? reinterpret_cast<MultiTextureCtorFn>(0x00ec8010)(greenMem, 0x100u, 1u, 0x15u, 0u, 0x10u) : nullptr;

        void* blueMem = reinterpret_cast<GlobalNewFn>(0x0040eea0)(0x28u);
        m_ccLutBlue = blueMem ? reinterpret_cast<MultiTextureCtorFn>(0x00ec8010)(blueMem, 1u, 0x100u, 0x15u, 0u, 0x10u) : nullptr;

        m_colorDofEffect = new PCColorDOFEffect(this);
        m_bloomEffect = new PCBloomEffect(this);
        m_finishEffect = new PCFinishEffect(this);
        m_feedbackEffect = new PCFeedbackEffect(this);
        m_waterEffect = new PCWaterEffect(this);
    }

    m_noiseEffect = new PCNoiseEffect(this);
}

// Retail: 0x00619700 (PDB: 0x0061c210)
PCEffectManager::~PCEffectManager()
{
    DestroyBuffers();

    if (m_blurShaderTable) {
        auto** vtbl = *reinterpret_cast<void***>(m_blurShaderTable);
        reinterpret_cast<ScalarDeletingDtorFn>(vtbl[0])(m_blurShaderTable, 1u);
        m_blurShaderTable = nullptr;
    }
    if (m_ccLutRed) {
        auto** vtbl = *reinterpret_cast<void***>(m_ccLutRed);
        reinterpret_cast<ScalarDeletingDtorFn>(vtbl[0])(m_ccLutRed, 1u);
        m_ccLutRed = nullptr;
    }
    if (m_ccLutGreen) {
        auto** vtbl = *reinterpret_cast<void***>(m_ccLutGreen);
        reinterpret_cast<ScalarDeletingDtorFn>(vtbl[0])(m_ccLutGreen, 1u);
        m_ccLutGreen = nullptr;
    }
    if (m_ccLutBlue) {
        auto** vtbl = *reinterpret_cast<void***>(m_ccLutBlue);
        reinterpret_cast<ScalarDeletingDtorFn>(vtbl[0])(m_ccLutBlue, 1u);
        m_ccLutBlue = nullptr;
    }
    m_colorConvertPS = nullptr;

    delete m_colorDofEffect;
    m_colorDofEffect = nullptr;
    delete m_bloomEffect;
    m_bloomEffect = nullptr;
    delete m_finishEffect;
    m_finishEffect = nullptr;
    delete m_feedbackEffect;
    m_feedbackEffect = nullptr;
    delete m_noiseEffect;
    m_noiseEffect = nullptr;
    delete m_waterEffect;
    m_waterEffect = nullptr;
}

// Retail: 0x0046d7e0 / ICF (PDB: 0x004702f0)
void PCEffectManager::BeginFrame()
{
}

// Retail: 0x00619150 (PDB: 0x0061bc60)
void PCEffectManager::EndFrame(PCRenderContext* context)
{
    if (!m_enabled) {
        return;
    }

    m_colorDofEffect->EndFrame();
    m_bloomEffect->EndFrame();
    m_feedbackEffect->EndFrame(context);

    if (m_motionBlurTexture && m_motionBlurAlpha > 0.0f) {
        if (m_hasMotionBlurFrame) {
            const uint32_t alpha = static_cast<uint32_t>((1.0f - m_motionBlurAlpha) * 255.0f);
            const uint32_t color = (alpha << 24) | 0x00ffffffu;
            DrawQuad(
                m_motionBlurTexture,
                nullptr,
                0.0f,
                0.0f,
                static_cast<float>(m_width),
                static_cast<float>(m_height),
                color,
                0u,
                2u,
                7u);
        }

        void* dstSurf = m_motionBlurTexture ? (reinterpret_cast<uint8_t*>(m_motionBlurTexture) + 0x10) : nullptr;
        auto* backTarget = context ? *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(context) + 0x0c) : nullptr;
        void* srcSurf = backTarget ? (backTarget + 0x0c) : nullptr;
        auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
        reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, srcSurf, nullptr, dstSurf, nullptr);
        m_hasMotionBlurFrame = true;
    } else {
        m_hasMotionBlurFrame = false;
    }
}

// Retail: 0x00617f90 (PDB: 0x0061aaa0)
void PCEffectManager::DrawWaterEffect(PCRenderContext* context)
{
    if (m_enabled) {
        m_waterEffect->EndScene(context);
    }
}

// Retail: 0x00617fa0 (PDB: 0x0061aab0)
void PCEffectManager::BeginScene()
{
    if (m_enabled) {
        m_colorDofEffect->BeginScene();
        m_bloomEffect->BeginScene();
        m_finishEffect->BeginScene();
        m_feedbackEffect->BeginScene();
        m_waterEffect->BeginScene();
    }
    m_noiseEffect->BeginScene();
}

// Retail: 0x00617fe0 (PDB: 0x0061aaf0)
void PCEffectManager::AddDrawable(PCDrawable* drawable)
{
    if (!m_enabled || !drawable) {
        return;
    }

    auto** vtbl = *reinterpret_cast<void***>(drawable);
    const uint32_t passMask = reinterpret_cast<DrawableGetPassMaskFn>(vtbl[0x0c / 4])(drawable);
    if (passMask & 0x400u) {
        m_bloomEffect->AddDrawable(drawable);
    }
    if (passMask & 0x800u) {
        m_waterEffect->AddDrawable(drawable);
    }
}

// Retail: 0x00618020 (PDB: 0x0061ab30)
void PCEffectManager::AddParameters(RenderFSEffect* effect, float weight)
{
    if (m_enabled) {
        m_colorDofEffect->AddParameters(effect->sColourDOF, weight);
        m_bloomEffect->AddParameters(effect->sBloom, weight);
        m_finishEffect->AddParameters(effect->sFinish, weight);
        m_feedbackEffect->AddParameters(effect->sFeedback, weight);
    }
    m_noiseEffect->AddParameters(effect->sNoise, weight);
}

// Retail: 0x00618090 (PDB: 0x0061aba0)
void PCEffectManager::AddWaterParameters(const RenderFSEffect::WaterParams* params, float weight)
{
    if (m_enabled) {
        m_waterEffect->AddParameters(*params, weight);
    }
}

// Retail: 0x006180a0 (PDB: 0x0061abb0)
bool PCEffectManager::PrepareDoFTexture(PCColorDOFDrawableList& drawables)
{
    if (!m_colorDofEffect) {
        return false;
    }
    return m_colorDofEffect->PrepareDoFTexture(drawables);
}

// Retail: 0x006180c0 (PDB: 0x0061abd0)
void PCEffectManager::EndScene(PCRenderContext* context)
{
    if (m_enabled) {
        m_colorDofEffect->EndScene(context);
        m_bloomEffect->EndScene(context);
        m_finishEffect->EndScene(context);
    }
    m_noiseEffect->EndScene(context);
    if (m_enabled) {
        m_feedbackEffect->EndScene(context);
    }
}

// Retail: 0x00618110 (PDB: 0x0061ac20)
void PCEffectManager::UpdateTime(float dt)
{
    if (m_enabled) {
        m_waterEffect->UpdateTime(dt);
    }
}

// Retail: 0x006197c0 (PDB: 0x0061c2d0)
void PCEffectManager::Resize(int width, int height)
{
    if (width < 1) {
        width = 1;
    }
    if (height < 1) {
        height = 1;
    }
    DestroyBuffers();
    CreateBuffers(width, height);
}

// Retail: 0x00618890 (PDB: 0x0061b3a0)
void PCEffectManager::CreateBuffers(int width, int height)
{
    m_width = static_cast<uint32_t>(width);
    m_height = static_cast<uint32_t>(height);

    if (!m_enabled) {
        m_blurBuffers[0] = nullptr;
        m_blurBuffers[1] = nullptr;
        m_blurBuffers[2] = nullptr;
        m_blurBuffers[3] = nullptr;
        return;
    }

    uint32_t curW = static_cast<uint32_t>(width) >> 1;
    uint32_t curH = static_cast<uint32_t>(height) >> 1;
    for (uint32_t i = 0; i < 4u; ++i) {
        if (!*reinterpret_cast<uint8_t*>(0x01159cf4)) {
            reinterpret_cast<AllocInitFn>(0x005d9a00)();
        }
        void* globalAlloc = *reinterpret_cast<void**>(0x01159cfc);
        auto** allocVtbl = *reinterpret_cast<void***>(globalAlloc);
        void* texMem = reinterpret_cast<AllocAllocFn>(allocVtbl[0x34 / 4])(globalAlloc, 0x40u, 0u);

        PCDeviceTexture* tex = nullptr;
        if (texMem) {
            tex = reinterpret_cast<DeviceTextureCtorFn>(0x00ec8060)(texMem, curW, curH, 0u, 0u, 1u, 0x12u);
        }
        m_blurBuffers[i] = tex;
        curW >>= 1;
        curH >>= 1;
    }
}

// Retail: 0x006196c0 (PDB: 0x0061c1d0)
void PCEffectManager::DestroyBuffers()
{
    if (m_feedbackEffect) {
        auto* internalRes = reinterpret_cast<uint8_t*>(m_feedbackEffect) + 0x04;
        auto** vtbl = *reinterpret_cast<void***>(internalRes);
        reinterpret_cast<InternalResOnDestroyFn>(vtbl[0x08 / 4])(internalRes);
    }

    for (uint32_t i = 0; i < 4u; ++i) {
        if (m_blurBuffers[i]) {
            auto** vtbl = *reinterpret_cast<void***>(m_blurBuffers[i]);
            reinterpret_cast<TextureReleaseFn>(vtbl[0x18 / 4])(m_blurBuffers[i]);
            m_blurBuffers[i] = nullptr;
        }
    }
}

// Retail: 0x00618120 (PDB: 0x0061ac30)
void PCEffectManager::Gaussian3x3(PCDeviceTexture* dst, PCDeviceTexture* src, uint32_t alpha)
{
    if (alpha >= 0xffu) {
        alpha = 0xffu;
    }

    auto* dstBytes = reinterpret_cast<uint8_t*>(dst);
    auto* srcBytes = reinterpret_cast<uint8_t*>(src);

    const float dstW = static_cast<float>(*reinterpret_cast<uint32_t*>(dstBytes + 0x18));
    const float dstH = static_cast<float>(*reinterpret_cast<uint32_t*>(dstBytes + 0x1c));
    const float du = 1.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(srcBytes + 0x18));
    const float dv = 1.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(srcBytes + 0x1c));
    const float halfInvW = 0.5f / dstW;
    const float halfInvH = 0.5f / dstH;

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceSetRenderTargetFn>(0x00ec54b0)(devMgr, *reinterpret_cast<void**>(dstBytes + 0x38));

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    for (uint8_t stage = 0u; stage < 4u; ++stage) {
        reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, stage, src);
        reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, stage, 0u);
    }

    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, (alpha < 0xffu) ? 2u : 0u);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);
    reinterpret_cast<StateSetVertexShaderFn>(0x00ecb710)(stateMgr, nullptr);

    void* ps = reinterpret_cast<ShaderTableGetPSFn>(0x00ecae10)(m_blurShaderTable, 0u);
    reinterpret_cast<StateSetPixelShaderFn>(0x00ecb200)(stateMgr, ps);

    const uint32_t color = alpha << 24;
    const float x0 = -halfInvW;
    const float x1 = dstW - halfInvW;
    const float y0 = -halfInvH;
    const float y1 = dstH - halfInvH;
    constexpr float kZ = 0.0001f;

    BlurQuadVertex verts[4];
    // Vertex 0: top-right (u=1, v=0)
    verts[0] = { x1, y0, kZ, 1.0f, color, 1.0f - du, 0.0f, 1.0f + du, 0.0f, 1.0f, -dv, 1.0f, dv };
    // Vertex 1: top-left (u=0, v=0)
    verts[1] = { x0, y0, kZ, 1.0f, color, -du, 0.0f, du, 0.0f, 0.0f, -dv, 0.0f, dv };
    // Vertex 2: bottom-right (u=1, v=1)
    verts[2] = { x1, y1, kZ, 1.0f, color, 1.0f - du, 1.0f, 1.0f + du, 1.0f, 1.0f, 1.0f - dv, 1.0f, 1.0f + dv };
    // Vertex 3: bottom-left (u=0, v=1)
    verts[3] = { x0, y1, kZ, 1.0f, color, -du, 1.0f, du, 1.0f, 0.0f, 1.0f - dv, 0.0f, 1.0f + dv };

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);
    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x444u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 5u, 2u, verts, sizeof(BlurQuadVertex));

    for (uint8_t stage = 0u; stage < 4u; ++stage) {
        reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, stage, nullptr);
    }
}

// Retail: 0x00618500 (PDB: 0x0061b010)
void PCEffectManager::DownSample(PCDeviceTexture* dst, PCDeviceTexture* src)
{
    auto* dstBytes = reinterpret_cast<uint8_t*>(dst);
    auto* srcBytes = reinterpret_cast<uint8_t*>(src);

    const float dstW = static_cast<float>(*reinterpret_cast<uint32_t*>(dstBytes + 0x18));
    const float dstH = static_cast<float>(*reinterpret_cast<uint32_t*>(dstBytes + 0x1c));
    const float du = 1.0f / static_cast<float>(*reinterpret_cast<uint32_t*>(srcBytes + 0x18));
    const float dv = 1.0f / static_cast<float>(*reinterpret_cast<uint32_t*>(srcBytes + 0x1c));
    const float halfInvW = 0.5f / dstW;
    const float halfInvH = 0.5f / dstH;

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceSetRenderTargetFn>(0x00ec54b0)(devMgr, *reinterpret_cast<void**>(dstBytes + 0x38));

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    for (uint8_t stage = 0u; stage < 4u; ++stage) {
        reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, stage, src);
        reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, stage, 0u);
    }

    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 0u);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);
    reinterpret_cast<StateSetVertexShaderFn>(0x00ecb710)(stateMgr, nullptr);

    void* ps = reinterpret_cast<ShaderTableGetPSFn>(0x00ecae10)(m_blurShaderTable, 0u);
    reinterpret_cast<StateSetPixelShaderFn>(0x00ecb200)(stateMgr, ps);

    const float x0 = -halfInvW;
    const float x1 = dstW - halfInvW;
    const float y0 = -halfInvH;
    const float y1 = dstH - halfInvH;
    constexpr float kZ = 0.0001f;

    BlurQuadVertex verts[4];
    // Vertex 0: top-right (u=1, v=0)
    verts[0] = { x1, y0, kZ, 1.0f, 0xffffffffu, 1.0f - du, -dv, 1.0f + du, -dv, 1.0f + du, dv, 1.0f - du, dv };
    // Vertex 1: top-left (u=0, v=0)
    verts[1] = { x0, y0, kZ, 1.0f, 0xffffffffu, -du, -dv, du, -dv, du, dv, -du, dv };
    // Vertex 2: bottom-right (u=1, v=1)
    verts[2] = { x1, y1, kZ, 1.0f, 0xffffffffu, 1.0f - du, 1.0f - dv, 1.0f + du, 1.0f - dv, 1.0f + du, 1.0f + dv, 1.0f - du, 1.0f + dv };
    // Vertex 3: bottom-left (u=0, v=1)
    verts[3] = { x0, y1, kZ, 1.0f, 0xffffffffu, -du, 1.0f - dv, du, 1.0f - dv, du, 1.0f + dv, -du, 1.0f + dv };

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);
    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x444u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 5u, 2u, verts, sizeof(BlurQuadVertex));

    for (uint8_t stage = 0u; stage < 4u; ++stage) {
        reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, stage, nullptr);
    }
}

// Retail: 0x00618920 (PDB: 0x0061b430)
void PCEffectManager::DrawQuad(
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
    uint32_t combiner)
{
    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (*reinterpret_cast<uint32_t*>(devMgr + 0x10) != 0u) {
        return;
    }

    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, tex0);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 0u, 0u);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, tex1);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 1u, 0u);
    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, polyFlags | 0x610u);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, blendMode);
    reinterpret_cast<StateSetCombinerFn>(0x00ecc0d0)(stateMgr, combiner);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);
    reinterpret_cast<StateSetVertexShaderFn>(0x00ecb710)(stateMgr, nullptr);

    float offU0 = 0.0f;
    float offV0 = 0.0f;
    float offU1 = 0.0f;
    float offV1 = 0.0f;
    if (tex0) {
        auto* b = reinterpret_cast<uint8_t*>(tex0);
        offU0 = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(b + 0x18));
        offV0 = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(b + 0x1c));
    }
    if (tex1) {
        auto* b = reinterpret_cast<uint8_t*>(tex1);
        offU1 = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(b + 0x18));
        offV1 = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(b + 0x1c));
    }

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto* curRT = *reinterpret_cast<uint8_t**>(devMgr + 0x1e4);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);

    D3DViewportRaw vp{};
    reinterpret_cast<D3DGetViewportFn>(d3dVtbl[0xc0 / 4])(d3dDev, &vp);

    const float vpOffX = static_cast<float>(vp.X) - (0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(curRT + 0x10)));
    const float vpOffY = static_cast<float>(vp.Y) - (0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(curRT + 0x14)));

    const float sx0 = x0 + vpOffX;
    const float sx1 = x1 + vpOffX;
    const float sy0 = y0 + vpOffY;
    const float sy1 = y1 + vpOffY;
    constexpr float kZ = 0.0001f;

    TwoTexQuadVertex verts[4];
    verts[0] = { sx1, sy0, kZ, 1.0f, color0, u1 + offU0, v0 + offV0, u1 + offU1, v0 + offV1 };
    verts[1] = { sx0, sy0, kZ, 1.0f, color0, u0 + offU0, v0 + offV0, u0 + offU1, v0 + offV1 };
    verts[2] = { sx1, sy1, kZ, 1.0f, color0, u1 + offU0, v1 + offV0, u1 + offU1, v1 + offV1 };
    verts[3] = { sx0, sy1, kZ, 1.0f, color0, u0 + offU0, v1 + offV0, u0 + offU1, v1 + offV1 };

    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x244u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 5u, 2u, verts, sizeof(TwoTexQuadVertex));
}

// Retail: 0x00618cc0 (PDB: 0x0061b7d0)
void PCEffectManager::DrawQuadNoSetup(
    float x0,
    float y0,
    float x1,
    float y1,
    float u0,
    float v0,
    float u1,
    float v1,
    uint32_t color)
{
    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);
    reinterpret_cast<StateSetVertexShaderFn>(0x00ecb710)(stateMgr, nullptr);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto* curRT = *reinterpret_cast<uint8_t**>(devMgr + 0x1e4);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);

    D3DViewportRaw vp{};
    reinterpret_cast<D3DGetViewportFn>(d3dVtbl[0xc0 / 4])(d3dDev, &vp);

    const float vpOffX = static_cast<float>(vp.X) - (0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(curRT + 0x10)));
    const float vpOffY = static_cast<float>(vp.Y) - (0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(curRT + 0x14)));

    const float sx0 = x0 + vpOffX;
    const float sx1 = x1 + vpOffX;
    const float sy0 = y0 + vpOffY;
    const float sy1 = y1 + vpOffY;
    constexpr float kZ = 0.0001f;

    TwoTexQuadVertex verts[4];
    verts[0] = { sx1, sy0, kZ, 1.0f, color, u1, v0, u1, v0 };
    verts[1] = { sx0, sy0, kZ, 1.0f, color, u0, v0, u0, v0 };
    verts[2] = { sx1, sy1, kZ, 1.0f, color, u1, v1, u1, v1 };
    verts[3] = { sx0, sy1, kZ, 1.0f, color, u0, v1, u0, v1 };

    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x244u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 5u, 2u, verts, sizeof(TwoTexQuadVertex));
}

// Retail: 0x00619240 (PDB: 0x0061bd50)
void PCEffectManager::ColorConvertTextureToTarget(
    PCRenderTarget* target,
    PCDeviceTexture* src,
    uint8_t (*redLut)[256],
    uint8_t (*greenLut)[256],
    uint8_t (*blueLut)[256])
{
    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (*reinterpret_cast<uint32_t*>(devMgr + 0x10) != 0u || !m_colorConvertPS) {
        return;
    }

    void* prevDepth = *reinterpret_cast<void**>(devMgr + 0x1ec);
    reinterpret_cast<DeviceSetDepthSurfaceFn>(0x00ec5510)(devMgr, nullptr);

    auto advanceMultiTex = [](void* multiTex) -> void* {
        auto* mt = reinterpret_cast<uint8_t*>(multiTex);
        auto** ring = *reinterpret_cast<void***>(mt + 0x24);
        if (ring) {
            auto* base = reinterpret_cast<uint8_t*>(ring[0]);
            auto* cur = *reinterpret_cast<uint8_t**>(mt + 0x20);
            const uint32_t count = *reinterpret_cast<uint32_t*>(mt + 0x1c);
            const int32_t nextIdx = ((static_cast<int32_t>(cur - base) >> 6) + 1) & static_cast<int32_t>(count - 1u);
            *reinterpret_cast<void**>(mt + 0x20) = ring[nextIdx];
        }
        return *reinterpret_cast<void**>(mt + 0x20);
    };

    // Upload Red 1x256 LUT
    void* redTex = advanceMultiTex(m_ccLutRed);
    if (uint8_t* dst = reinterpret_cast<TextureLockFn>(0x00ec7900)(redTex)) {
        const uint32_t pitch = (*reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(redTex) + 0x14) >> 2) * 4u;
        for (uint32_t i = 0; i < 256u; ++i) {
            *reinterpret_cast<uint32_t*>(dst) = PackRGBOpaque(redLut[0][i], redLut[1][i], redLut[2][i]);
            dst += pitch;
        }
        reinterpret_cast<TextureUnlockFn>(0x00ec7980)(redTex);
    }

    // Upload Green 256x1 LUT
    void* greenTex = advanceMultiTex(m_ccLutGreen);
    if (uint8_t* dst = reinterpret_cast<TextureLockFn>(0x00ec7900)(greenTex)) {
        auto* dst32 = reinterpret_cast<uint32_t*>(dst);
        for (uint32_t i = 0; i < 256u; ++i) {
            *dst32++ = PackRGBOpaque(greenLut[0][i], greenLut[1][i], greenLut[2][i]);
        }
        reinterpret_cast<TextureUnlockFn>(0x00ec7980)(greenTex);
    }

    // Upload Blue 1x256 LUT
    void* blueTex = advanceMultiTex(m_ccLutBlue);
    if (uint8_t* dst = reinterpret_cast<TextureLockFn>(0x00ec7900)(blueTex)) {
        const uint32_t pitch = (*reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(blueTex) + 0x14) >> 2) * 4u;
        for (uint32_t i = 0; i < 256u; ++i) {
            *reinterpret_cast<uint32_t*>(dst) = PackRGBOpaque(blueLut[0][i], blueLut[1][i], blueLut[2][i]);
            dst += pitch;
        }
        reinterpret_cast<TextureUnlockFn>(0x00ec7980)(blueTex);
    }

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    auto* stateMgr = *reinterpret_cast<uint8_t**>(devMgr + 0x214);
    reinterpret_cast<StateSetCombinerFn>(0x00ecc0d0)(stateMgr, 7u);
    reinterpret_cast<StateSetBlendModeFn>(0x00ecb8d0)(stateMgr, 0u);
    reinterpret_cast<StateSetPolyFlagsFn>(0x00ecb240)(stateMgr, 0x610u);

    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 0u, src);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 0u, 0u);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, m_ccLutRed);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 1u, 0u);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 2u, m_ccLutGreen);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 2u, 0u);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 3u, m_ccLutBlue);
    reinterpret_cast<StateSetTextureWrapFn>(0x00ecb5b0)(stateMgr, 3u, 0u);
    reinterpret_cast<StateSetVertexBufferFn>(0x00ecb630)(stateMgr, nullptr, nullptr);
    reinterpret_cast<StateSetVertexShaderFn>(0x00ecb710)(stateMgr, nullptr);
    reinterpret_cast<StateSetPixelShaderFn>(0x00ecb200)(stateMgr, m_colorConvertPS);

    auto* srcBytes = reinterpret_cast<uint8_t*>(src);
    auto* tgtBytes = reinterpret_cast<uint8_t*>(target);
    const float offU = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(srcBytes + 0x18));
    const float offV = 0.5f / static_cast<float>(*reinterpret_cast<uint32_t*>(srcBytes + 0x1c));
    const float tgtW = static_cast<float>(*reinterpret_cast<uint32_t*>(tgtBytes + 0x10));
    const float tgtH = static_cast<float>(*reinterpret_cast<uint32_t*>(tgtBytes + 0x14));
    constexpr float kZ = 0.0001f;

    OneTexQuadVertex verts[4];
    verts[0] = { tgtW, 0.0f, kZ, 1.0f, 1.0f + offU, offV };
    verts[1] = { 0.0f, 0.0f, kZ, 1.0f, offU, offV };
    verts[2] = { tgtW, tgtH, kZ, 1.0f, 1.0f + offU, 1.0f + offV };
    verts[3] = { 0.0f, tgtH, kZ, 1.0f, offU, 1.0f + offV };

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceSetRenderTargetFn>(0x00ec54b0)(devMgr, target);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    void* d3dDev = *reinterpret_cast<void**>(devMgr + 0x20);
    auto** d3dVtbl = *reinterpret_cast<void***>(d3dDev);
    reinterpret_cast<D3DSetFVFFn>(d3dVtbl[0x164 / 4])(d3dDev, 0x104u);
    reinterpret_cast<D3DDrawPrimitiveUPFn>(d3dVtbl[0x14c / 4])(d3dDev, 5u, 2u, verts, sizeof(OneTexQuadVertex));

    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 1u, nullptr);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 2u, nullptr);
    reinterpret_cast<StateSetDeviceTextureFn>(0x00ecc9a0)(stateMgr, 3u, nullptr);

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceSetDepthSurfaceFn>(0x00ec5510)(devMgr, prevDepth);
}

// Retail: 0x00619650 (PDB: 0x0061c160)
PCDeviceTexture* PCEffectManager::ColorConvertTexture(
    PCDeviceTexture* src,
    uint8_t (*redLut)[256],
    uint8_t (*greenLut)[256],
    uint8_t (*blueLut)[256])
{
    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (*reinterpret_cast<uint32_t*>(devMgr + 0x10) != 0u || !m_colorConvertPS) {
        auto** vtbl = *reinterpret_cast<void***>(src);
        reinterpret_cast<TextureAddRefFn>(vtbl[0x14 / 4])(src);
        return src;
    }

    auto* bufMgr = reinterpret_cast<uint8_t*>(m_bufferManager);
    const uint32_t halfW = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
    const uint32_t halfH = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
    PCDeviceTexture* dst = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW, halfH);

    auto* dstTarget = *reinterpret_cast<PCRenderTarget**>(reinterpret_cast<uint8_t*>(dst) + 0x38);
    ColorConvertTextureToTarget(dstTarget, src, redLut, greenLut, blueLut);
    return dst;
}

// Retail: 0x00619800 (PDB: 0x0061c310)
void PCEffectManager::ColorConvertBackBuffer(
    uint8_t (*redLut)[256],
    uint8_t (*greenLut)[256],
    uint8_t (*blueLut)[256],
    PCRenderContext* context)
{
    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    if (*reinterpret_cast<uint32_t*>(devMgr + 0x10) != 0u || !m_colorConvertPS) {
        return;
    }

    auto* bufMgr = reinterpret_cast<uint8_t*>(m_bufferManager);
    const uint32_t fullW = *reinterpret_cast<uint32_t*>(bufMgr + 0x00);
    const uint32_t fullH = *reinterpret_cast<uint32_t*>(bufMgr + 0x04);
    PCDeviceTexture* tempCopy = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, fullW, fullH);

    auto* backTarget = *reinterpret_cast<PCRenderTarget**>(reinterpret_cast<uint8_t*>(context) + 0x0c);
    void* dstSurf = tempCopy ? (reinterpret_cast<uint8_t*>(tempCopy) + 0x10) : nullptr;
    void* srcSurf = backTarget ? (reinterpret_cast<uint8_t*>(backTarget) + 0x0c) : nullptr;

    devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceCopyFn>(0x00ec5250)(devMgr, srcSurf, nullptr, dstSurf, nullptr);

    ColorConvertTextureToTarget(backTarget, tempCopy, redLut, greenLut, blueLut);

    auto** vtbl = *reinterpret_cast<void***>(tempCopy);
    reinterpret_cast<TextureReleaseFn>(vtbl[0x18 / 4])(tempCopy);
}

// Retail: 0x00619880 (PDB: 0x0061c390)
PCDeviceTexture* PCEffectManager::Blur(PCDeviceTexture* src, float radius)
{
    if (radius <= 0.0f) {
        auto** vtbl = *reinterpret_cast<void***>(src);
        reinterpret_cast<TextureAddRefFn>(vtbl[0x14 / 4])(src);
        return src;
    }

    if (radius > 4.0f) {
        radius = 4.0f;
    }

    auto* devMgr = *reinterpret_cast<uint8_t**>(0x01392d58);
    reinterpret_cast<DeviceSetDepthSurfaceFn>(0x00ec5510)(devMgr, nullptr);

    auto* bufMgr = reinterpret_cast<uint8_t*>(m_bufferManager);
    const uint32_t halfW = (*reinterpret_cast<uint32_t*>(bufMgr + 0x00)) >> 1;
    const uint32_t halfH = (*reinterpret_cast<uint32_t*>(bufMgr + 0x04)) >> 1;
    PCDeviceTexture* result = reinterpret_cast<AllocBufferFn>(0x00ec25f0)(bufMgr, halfW, halfH);

    const double ceilRadius = std::ceil(static_cast<double>(radius));
    const float frac = static_cast<float>(ceilRadius) - radius;
    uint32_t level = static_cast<uint32_t>(ceilRadius);
    if (level > kMaxBlur) {
        level = kMaxBlur;
    }

    uint32_t blendAlpha = static_cast<uint32_t>(frac * 255.0f);
    if (blendAlpha >= 0xffu) {
        blendAlpha = 0xffu;
    }

    PCDeviceTexture* curTex = m_blurBuffers[level - 1u];
    DownSample(curTex, src);

    if (blendAlpha != 0u) {
        PCDeviceTexture* prevTarget = (level >= 2u) ? m_blurBuffers[level - 2u] : result;
        DownSample(prevTarget, src);
    }

    const int32_t topIdx = static_cast<int32_t>(level) - 1;
    for (int32_t i = topIdx; i >= 0; --i) {
        PCDeviceTexture* passSrc = curTex;
        curTex = (i > 0) ? m_blurBuffers[i - 1] : result;
        const uint32_t passAlpha = (i == topIdx) ? (0xffu - blendAlpha) : 0xffu;
        Gaussian3x3(curTex, passSrc, passAlpha);
    }

    return result;
}

} // namespace cdc
