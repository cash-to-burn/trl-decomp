#include "hooks_tier7_d3d_world.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/pc/D3D/RenderRA.h"
#include "game/pc/D3D/d3dinstance.h"
#include "game/pc/D3D/d3dterrain.h"
#include "game/pc/D3D/pcbgobject.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, pure __cdecl, >= 5 bytes, no relative branch in stolen bytes):
// 1. Standard 16-byte stack align frame: push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// 2. D3D_ActivateLights @ 0x0040A590: sub esp, 0xc0
const uint8_t kPrologue_SubEspC0[6] = {
    0x81, 0xEC, 0xC0, 0x00, 0x00, 0x00
};
// 3. SetupVMOPalette @ 0x0040A6A0: sub esp, 0x80
const uint8_t kPrologue_SubEsp80[6] = {
    0x81, 0xEC, 0x80, 0x00, 0x00, 0x00
};
// 4. CreateVertexShaderFlagsDOF @ 0x0040ADF0: mov cl, [esp+4]; test cl, 2
const uint8_t kPrologue_ShaderFlagsDOF[7] = {
    0x8A, 0x4C, 0x24, 0x04, 0xF6, 0xC1, 0x02
};
// 5. D3DTERRAIN_ResetHash @ 0x0040BC70: mov ecx, DWORD PTR ds:0x00f126f0
const uint8_t kPrologue_ResetHash[6] = {
    0x8B, 0x0D, 0xF0, 0x26, 0xF1, 0x00
};
// 6. RenderG2_SetWideScreen @ 0x0040C690: mov ecx, DWORD PTR ds:0x010fc854
const uint8_t kPrologue_SetWideScreen[6] = {
    0x8B, 0x0D, 0x54, 0xC8, 0x0F, 0x01
};
// 7. RenderG2_IsWideScreenEnabled @ 0x0040C6B0: mov al, ds:0x00f48a4c
const uint8_t kPrologue_IsWideScreen[5] = {
    0xA0, 0x4C, 0x8A, 0xF4, 0x00
};
// 8. RenderG2_BeginScene @ 0x0040C6C0: mov eax, ds:0x01002428
const uint8_t kPrologue_BeginScene[5] = {
    0xA1, 0x28, 0x24, 0x00, 0x01
};
// 9. RenderG2_MotionBlur @ 0x0040C6E0: push esi; mov esi, [esp+8]
const uint8_t kPrologue_MotionBlur[5] = {
    0x56, 0x8B, 0x74, 0x24, 0x08
};
// 10. RenderG2_SaveMotionBlur @ 0x0040C780: mov eax, ds:0x00f126f8
const uint8_t kPrologue_SaveMotionBlur[5] = {
    0xA1, 0xF8, 0x26, 0xF1, 0x00
};
// 11. RenderG2_RestoreMotionBlur @ 0x0040C7D0: mov eax, ds:0x00f48a30
const uint8_t kPrologue_RestoreMotionBlur[5] = {
    0xA1, 0x30, 0x8A, 0xF4, 0x00
};
// 12. RenderG2_EndScene @ 0x0040C840: push ecx; mov eax, ds:0x00f126f8
const uint8_t kPrologue_EndScene[6] = {
    0x51, 0xA1, 0xF8, 0x26, 0xF1, 0x00
};

enum Tier7Slot {
    T7_InstanceDraw = 0,
    T7_DRAW_DrawInstance,
    T7_D3D_ActivateLights,
    T7_SetupVMOPalette,
    T7_CreateVertexShaderFlagsDOF,
    T7_D3DTERRAIN_ResetHash,
    T7_DrawOctreeSphereNoClip,
    T7_DrawOctreeSphere,
    T7_CullBGInstanceLights,
    T7_BGOBJECT_Draw,
    T7_RenderG2_SetBGColor,
    T7_RenderG2_SetFog,
    T7_RenderG2_SetWideScreen,
    T7_RenderG2_IsWideScreenEnabled,
    T7_RenderG2_BeginScene,
    T7_RenderG2_MotionBlur,
    T7_RenderG2_SaveMotionBlur,
    T7_RenderG2_RestoreMotionBlur,
    T7_RenderG2_EndScene,
    T7_COUNT
};

