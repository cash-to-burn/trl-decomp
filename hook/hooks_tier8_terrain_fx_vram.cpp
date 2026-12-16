#include "hooks_tier8_terrain_fx_vram.h"
#include "detour.h"
#include "log.h"

#include <cmath>
#include <cstdint>
#include <windows.h>

#include "game/fxWetDirty.h"
#include "game/pc/vram.h"
#include "game/terrain.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, pure __cdecl, >= 5 bytes, no relative branch in stolen bytes):
// 1. Standard 16-byte stack align frame: push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// 2. OLDCOLLIDE_PointInTriangle2D @ 0x0046B3B0: fld [esp+0x1c]; fsub [esp+4]
const uint8_t kPrologue_PointInTri2D[8] = {
    0xD9, 0x44, 0x24, 0x1C, 0xD8, 0x64, 0x24, 0x04
};
// 3. TERRAIN_RenderNoCullGroups @ 0x0046B560: mov ecx, [esp+4]; mov edx, ds:0x010e52c4
const uint8_t kPrologue_RenderNoCull[10] = {
    0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x15, 0xC4, 0x52, 0x0E, 0x01
};
// 4. TERRAIN_GetUnitFog @ 0x0046B5D0: mov ecx, [esp+4]; mov al, [ecx+0x37]
const uint8_t kPrologue_GetUnitFog[7] = {
    0x8B, 0x4C, 0x24, 0x04, 0x8A, 0x41, 0x37
};
// 5. TERRAIN_DrawUnitFSFX @ 0x0046B820: mov eax, [esp+4]; mov ecx, [eax+8]
const uint8_t kPrologue_DrawUnitFSFX[7] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x48, 0x08
};
// 6. TERRAIN_FSFXStack_Init @ 0x0046B880: xor eax, eax; mov ds:0x010fa260, eax
const uint8_t kPrologue_FSFXInit[7] = {
    0x33, 0xC0, 0xA3, 0x60, 0xA2, 0x0F, 0x01
};
// 7. TERRAIN_FSFXStack_Set_Primary @ 0x0046B900: push ecx; fld ds:0x00f0e98c
const uint8_t kPrologue_FSFXSetPrimary[7] = {
    0x51, 0xD9, 0x05, 0x8C, 0xE9, 0xF0, 0x00
};
// 8. TERRAIN_FSFXStack_Adjust @ 0x0046BB60: mov edx, [esp+8]; push esi
const uint8_t kPrologue_FSFXAdjust[5] = {
    0x8B, 0x54, 0x24, 0x08, 0x56
};
// 9. TERRAIN_DrawUnits @ 0x0046BE50: push ecx; push esi; mov esi, 0x0115823d
const uint8_t kPrologue_DrawUnits[7] = {
    0x51, 0x56, 0xBE, 0x3D, 0x82, 0x15, 0x01
};
// 10. OLDCOLLIDE_PointInTrianglef @ 0x0046C030: sub esp, 0x1c; push ebx; mov ebx, [esp+0x24]
const uint8_t kPrologue_PointInTrif[8] = {
    0x83, 0xEC, 0x1C, 0x53, 0x8B, 0x5C, 0x24, 0x24
};
// 11. TERRAIN_FSFXStack_Relocate @ 0x0046C180: push ebp; mov ebp, esp; mov edx, [ebp+8]
const uint8_t kPrologue_FSFXRelocate[6] = {
    0x55, 0x8B, 0xEC, 0x8B, 0x55, 0x08
};
// 12. TERRAIN_DeterminePortals @ 0x0046CEA0: mov ecx, [esp+4]; push ebx
const uint8_t kPrologue_DeterminePortals[5] = {
    0x8B, 0x4C, 0x24, 0x04, 0x53
};
// 13. FX_EndWetDirty @ 0x0044BD90: push ebx; push esi; mov esi, [esp+0xc]
const uint8_t kPrologue_FXEndWetDirty[6] = {
    0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C
};
// 14. FX_Add_Dirt @ 0x0044BE00: push ebx; mov ebx, [esp+8]
const uint8_t kPrologue_PushEbxArg0[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x08
};
// 15. FX_WetDirtyBuildVirtualTransforms @ 0x0044BEA0: sub esp, 8; push ebx; mov ebx, [esp+0x18]
const uint8_t kPrologue_FXBuildVirt[8] = {
    0x83, 0xEC, 0x08, 0x53, 0x8B, 0x5C, 0x24, 0x18
};
// 16. FX_WetDirtyDraw @ 0x0044BF50: push ebx; push ebp; push esi; mov esi, [esp+0x10]
const uint8_t kPrologue_FXWetDirtyDraw[7] = {
    0x53, 0x55, 0x56, 0x8B, 0x74, 0x24, 0x10
};
// 17. FX_StartWetDirty @ 0x0044C090: mov eax, ds:0x0107f66c
const uint8_t kPrologue_FXStartWetDirty[5] = {
    0xA1, 0x6C, 0xF6, 0x07, 0x01
};
// 18. FX_Update_WetDirty @ 0x0044C930: sub esp, 0x50; push ebx; mov ebx, [esp+0x58]
const uint8_t kPrologue_FXUpdateWetDirty[8] = {
    0x83, 0xEC, 0x50, 0x53, 0x8B, 0x5C, 0x24, 0x58
};
// 19. mov al, ds:0x0107f65f (FX_WetDirty_Make_Wet, FX_Increase_Dirty)
const uint8_t kPrologue_FXWetDirtyActive[5] = {
    0xA0, 0x5F, 0xF6, 0x07, 0x01
};
// 20. FX_Process_WetDirty @ 0x0044CE60: mov eax, ds:0x0111707c
const uint8_t kPrologue_FXProcessWetDirty[5] = {
    0xA1, 0x7C, 0x70, 0x11, 0x01
};
// 21. VRAM_TPageIDLoaded @ 0x004031D0: mov eax, [esp+4]; cmp eax, 0x500
const uint8_t kPrologue_VRAMTPageLoaded[9] = {
    0x8B, 0x44, 0x24, 0x04, 0x3D, 0x00, 0x05, 0x00, 0x00
};
// 22. VRAM_UpdateObject @ 0x00403200: sub esp, 8; push esi; mov esi, [esp+0x10]
const uint8_t kPrologue_VRAMUpdateObj[8] = {
    0x83, 0xEC, 0x08, 0x56, 0x8B, 0x74, 0x24, 0x10
};
// 23. VRAM_UpdateUnit @ 0x00403310: mov eax, [esp+4]; or BYTE PTR [eax+6], 8
const uint8_t kPrologue_VRAMUpdateUnit[8] = {
    0x8B, 0x44, 0x24, 0x04, 0x80, 0x48, 0x06, 0x08
};

