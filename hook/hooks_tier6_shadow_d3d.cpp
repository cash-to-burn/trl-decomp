#include "hooks_tier6_shadow_d3d.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/drawgroupcontroller.h"
#include "game/pc/D3D/d3dfxdraw.h"
#include "game/pc/D3D/d3dshadow.h"
#include "game/pc/D3D/d3dtextr.h"
#include "game/shadow.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// 1. Standard 16-byte stack align frame: push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// 2. MATH3D_SquareLengthCheckf @ 0x00465DE0: fld [esp+4]; fmul [esp+4]
const uint8_t kPrologue_SquareLengthCheckf[8] = {
    0xD9, 0x44, 0x24, 0x04, 0xD8, 0x4C, 0x24, 0x04
};
// 3. ShadowProcess @ 0x00467210: mov eax, ds:0x010c092c
const uint8_t kPrologue_ShadowProcess[5] = {
    0xA1, 0x2C, 0x09, 0x0C, 0x01
};
// 4. D3DShadow_ResetShadowLists @ 0x0040D5F0: xor eax, eax; mov ds:0x00ffa654, eax
const uint8_t kPrologue_D3DShadow_Reset[7] = {
    0x33, 0xC0, 0xA3, 0x54, 0xA6, 0xFF, 0x00
};
// 5. D3DShadow_AddTerrainStrip @ 0x0040D610: mov ecx, [esp+8]; mov eax, ds:0x00ffa658
const uint8_t kPrologue_D3DShadow_AddTerrain[9] = {
    0x8B, 0x4C, 0x24, 0x08, 0xA1, 0x58, 0xA6, 0xFF, 0x00
};
// 6. D3DShadow_AddBgInstance @ 0x0040D660: mov edx, [esp+0xc]; mov eax, ds:0x00ffa658
const uint8_t kPrologue_D3DShadow_AddBg[9] = {
    0x8B, 0x54, 0x24, 0x0C, 0xA1, 0x58, 0xA6, 0xFF, 0x00
};
// 7. Shadow_Draw @ 0x0040DF20: mov al, ds:0x00f11f56
const uint8_t kPrologue_Shadow_Draw[5] = {
    0xA0, 0x56, 0x1F, 0xF1, 0x00
};
// 8. mov eax, [esp+4]; lea eax, [eax+eax*2] (SKUTEX_Get/Inc/DecRefCount, D3DTEX_ClearUsedFlag)
const uint8_t kPrologue_TexSlotIdx[7] = {
    0x8B, 0x44, 0x24, 0x04, 0x8D, 0x04, 0x40
};
// 9. D3DTEX_GetCDCTexture @ 0x0040E200: mov eax, [esp+4]; and eax, 0x7ff
const uint8_t kPrologue_D3DTEX_GetCDC[9] = {
    0x8B, 0x44, 0x24, 0x04, 0x25, 0xFF, 0x07, 0x00, 0x00
};
// 10. D3DTEX_FlushStateCache @ 0x0040E5D0: mov DWORD PTR ds:0x00ffa660, 0xffffffff
const uint8_t kPrologue_D3DTEX_Flush[10] = {
    0xC7, 0x05, 0x60, 0xA6, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0xFF
};
// 11. D3DTEX_UpdateGlobalColorWrite @ 0x0040E620: mov eax, ds:0x00f12724
const uint8_t kPrologue_D3DTEX_ColorWrite[5] = {
    0xA1, 0x24, 0x27, 0xF1, 0x00
};
// 12. D3DTEX_UpdateGlobalAlphaTestEnable @ 0x0040E6C0: mov al, [esp+4]; mov cl, ds:0x00f12729
const uint8_t kPrologue_D3DTEX_AlphaTest[10] = {
    0x8A, 0x44, 0x24, 0x04, 0x8A, 0x0D, 0x29, 0x27, 0xF1, 0x00
};
// 13. D3DTEX_SetTPageStateCached @ 0x0040E710: push ebx; mov ebx, [esp+8]
const uint8_t kPrologue_PushEbxArg0[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x08
};
// 14. DRAWGROUPCONTROLLER_UnhideRandomDrawgroup @ 0x0052BE30: push ebx; push esi; push edi; mov edi, [esp+0x14]
const uint8_t kPrologue_DGC_UnhideRandom[7] = {
    0x53, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x14
};

