#include "hooks_tier14_fsfx.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.h"

namespace {

struct RenderEffectAccess : public cdc::PCRenderEffect {
    using cdc::PCRenderEffect::BlendColor;
    using cdc::PCRenderEffect::BlendPalette;
};

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// PCRenderEffect static helpers (2)
const uint8_t kPrologue_BlendColor[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x0C
};
const uint8_t kPrologue_BlendPalette[7] = {
    0x51, 0x53, 0x56, 0x8B, 0x74, 0x24, 0x10
};

// PCBloomEffect.cpp (6)
const uint8_t kPrologue_DrawQuad10[8] = {
    0x8B, 0x44, 0x24, 0x28, 0x8B, 0x54, 0x24, 0x24
};
const uint8_t kPrologue_Bloom_AddDrawable[6] = {
    0x8B, 0x41, 0x14, 0x83, 0xC1, 0x14
};
const uint8_t kPrologue_Bloom_AddParams[7] = {
    0x8B, 0x54, 0x24, 0x04, 0x8A, 0x42, 0x08
};
const uint8_t kPrologue_Bloom_EndFrame[5] = {
    0x33, 0xC0, 0x89, 0x41, 0x20
};
const uint8_t kPrologue_Bloom_BeginScene[5] = {
    0x33, 0xC0, 0x88, 0x41, 0x10
};
const uint8_t kPrologue_Bloom_EndScene[6] = {
    0x83, 0xEC, 0x10, 0x57, 0x8B, 0xF9
};

// PCColorDOFEffect.cpp (5)
const uint8_t kPrologue_PushEsiEdiArg0[6] = {
    0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C
};
const uint8_t kPrologue_MovEdxEcxPushEbxEdiXorEbx[6] = {
    0x8B, 0xD1, 0x53, 0x57, 0x33, 0xDB
};
const uint8_t kPrologue_ColorDof_EndFrame[8] = {
    0x33, 0xC0, 0x89, 0x81, 0x58, 0x15, 0x00, 0x00
};
const uint8_t kPrologue_SubEsp10PushEsiMovEsiEcx[6] = {
    0x83, 0xEC, 0x10, 0x56, 0x8B, 0xF1
};
const uint8_t kPrologue_ColorDof_PrepareDof[6] = {
    0x83, 0xEC, 0x0C, 0x56, 0x8B, 0xF1
};

// PCEffectManager.cpp (15)
const uint8_t kPrologue_PushEsiMovEsiEcxCmp0[6] = {
    0x56, 0x8B, 0xF1, 0x80, 0x3E, 0x00
};
const uint8_t kPrologue_EffMgr_AddDrawable[6] = {
    0x57, 0x8B, 0xF9, 0x80, 0x3F, 0x00
};
const uint8_t kPrologue_EffMgr_AddParams[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x08
};
const uint8_t kPrologue_EffMgr_PrepareDof[5] = {
    0x8B, 0x49, 0x10, 0x85, 0xC9
};
const uint8_t kPrologue_EffMgr_Gaussian3x3[6] = {
    0x81, 0xEC, 0xF0, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_EffMgr_DownSample[7] = {
    0x8B, 0x44, 0x24, 0x04, 0xDB, 0x40, 0x18
};
const uint8_t kPrologue_LoadDevMgrEax[5] = {
    0xA1, 0x58, 0x2D, 0x39, 0x01
};
const uint8_t kPrologue_EffMgr_ColorConvertToTarget[6] = {
    0x83, 0xEC, 0x68, 0x57, 0x8B, 0xF9
};
const uint8_t kPrologue_EffMgr_Resize[7] = {
    0x53, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x10
};
const uint8_t kPrologue_EffMgr_Blur[7] = {
    0xD9, 0x44, 0x24, 0x08, 0x83, 0xEC, 0x10
};

// PCFeedbackEffect.cpp (5)
const uint8_t kPrologue_Feedback_AddParams[7] = {
    0x56, 0x8B, 0xF1, 0x8B, 0x4C, 0x24, 0x08
};
const uint8_t kPrologue_Feedback_EndFrame[6] = {
    0x56, 0x8B, 0xF1, 0x8A, 0x46, 0x3C
};
const uint8_t kPrologue_Feedback_BeginScene[5] = {
    0x33, 0xC0, 0x88, 0x41, 0x34
};
const uint8_t kPrologue_Feedback_OnDestroy[6] = {
    0x56, 0x8B, 0xF1, 0x8B, 0x4E, 0x34
};
const uint8_t kPrologue_Feedback_EndScene[6] = {
    0x81, 0xEC, 0x90, 0x00, 0x00, 0x00
};

// PCNoiseEffect.cpp (3)
const uint8_t kPrologue_Noise_BeginScene[5] = {
    0x33, 0xC0, 0x88, 0x41, 0x1C
};
const uint8_t kPrologue_Noise_EndScene[5] = {
    0xB8, 0x1C, 0x35, 0x00, 0x00
};

// PCWaterEffect.cpp (5)
const uint8_t kPrologue_Water_AddDrawable[6] = {
    0x8B, 0x41, 0x24, 0x83, 0xC1, 0x24
};
const uint8_t kPrologue_Water_AddParams[7] = {
    0x8B, 0x54, 0x24, 0x04, 0x8A, 0x42, 0x10
};
const uint8_t kPrologue_Water_BeginScene[5] = {
    0x33, 0xC0, 0x88, 0x41, 0x18
};
const uint8_t kPrologue_Water_EndScene[5] = {
    0xB8, 0x34, 0x27, 0x00, 0x00
};
const uint8_t kPrologue_Water_UpdateTime[5] = {
    0xD9, 0x44, 0x24, 0x04, 0x56
};

struct Tier14Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

static inline void LogMilestone(const char* name, LONG hit)
{
    if (hit == 1000 || hit == 100000 || hit == 1000000) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

enum Tier14Index {
    // PCRenderEffect static helpers (2)
    T14_BLEND_COLOR = 0,
    T14_BLEND_PALETTE,
    // PCBloomEffect.cpp (6)
    T14_EFFMGR_DRAWQUAD10,
    T14_BLOOM_ADD_DRAWABLE,
    T14_BLOOM_ADD_PARAMS,
    T14_BLOOM_END_FRAME,
    T14_BLOOM_BEGIN_SCENE,
    T14_BLOOM_END_SCENE,
    // PCColorDOFEffect.cpp (5)
    T14_COLORDOF_ADD_PARAMS,
    T14_COLORDOF_BEGIN_SCENE,
    T14_COLORDOF_END_FRAME,
    T14_COLORDOF_END_SCENE,
    T14_COLORDOF_PREPARE_DOF,
    // PCEffectManager.cpp (15)
    T14_EFFMGR_BEGIN_SCENE,
    T14_EFFMGR_ADD_DRAWABLE,
    T14_EFFMGR_ADD_PARAMS,
    T14_EFFMGR_PREPARE_DOF,
    T14_EFFMGR_END_SCENE,
    T14_EFFMGR_GAUSSIAN3X3,
    T14_EFFMGR_DOWNSAMPLE,
    T14_EFFMGR_DRAWQUAD14,
    T14_EFFMGR_DRAWQUAD_NOSETUP,
    T14_EFFMGR_END_FRAME,
    T14_EFFMGR_CC_TO_TARGET,
    T14_EFFMGR_CC_TEXTURE,
    T14_EFFMGR_RESIZE,
    T14_EFFMGR_CC_BACKBUFFER,
    T14_EFFMGR_BLUR,
    // PCFeedbackEffect.cpp (5)
    T14_FEEDBACK_ADD_PARAMS,
    T14_FEEDBACK_END_FRAME,
    T14_FEEDBACK_BEGIN_SCENE,
    T14_FEEDBACK_ON_DESTROY,
    T14_FEEDBACK_END_SCENE,
    // PCFinishEffect.cpp (3)
    T14_FINISH_ADD_PARAMS,
    T14_FINISH_BEGIN_SCENE,
    T14_FINISH_END_SCENE,
    // PCNoiseEffect.cpp (3)
    T14_NOISE_ADD_PARAMS,
    T14_NOISE_BEGIN_SCENE,
    T14_NOISE_END_SCENE,
    // PCWaterEffect.cpp (5)
    T14_WATER_ADD_DRAWABLE,
    T14_WATER_ADD_PARAMS,
    T14_WATER_BEGIN_SCENE,
    T14_WATER_END_SCENE,
    T14_WATER_UPDATE_TIME,
    T14_COUNT
};

extern Tier14Entry g_tier14Hooks[T14_COUNT];

// ============================================================================
// PCRenderEffect static helpers (2)
// ============================================================================

static void __cdecl Detour_PCRenderEffect_BlendColor(uint32_t& dst, uint32_t src, float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLEND_COLOR].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCRenderEffect::BlendColor]: src=0x%08lX weight=%.3f",
                static_cast<unsigned long>(src), static_cast<double>(weight));
    }
    LogMilestone("PCRenderEffect::BlendColor", hit);
    RenderEffectAccess::BlendColor(dst, src, weight);
}