enum Tier8Slot {
    T8_OLDCOLLIDE_PointInTriangle2D = 0,
    T8_TERRAIN_CommonRenderLevel,
    T8_TERRAIN_RenderNoCullGroups,
    T8_TERRAIN_GetUnitFog,
    T8_TERRAIN_DrawUnitFSFX,
    T8_TERRAIN_FSFXStack_Init,
    T8_TERRAIN_FSFXStack_Set_Primary,
    T8_TERRAIN_FSFXStack_Adjust,
    T8_TERRAIN_FSFXStack_Process,
    T8_TERRAIN_DrawUnits,
    T8_OLDCOLLIDE_PointInTrianglef,
    T8_TERRAIN_FSFXStack_Relocate,
    T8_TERRAIN_CalculateFogging,
    T8_TERRAIN_GetClipRect,
    T8_TERRAIN_DeterminePortals,
    T8_TERRAIN_PrepareDraw,
    T8_TERRAIN_Process,
    T8_FX_EndWetDirty,
    T8_FX_Add_Dirt,
    T8_FX_WetDirtyBuildVirtualTransforms,
    T8_FX_WetDirtyDraw,
    T8_FX_StartWetDirty,
    T8_FX_Update_WetDirty,
    T8_FX_WetDirty_Make_Wet,
    T8_FX_Process_WetDirty,
    T8_FX_Increase_Dirty,
    T8_VRAM_TPageIDLoaded,
    T8_VRAM_UpdateObject,
    T8_VRAM_UpdateUnit,
    T8_COUNT
};

InlineDetour g_detours[T8_COUNT];
volatile LONG g_hits[T8_COUNT] = {};
volatile LONG g_portalDiffs = 0;
volatile LONG g_fogBadFarPlane = 0;
bool g_inPortalRetailCheck = false;