InlineDetour g_detours[T7_COUNT];
volatile LONG g_hits[T7_COUNT] = {};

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
// PC D3D Character & Prop Renderer Hooks (src/game/pc/D3D/d3dinstance.cpp)
// ===========================================================================

void __cdecl Hook_InstanceDraw(
    Model* model,
    cdc::Vector* lightRegList,
    cdc::Matrix* viewMat,
    cdc::Matrix* boneMatrices,
    uint32_t hideDrawGroupMask,
    float alpha,
    uint32_t drawFlags,
    Instance* instance,
    uint8_t* fadeColors,
    float zBias,
    cdc::Matrix* extraBoneMatrices)
{
    ::InstanceDraw(model, lightRegList, viewMat, boneMatrices, hideDrawGroupMask,
                   alpha, drawFlags, instance, fadeColors, zBias, extraBoneMatrices);
    const LONG hit = InterlockedIncrement(&g_hits[T7_InstanceDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [InstanceDraw] inst=%p alpha=%.2f flags=0x%X",
                static_cast<void*>(instance), alpha, drawFlags);
    } else {
        CheckMilestone("InstanceDraw", hit);
    }
}

void __cdecl Hook_DRAW_DrawInstance(
    Instance* instance,
    int32_t unused1,
    int32_t unused2,
    int32_t fadeValue,
    uint32_t drawFlags,
    Model* overrideModel,
    int32_t unused6,
    uint8_t* fadeColors,
    cdc::Matrix* extraBoneMatrices)
{
    ::DRAW_DrawInstance(instance, unused1, unused2, fadeValue, drawFlags,
                        overrideModel, unused6, fadeColors, extraBoneMatrices);
    const LONG hit = InterlockedIncrement(&g_hits[T7_DRAW_DrawInstance]);
    if (hit == 1) {
        HookLog("FIRST HIT [DRAW_DrawInstance] inst=%p fade=%d flags=0x%X",
                static_cast<void*>(instance), fadeValue, drawFlags);
    } else {
        CheckMilestone("DRAW_DrawInstance", hit);
    }
}

// ===========================================================================
// PC D3D Terrain Renderer Hooks (src/game/pc/D3D/d3dterrain.cpp)
// ===========================================================================

int __cdecl Hook_D3D_ActivateLights(uint32_t lightMask)
{
    const int ret = ::D3D_ActivateLights(lightMask);
    const LONG hit = InterlockedIncrement(&g_hits[T7_D3D_ActivateLights]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3D_ActivateLights] mask=0x%X -> %d", lightMask, ret);
    } else {
        CheckMilestone("D3D_ActivateLights", hit);
    }
    return ret;
}

void __cdecl Hook_SetupVMOPalette(TerrainTextureStripInfo* strip, Terrain* terrain)
{
    ::SetupVMOPalette(strip, terrain);
    const LONG hit = InterlockedIncrement(&g_hits[T7_SetupVMOPalette]);
    if (hit == 1) {
        HookLog("FIRST HIT [SetupVMOPalette] strip=%p", static_cast<void*>(strip));
    } else {
        CheckMilestone("SetupVMOPalette", hit);
    }
}

uint32_t __cdecl Hook_CreateVertexShaderFlagsDOF(uint32_t matFlags)
{
    const uint32_t ret = ::CreateVertexShaderFlagsDOF(matFlags);
    const LONG hit = InterlockedIncrement(&g_hits[T7_CreateVertexShaderFlagsDOF]);
    if (hit == 1) {
        HookLog("FIRST HIT [CreateVertexShaderFlagsDOF] matFlags=0x%X -> 0x%X", matFlags, ret);
    } else {
        CheckMilestone("CreateVertexShaderFlagsDOF", hit);
    }
    return ret;
}

