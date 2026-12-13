#include "hooks_tier10_rnd_d3d.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/pc/D3D/rnd_d3d.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, pure __cdecl, >= 5 bytes, no relative branch in stolen bytes):
const uint8_t kPrologue_SetTexScroll[6] = {
    0xD9, 0x05, 0x8C, 0xE9, 0xF0, 0x00
};
const uint8_t kPrologue_InitTexScroll[9] = {
    0x83, 0xEC, 0x10, 0x8B, 0x0D, 0x58, 0x2D, 0x39, 0x01
};
const uint8_t kPrologue_GetFrameHeap[5] = {
    0xA1, 0x14, 0x24, 0x00, 0x01
};
const uint8_t kPrologue_GetIndexPool[5] = {
    0xA1, 0x50, 0x24, 0x00, 0x01
};
const uint8_t kPrologue_DeviceMgrEax[5] = {
    0xA1, 0x58, 0x2D, 0x39, 0x01
};
const uint8_t kPrologue_SetBGColor[8] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x08
};
const uint8_t kPrologue_SetFog[6] = {
    0x8B, 0x0D, 0x58, 0x2D, 0x39, 0x01
};
const uint8_t kPrologue_SetLightOffset[7] = {
    0x83, 0xEC, 0x10, 0x8B, 0x44, 0x24, 0x14
};
const uint8_t kPrologue_SetBendConsts[6] = {
    0x81, 0xEC, 0x80, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_CreateBBCopy[5] = {
    0xA1, 0x20, 0x24, 0x00, 0x01
};
const uint8_t kPrologue_TPageZSorted[9] = {
    0x8B, 0x44, 0x24, 0x04, 0xA9, 0x00, 0xE0, 0x01, 0x00
};
const uint8_t kPrologue_GetDrawList[8] = {
    0x8A, 0x4C, 0x24, 0x08, 0x8B, 0x44, 0x24, 0x04
};
const uint8_t kPrologue_SetIndicesPtr[6] = {
    0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C
};
const uint8_t kPrologue_GetVB[6] = {
    0x8B, 0x0D, 0x4C, 0x24, 0x00, 0x01
};
const uint8_t kPrologue_ReturnShadowVB[6] = {
    0x8B, 0x0D, 0x3C, 0x24, 0x00, 0x01
};
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
const uint8_t kPrologue_RestoreAfterFSFX[6] = {
    0x8B, 0x0D, 0x40, 0x27, 0xF1, 0x00
};
const uint8_t kPrologue_EndScene[5] = {
    0xA1, 0x34, 0x24, 0x00, 0x01
};

struct Tier10Entry {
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

enum Tier10Index {
    T10_SET_TEX_SCROLL = 0,
    T10_INIT_TEX_SCROLL,
    T10_GET_FRAME_HEAP,
    T10_GET_INDEX_POOL,
    T10_IS_SUSPENDED,
    T10_SET_BG_COLOR,
    T10_SET_FOG,
    T10_SET_LIGHT_OFFSET,
    T10_SET_BEND_CONSTS,
    T10_CREATE_BB_COPY,
    T10_TPAGE_ZSORTED,
    T10_GET_DRAW_LIST,
    T10_SET_INDICES_PTR,
    T10_GET_VB,
    T10_GET_SHADOW_VB,
    T10_RETURN_SHADOW_VB,
    T10_GET_LINE_VB,
    T10_ACTIVATE_MATRIX,
    T10_RESTORE_AFTER_FSFX,
    T10_PREVGEN_END_SCENE,
    T10_END_SCENE,
    T10_COUNT
};

extern Tier10Entry g_tier10Hooks[T10_COUNT];

static void __cdecl Detour_D3D_SetTextureScroll(float scrollOffset)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_SET_TEX_SCROLL].hits);
    D3D_SetTextureScroll(scrollOffset);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_SetTextureScroll] off=%.4f", static_cast<double>(scrollOffset));
    } else {
        LogMilestone("D3D_SetTextureScroll", hit);
    }
}

static void __cdecl Detour_D3D_InitTextureScroll()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_INIT_TEX_SCROLL].hits);
    D3D_InitTextureScroll();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_InitTextureScroll]");
    } else {
        LogMilestone("D3D_InitTextureScroll", hit);
    }
}