struct PortalUnitSnapshot {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    int32_t drawState;
};

static void SnapshotPortalUnits(PortalUnitSnapshot out[8])
{
    const uint8_t* streamList = reinterpret_cast<const uint8_t*>(0x01158238u);
    for (int i = 0; i < 8; ++i) {
        const uint8_t* u = streamList + i * 0x5c;
        out[i].x = *reinterpret_cast<const int16_t*>(u + 0x3c);
        out[i].y = *reinterpret_cast<const int16_t*>(u + 0x3e);
        out[i].w = *reinterpret_cast<const int16_t*>(u + 0x40);
        out[i].h = *reinterpret_cast<const int16_t*>(u + 0x42);
        out[i].drawState = *reinterpret_cast<const int32_t*>(u + 0x44);
    }
}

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
// Terrain / Portal / Fog / FSFX Hooks (src/game/terrain.cpp)
// ===========================================================================

int __cdecl Hook_OLDCOLLIDE_PointInTriangle2D(
    float x0, float y0, float x1, float y1, float x2, float y2, float px, float py)
{
    const int ret = ::OLDCOLLIDE_PointInTriangle2D(x0, y0, x1, y1, x2, y2, px, py);
    const LONG hit = InterlockedIncrement(&g_hits[T8_OLDCOLLIDE_PointInTriangle2D]);
    if (hit == 1) {
        HookLog("FIRST HIT [OLDCOLLIDE_PointInTriangle2D] -> %d", ret);
    } else {
        CheckMilestone("OLDCOLLIDE_PointInTriangle2D", hit);
    }
    return ret;
}

void __cdecl Hook_TERRAIN_CommonRenderLevel(StreamUnit* unit)
{
    ::TERRAIN_CommonRenderLevel(unit);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_CommonRenderLevel]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_CommonRenderLevel] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("TERRAIN_CommonRenderLevel", hit);
    }
}

void __cdecl Hook_TERRAIN_RenderNoCullGroups(StreamUnit* unit)
{
    ::TERRAIN_RenderNoCullGroups(unit);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_RenderNoCullGroups]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_RenderNoCullGroups] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("TERRAIN_RenderNoCullGroups", hit);
    }
}

void __cdecl Hook_TERRAIN_GetUnitFog(
    StreamUnit* unit, float* r, float* g, float* b, float* fogNear, float* fogFar, float* fogMax)
{
    ::TERRAIN_GetUnitFog(unit, r, g, b, fogNear, fogFar, fogMax);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_GetUnitFog]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_GetUnitFog] near=%.1f far=%.1f",
                fogNear ? *fogNear : 0.0f, fogFar ? *fogFar : 0.0f);
    } else {
        CheckMilestone("TERRAIN_GetUnitFog", hit);
    }
}

void __cdecl Hook_TERRAIN_DrawUnitFSFX(StreamUnit* unit, float weight)
{
    ::TERRAIN_DrawUnitFSFX(unit, weight);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_DrawUnitFSFX]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_DrawUnitFSFX] weight=%.3f", weight);
    } else {
        CheckMilestone("TERRAIN_DrawUnitFSFX", hit);
    }
}

void __cdecl Hook_TERRAIN_FSFXStack_Init()
{
    ::TERRAIN_FSFXStack_Init();
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_FSFXStack_Init]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_FSFXStack_Init]");
    } else {
        CheckMilestone("TERRAIN_FSFXStack_Init", hit);
    }
}

void __cdecl Hook_TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist)
{
    ::TERRAIN_FSFXStack_Set_Primary(dtpid, streamUnitID, dist);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_FSFXStack_Set_Primary]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_FSFXStack_Set_Primary] dtpid=0x%X unit=%d dist=%.1f",
                dtpid, streamUnitID, dist);
    } else {
        CheckMilestone("TERRAIN_FSFXStack_Set_Primary", hit);
    }
}

void __cdecl Hook_TERRAIN_FSFXStack_Adjust(uint32_t dtpid, int streamUnitID, float weight)
{
    ::TERRAIN_FSFXStack_Adjust(dtpid, streamUnitID, weight);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_FSFXStack_Adjust]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_FSFXStack_Adjust] dtpid=0x%X unit=%d weight=%.3f",
                dtpid, streamUnitID, weight);
    } else {
        CheckMilestone("TERRAIN_FSFXStack_Adjust", hit);
    }
}