enum Tier6Slot {
    T6_MATH3D_SquareLengthCheckf = 0,
    T6_ShadowConversionMatrix,
    T6_CreateShadow,
    T6_ShadowInstance,
    T6_ShadowProcess,
    T6_D3DShadow_ResetShadowLists,
    T6_D3DShadow_AddTerrainStrip,
    T6_D3DShadow_AddBgInstance,
    T6_ShadowInstanceDraw,
    T6_ShadowTerrainDraw,
    T6_ShadowBGObjectDraw,
    T6_Shadow_Draw,
    T6_SKUTEX_GetRefCount,
    T6_SKUTEX_IncRefCount,
    T6_D3DTEX_ClearUsedFlag,
    T6_SKUTEX_DecRefCount,
    T6_D3DTEX_GetCDCTexture,
    T6_D3DTEX_FlushStateCache,
    T6_D3DTEX_UpdateGlobalColorWrite,
    T6_D3DTEX_UpdateGlobalAlphaTestEnable,
    T6_D3DTEX_SetTPageStateCached,
    T6_DRAW_FXDrawList,
    T6_FXDRAW_DrawModelParticles,
    T6_DGC_UnhideRandomDrawgroup,
    T6_COUNT
};

InlineDetour g_detours[T6_COUNT];
volatile LONG g_hits[T6_COUNT] = {};

inline bool IsMilestone(LONG count)
{
    return count == 1000 || count == 100000 || count == 1000000;
}

inline void CheckMilestone(const char* name, LONG hit)
{
    if (IsMilestone(hit)) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

// ===========================================================================
// Real-Time Shadow Logic Hooks (src/game/shadow.cpp)
// ===========================================================================

float __cdecl Hook_MATH3D_SquareLengthCheckf(float x, float y, float z, float r)
{
    const float ret = ::MATH3D_SquareLengthCheckf(x, y, z, r);
    const LONG hit = InterlockedIncrement(&g_hits[T6_MATH3D_SquareLengthCheckf]);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_SquareLengthCheckf] (%.2f,%.2f,%.2f) r=%.2f -> %.2f", x, y, z, r, ret);
    } else {
        CheckMilestone("MATH3D_SquareLengthCheckf", hit);
    }
    return ret;
}

void __cdecl Hook_ShadowConversionMatrix(
    cdc::Matrix* out, float dist, float scaleX, float scaleY,
    float offsetX, float offsetY, float minZ, float maxZ, float nearZ, float farZ)
{
    ::ShadowConversionMatrix(out, dist, scaleX, scaleY, offsetX, offsetY, minZ, maxZ, nearZ, farZ);
    const LONG hit = InterlockedIncrement(&g_hits[T6_ShadowConversionMatrix]);
    if (hit == 1) {
        HookLog("FIRST HIT [ShadowConversionMatrix] dist=%.2f near=%.2f far=%.2f", dist, nearZ, farZ);
    } else {
        CheckMilestone("ShadowConversionMatrix", hit);
    }
}

void __cdecl Hook_CreateShadow(
    _ShadowTracker* tracker, Instance* inst, cdc::Vector3* lightPos,
    float radius, TerrainLight* light, int isSun)
{
    ::CreateShadow(tracker, inst, lightPos, radius, light, isSun);
    const LONG hit = InterlockedIncrement(&g_hits[T6_CreateShadow]);
    if (hit == 1) {
        HookLog("FIRST HIT [CreateShadow] inst=%p r=%.2f isSun=%d", static_cast<void*>(inst), radius, isSun);
    } else {
        CheckMilestone("CreateShadow", hit);
    }
}

void __cdecl Hook_ShadowInstance(Instance* inst)
{
    ::ShadowInstance(inst);
    const LONG hit = InterlockedIncrement(&g_hits[T6_ShadowInstance]);
    if (hit == 1) {
        HookLog("FIRST HIT [ShadowInstance] inst=%p", static_cast<void*>(inst));
    } else {
        CheckMilestone("ShadowInstance", hit);
    }
}

void __cdecl Hook_ShadowProcess()
{
    ::ShadowProcess();
    const LONG hit = InterlockedIncrement(&g_hits[T6_ShadowProcess]);
    if (hit == 1) {
        HookLog("FIRST HIT [ShadowProcess]");
    } else {
        CheckMilestone("ShadowProcess", hit);
    }
}