static cdc::TransientHeapAllocator* __cdecl Detour_GetFrameHeap()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_GET_FRAME_HEAP].hits);
    cdc::TransientHeapAllocator* res = GetFrameHeap();
    if (hit == 1) {
        HookLog("FIRST HIT [GetFrameHeap] -> %p", res);
    } else {
        LogMilestone("GetFrameHeap", hit);
    }
    return res;
}

static cdc::PCIndexPool* __cdecl Detour_GetIndexPool()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_GET_INDEX_POOL].hits);
    cdc::PCIndexPool* res = GetIndexPool();
    if (hit == 1) {
        HookLog("FIRST HIT [GetIndexPool] -> %p", res);
    } else {
        LogMilestone("GetIndexPool", hit);
    }
    return res;
}

static bool __cdecl Detour_D3D_IsSuspended()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_IS_SUSPENDED].hits);
    bool res = D3D_IsSuspended();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_IsSuspended] -> %d", res ? 1 : 0);
    } else {
        LogMilestone("D3D_IsSuspended", hit);
    }
    return res;
}

static void __cdecl Detour_D3D_SetBGColor(uint32_t r, uint32_t g, uint32_t b)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_SET_BG_COLOR].hits);
    D3D_SetBGColor(r, g, b);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_SetBGColor] rgb=(%u,%u,%u)", r, g, b);
    } else {
        LogMilestone("D3D_SetBGColor", hit);
    }
}

static void __cdecl Detour_D3D_SetFog(uint32_t r, uint32_t g, uint32_t b, float fogNear, float fogFar)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_SET_FOG].hits);
    D3D_SetFog(r, g, b, fogNear, fogFar);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_SetFog] rgb=(%u,%u,%u) near=%.1f far=%.1f",
                r, g, b, static_cast<double>(fogNear), static_cast<double>(fogFar));
    } else {
        LogMilestone("D3D_SetFog", hit);
    }
}

static void __cdecl Detour_D3D_SetLightOffset(const cdc::Vector3* offset)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_SET_LIGHT_OFFSET].hits);
    D3D_SetLightOffset(offset);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_SetLightOffset] off=%p", offset);
    } else {
        LogMilestone("D3D_SetLightOffset", hit);
    }
}

static void __cdecl Detour_D3D_SetBendConstants()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_SET_BEND_CONSTS].hits);
    D3D_SetBendConstants();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_SetBendConstants]");
    } else {
        LogMilestone("D3D_SetBendConstants", hit);
    }
}

static void __cdecl Detour_D3D_CreateBackbufferCopy()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_CREATE_BB_COPY].hits);
    D3D_CreateBackbufferCopy();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_CreateBackbufferCopy]");
    } else {
        LogMilestone("D3D_CreateBackbufferCopy", hit);
    }
}

static bool __cdecl Detour_D3D_TPageIDZSorted(uint32_t tpageId)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_TPAGE_ZSORTED].hits);
    bool res = D3D_TPageIDZSorted(tpageId);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_TPageIDZSorted] tpage=0x%X -> %d", tpageId, res ? 1 : 0);
    } else {
        LogMilestone("D3D_TPageIDZSorted", hit);
    }
    return res;
}

static cdc::PCDrawableList* __cdecl Detour_GetDrawListByTpageId(uint32_t tpageId, bool isReflect)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_GET_DRAW_LIST].hits);
    cdc::PCDrawableList* res = GetDrawListByTpageId(tpageId, isReflect);
    if (hit == 1) {
        HookLog("FIRST HIT [GetDrawListByTpageId] tpage=0x%X refl=%d -> %p",
                tpageId, isReflect ? 1 : 0, res);
    } else {
        LogMilestone("GetDrawListByTpageId", hit);
    }
    return res;
}

static void __cdecl Detour_D3D_SetIndicesPtr(
    SimpleDrawable* drawable, uint16_t* endPtr, float sortZ, float zBias)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_SET_INDICES_PTR].hits);
    D3D_SetIndicesPtr(drawable, endPtr, sortZ, zBias);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_SetIndicesPtr] d=%p z=%.2f bias=%.4f",
                drawable, static_cast<double>(sortZ), static_cast<double>(zBias));
    } else {
        LogMilestone("D3D_SetIndicesPtr", hit);
    }
}