void __cdecl Hook_TERRAIN_FSFXStack_Process()
{
    ::TERRAIN_FSFXStack_Process();
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_FSFXStack_Process]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_FSFXStack_Process]");
    } else {
        CheckMilestone("TERRAIN_FSFXStack_Process", hit);
    }
}

void __cdecl Hook_TERRAIN_DrawUnits(StreamUnit* unit)
{
    ::TERRAIN_DrawUnits(unit);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_DrawUnits]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_DrawUnits] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("TERRAIN_DrawUnits", hit);
    }
}

int __cdecl Hook_OLDCOLLIDE_PointInTrianglef(
    const cdc::Vector* v0, const cdc::Vector* v1, const cdc::Vector* v2,
    const cdc::Vector* pt, const cdc::Vector* normal)
{
    const int ret = ::OLDCOLLIDE_PointInTrianglef(v0, v1, v2, pt, normal);
    const LONG hit = InterlockedIncrement(&g_hits[T8_OLDCOLLIDE_PointInTrianglef]);
    if (hit == 1) {
        HookLog("FIRST HIT [OLDCOLLIDE_PointInTrianglef] -> %d", ret);
    } else {
        CheckMilestone("OLDCOLLIDE_PointInTrianglef", hit);
    }
    return ret;
}

void __cdecl Hook_TERRAIN_FSFXStack_Relocate(const cdc::Vector3& offset)
{
    ::TERRAIN_FSFXStack_Relocate(offset);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_FSFXStack_Relocate]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_FSFXStack_Relocate] (%.1f,%.1f,%.1f)", offset.x, offset.y, offset.z);
    } else {
        CheckMilestone("TERRAIN_FSFXStack_Relocate", hit);
    }
}

void __cdecl Hook_TERRAIN_CalculateFogging(StreamUnit* unit)
{
    ::TERRAIN_CalculateFogging(unit);
    const float farPlane = *reinterpret_cast<const float*>(0x010FC850u);
    if (!std::isfinite(farPlane) || farPlane <= 0.0f) {
        const LONG bad = InterlockedIncrement(&g_fogBadFarPlane);
        if (bad <= 10) {
            HookLog("WARN [TERRAIN_CalculateFogging] bad farPlane=%.3f unit=%p",
                    static_cast<double>(farPlane), static_cast<void*>(unit));
        }
    }
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_CalculateFogging]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_CalculateFogging] unit=%p farPlane=%.1f",
                static_cast<void*>(unit), static_cast<double>(farPlane));
    } else {
        CheckMilestone("TERRAIN_CalculateFogging", hit);
    }
}

int __cdecl Hook_TERRAIN_GetClipRect(StreamUnitPortal* portal, RECT_PSX* rect)
{
    if (g_inPortalRetailCheck && g_detours[T8_TERRAIN_GetClipRect].trampoline != nullptr) {
        using RetailFn = int (__cdecl*)(StreamUnitPortal*, RECT_PSX*);
        return reinterpret_cast<RetailFn>(g_detours[T8_TERRAIN_GetClipRect].trampoline)(portal, rect);
    }
    const int ret = ::TERRAIN_GetClipRect(portal, rect);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_GetClipRect]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_GetClipRect] -> %d", ret);
    } else {
        CheckMilestone("TERRAIN_GetClipRect", hit);
    }
    return ret;
}