// ===========================================================================
// PC D3D Shadow Renderer Hooks (src/game/pc/D3D/d3dshadow.cpp)
// ===========================================================================

void __cdecl Hook_D3DShadow_ResetShadowLists()
{
    ::D3DShadow_ResetShadowLists();
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DShadow_ResetShadowLists]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DShadow_ResetShadowLists]");
    } else {
        CheckMilestone("D3DShadow_ResetShadowLists", hit);
    }
}

void __cdecl Hook_D3DShadow_AddTerrainStrip(
    TerrainTextureStripInfo* strip, uint32_t shadowMask,
    TerrainGroup* terrainGroup, Terrain* terrain)
{
    ::D3DShadow_AddTerrainStrip(strip, shadowMask, terrainGroup, terrain);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DShadow_AddTerrainStrip]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DShadow_AddTerrainStrip] mask=0x%X", shadowMask);
    } else {
        CheckMilestone("D3DShadow_AddTerrainStrip", hit);
    }
}

void __cdecl Hook_D3DShadow_AddBgInstance(
    BGObjectStripInfo* strip, BGInstance* bgInstance, uint32_t shadowMask)
{
    ::D3DShadow_AddBgInstance(strip, bgInstance, shadowMask);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DShadow_AddBgInstance]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DShadow_AddBgInstance] mask=0x%X", shadowMask);
    } else {
        CheckMilestone("D3DShadow_AddBgInstance", hit);
    }
}

void __cdecl Hook_ShadowInstanceDraw(
    void* shadowHandle, Model* model, uint32_t color,
    const cdc::Matrix& shadowMat, cdc::Matrix* boneMatrices, uint32_t hideGroupMask)
{
    ::ShadowInstanceDraw(shadowHandle, model, color, shadowMat, boneMatrices, hideGroupMask);
    const LONG hit = InterlockedIncrement(&g_hits[T6_ShadowInstanceDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [ShadowInstanceDraw] color=0x%08X hideMask=0x%X", color, hideGroupMask);
    } else {
        CheckMilestone("ShadowInstanceDraw", hit);
    }
}

void __cdecl Hook_ShadowTerrainDraw(void* shadowHandle, uint32_t shadowIndex, _ShadowData* shadowData)
{
    ::ShadowTerrainDraw(shadowHandle, shadowIndex, shadowData);
    const LONG hit = InterlockedIncrement(&g_hits[T6_ShadowTerrainDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [ShadowTerrainDraw] idx=%u", shadowIndex);
    } else {
        CheckMilestone("ShadowTerrainDraw", hit);
    }
}

void __cdecl Hook_ShadowBGObjectDraw(void* shadowHandle, uint32_t shadowIndex, _ShadowData* shadowData)
{
    ::ShadowBGObjectDraw(shadowHandle, shadowIndex, shadowData);
    const LONG hit = InterlockedIncrement(&g_hits[T6_ShadowBGObjectDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [ShadowBGObjectDraw] idx=%u", shadowIndex);
    } else {
        CheckMilestone("ShadowBGObjectDraw", hit);
    }
}

void __cdecl Hook_Shadow_Draw(_ShadowTracker* shadowTracker)
{
    ::Shadow_Draw(shadowTracker);
    const LONG hit = InterlockedIncrement(&g_hits[T6_Shadow_Draw]);
    if (hit == 1) {
        HookLog("FIRST HIT [Shadow_Draw] numShadows=%d", shadowTracker ? shadowTracker->numShadows : -1);
    } else {
        CheckMilestone("Shadow_Draw", hit);
    }
}

// ===========================================================================
// PC D3D Texture & State Cache Hooks (src/game/pc/D3D/d3dtextr.cpp)
// ===========================================================================

int __cdecl Hook_SKUTEX_GetRefCount(int texId)
{
    const int ret = ::SKUTEX_GetRefCount(texId);
    const LONG hit = InterlockedIncrement(&g_hits[T6_SKUTEX_GetRefCount]);
    if (hit == 1) {
        HookLog("FIRST HIT [SKUTEX_GetRefCount] texId=%d -> %d", texId, ret);
    } else {
        CheckMilestone("SKUTEX_GetRefCount", hit);
    }
    return ret;
}

int __cdecl Hook_SKUTEX_IncRefCount(int texId)
{
    const int ret = ::SKUTEX_IncRefCount(texId);
    const LONG hit = InterlockedIncrement(&g_hits[T6_SKUTEX_IncRefCount]);
    if (hit == 1) {
        HookLog("FIRST HIT [SKUTEX_IncRefCount] texId=%d -> %d", texId, ret);
    } else {
        CheckMilestone("SKUTEX_IncRefCount", hit);
    }
    return ret;
}

void __cdecl Hook_D3DTEX_ClearUsedFlag(int texId)
{
    ::D3DTEX_ClearUsedFlag(texId);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DTEX_ClearUsedFlag]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTEX_ClearUsedFlag] texId=%d", texId);
    } else {
        CheckMilestone("D3DTEX_ClearUsedFlag", hit);
    }
}