void __cdecl Hook_D3DTERRAIN_ResetHash()
{
    ::D3DTERRAIN_ResetHash();
    const LONG hit = InterlockedIncrement(&g_hits[T7_D3DTERRAIN_ResetHash]);
    if (hit == 1) {
        HookLog("FIRST HIT [D3DTERRAIN_ResetHash]");
    } else {
        CheckMilestone("D3DTERRAIN_ResetHash", hit);
    }
}

void __cdecl Hook_DrawOctreeSphereNoClip(OctreeSphere* sphere, uint32_t lightMask, uint32_t shadowMask)
{
    ::DrawOctreeSphereNoClip(sphere, lightMask, shadowMask);
    const LONG hit = InterlockedIncrement(&g_hits[T7_DrawOctreeSphereNoClip]);
    if (hit == 1) {
        HookLog("FIRST HIT [DrawOctreeSphereNoClip] light=0x%X shadow=0x%X", lightMask, shadowMask);
    } else {
        CheckMilestone("DrawOctreeSphereNoClip", hit);
    }
}

void __cdecl Hook_DrawOctreeSphere(OctreeSphere* sphere, uint32_t lightMask, uint32_t shadowMask)
{
    ::DrawOctreeSphere(sphere, lightMask, shadowMask);
    const LONG hit = InterlockedIncrement(&g_hits[T7_DrawOctreeSphere]);
    if (hit == 1) {
        HookLog("FIRST HIT [DrawOctreeSphere] light=0x%X shadow=0x%X", lightMask, shadowMask);
    } else {
        CheckMilestone("DrawOctreeSphere", hit);
    }
}

// ===========================================================================
// PC D3D Background Object Renderer Hooks (src/game/pc/D3D/pcbgobject.cpp)
// ===========================================================================

uint32_t __cdecl Hook_CullBGInstanceLights(const BGInstance* bgInstance)
{
    const uint32_t ret = ::CullBGInstanceLights(bgInstance);
    const LONG hit = InterlockedIncrement(&g_hits[T7_CullBGInstanceLights]);
    if (hit == 1) {
        HookLog("FIRST HIT [CullBGInstanceLights] bg=%p -> 0x%X",
                static_cast<const void*>(bgInstance), ret);
    } else {
        CheckMilestone("CullBGInstanceLights", hit);
    }
    return ret;
}

void __cdecl Hook_BGOBJECT_Draw(Terrain* terrain, CameraCore* cameraCore)
{
    ::BGOBJECT_Draw(terrain, cameraCore);
    const LONG hit = InterlockedIncrement(&g_hits[T7_BGOBJECT_Draw]);
    if (hit == 1) {
        HookLog("FIRST HIT [BGOBJECT_Draw] terrain=%p", static_cast<void*>(terrain));
    } else {
        CheckMilestone("BGOBJECT_Draw", hit);
    }
}

// ===========================================================================
// PC RenderRA Bridge Hooks (src/game/pc/D3D/RenderRA.cpp)
// ===========================================================================

void __cdecl Hook_RenderG2_SetBGColor(float r, float g, float b)
{
    ::RenderG2_SetBGColor(r, g, b);
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_SetBGColor]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_SetBGColor] (%.1f,%.1f,%.1f)", r, g, b);
    } else {
        CheckMilestone("RenderG2_SetBGColor", hit);
    }
}

void __cdecl Hook_RenderG2_SetFog(float r, float g, float b, float fogNear, float fogFar)
{
    ::RenderG2_SetFog(r, g, b, fogNear, fogFar);
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_SetFog]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_SetFog] near=%.1f far=%.1f", fogNear, fogFar);
    } else {
        CheckMilestone("RenderG2_SetFog", hit);
    }
}