void __cdecl Hook_TERRAIN_DeterminePortals(StreamUnit* unit)
{
    PortalUnitSnapshot retailSnap[8];
    bool haveRetail = false;
    if (g_detours[T8_TERRAIN_DeterminePortals].trampoline != nullptr) {
        using RetailFn = void (__cdecl*)(StreamUnit*);
        g_inPortalRetailCheck = true;
        reinterpret_cast<RetailFn>(g_detours[T8_TERRAIN_DeterminePortals].trampoline)(unit);
        g_inPortalRetailCheck = false;
        SnapshotPortalUnits(retailSnap);
        haveRetail = true;
    }

    ::TERRAIN_DeterminePortals(unit);

    if (haveRetail) {
        PortalUnitSnapshot decompSnap[8];
        SnapshotPortalUnits(decompSnap);
        for (int i = 0; i < 8; ++i) {
            const bool stateDiff = (decompSnap[i].drawState != retailSnap[i].drawState);
            const bool rectDiff = (decompSnap[i].drawState == 1 && retailSnap[i].drawState == 1) &&
                                  (decompSnap[i].x != retailSnap[i].x ||
                                   decompSnap[i].y != retailSnap[i].y ||
                                   decompSnap[i].w != retailSnap[i].w ||
                                   decompSnap[i].h != retailSnap[i].h);
            if (stateDiff || rectDiff) {
                const LONG d = InterlockedIncrement(&g_portalDiffs);
                if (d <= 20) {
                    HookLog("DIFF #%ld [TERRAIN_DeterminePortals] slot=%d "
                            "decomp=(state=%d rect=%d,%d,%d,%d) retail=(state=%d rect=%d,%d,%d,%d)",
                            static_cast<long>(d), i,
                            static_cast<int>(decompSnap[i].drawState),
                            static_cast<int>(decompSnap[i].x), static_cast<int>(decompSnap[i].y),
                            static_cast<int>(decompSnap[i].w), static_cast<int>(decompSnap[i].h),
                            static_cast<int>(retailSnap[i].drawState),
                            static_cast<int>(retailSnap[i].x), static_cast<int>(retailSnap[i].y),
                            static_cast<int>(retailSnap[i].w), static_cast<int>(retailSnap[i].h));
                }
                break;
            }
        }
    }

    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_DeterminePortals]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_DeterminePortals] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("TERRAIN_DeterminePortals", hit);
    }
}

void __cdecl Hook_TERRAIN_PrepareDraw()
{
    ::TERRAIN_PrepareDraw();
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_PrepareDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_PrepareDraw]");
    } else {
        CheckMilestone("TERRAIN_PrepareDraw", hit);
    }
}

void __cdecl Hook_TERRAIN_Process(StreamUnit* unit)
{
    ::TERRAIN_Process(unit);
    const LONG hit = InterlockedIncrement(&g_hits[T8_TERRAIN_Process]);
    if (hit == 1) {
        HookLog("FIRST HIT [TERRAIN_Process] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("TERRAIN_Process", hit);
    }
}

// ===========================================================================
// Wet & Dirty Character FX Hooks (src/game/fxWetDirty.cpp)
// ===========================================================================

void __cdecl Hook_FX_EndWetDirty(FXWetDirty* fx)
{
    ::FX_EndWetDirty(fx);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_EndWetDirty]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_EndWetDirty]");
    } else {
        CheckMilestone("FX_EndWetDirty", hit);
    }
}

void __cdecl Hook_FX_Add_Dirt(FXWetDirty* fx, int segment, int amount)
{
    ::FX_Add_Dirt(fx, segment, amount);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_Add_Dirt]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_Add_Dirt] seg=%d amt=%d", segment, amount);
    } else {
        CheckMilestone("FX_Add_Dirt", hit);
    }
}

void __cdecl Hook_FX_WetDirtyBuildVirtualTransforms(
    BaseInstance* inst, Model* model, cdc::Matrix* virtSegments)
{
    ::FX_WetDirtyBuildVirtualTransforms(inst, model, virtSegments);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_WetDirtyBuildVirtualTransforms]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_WetDirtyBuildVirtualTransforms]");
    } else {
        CheckMilestone("FX_WetDirtyBuildVirtualTransforms", hit);
    }
}

void __cdecl Hook_FX_WetDirtyDraw(BaseInstance* inst, void* arg1, void* arg2, void* arg3)
{
    ::FX_WetDirtyDraw(inst, arg1, arg2, arg3);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_WetDirtyDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_WetDirtyDraw] inst=%p", static_cast<void*>(inst));
    } else {
        CheckMilestone("FX_WetDirtyDraw", hit);
    }
}

void __cdecl Hook_FX_StartWetDirty(int startSeg, int startVal, int burnSpeed, int facesPerFrame, int mode)
{
    ::FX_StartWetDirty(startSeg, startVal, burnSpeed, facesPerFrame, mode);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_StartWetDirty]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_StartWetDirty] seg=%d mode=%d", startSeg, mode);
    } else {
        CheckMilestone("FX_StartWetDirty", hit);
    }
}