int __cdecl Hook_SKUTEX_DecRefCount(int texId)
{
    const int ret = ::SKUTEX_DecRefCount(texId);
    const LONG hit = InterlockedIncrement(&g_hits[T6_SKUTEX_DecRefCount]);
    if (hit == 1) {
        HookLog("FIRST HIT [SKUTEX_DecRefCount] texId=%d -> %d", texId, ret);
    } else {
        CheckMilestone("SKUTEX_DecRefCount", hit);
    }
    return ret;
}

cdc::TextureMap* __cdecl Hook_D3DTEX_GetCDCTexture(int tpageId)
{
    cdc::TextureMap* ret = ::D3DTEX_GetCDCTexture(tpageId);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DTEX_GetCDCTexture]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTEX_GetCDCTexture] tpage=0x%X -> %p", tpageId, static_cast<void*>(ret));
    } else {
        CheckMilestone("D3DTEX_GetCDCTexture", hit);
    }
    return ret;
}

void __cdecl Hook_D3DTEX_FlushStateCache()
{
    ::D3DTEX_FlushStateCache();
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DTEX_FlushStateCache]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTEX_FlushStateCache]");
    } else {
        CheckMilestone("D3DTEX_FlushStateCache", hit);
    }
}

void __cdecl Hook_D3DTEX_UpdateGlobalColorWrite(uint32_t mask)
{
    ::D3DTEX_UpdateGlobalColorWrite(mask);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DTEX_UpdateGlobalColorWrite]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTEX_UpdateGlobalColorWrite] mask=0x%X", mask);
    } else {
        CheckMilestone("D3DTEX_UpdateGlobalColorWrite", hit);
    }
}

void __cdecl Hook_D3DTEX_UpdateGlobalAlphaTestEnable(bool enable)
{
    ::D3DTEX_UpdateGlobalAlphaTestEnable(enable);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DTEX_UpdateGlobalAlphaTestEnable]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTEX_UpdateGlobalAlphaTestEnable] enable=%d", enable ? 1 : 0);
    } else {
        CheckMilestone("D3DTEX_UpdateGlobalAlphaTestEnable", hit);
    }
}

void __cdecl Hook_D3DTEX_SetTPageStateCached(uint32_t tpageId)
{
    ::D3DTEX_SetTPageStateCached(tpageId);
    const LONG hit = InterlockedIncrement(&g_hits[T6_D3DTEX_SetTPageStateCached]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTEX_SetTPageStateCached] tpage=0x%X", tpageId);
    } else {
        CheckMilestone("D3DTEX_SetTPageStateCached", hit);
    }
}

// ===========================================================================
// PC D3D Particle & FX Renderer Hooks (src/game/pc/D3D/d3dfxdraw.cpp)
// ===========================================================================

void __cdecl Hook_DRAW_FXDrawList(_FXTracker* fxTracker)
{
    ::DRAW_FXDrawList(fxTracker);
    const LONG hit = InterlockedIncrement(&g_hits[T6_DRAW_FXDrawList]);
    if (hit == 1) {
        HookLog("FIRST HIT [DRAW_FXDrawList] tracker=%p", static_cast<void*>(fxTracker));
    } else {
        CheckMilestone("DRAW_FXDrawList", hit);
    }
}