void __cdecl Hook_RenderG2_SetWideScreen(bool widescreen)
{
    ::RenderG2_SetWideScreen(widescreen);
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_SetWideScreen]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_SetWideScreen] %d", widescreen ? 1 : 0);
    } else {
        CheckMilestone("RenderG2_SetWideScreen", hit);
    }
}

bool __cdecl Hook_RenderG2_IsWideScreenEnabled()
{
    const bool ret = ::RenderG2_IsWideScreenEnabled();
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_IsWideScreenEnabled]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_IsWideScreenEnabled] -> %d", ret ? 1 : 0);
    } else {
        CheckMilestone("RenderG2_IsWideScreenEnabled", hit);
    }
    return ret;
}

void __cdecl Hook_RenderG2_BeginScene(bool clearBuffers)
{
    ::RenderG2_BeginScene(clearBuffers);
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_BeginScene]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_BeginScene] clear=%d", clearBuffers ? 1 : 0);
    } else {
        CheckMilestone("RenderG2_BeginScene", hit);
    }
}

void __cdecl Hook_RenderG2_MotionBlur(int blurPercent, int fadeFrames, int holdTime)
{
    ::RenderG2_MotionBlur(blurPercent, fadeFrames, holdTime);
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_MotionBlur]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_MotionBlur] pct=%d fade=%d hold=%d", blurPercent, fadeFrames, holdTime);
    } else {
        CheckMilestone("RenderG2_MotionBlur", hit);
    }
}

void __cdecl Hook_RenderG2_SaveMotionBlur()
{
    ::RenderG2_SaveMotionBlur();
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_SaveMotionBlur]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_SaveMotionBlur]");
    } else {
        CheckMilestone("RenderG2_SaveMotionBlur", hit);
    }
}

void __cdecl Hook_RenderG2_RestoreMotionBlur()
{
    ::RenderG2_RestoreMotionBlur();
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_RestoreMotionBlur]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_RestoreMotionBlur]");
    } else {
        CheckMilestone("RenderG2_RestoreMotionBlur", hit);
    }
}

void __cdecl Hook_RenderG2_EndScene(RenderG2_FrameRate frameRate)
{
    ::RenderG2_EndScene(frameRate);
    const LONG hit = InterlockedIncrement(&g_hits[T7_RenderG2_EndScene]);
    if (hit == 1) {
        HookLog("FIRST HIT [RenderG2_EndScene] rate=%d", static_cast<int>(frameRate));
    } else {
        CheckMilestone("RenderG2_EndScene", hit);
    }
}

} // namespace