void __cdecl Hook_FX_Update_WetDirty(FXWetDirty* fx)
{
    ::FX_Update_WetDirty(fx);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_Update_WetDirty]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_Update_WetDirty]");
    } else {
        CheckMilestone("FX_Update_WetDirty", hit);
    }
}

void __cdecl Hook_FX_WetDirty_Make_Wet(bool fullWet)
{
    ::FX_WetDirty_Make_Wet(fullWet);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_WetDirty_Make_Wet]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_WetDirty_Make_Wet] fullWet=%d", fullWet ? 1 : 0);
    } else {
        CheckMilestone("FX_WetDirty_Make_Wet", hit);
    }
}

void __cdecl Hook_FX_Process_WetDirty(FXWetDirty* fx)
{
    ::FX_Process_WetDirty(fx);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_Process_WetDirty]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_Process_WetDirty]");
    } else {
        CheckMilestone("FX_Process_WetDirty", hit);
    }
}

void __cdecl Hook_FX_Increase_Dirty(int segment, int amount, int frames)
{
    ::FX_Increase_Dirty(segment, amount, frames);
    const LONG hit = InterlockedIncrement(&g_hits[T8_FX_Increase_Dirty]);
    if (hit == 1) {
        HookLog("FIRST HIT [FX_Increase_Dirty] seg=%d amt=%d frames=%d", segment, amount, frames);
    } else {
        CheckMilestone("FX_Increase_Dirty", hit);
    }
}

// ===========================================================================
// PC VRAM Cache Hooks (src/game/pc/vram.cpp)
// ===========================================================================

bool __cdecl Hook_VRAM_TPageIDLoaded(uint32_t tpageID)
{
    const bool ret = ::VRAM_TPageIDLoaded(tpageID);
    const LONG hit = InterlockedIncrement(&g_hits[T8_VRAM_TPageIDLoaded]);
    if (hit == 1) {
        HookLog("FIRST HIT [VRAM_TPageIDLoaded] tpage=0x%X -> %d", tpageID, ret ? 1 : 0);
    } else {
        CheckMilestone("VRAM_TPageIDLoaded", hit);
    }
    return ret;
}

void __cdecl Hook_VRAM_UpdateObject(ObjectTracker* tracker)
{
    ::VRAM_UpdateObject(tracker);
    const LONG hit = InterlockedIncrement(&g_hits[T8_VRAM_UpdateObject]);
    if (hit == 1) {
        HookLog("FIRST HIT [VRAM_UpdateObject] tracker=%p", static_cast<void*>(tracker));
    } else {
        CheckMilestone("VRAM_UpdateObject", hit);
    }
}

void __cdecl Hook_VRAM_UpdateUnit(StreamUnit* unit)
{
    ::VRAM_UpdateUnit(unit);
    const LONG hit = InterlockedIncrement(&g_hits[T8_VRAM_UpdateUnit]);
    if (hit == 1) {
        HookLog("FIRST HIT [VRAM_UpdateUnit] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("VRAM_UpdateUnit", hit);
    }
}

} // namespace