static void __cdecl Detour_PCRenderEffect_BlendPalette(uint8_t* dst, const uint8_t* src, float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLEND_PALETTE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCRenderEffect::BlendPalette]: weight=%.3f", static_cast<double>(weight));
    }
    LogMilestone("PCRenderEffect::BlendPalette", hit);
    RenderEffectAccess::BlendPalette(dst, src, weight);
}

// ============================================================================
// PCBloomEffect.cpp detours (6)
// ============================================================================

static void __thiscall Detour_PCEffectManager_DrawQuad10(
    cdc::PCEffectManager* self,
    cdc::PCDeviceTexture* tex0,
    cdc::PCDeviceTexture* tex1,
    float x0,
    float y0,
    float x1,
    float y1,
    uint32_t color0,
    uint32_t color1,
    uint32_t blendMode,
    uint32_t combiner)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_DRAWQUAD10].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::DrawQuad(10)]: self=%p blend=%lu comb=%lu",
                static_cast<void*>(self), static_cast<unsigned long>(blendMode), static_cast<unsigned long>(combiner));
    }
    LogMilestone("PCEffectManager::DrawQuad(10)", hit);
    self->DrawQuad(tex0, tex1, x0, y0, x1, y1, color0, color1, blendMode, combiner);
}

static void __thiscall Detour_PCBloomEffect_AddDrawable(cdc::PCBloomEffect* self, cdc::PCDrawable* drawable)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLOOM_ADD_DRAWABLE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCBloomEffect::AddDrawable]: self=%p drawable=%p",
                static_cast<void*>(self), static_cast<void*>(drawable));
    }
    LogMilestone("PCBloomEffect::AddDrawable", hit);
    self->AddDrawable(drawable);
}