void __cdecl Hook_FXDRAW_DrawModelParticles(cdc::Matrix* viewMat, _FXTracker* fxTracker)
{
    ::FXDRAW_DrawModelParticles(viewMat, fxTracker);
    const LONG hit = InterlockedIncrement(&g_hits[T6_FXDRAW_DrawModelParticles]);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawModelParticles] tracker=%p", static_cast<void*>(fxTracker));
    } else {
        CheckMilestone("FXDRAW_DrawModelParticles", hit);
    }
}

// ===========================================================================
// DrawGroupController Hook (src/game/drawgroupcontroller.cpp)
// ===========================================================================

void __cdecl Hook_DGC_UnhideRandomDrawgroup(Instance* instance, DrawGroupSetProp* prop)
{
    ::DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(instance, prop);
    const LONG hit = InterlockedIncrement(&g_hits[T6_DGC_UnhideRandomDrawgroup]);
    if (hit == 1) {
        HookLog("FIRST HIT [DRAWGROUPCONTROLLER_UnhideRandomDrawgroup] inst=%p", static_cast<void*>(instance));
    } else {
        CheckMilestone("DRAWGROUPCONTROLLER_UnhideRandomDrawgroup", hit);
    }
}

} // namespace

void HooksTier6_Install()
{
    HookLog("--- Installing Tier 6 Shadow, D3D Texture/FX & DrawGroup Hooks ---");

    struct HookSpec {
        Tier6Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
        const uint8_t* prologue;
        size_t prologueLen;
    };

    const HookSpec specs[T6_COUNT] = {
        { T6_MATH3D_SquareLengthCheckf,         "MATH3D_SquareLengthCheckf",                  0x00465DE0, reinterpret_cast<void*>(&Hook_MATH3D_SquareLengthCheckf),         kPrologue_SquareLengthCheckf, sizeof(kPrologue_SquareLengthCheckf) },
        { T6_ShadowConversionMatrix,            "ShadowConversionMatrix",                     0x00466200, reinterpret_cast<void*>(&Hook_ShadowConversionMatrix),            kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_CreateShadow,                      "CreateShadow",                               0x004662C0, reinterpret_cast<void*>(&Hook_CreateShadow),                      kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_ShadowInstance,                    "ShadowInstance",                             0x00466D80, reinterpret_cast<void*>(&Hook_ShadowInstance),                    kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_ShadowProcess,                     "ShadowProcess",                              0x00467210, reinterpret_cast<void*>(&Hook_ShadowProcess),                     kPrologue_ShadowProcess,      sizeof(kPrologue_ShadowProcess) },
        { T6_D3DShadow_ResetShadowLists,        "D3DShadow_ResetShadowLists",                 0x0040D5F0, reinterpret_cast<void*>(&Hook_D3DShadow_ResetShadowLists),        kPrologue_D3DShadow_Reset,    sizeof(kPrologue_D3DShadow_Reset) },
        { T6_D3DShadow_AddTerrainStrip,         "D3DShadow_AddTerrainStrip",                  0x0040D610, reinterpret_cast<void*>(&Hook_D3DShadow_AddTerrainStrip),         kPrologue_D3DShadow_AddTerrain, sizeof(kPrologue_D3DShadow_AddTerrain) },
        { T6_D3DShadow_AddBgInstance,           "D3DShadow_AddBgInstance",                    0x0040D660, reinterpret_cast<void*>(&Hook_D3DShadow_AddBgInstance),           kPrologue_D3DShadow_AddBg,    sizeof(kPrologue_D3DShadow_AddBg) },
        { T6_ShadowInstanceDraw,                "ShadowInstanceDraw",                         0x0040CEF0, reinterpret_cast<void*>(&Hook_ShadowInstanceDraw),                kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_ShadowTerrainDraw,                 "ShadowTerrainDraw",                          0x0040D440, reinterpret_cast<void*>(&Hook_ShadowTerrainDraw),                 kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_ShadowBGObjectDraw,                "ShadowBGObjectDraw",                         0x0040D6A0, reinterpret_cast<void*>(&Hook_ShadowBGObjectDraw),                kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_Shadow_Draw,                       "Shadow_Draw",                                0x0040DF20, reinterpret_cast<void*>(&Hook_Shadow_Draw),                       kPrologue_Shadow_Draw,        sizeof(kPrologue_Shadow_Draw) },
        { T6_SKUTEX_GetRefCount,                "SKUTEX_GetRefCount",                         0x0040E180, reinterpret_cast<void*>(&Hook_SKUTEX_GetRefCount),                kPrologue_TexSlotIdx,         sizeof(kPrologue_TexSlotIdx) },
        { T6_SKUTEX_IncRefCount,                "SKUTEX_IncRefCount",                         0x0040E190, reinterpret_cast<void*>(&Hook_SKUTEX_IncRefCount),                kPrologue_TexSlotIdx,         sizeof(kPrologue_TexSlotIdx) },
        { T6_D3DTEX_ClearUsedFlag,              "D3DTEX_ClearUsedFlag",                       0x0040E1B0, reinterpret_cast<void*>(&Hook_D3DTEX_ClearUsedFlag),              kPrologue_TexSlotIdx,         sizeof(kPrologue_TexSlotIdx) },
        { T6_SKUTEX_DecRefCount,                "SKUTEX_DecRefCount",                         0x0040E1C0, reinterpret_cast<void*>(&Hook_SKUTEX_DecRefCount),                kPrologue_TexSlotIdx,         sizeof(kPrologue_TexSlotIdx) },
        { T6_D3DTEX_GetCDCTexture,              "D3DTEX_GetCDCTexture",                       0x0040E200, reinterpret_cast<void*>(&Hook_D3DTEX_GetCDCTexture),              kPrologue_D3DTEX_GetCDC,      sizeof(kPrologue_D3DTEX_GetCDC) },
        { T6_D3DTEX_FlushStateCache,            "D3DTEX_FlushStateCache",                     0x0040E5D0, reinterpret_cast<void*>(&Hook_D3DTEX_FlushStateCache),            kPrologue_D3DTEX_Flush,       sizeof(kPrologue_D3DTEX_Flush) },
        { T6_D3DTEX_UpdateGlobalColorWrite,     "D3DTEX_UpdateGlobalColorWrite",              0x0040E620, reinterpret_cast<void*>(&Hook_D3DTEX_UpdateGlobalColorWrite),     kPrologue_D3DTEX_ColorWrite,  sizeof(kPrologue_D3DTEX_ColorWrite) },
        { T6_D3DTEX_UpdateGlobalAlphaTestEnable,"D3DTEX_UpdateGlobalAlphaTestEnable",         0x0040E6C0, reinterpret_cast<void*>(&Hook_D3DTEX_UpdateGlobalAlphaTestEnable),kPrologue_D3DTEX_AlphaTest,   sizeof(kPrologue_D3DTEX_AlphaTest) },
        { T6_D3DTEX_SetTPageStateCached,        "D3DTEX_SetTPageStateCached",                 0x0040E710, reinterpret_cast<void*>(&Hook_D3DTEX_SetTPageStateCached),        kPrologue_PushEbxArg0,        sizeof(kPrologue_PushEbxArg0) },
        { T6_DRAW_FXDrawList,                   "DRAW_FXDrawList",                            0x00406D90, reinterpret_cast<void*>(&Hook_DRAW_FXDrawList),                   kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_FXDRAW_DrawModelParticles,         "FXDRAW_DrawModelParticles",                  0x00407D70, reinterpret_cast<void*>(&Hook_FXDRAW_DrawModelParticles),         kPrologue_FrameAlign16,       sizeof(kPrologue_FrameAlign16) },
        { T6_DGC_UnhideRandomDrawgroup,         "DRAWGROUPCONTROLLER_UnhideRandomDrawgroup",  0x0052BE30, reinterpret_cast<void*>(&Hook_DGC_UnhideRandomDrawgroup),         kPrologue_DGC_UnhideRandom,   sizeof(kPrologue_DGC_UnhideRandom) },
    };

    int active = 0;
    for (int i = 0; i < T6_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           specs[i].prologue, specs[i].prologueLen)) {
            ++active;
        }
    }
    HookLog("--- Tier 6 Hook Install Complete: %d / %d active ---", active, static_cast<int>(T6_COUNT));
}

void HooksTier6_Remove()
{
    for (int i = 0; i < T6_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier6_LogSummary()
{
    HookLog("=== Tier 6 Shadow, D3D Texture/FX & DrawGroup Summary ===");
    for (int i = 0; i < T6_COUNT; ++i) {
        HookLog("  %-42s @ 0x%08lX [%s]: %8ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hits[i]));
    }
}