static void __cdecl Detour_D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t count)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_GET_VB].hits);
    D3D_GetVB(outVerts, outBase, count);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_GetVB] count=%u base=%d", count, outBase ? *outBase : -1);
    } else {
        LogMilestone("D3D_GetVB", hit);
    }
}

static void __cdecl Detour_D3D_GetShadowVB(SHADOWVERTEX** outVerts, int* outBase, uint32_t count)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_GET_SHADOW_VB].hits);
    D3D_GetShadowVB(outVerts, outBase, count);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_GetShadowVB] count=%u base=%d", count, outBase ? *outBase : -1);
    } else {
        LogMilestone("D3D_GetShadowVB", hit);
    }
}

static void __cdecl Detour_D3D_ReturnShadowVBVertices(uint32_t unusedCount)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_RETURN_SHADOW_VB].hits);
    D3D_ReturnShadowVBVertices(unusedCount);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_ReturnShadowVBVertices] count=%u", unusedCount);
    } else {
        LogMilestone("D3D_ReturnShadowVBVertices", hit);
    }
}

static void __cdecl Detour_D3D_GetLineVB(void** outVerts, uint32_t count)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_GET_LINE_VB].hits);
    D3D_GetLineVB(outVerts, count);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_GetLineVB] count=%u", count);
    } else {
        LogMilestone("D3D_GetLineVB", hit);
    }
}

static void __cdecl Detour_D3D_ActivateMatrix(float zBias)
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_ACTIVATE_MATRIX].hits);
    D3D_ActivateMatrix(zBias);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_ActivateMatrix] zBias=%.4f", static_cast<double>(zBias));
    } else {
        LogMilestone("D3D_ActivateMatrix", hit);
    }
}

static void __cdecl Detour_D3D_RestoreStateAfterFSFX()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_RESTORE_AFTER_FSFX].hits);
    D3D_RestoreStateAfterFSFX();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_RestoreStateAfterFSFX]");
    } else {
        LogMilestone("D3D_RestoreStateAfterFSFX", hit);
    }
}

static void __cdecl Detour_D3D_PrevGen_EndScene()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_PREVGEN_END_SCENE].hits);
    D3D_PrevGen_EndScene();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_PrevGen_EndScene]");
    } else {
        LogMilestone("D3D_PrevGen_EndScene", hit);
    }
}

static void __cdecl Detour_D3D_EndScene()
{
    LONG hit = InterlockedIncrement(&g_tier10Hooks[T10_END_SCENE].hits);
    D3D_EndScene();
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_EndScene]");
    } else {
        LogMilestone("D3D_EndScene", hit);
    }
}