static void __thiscall Detour_PCBloomEffect_AddParameters(
    cdc::PCBloomEffect* self,
    const cdc::RenderFSEffect::BloomParams& params,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLOOM_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCBloomEffect::AddParameters]: enabled=%d weight=%.3f",
                params.m_isEnabled ? 1 : 0, static_cast<double>(weight));
    }
    LogMilestone("PCBloomEffect::AddParameters", hit);
    self->AddParameters(params, weight);
}

static void __thiscall Detour_PCBloomEffect_EndFrame(cdc::PCBloomEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLOOM_END_FRAME].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCBloomEffect::EndFrame]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCBloomEffect::EndFrame", hit);
    self->EndFrame();
}

static void __thiscall Detour_PCBloomEffect_BeginScene(cdc::PCBloomEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLOOM_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCBloomEffect::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCBloomEffect::BeginScene", hit);
    self->BeginScene();
}

static void __thiscall Detour_PCBloomEffect_EndScene(cdc::PCBloomEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_BLOOM_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCBloomEffect::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCBloomEffect::EndScene", hit);
    self->EndScene(context);
}

// ============================================================================
// PCColorDOFEffect.cpp detours (5)
// ============================================================================

static void __thiscall Detour_PCColorDOFEffect_AddParameters(
    cdc::PCColorDOFEffect* self,
    const cdc::RenderFSEffect::ColourDOFParams& params,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_COLORDOF_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCColorDOFEffect::AddParameters]: enabled=%d weight=%.3f",
                params.m_isEnabled ? 1 : 0, static_cast<double>(weight));
    }
    LogMilestone("PCColorDOFEffect::AddParameters", hit);
    self->AddParameters(params, weight);
}

static void __thiscall Detour_PCColorDOFEffect_BeginScene(cdc::PCColorDOFEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_COLORDOF_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCColorDOFEffect::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCColorDOFEffect::BeginScene", hit);
    self->BeginScene();
}

static void __thiscall Detour_PCColorDOFEffect_EndFrame(cdc::PCColorDOFEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_COLORDOF_END_FRAME].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCColorDOFEffect::EndFrame]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCColorDOFEffect::EndFrame", hit);
    self->EndFrame();
}

static void __thiscall Detour_PCColorDOFEffect_EndScene(cdc::PCColorDOFEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_COLORDOF_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCColorDOFEffect::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCColorDOFEffect::EndScene", hit);
    self->EndScene(context);
}

static bool __thiscall Detour_PCColorDOFEffect_PrepareDoFTexture(
    cdc::PCColorDOFEffect* self,
    cdc::PCColorDOFDrawableList& drawables)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_COLORDOF_PREPARE_DOF].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCColorDOFEffect::PrepareDoFTexture]: self=%p count=%lu",
                static_cast<void*>(self), static_cast<unsigned long>(drawables.m_count));
    }
    LogMilestone("PCColorDOFEffect::PrepareDoFTexture", hit);
    return self->PrepareDoFTexture(drawables);
}

// ============================================================================
// PCEffectManager.cpp detours (15)
// ============================================================================

static void __thiscall Detour_PCEffectManager_BeginScene(cdc::PCEffectManager* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCEffectManager::BeginScene", hit);
    self->BeginScene();
}

static void __thiscall Detour_PCEffectManager_AddDrawable(cdc::PCEffectManager* self, cdc::PCDrawable* drawable)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_ADD_DRAWABLE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::AddDrawable]: self=%p drawable=%p",
                static_cast<void*>(self), static_cast<void*>(drawable));
    }
    LogMilestone("PCEffectManager::AddDrawable", hit);
    self->AddDrawable(drawable);
}

static void __thiscall Detour_PCEffectManager_AddParameters(
    cdc::PCEffectManager* self,
    cdc::RenderFSEffect* effect,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::AddParameters]: self=%p effect=%p weight=%.3f",
                static_cast<void*>(self), static_cast<void*>(effect), static_cast<double>(weight));
    }
    LogMilestone("PCEffectManager::AddParameters", hit);
    self->AddParameters(effect, weight);
}

static bool __thiscall Detour_PCEffectManager_PrepareDoFTexture(
    cdc::PCEffectManager* self,
    cdc::PCColorDOFDrawableList& drawables)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_PREPARE_DOF].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::PrepareDoFTexture]: self=%p count=%lu",
                static_cast<void*>(self), static_cast<unsigned long>(drawables.m_count));
    }
    LogMilestone("PCEffectManager::PrepareDoFTexture", hit);
    return self->PrepareDoFTexture(drawables);
}