void HooksTier8_Install()
{
    HookLog("--- Installing Tier 8 Terrain, Wet/Dirty FX & VRAM Hooks ---");

    struct HookSpec {
        Tier8Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
        const uint8_t* prologue;
        size_t prologueLen;
    };

    const HookSpec specs[T8_COUNT] = {
        { T8_OLDCOLLIDE_PointInTriangle2D,      "OLDCOLLIDE_PointInTriangle2D",      0x0046B3B0, reinterpret_cast<void*>(&Hook_OLDCOLLIDE_PointInTriangle2D),      kPrologue_PointInTri2D,     sizeof(kPrologue_PointInTri2D) },
        { T8_TERRAIN_CommonRenderLevel,         "TERRAIN_CommonRenderLevel",         0x0046B4A0, reinterpret_cast<void*>(&Hook_TERRAIN_CommonRenderLevel),         kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16) },
        { T8_TERRAIN_RenderNoCullGroups,        "TERRAIN_RenderNoCullGroups",        0x0046B560, reinterpret_cast<void*>(&Hook_TERRAIN_RenderNoCullGroups),        kPrologue_RenderNoCull,     sizeof(kPrologue_RenderNoCull) },
        { T8_TERRAIN_GetUnitFog,                "TERRAIN_GetUnitFog",                0x0046B5D0, reinterpret_cast<void*>(&Hook_TERRAIN_GetUnitFog),                kPrologue_GetUnitFog,       sizeof(kPrologue_GetUnitFog) },
        { T8_TERRAIN_DrawUnitFSFX,              "TERRAIN_DrawUnitFSFX",              0x0046B820, reinterpret_cast<void*>(&Hook_TERRAIN_DrawUnitFSFX),              kPrologue_DrawUnitFSFX,     sizeof(kPrologue_DrawUnitFSFX) },
        { T8_TERRAIN_FSFXStack_Init,            "TERRAIN_FSFXStack_Init",            0x0046B880, reinterpret_cast<void*>(&Hook_TERRAIN_FSFXStack_Init),            kPrologue_FSFXInit,         sizeof(kPrologue_FSFXInit) },
        { T8_TERRAIN_FSFXStack_Set_Primary,     "TERRAIN_FSFXStack_Set_Primary",     0x0046B900, reinterpret_cast<void*>(&Hook_TERRAIN_FSFXStack_Set_Primary),     kPrologue_FSFXSetPrimary,   sizeof(kPrologue_FSFXSetPrimary) },
        { T8_TERRAIN_FSFXStack_Adjust,          "TERRAIN_FSFXStack_Adjust",          0x0046BB60, reinterpret_cast<void*>(&Hook_TERRAIN_FSFXStack_Adjust),          kPrologue_FSFXAdjust,       sizeof(kPrologue_FSFXAdjust) },
        { T8_TERRAIN_FSFXStack_Process,         "TERRAIN_FSFXStack_Process",         0x0046BBB0, reinterpret_cast<void*>(&Hook_TERRAIN_FSFXStack_Process),         kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16) },
        { T8_TERRAIN_DrawUnits,                 "TERRAIN_DrawUnits",                 0x0046BE50, reinterpret_cast<void*>(&Hook_TERRAIN_DrawUnits),                 kPrologue_DrawUnits,        sizeof(kPrologue_DrawUnits) },
        { T8_OLDCOLLIDE_PointInTrianglef,       "OLDCOLLIDE_PointInTrianglef",       0x0046C030, reinterpret_cast<void*>(&Hook_OLDCOLLIDE_PointInTrianglef),       kPrologue_PointInTrif,      sizeof(kPrologue_PointInTrif) },
        { T8_TERRAIN_FSFXStack_Relocate,        "TERRAIN_FSFXStack_Relocate",        0x0046C180, reinterpret_cast<void*>(&Hook_TERRAIN_FSFXStack_Relocate),        kPrologue_FSFXRelocate,     sizeof(kPrologue_FSFXRelocate) },
        { T8_TERRAIN_CalculateFogging,          "TERRAIN_CalculateFogging",          0x0046C1C0, reinterpret_cast<void*>(&Hook_TERRAIN_CalculateFogging),          kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16) },
        { T8_TERRAIN_GetClipRect,               "TERRAIN_GetClipRect",               0x0046CD70, reinterpret_cast<void*>(&Hook_TERRAIN_GetClipRect),               kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16) },
        { T8_TERRAIN_DeterminePortals,          "TERRAIN_DeterminePortals",          0x0046CEA0, reinterpret_cast<void*>(&Hook_TERRAIN_DeterminePortals),          kPrologue_DeterminePortals, sizeof(kPrologue_DeterminePortals) },
        { T8_TERRAIN_PrepareDraw,               "TERRAIN_PrepareDraw",               0x0046CFA0, reinterpret_cast<void*>(&Hook_TERRAIN_PrepareDraw),               kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16) },
        { T8_TERRAIN_Process,                   "TERRAIN_Process",                   0x0046DEE0, reinterpret_cast<void*>(&Hook_TERRAIN_Process),                   kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16) },
        { T8_FX_EndWetDirty,                    "FX_EndWetDirty",                    0x0044BD90, reinterpret_cast<void*>(&Hook_FX_EndWetDirty),                    kPrologue_FXEndWetDirty,    sizeof(kPrologue_FXEndWetDirty) },
        { T8_FX_Add_Dirt,                       "FX_Add_Dirt",                       0x0044BE00, reinterpret_cast<void*>(&Hook_FX_Add_Dirt),                       kPrologue_PushEbxArg0,      sizeof(kPrologue_PushEbxArg0) },
        { T8_FX_WetDirtyBuildVirtualTransforms, "FX_WetDirtyBuildVirtualTransforms", 0x0044BEA0, reinterpret_cast<void*>(&Hook_FX_WetDirtyBuildVirtualTransforms), kPrologue_FXBuildVirt,      sizeof(kPrologue_FXBuildVirt) },
        { T8_FX_WetDirtyDraw,                   "FX_WetDirtyDraw",                   0x0044BF50, reinterpret_cast<void*>(&Hook_FX_WetDirtyDraw),                   kPrologue_FXWetDirtyDraw,   sizeof(kPrologue_FXWetDirtyDraw) },
        { T8_FX_StartWetDirty,                  "FX_StartWetDirty",                  0x0044C090, reinterpret_cast<void*>(&Hook_FX_StartWetDirty),                  kPrologue_FXStartWetDirty,  sizeof(kPrologue_FXStartWetDirty) },
        { T8_FX_Update_WetDirty,                "FX_Update_WetDirty",                0x0044C930, reinterpret_cast<void*>(&Hook_FX_Update_WetDirty),                kPrologue_FXUpdateWetDirty, sizeof(kPrologue_FXUpdateWetDirty) },
        { T8_FX_WetDirty_Make_Wet,              "FX_WetDirty_Make_Wet",              0x0044CD60, reinterpret_cast<void*>(&Hook_FX_WetDirty_Make_Wet),              kPrologue_FXWetDirtyActive, sizeof(kPrologue_FXWetDirtyActive) },
        { T8_FX_Process_WetDirty,               "FX_Process_WetDirty",               0x0044CE60, reinterpret_cast<void*>(&Hook_FX_Process_WetDirty),               kPrologue_FXProcessWetDirty,sizeof(kPrologue_FXProcessWetDirty) },
        { T8_FX_Increase_Dirty,                 "FX_Increase_Dirty",                 0x0044CEA0, reinterpret_cast<void*>(&Hook_FX_Increase_Dirty),                 kPrologue_FXWetDirtyActive, sizeof(kPrologue_FXWetDirtyActive) },
        { T8_VRAM_TPageIDLoaded,                "VRAM_TPageIDLoaded",                0x004031D0, reinterpret_cast<void*>(&Hook_VRAM_TPageIDLoaded),                kPrologue_VRAMTPageLoaded,  sizeof(kPrologue_VRAMTPageLoaded) },
        { T8_VRAM_UpdateObject,                 "VRAM_UpdateObject",                 0x00403200, reinterpret_cast<void*>(&Hook_VRAM_UpdateObject),                 kPrologue_VRAMUpdateObj,    sizeof(kPrologue_VRAMUpdateObj) },
        { T8_VRAM_UpdateUnit,                   "VRAM_UpdateUnit",                   0x00403310, reinterpret_cast<void*>(&Hook_VRAM_UpdateUnit),                   kPrologue_VRAMUpdateUnit,   sizeof(kPrologue_VRAMUpdateUnit) },
    };

    int active = 0;
    for (int i = 0; i < T8_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           specs[i].prologue, specs[i].prologueLen)) {
            ++active;
        }
    }
    HookLog("--- Tier 8 Hook Install Complete: %d / %d active ---", active, static_cast<int>(T8_COUNT));
}

void HooksTier8_Remove()
{
    for (int i = 0; i < T8_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier8_LogSummary()
{
    HookLog("=== Tier 8 Terrain, Wet/Dirty FX & VRAM Summary ===");
    for (int i = 0; i < T8_COUNT; ++i) {
        HookLog("  %-42s @ 0x%08lX [%s]: %8ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hits[i]));
    }
    HookLog("  (Diagnostics: TERRAIN_DeterminePortals diffs=%ld, TERRAIN_CalculateFogging badFarPlane=%ld)",
            static_cast<long>(g_portalDiffs), static_cast<long>(g_fogBadFarPlane));
}