Tier10Entry g_tier10Hooks[T10_COUNT] = {
    { "D3D_SetTextureScroll",       0x00413800, reinterpret_cast<void*>(&Detour_D3D_SetTextureScroll),       kPrologue_SetTexScroll,     sizeof(kPrologue_SetTexScroll),     {}, 0 },
    { "D3D_InitTextureScroll",      0x004159C0, reinterpret_cast<void*>(&Detour_D3D_InitTextureScroll),      kPrologue_InitTexScroll,    sizeof(kPrologue_InitTexScroll),    {}, 0 },
    { "GetFrameHeap",               0x00413970, reinterpret_cast<void*>(&Detour_GetFrameHeap),               kPrologue_GetFrameHeap,     sizeof(kPrologue_GetFrameHeap),     {}, 0 },
    { "GetIndexPool",               0x00413980, reinterpret_cast<void*>(&Detour_GetIndexPool),               kPrologue_GetIndexPool,     sizeof(kPrologue_GetIndexPool),     {}, 0 },
    { "D3D_IsSuspended",            0x00413990, reinterpret_cast<void*>(&Detour_D3D_IsSuspended),            kPrologue_DeviceMgrEax,     sizeof(kPrologue_DeviceMgrEax),     {}, 0 },
    { "D3D_SetBGColor",             0x00413A40, reinterpret_cast<void*>(&Detour_D3D_SetBGColor),             kPrologue_SetBGColor,       sizeof(kPrologue_SetBGColor),       {}, 0 },
    { "D3D_SetFog",                 0x00413A60, reinterpret_cast<void*>(&Detour_D3D_SetFog),                 kPrologue_SetFog,           sizeof(kPrologue_SetFog),           {}, 0 },
    { "D3D_SetLightOffset",         0x00413B50, reinterpret_cast<void*>(&Detour_D3D_SetLightOffset),         kPrologue_SetLightOffset,   sizeof(kPrologue_SetLightOffset),   {}, 0 },
    { "D3D_SetBendConstants",       0x00413B90, reinterpret_cast<void*>(&Detour_D3D_SetBendConstants),       kPrologue_SetBendConsts,    sizeof(kPrologue_SetBendConsts),    {}, 0 },
    { "D3D_CreateBackbufferCopy",   0x00413D80, reinterpret_cast<void*>(&Detour_D3D_CreateBackbufferCopy),   kPrologue_CreateBBCopy,     sizeof(kPrologue_CreateBBCopy),     {}, 0 },
    { "D3D_TPageIDZSorted",         0x00413DC0, reinterpret_cast<void*>(&Detour_D3D_TPageIDZSorted),         kPrologue_TPageZSorted,     sizeof(kPrologue_TPageZSorted),     {}, 0 },
    { "GetDrawListByTpageId",       0x00413E90, reinterpret_cast<void*>(&Detour_GetDrawListByTpageId),       kPrologue_GetDrawList,      sizeof(kPrologue_GetDrawList),      {}, 0 },
    { "D3D_SetIndicesPtr",          0x00413EB0, reinterpret_cast<void*>(&Detour_D3D_SetIndicesPtr),          kPrologue_SetIndicesPtr,    sizeof(kPrologue_SetIndicesPtr),    {}, 0 },
    { "D3D_GetVB",                  0x00413EF0, reinterpret_cast<void*>(&Detour_D3D_GetVB),                  kPrologue_GetVB,            sizeof(kPrologue_GetVB),            {}, 0 },
    { "D3D_GetShadowVB",            0x00413F40, reinterpret_cast<void*>(&Detour_D3D_GetShadowVB),            kPrologue_GetVB,            sizeof(kPrologue_GetVB),            {}, 0 },
    { "D3D_ReturnShadowVBVertices", 0x00413F90, reinterpret_cast<void*>(&Detour_D3D_ReturnShadowVBVertices), kPrologue_ReturnShadowVB,   sizeof(kPrologue_ReturnShadowVB),   {}, 0 },
    { "D3D_GetLineVB",              0x00413FC0, reinterpret_cast<void*>(&Detour_D3D_GetLineVB),              kPrologue_GetVB,            sizeof(kPrologue_GetVB),            {}, 0 },
    { "D3D_ActivateMatrix",         0x00414C30, reinterpret_cast<void*>(&Detour_D3D_ActivateMatrix),         kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
    { "D3D_RestoreStateAfterFSFX",  0x00414CE0, reinterpret_cast<void*>(&Detour_D3D_RestoreStateAfterFSFX),  kPrologue_RestoreAfterFSFX, sizeof(kPrologue_RestoreAfterFSFX), {}, 0 },
    { "D3D_PrevGen_EndScene",       0x00414E50, reinterpret_cast<void*>(&Detour_D3D_PrevGen_EndScene),       kPrologue_DeviceMgrEax,     sizeof(kPrologue_DeviceMgrEax),     {}, 0 },
    { "D3D_EndScene",               0x00415630, reinterpret_cast<void*>(&Detour_D3D_EndScene),               kPrologue_EndScene,         sizeof(kPrologue_EndScene),         {}, 0 },
};

} // namespace

void HooksTier10_Install()
{
    HookLog("--- Installing Tier 10 PC D3D Core Renderer Hooks (rnd_d3d.cpp) ---");
    int installed = 0;
    for (int i = 0; i < T10_COUNT; ++i) {
        Tier10Entry& e = g_tier10Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 10 Hook Install Complete: %d / %d active ---", installed, T10_COUNT);
}

void HooksTier10_Remove()
{
    for (int i = T10_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier10Hooks[i].hook);
    }
}

void HooksTier10_LogSummary()
{
    HookLog("=== Tier 10 PC D3D Core Renderer Summary (rnd_d3d.cpp) ===");
    for (int i = 0; i < T10_COUNT; ++i) {
        const Tier10Entry& e = g_tier10Hooks[i];
        HookLog("  %-36s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