static void __thiscall Detour_PCEffectManager_EndScene(cdc::PCEffectManager* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCEffectManager::EndScene", hit);
    self->EndScene(context);
}

static void __thiscall Detour_PCEffectManager_Gaussian3x3(
    cdc::PCEffectManager* self,
    cdc::PCDeviceTexture* dst,
    cdc::PCDeviceTexture* src,
    uint32_t alpha)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_GAUSSIAN3X3].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::Gaussian3x3]: dst=%p src=%p alpha=%lu",
                static_cast<void*>(dst), static_cast<void*>(src), static_cast<unsigned long>(alpha));
    }
    LogMilestone("PCEffectManager::Gaussian3x3", hit);
    self->Gaussian3x3(dst, src, alpha);
}

static void __thiscall Detour_PCEffectManager_DownSample(
    cdc::PCEffectManager* self,
    cdc::PCDeviceTexture* dst,
    cdc::PCDeviceTexture* src)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_DOWNSAMPLE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::DownSample]: dst=%p src=%p",
                static_cast<void*>(dst), static_cast<void*>(src));
    }
    LogMilestone("PCEffectManager::DownSample", hit);
    self->DownSample(dst, src);
}

static void __thiscall Detour_PCEffectManager_DrawQuad14(
    cdc::PCEffectManager* self,
    cdc::PCDeviceTexture* tex0,
    cdc::PCDeviceTexture* tex1,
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
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_DRAWQUAD14].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::DrawQuad(14)]: tex0=%p blend=%lu comb=%lu",
                static_cast<void*>(tex0), static_cast<unsigned long>(blendMode), static_cast<unsigned long>(combiner));
    }
    LogMilestone("PCEffectManager::DrawQuad(14)", hit);
    self->DrawQuad(tex0, tex1, x0, y0, x1, y1, u0, v0, u1, v1, color0, polyFlags, blendMode, combiner);
}

static void __thiscall Detour_PCEffectManager_DrawQuadNoSetup(
    cdc::PCEffectManager* self,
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
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_DRAWQUAD_NOSETUP].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::DrawQuadNoSetup]: color=0x%08lX",
                static_cast<unsigned long>(color));
    }
    LogMilestone("PCEffectManager::DrawQuadNoSetup", hit);
    self->DrawQuadNoSetup(x0, y0, x1, y1, u0, v0, u1, v1, color);
}

static void __thiscall Detour_PCEffectManager_EndFrame(cdc::PCEffectManager* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_END_FRAME].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::EndFrame]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCEffectManager::EndFrame", hit);
    self->EndFrame(context);
}

static void __thiscall Detour_PCEffectManager_ColorConvertTextureToTarget(
    cdc::PCEffectManager* self,
    cdc::PCRenderTarget* target,
    cdc::PCDeviceTexture* src,
    uint8_t (*redLut)[256],
    uint8_t (*greenLut)[256],
    uint8_t (*blueLut)[256])
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_CC_TO_TARGET].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::ColorConvertTextureToTarget]: target=%p src=%p",
                static_cast<void*>(target), static_cast<void*>(src));
    }
    LogMilestone("PCEffectManager::ColorConvertTextureToTarget", hit);
    self->ColorConvertTextureToTarget(target, src, redLut, greenLut, blueLut);
}

static cdc::PCDeviceTexture* __thiscall Detour_PCEffectManager_ColorConvertTexture(
    cdc::PCEffectManager* self,
    cdc::PCDeviceTexture* src,
    uint8_t (*redLut)[256],
    uint8_t (*greenLut)[256],
    uint8_t (*blueLut)[256])
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_CC_TEXTURE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::ColorConvertTexture]: src=%p", static_cast<void*>(src));
    }
    LogMilestone("PCEffectManager::ColorConvertTexture", hit);
    return self->ColorConvertTexture(src, redLut, greenLut, blueLut);
}

static void __thiscall Detour_PCEffectManager_Resize(cdc::PCEffectManager* self, int width, int height)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_RESIZE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::Resize]: %dx%d", width, height);
    }
    LogMilestone("PCEffectManager::Resize", hit);
    self->Resize(width, height);
}

static void __thiscall Detour_PCEffectManager_ColorConvertBackBuffer(
    cdc::PCEffectManager* self,
    uint8_t (*redLut)[256],
    uint8_t (*greenLut)[256],
    uint8_t (*blueLut)[256],
    cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_CC_BACKBUFFER].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::ColorConvertBackBuffer]: ctx=%p", static_cast<void*>(context));
    }
    LogMilestone("PCEffectManager::ColorConvertBackBuffer", hit);
    self->ColorConvertBackBuffer(redLut, greenLut, blueLut, context);
}