void HooksTier7_Install()
{
    HookLog("--- Installing Tier 7 PC D3D World & Character Renderer Hooks ---");

    struct HookSpec {
        Tier7Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
        const uint8_t* prologue;
        size_t prologueLen;
    };

    const HookSpec specs[T7_COUNT] = {
        { T7_InstanceDraw,                 "InstanceDraw",                 0x00408900, reinterpret_cast<void*>(&Hook_InstanceDraw),                 kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_DRAW_DrawInstance,            "DRAW_DrawInstance",            0x0040A040, reinterpret_cast<void*>(&Hook_DRAW_DrawInstance),            kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_D3D_ActivateLights,           "D3D_ActivateLights",           0x0040A590, reinterpret_cast<void*>(&Hook_D3D_ActivateLights),           kPrologue_SubEspC0,        sizeof(kPrologue_SubEspC0) },
        { T7_SetupVMOPalette,              "SetupVMOPalette",              0x0040A6A0, reinterpret_cast<void*>(&Hook_SetupVMOPalette),              kPrologue_SubEsp80,        sizeof(kPrologue_SubEsp80) },
        { T7_CreateVertexShaderFlagsDOF,   "CreateVertexShaderFlagsDOF",   0x0040ADF0, reinterpret_cast<void*>(&Hook_CreateVertexShaderFlagsDOF),   kPrologue_ShaderFlagsDOF,  sizeof(kPrologue_ShaderFlagsDOF) },
        { T7_D3DTERRAIN_ResetHash,         "D3DTERRAIN_ResetHash",         0x0040BC70, reinterpret_cast<void*>(&Hook_D3DTERRAIN_ResetHash),         kPrologue_ResetHash,       sizeof(kPrologue_ResetHash) },
        { T7_DrawOctreeSphereNoClip,       "DrawOctreeSphereNoClip",       0x0040BFF0, reinterpret_cast<void*>(&Hook_DrawOctreeSphereNoClip),       kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_DrawOctreeSphere,             "DrawOctreeSphere",             0x0040C090, reinterpret_cast<void*>(&Hook_DrawOctreeSphere),             kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_CullBGInstanceLights,         "CullBGInstanceLights",         0x004127A0, reinterpret_cast<void*>(&Hook_CullBGInstanceLights),         kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_BGOBJECT_Draw,                "BGOBJECT_Draw",                0x00412B30, reinterpret_cast<void*>(&Hook_BGOBJECT_Draw),                kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_RenderG2_SetBGColor,          "RenderG2_SetBGColor",          0x0040C590, reinterpret_cast<void*>(&Hook_RenderG2_SetBGColor),          kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_RenderG2_SetFog,              "RenderG2_SetFog",              0x0040C600, reinterpret_cast<void*>(&Hook_RenderG2_SetFog),              kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16) },
        { T7_RenderG2_SetWideScreen,       "RenderG2_SetWideScreen",       0x0040C690, reinterpret_cast<void*>(&Hook_RenderG2_SetWideScreen),       kPrologue_SetWideScreen,   sizeof(kPrologue_SetWideScreen) },
        { T7_RenderG2_IsWideScreenEnabled, "RenderG2_IsWideScreenEnabled", 0x0040C6B0, reinterpret_cast<void*>(&Hook_RenderG2_IsWideScreenEnabled), kPrologue_IsWideScreen,    sizeof(kPrologue_IsWideScreen) },
        { T7_RenderG2_BeginScene,          "RenderG2_BeginScene",          0x0040C6C0, reinterpret_cast<void*>(&Hook_RenderG2_BeginScene),          kPrologue_BeginScene,      sizeof(kPrologue_BeginScene) },
        { T7_RenderG2_MotionBlur,          "RenderG2_MotionBlur",          0x0040C6E0, reinterpret_cast<void*>(&Hook_RenderG2_MotionBlur),          kPrologue_MotionBlur,      sizeof(kPrologue_MotionBlur) },
        { T7_RenderG2_SaveMotionBlur,      "RenderG2_SaveMotionBlur",      0x0040C780, reinterpret_cast<void*>(&Hook_RenderG2_SaveMotionBlur),      kPrologue_SaveMotionBlur,  sizeof(kPrologue_SaveMotionBlur) },
        { T7_RenderG2_RestoreMotionBlur,   "RenderG2_RestoreMotionBlur",   0x0040C7D0, reinterpret_cast<void*>(&Hook_RenderG2_RestoreMotionBlur),   kPrologue_RestoreMotionBlur, sizeof(kPrologue_RestoreMotionBlur) },
        { T7_RenderG2_EndScene,            "RenderG2_EndScene",            0x0040C840, reinterpret_cast<void*>(&Hook_RenderG2_EndScene),            kPrologue_EndScene,        sizeof(kPrologue_EndScene) },
    };

    int active = 0;
    for (int i = 0; i < T7_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           specs[i].prologue, specs[i].prologueLen)) {
            ++active;
        }
    }
    HookLog("--- Tier 7 Hook Install Complete: %d / %d active ---", active, static_cast<int>(T7_COUNT));
}

void HooksTier7_Remove()
{
    for (int i = 0; i < T7_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier7_LogSummary()
{
    HookLog("=== Tier 7 PC D3D World & Character Renderer Summary ===");
    for (int i = 0; i < T7_COUNT; ++i) {
        HookLog("  %-42s @ 0x%08lX [%s]: %8ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hits[i]));
    }
}