static cdc::PCDeviceTexture* __thiscall Detour_PCEffectManager_Blur(
    cdc::PCEffectManager* self,
    cdc::PCDeviceTexture* src,
    float radius)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_EFFMGR_BLUR].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCEffectManager::Blur]: src=%p radius=%.3f",
                static_cast<void*>(src), static_cast<double>(radius));
    }
    LogMilestone("PCEffectManager::Blur", hit);
    return self->Blur(src, radius);
}

// ============================================================================
// PCFeedbackEffect.cpp detours (5)
// ============================================================================

static void __thiscall Detour_PCFeedbackEffect_AddParameters(
    cdc::PCFeedbackEffect* self,
    const cdc::RenderFSEffect::FeedbackParams& params,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FEEDBACK_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFeedbackEffect::AddParameters]: enabled=%d weight=%.3f",
                params.m_isEnabled ? 1 : 0, static_cast<double>(weight));
    }
    LogMilestone("PCFeedbackEffect::AddParameters", hit);
    self->AddParameters(params, weight);
}

static void __thiscall Detour_PCFeedbackEffect_EndFrame(cdc::PCFeedbackEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FEEDBACK_END_FRAME].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFeedbackEffect::EndFrame]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCFeedbackEffect::EndFrame", hit);
    self->EndFrame(context);
}

static void __thiscall Detour_PCFeedbackEffect_BeginScene(cdc::PCFeedbackEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FEEDBACK_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFeedbackEffect::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCFeedbackEffect::BeginScene", hit);
    self->BeginScene();
}

// Retail 0x00619C30 is called through the PCInternalResource subobject vtable
// (this = PCFeedbackEffect* + 0x04). Adjust back by -0x04 and invoke non-virtually.
static void __thiscall Detour_PCFeedbackEffect_OnDestroyDevice(void* internalResSelf)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FEEDBACK_ON_DESTROY].hits);
    auto* self = reinterpret_cast<cdc::PCFeedbackEffect*>(
        reinterpret_cast<uint8_t*>(internalResSelf) - 0x04);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFeedbackEffect::OnDestroyDevice]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCFeedbackEffect::OnDestroyDevice", hit);
    self->PCFeedbackEffect::OnDestroyDevice();
}

static void __thiscall Detour_PCFeedbackEffect_EndScene(cdc::PCFeedbackEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FEEDBACK_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFeedbackEffect::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCFeedbackEffect::EndScene", hit);
    self->EndScene(context);
}

// ============================================================================
// PCFinishEffect.cpp detours (3)
// ============================================================================

static void __thiscall Detour_PCFinishEffect_AddParameters(
    cdc::PCFinishEffect* self,
    const cdc::RenderFSEffect::FinishParams& params,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FINISH_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFinishEffect::AddParameters]: enabled=%d weight=%.3f",
                params.m_isEnabled ? 1 : 0, static_cast<double>(weight));
    }
    LogMilestone("PCFinishEffect::AddParameters", hit);
    self->AddParameters(params, weight);
}

static void __thiscall Detour_PCFinishEffect_BeginScene(cdc::PCFinishEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FINISH_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFinishEffect::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCFinishEffect::BeginScene", hit);
    self->BeginScene();
}

static void __thiscall Detour_PCFinishEffect_EndScene(cdc::PCFinishEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_FINISH_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCFinishEffect::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCFinishEffect::EndScene", hit);
    self->EndScene(context);
}

// ============================================================================
// PCNoiseEffect.cpp detours (3)
// ============================================================================

static void __thiscall Detour_PCNoiseEffect_AddParameters(
    cdc::PCNoiseEffect* self,
    const cdc::RenderFSEffect::NoiseParams& params,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_NOISE_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCNoiseEffect::AddParameters]: enabled=%d weight=%.3f",
                params.m_isEnabled ? 1 : 0, static_cast<double>(weight));
    }
    LogMilestone("PCNoiseEffect::AddParameters", hit);
    self->AddParameters(params, weight);
}

static void __thiscall Detour_PCNoiseEffect_BeginScene(cdc::PCNoiseEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_NOISE_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCNoiseEffect::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCNoiseEffect::BeginScene", hit);
    self->BeginScene();
}

static void __thiscall Detour_PCNoiseEffect_EndScene(cdc::PCNoiseEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_NOISE_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCNoiseEffect::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCNoiseEffect::EndScene", hit);
    self->EndScene(context);
}

// ============================================================================
// PCWaterEffect.cpp detours (5)
// ============================================================================

static void __thiscall Detour_PCWaterEffect_AddDrawable(cdc::PCWaterEffect* self, cdc::PCDrawable* drawable)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_WATER_ADD_DRAWABLE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCWaterEffect::AddDrawable]: self=%p drawable=%p",
                static_cast<void*>(self), static_cast<void*>(drawable));
    }
    LogMilestone("PCWaterEffect::AddDrawable", hit);
    self->AddDrawable(drawable);
}

static void __thiscall Detour_PCWaterEffect_AddParameters(
    cdc::PCWaterEffect* self,
    const cdc::RenderFSEffect::WaterParams& params,
    float weight)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_WATER_ADD_PARAMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCWaterEffect::AddParameters]: enabled=%d weight=%.3f",
                params.m_isEnabled ? 1 : 0, static_cast<double>(weight));
    }
    LogMilestone("PCWaterEffect::AddParameters", hit);
    self->AddParameters(params, weight);
}

static void __thiscall Detour_PCWaterEffect_BeginScene(cdc::PCWaterEffect* self)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_WATER_BEGIN_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCWaterEffect::BeginScene]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("PCWaterEffect::BeginScene", hit);
    self->BeginScene();
}

static void __thiscall Detour_PCWaterEffect_EndScene(cdc::PCWaterEffect* self, cdc::PCRenderContext* context)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_WATER_END_SCENE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCWaterEffect::EndScene]: self=%p ctx=%p",
                static_cast<void*>(self), static_cast<void*>(context));
    }
    LogMilestone("PCWaterEffect::EndScene", hit);
    self->EndScene(context);
}

static void __thiscall Detour_PCWaterEffect_UpdateTime(cdc::PCWaterEffect* self, float dt)
{
    LONG hit = InterlockedIncrement(&g_tier14Hooks[T14_WATER_UPDATE_TIME].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [PCWaterEffect::UpdateTime]: dt=%.4f", static_cast<double>(dt));
    }
    LogMilestone("PCWaterEffect::UpdateTime", hit);
    self->UpdateTime(dt);
}

Tier14Entry g_tier14Hooks[T14_COUNT] = {
    // PCRenderEffect static helpers (2)
    { "PCRenderEffect::BlendColor",                   0x006171B0, reinterpret_cast<void*>(&Detour_PCRenderEffect_BlendColor),                   kPrologue_BlendColor,                 sizeof(kPrologue_BlendColor),                 {}, 0 },
    { "PCRenderEffect::BlendPalette",                 0x00617280, reinterpret_cast<void*>(&Detour_PCRenderEffect_BlendPalette),                 kPrologue_BlendPalette,               sizeof(kPrologue_BlendPalette),               {}, 0 },
    // PCBloomEffect.cpp (6)
    { "PCEffectManager::DrawQuad(10)",                0x00616DB0, reinterpret_cast<void*>(&Detour_PCEffectManager_DrawQuad10),                  kPrologue_DrawQuad10,                 sizeof(kPrologue_DrawQuad10),                 {}, 0 },
    { "PCBloomEffect::AddDrawable",                   0x00616E00, reinterpret_cast<void*>(&Detour_PCBloomEffect_AddDrawable),                   kPrologue_Bloom_AddDrawable,          sizeof(kPrologue_Bloom_AddDrawable),          {}, 0 },
    { "PCBloomEffect::AddParameters",                 0x00616E10, reinterpret_cast<void*>(&Detour_PCBloomEffect_AddParameters),                 kPrologue_Bloom_AddParams,            sizeof(kPrologue_Bloom_AddParams),            {}, 0 },
    { "PCBloomEffect::EndFrame",                      0x00616E70, reinterpret_cast<void*>(&Detour_PCBloomEffect_EndFrame),                      kPrologue_Bloom_EndFrame,             sizeof(kPrologue_Bloom_EndFrame),             {}, 0 },
    { "PCBloomEffect::BeginScene",                    0x00616E80, reinterpret_cast<void*>(&Detour_PCBloomEffect_BeginScene),                    kPrologue_Bloom_BeginScene,           sizeof(kPrologue_Bloom_BeginScene),           {}, 0 },
    { "PCBloomEffect::EndScene",                      0x00616EF0, reinterpret_cast<void*>(&Detour_PCBloomEffect_EndScene),                      kPrologue_Bloom_EndScene,             sizeof(kPrologue_Bloom_EndScene),             {}, 0 },
    // PCColorDOFEffect.cpp (5)
    { "PCColorDOFEffect::AddParameters",              0x006172D0, reinterpret_cast<void*>(&Detour_PCColorDOFEffect_AddParameters),              kPrologue_PushEsiEdiArg0,             sizeof(kPrologue_PushEsiEdiArg0),             {}, 0 },
    { "PCColorDOFEffect::BeginScene",                 0x00617550, reinterpret_cast<void*>(&Detour_PCColorDOFEffect_BeginScene),                 kPrologue_MovEdxEcxPushEbxEdiXorEbx,  sizeof(kPrologue_MovEdxEcxPushEbxEdiXorEbx),  {}, 0 },
    { "PCColorDOFEffect::EndFrame",                   0x006175F0, reinterpret_cast<void*>(&Detour_PCColorDOFEffect_EndFrame),                   kPrologue_ColorDof_EndFrame,          sizeof(kPrologue_ColorDof_EndFrame),          {}, 0 },
    { "PCColorDOFEffect::EndScene",                   0x00617870, reinterpret_cast<void*>(&Detour_PCColorDOFEffect_EndScene),                   kPrologue_SubEsp10PushEsiMovEsiEcx,   sizeof(kPrologue_SubEsp10PushEsiMovEsiEcx),   {}, 0 },
    { "PCColorDOFEffect::PrepareDoFTexture",          0x00617B80, reinterpret_cast<void*>(&Detour_PCColorDOFEffect_PrepareDoFTexture),          kPrologue_ColorDof_PrepareDof,        sizeof(kPrologue_ColorDof_PrepareDof),        {}, 0 },
    // PCEffectManager.cpp (15)
    { "PCEffectManager::BeginScene",                  0x00617FA0, reinterpret_cast<void*>(&Detour_PCEffectManager_BeginScene),                  kPrologue_PushEsiMovEsiEcxCmp0,       sizeof(kPrologue_PushEsiMovEsiEcxCmp0),       {}, 0 },
    { "PCEffectManager::AddDrawable",                 0x00617FE0, reinterpret_cast<void*>(&Detour_PCEffectManager_AddDrawable),                 kPrologue_EffMgr_AddDrawable,         sizeof(kPrologue_EffMgr_AddDrawable),         {}, 0 },
    { "PCEffectManager::AddParameters",               0x00618020, reinterpret_cast<void*>(&Detour_PCEffectManager_AddParameters),               kPrologue_EffMgr_AddParams,           sizeof(kPrologue_EffMgr_AddParams),           {}, 0 },
    { "PCEffectManager::PrepareDoFTexture",           0x006180A0, reinterpret_cast<void*>(&Detour_PCEffectManager_PrepareDoFTexture),           kPrologue_EffMgr_PrepareDof,          sizeof(kPrologue_EffMgr_PrepareDof),          {}, 0 },
    { "PCEffectManager::EndScene",                    0x006180C0, reinterpret_cast<void*>(&Detour_PCEffectManager_EndScene),                    kPrologue_PushEsiMovEsiEcxCmp0,       sizeof(kPrologue_PushEsiMovEsiEcxCmp0),       {}, 0 },
    { "PCEffectManager::Gaussian3x3",                 0x00618120, reinterpret_cast<void*>(&Detour_PCEffectManager_Gaussian3x3),                 kPrologue_EffMgr_Gaussian3x3,         sizeof(kPrologue_EffMgr_Gaussian3x3),         {}, 0 },
    { "PCEffectManager::DownSample",                  0x00618500, reinterpret_cast<void*>(&Detour_PCEffectManager_DownSample),                  kPrologue_EffMgr_DownSample,          sizeof(kPrologue_EffMgr_DownSample),          {}, 0 },
    { "PCEffectManager::DrawQuad(14)",                0x00618920, reinterpret_cast<void*>(&Detour_PCEffectManager_DrawQuad14),                  kPrologue_LoadDevMgrEax,              sizeof(kPrologue_LoadDevMgrEax),              {}, 0 },
    { "PCEffectManager::DrawQuadNoSetup",             0x00618CC0, reinterpret_cast<void*>(&Detour_PCEffectManager_DrawQuadNoSetup),             kPrologue_LoadDevMgrEax,              sizeof(kPrologue_LoadDevMgrEax),              {}, 0 },
    { "PCEffectManager::EndFrame",                    0x00619150, reinterpret_cast<void*>(&Detour_PCEffectManager_EndFrame),                    kPrologue_PushEsiMovEsiEcxCmp0,       sizeof(kPrologue_PushEsiMovEsiEcxCmp0),       {}, 0 },
    { "PCEffectManager::ColorConvertTextureToTarget", 0x00619240, reinterpret_cast<void*>(&Detour_PCEffectManager_ColorConvertTextureToTarget), kPrologue_EffMgr_ColorConvertToTarget,sizeof(kPrologue_EffMgr_ColorConvertToTarget),{}, 0 },
    { "PCEffectManager::ColorConvertTexture",         0x00619650, reinterpret_cast<void*>(&Detour_PCEffectManager_ColorConvertTexture),         kPrologue_LoadDevMgrEax,              sizeof(kPrologue_LoadDevMgrEax),              {}, 0 },
    { "PCEffectManager::Resize",                      0x006197C0, reinterpret_cast<void*>(&Detour_PCEffectManager_Resize),                      kPrologue_EffMgr_Resize,              sizeof(kPrologue_EffMgr_Resize),              {}, 0 },
    { "PCEffectManager::ColorConvertBackBuffer",      0x00619800, reinterpret_cast<void*>(&Detour_PCEffectManager_ColorConvertBackBuffer),      kPrologue_LoadDevMgrEax,              sizeof(kPrologue_LoadDevMgrEax),              {}, 0 },
    { "PCEffectManager::Blur",                        0x00619880, reinterpret_cast<void*>(&Detour_PCEffectManager_Blur),                        kPrologue_EffMgr_Blur,                sizeof(kPrologue_EffMgr_Blur),                {}, 0 },
    // PCFeedbackEffect.cpp (5)
    { "PCFeedbackEffect::AddParameters",              0x00619A40, reinterpret_cast<void*>(&Detour_PCFeedbackEffect_AddParameters),              kPrologue_Feedback_AddParams,         sizeof(kPrologue_Feedback_AddParams),         {}, 0 },
    { "PCFeedbackEffect::EndFrame",                   0x00619B80, reinterpret_cast<void*>(&Detour_PCFeedbackEffect_EndFrame),                   kPrologue_Feedback_EndFrame,          sizeof(kPrologue_Feedback_EndFrame),          {}, 0 },
    { "PCFeedbackEffect::BeginScene",                 0x00619BF0, reinterpret_cast<void*>(&Detour_PCFeedbackEffect_BeginScene),                 kPrologue_Feedback_BeginScene,        sizeof(kPrologue_Feedback_BeginScene),        {}, 0 },
    { "PCFeedbackEffect::OnDestroyDevice",            0x00619C30, reinterpret_cast<void*>(&Detour_PCFeedbackEffect_OnDestroyDevice),            kPrologue_Feedback_OnDestroy,         sizeof(kPrologue_Feedback_OnDestroy),         {}, 0 },
    { "PCFeedbackEffect::EndScene",                   0x00619C50, reinterpret_cast<void*>(&Detour_PCFeedbackEffect_EndScene),                   kPrologue_Feedback_EndScene,          sizeof(kPrologue_Feedback_EndScene),          {}, 0 },
    // PCFinishEffect.cpp (3)
    { "PCFinishEffect::AddParameters",                0x0061A150, reinterpret_cast<void*>(&Detour_PCFinishEffect_AddParameters),                kPrologue_PushEsiEdiArg0,             sizeof(kPrologue_PushEsiEdiArg0),             {}, 0 },
    { "PCFinishEffect::BeginScene",                   0x0061A2B0, reinterpret_cast<void*>(&Detour_PCFinishEffect_BeginScene),                   kPrologue_MovEdxEcxPushEbxEdiXorEbx,  sizeof(kPrologue_MovEdxEcxPushEbxEdiXorEbx),  {}, 0 },
    { "PCFinishEffect::EndScene",                     0x0061A300, reinterpret_cast<void*>(&Detour_PCFinishEffect_EndScene),                     kPrologue_SubEsp10PushEsiMovEsiEcx,   sizeof(kPrologue_SubEsp10PushEsiMovEsiEcx),   {}, 0 },
    // PCNoiseEffect.cpp (3)
    { "PCNoiseEffect::AddParameters",                 0x0061A500, reinterpret_cast<void*>(&Detour_PCNoiseEffect_AddParameters),                 kPrologue_PushEsiEdiArg0,             sizeof(kPrologue_PushEsiEdiArg0),             {}, 0 },
    { "PCNoiseEffect::BeginScene",                    0x0061A5D0, reinterpret_cast<void*>(&Detour_PCNoiseEffect_BeginScene),                    kPrologue_Noise_BeginScene,           sizeof(kPrologue_Noise_BeginScene),           {}, 0 },
    { "PCNoiseEffect::EndScene",                      0x0061A5F0, reinterpret_cast<void*>(&Detour_PCNoiseEffect_EndScene),                      kPrologue_Noise_EndScene,             sizeof(kPrologue_Noise_EndScene),             {}, 0 },
    // PCWaterEffect.cpp (5)
    { "PCWaterEffect::AddDrawable",                   0x0061AAB0, reinterpret_cast<void*>(&Detour_PCWaterEffect_AddDrawable),                   kPrologue_Water_AddDrawable,          sizeof(kPrologue_Water_AddDrawable),          {}, 0 },
    { "PCWaterEffect::AddParameters",                 0x0061AAC0, reinterpret_cast<void*>(&Detour_PCWaterEffect_AddParameters),                 kPrologue_Water_AddParams,            sizeof(kPrologue_Water_AddParams),            {}, 0 },
    { "PCWaterEffect::BeginScene",                    0x0061AB60, reinterpret_cast<void*>(&Detour_PCWaterEffect_BeginScene),                    kPrologue_Water_BeginScene,           sizeof(kPrologue_Water_BeginScene),           {}, 0 },
    { "PCWaterEffect::EndScene",                      0x0061AB80, reinterpret_cast<void*>(&Detour_PCWaterEffect_EndScene),                      kPrologue_Water_EndScene,             sizeof(kPrologue_Water_EndScene),             {}, 0 },
    { "PCWaterEffect::UpdateTime",                    0x0061B010, reinterpret_cast<void*>(&Detour_PCWaterEffect_UpdateTime),                    kPrologue_Water_UpdateTime,           sizeof(kPrologue_Water_UpdateTime),           {}, 0 },
};

} // namespace

void HooksTier14_Install()
{
    HookLog("--- Installing Tier 14 Fullscreen Post-Processing FX (fsfx) Hooks ---");
    int installed = 0;
    for (int i = 0; i < T14_COUNT; ++i) {
        Tier14Entry& e = g_tier14Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 14 Hook Install Complete: %d / %d active ---", installed, T14_COUNT);
}

void HooksTier14_Remove()
{
    for (int i = T14_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier14Hooks[i].hook);
    }
}

void HooksTier14_LogSummary()
{
    HookLog("=== Tier 14 Fullscreen Post-Processing FX (fsfx) Summary ===");
    for (int i = 0; i < T14_COUNT; ++i) {
        const Tier14Entry& e = g_tier14Hooks[i];
        HookLog("  %-46s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
