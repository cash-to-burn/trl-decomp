#include "hooks_tier5_render_player.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/Pipe3d.h"
#include "game/pc/RenderLayer.h"
#include "game/pc/transform.h"
#include "game/player/playerlib.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// 1. Standard 16-byte stack align frame: push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// 2. mov eax, [esp+4]; fld DWORD PTR [eax] (TRANS_RotTransPersVectorf, TRANS_RotMatrixZYXf, TRANS_ScaleMatrixf, G2_SetBGColor)
const uint8_t kPrologue_Arg0Fld[6] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x00
};
// 3. mov eax, [esp+4]; mov ecx, [esp+8] (TRANS_DisplaceMatrixf)
const uint8_t kPrologue_TwoArgMov[8] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x08
};
// 4. fld DWORD PTR ds:0x00f3c500 (TRANS_TransToDrawVertex2D, TRANS_TransToDrawVertex)
const uint8_t kPrologue_FldTransformMat[6] = {
    0xD9, 0x05, 0x00, 0xC5, 0xF3, 0x00
};
// 5. TRANS_BuildWeightedMatrix @ 0x00402E90: mov ecx, [esp+4]; fld DWORD PTR ds:0x00efd40c
const uint8_t kPrologue_BuildWeightedMatrix[10] = {
    0x8B, 0x4C, 0x24, 0x04, 0xD9, 0x05, 0x0C, 0xD4, 0xEF, 0x00
};
// 6. cdcRenderLayer::BeginFrame @ 0x004186B0: push ecx; mov al, ds:0x010e5393
const uint8_t kPrologue_RL_BeginFrame[6] = {
    0x51, 0xA0, 0x93, 0x53, 0x0E, 0x01
};
// 7. cdcRenderLayer::EndFrame @ 0x00418700: fild DWORD PTR ds:0x00f12714
const uint8_t kPrologue_RL_EndFrame[6] = {
    0xDB, 0x05, 0x14, 0x27, 0xF1, 0x00
};
// 8. cdcRenderLayer::D3D_BeginScene @ 0x00418D60: mov ecx, DWORD PTR ds:0x0100270c
const uint8_t kPrologue_RL_D3D_BeginScene[6] = {
    0x8B, 0x0D, 0x0C, 0x27, 0x00, 0x01
};
// 9. cdcRenderLayer::G2_SetFog @ 0x00418E10: mov eax, [esp+4]; fld DWORD PTR [esp+8]
const uint8_t kPrologue_RL_G2_SetFog[8] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x44, 0x24, 0x08
};
// 10. mov eax, [esp+4]; mov ecx, [eax] (G2_SetGlobalAmbient, G2_SetVertexColorModulation)
const uint8_t kPrologue_Arg0Deref[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x08
};
// 11. PIPE3D_InstanceListMarkVisible @ 0x00462F40: mov eax, [esp+4]; push ebx; push ebp
const uint8_t kPrologue_PIPE3D_MarkVisible[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x53, 0x55
};
// 12. playerInvUpdateBoneset @ 0x005A4370: mov eax, [esp+4]; mov ecx, [eax+0xf4]
const uint8_t kPrologue_playerInvUpdateBoneset[10] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x88, 0xF4, 0x00, 0x00, 0x00
};
// 13. mov ecx, DWORD PTR ds:0x0111707c (playerCombatMovement, playerProcessAerialAssault)
const uint8_t kPrologue_LoadGPlayerEcx[6] = {
    0x8B, 0x0D, 0x7C, 0x70, 0x11, 0x01
};
// 14. UpdateGroundControlZone @ 0x005A5470: push ebx; mov ebx, [esp+8]
const uint8_t kPrologue_UpdateGroundControlZone[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x08
};

enum Tier5Slot {
    T5_TRANS_RotTransPersVectorf = 0,
    T5_TRANS_DisplaceMatrixf,
    T5_TRANS_TransToDrawVertex2D,
    T5_TRANS_TransToDrawVertex,
    T5_TRANS_RotMatrixZYXf,
    T5_TRANS_ScaleMatrixf,
    T5_TRANS_NormalizeMatrixf,
    T5_TRANS_InvertTransformf,
    T5_TRANS_BuildWeightedMatrix,
    T5_RL_BeginFrame,
    T5_RL_EndFrame,
    T5_RL_D3D_BeginScene,
    T5_RL_G2_SetBGColor,
    T5_RL_G2_SetFog,
    T5_RL_G2_SetGlobalAmbient,
    T5_RL_G2_SetVertexColorModulation,
    T5_PIPE3D_CheckInstanceVisibility,
    T5_PIPE3D_InstanceListMarkVisible,
    T5_PIPE3D_InstanceListTransformAndDraw,
    T5_playerInvUpdateBoneset,
    T5_playerCombatMovement,
    T5_UpdateGroundControlZone,
    T5_playerProcessAerialAssault,
    T5_playerProcessCombatLock,
    T5_COUNT
};

InlineDetour g_detours[T5_COUNT];
volatile LONG g_hits[T5_COUNT] = {};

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
// PC 3D Transform Pipeline Hooks (src/game/pc/transform.cpp)
// ===========================================================================

cdc::Vector3* __cdecl Hook_TRANS_RotTransPersVectorf(const cdc::Vector3* vIn, cdc::Vector3* vOut)
{
    cdc::Vector3* ret = ::TRANS_RotTransPersVectorf(vIn, vOut);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_RotTransPersVectorf]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_RotTransPersVectorf] in=(%.2f,%.2f,%.2f) out=(%.2f,%.2f,%.2f)",
                vIn ? vIn->x : 0.0f, vIn ? vIn->y : 0.0f, vIn ? vIn->z : 0.0f,
                vOut ? vOut->x : 0.0f, vOut ? vOut->y : 0.0f, vOut ? vOut->z : 0.0f);
    } else {
        CheckMilestone("TRANS_RotTransPersVectorf", hit);
    }
    return ret;
}

void __cdecl Hook_TRANS_DisplaceMatrixf(cdc::Matrix* mat, const cdc::Vector3* offset)
{
    ::TRANS_DisplaceMatrixf(mat, offset);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_DisplaceMatrixf]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_DisplaceMatrixf] offset=(%.2f,%.2f,%.2f)",
                offset ? offset->x : 0.0f, offset ? offset->y : 0.0f, offset ? offset->z : 0.0f);
    } else {
        CheckMilestone("TRANS_DisplaceMatrixf", hit);
    }
}

void __cdecl Hook_TRANS_TransToDrawVertex2D(DRAWVERTEX* dst, float x, float y, float z)
{
    ::TRANS_TransToDrawVertex2D(dst, x, y, z);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_TransToDrawVertex2D]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_TransToDrawVertex2D] (%.2f,%.2f,%.2f)", x, y, z);
    } else {
        CheckMilestone("TRANS_TransToDrawVertex2D", hit);
    }
}

void __cdecl Hook_TRANS_TransToDrawVertex(DRAWVERTEX* dst, float x, float y, float z)
{
    ::TRANS_TransToDrawVertex(dst, x, y, z);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_TransToDrawVertex]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_TransToDrawVertex] (%.2f,%.2f,%.2f)", x, y, z);
    } else {
        CheckMilestone("TRANS_TransToDrawVertex", hit);
    }
}

void __cdecl Hook_TRANS_RotMatrixZYXf(const cdc::Vector3* euler, cdc::Matrix* out)
{
    ::TRANS_RotMatrixZYXf(euler, out);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_RotMatrixZYXf]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_RotMatrixZYXf] euler=(%.3f,%.3f,%.3f)",
                euler ? euler->x : 0.0f, euler ? euler->y : 0.0f, euler ? euler->z : 0.0f);
    } else {
        CheckMilestone("TRANS_RotMatrixZYXf", hit);
    }
}

void __cdecl Hook_TRANS_ScaleMatrixf(cdc::Matrix* mat, const cdc::Vector3* scale)
{
    ::TRANS_ScaleMatrixf(mat, scale);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_ScaleMatrixf]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_ScaleMatrixf] scale=(%.3f,%.3f,%.3f)",
                scale ? scale->x : 0.0f, scale ? scale->y : 0.0f, scale ? scale->z : 0.0f);
    } else {
        CheckMilestone("TRANS_ScaleMatrixf", hit);
    }
}

void __cdecl Hook_TRANS_NormalizeMatrixf(cdc::Matrix* out, const cdc::Matrix* in)
{
    ::TRANS_NormalizeMatrixf(out, in);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_NormalizeMatrixf]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_NormalizeMatrixf]");
    } else {
        CheckMilestone("TRANS_NormalizeMatrixf", hit);
    }
}

void __cdecl Hook_TRANS_InvertTransformf(cdc::Matrix* out, const cdc::Matrix* in)
{
    ::TRANS_InvertTransformf(out, in);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_InvertTransformf]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_InvertTransformf]");
    } else {
        CheckMilestone("TRANS_InvertTransformf", hit);
    }
}

void __cdecl Hook_TRANS_BuildWeightedMatrix(
    const cdc::Matrix* a, const cdc::Matrix* b, cdc::Matrix* out, float weight)
{
    ::TRANS_BuildWeightedMatrix(a, b, out, weight);
    const LONG hit = InterlockedIncrement(&g_hits[T5_TRANS_BuildWeightedMatrix]);
    if (hit == 1) {
        HookLog("FIRST HIT [TRANS_BuildWeightedMatrix] weight=%.3f", weight);
    } else {
        CheckMilestone("TRANS_BuildWeightedMatrix", hit);
    }
}

// ===========================================================================
// PC RenderLayer Hooks (src/game/pc/RenderLayer.cpp)
// ===========================================================================

void __cdecl Hook_RL_BeginFrame()
{
    cdcRenderLayer::BeginFrame();
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_BeginFrame]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::BeginFrame]");
    } else {
        CheckMilestone("cdcRenderLayer::BeginFrame", hit);
    }
}

void __cdecl Hook_RL_EndFrame()
{
    cdcRenderLayer::EndFrame();
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_EndFrame]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::EndFrame]");
    } else {
        CheckMilestone("cdcRenderLayer::EndFrame", hit);
    }
}

void __cdecl Hook_RL_D3D_BeginScene()
{
    cdcRenderLayer::D3D_BeginScene();
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_D3D_BeginScene]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::D3D_BeginScene]");
    } else {
        CheckMilestone("cdcRenderLayer::D3D_BeginScene", hit);
    }
}

void __cdecl Hook_RL_G2_SetBGColor(const cdc::Vector* color)
{
    cdcRenderLayer::G2_SetBGColor(color);
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_G2_SetBGColor]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::G2_SetBGColor] (%.1f,%.1f,%.1f)",
                color ? color->x : 0.0f, color ? color->y : 0.0f, color ? color->z : 0.0f);
    } else {
        CheckMilestone("cdcRenderLayer::G2_SetBGColor", hit);
    }
}

void __cdecl Hook_RL_G2_SetFog(const cdc::Vector* color, float fogNear, float fogFar)
{
    cdcRenderLayer::G2_SetFog(color, fogNear, fogFar);
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_G2_SetFog]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::G2_SetFog] near=%.1f far=%.1f", fogNear, fogFar);
    } else {
        CheckMilestone("cdcRenderLayer::G2_SetFog", hit);
    }
}

void __cdecl Hook_RL_G2_SetGlobalAmbient(const cdc::Vector* color)
{
    cdcRenderLayer::G2_SetGlobalAmbient(color);
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_G2_SetGlobalAmbient]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::G2_SetGlobalAmbient] (%.3f,%.3f,%.3f)",
                color ? color->x : 0.0f, color ? color->y : 0.0f, color ? color->z : 0.0f);
    } else {
        CheckMilestone("cdcRenderLayer::G2_SetGlobalAmbient", hit);
    }
}

void __cdecl Hook_RL_G2_SetVertexColorModulation(const cdc::Vector* color)
{
    cdcRenderLayer::G2_SetVertexColorModulation(color);
    const LONG hit = InterlockedIncrement(&g_hits[T5_RL_G2_SetVertexColorModulation]);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::G2_SetVertexColorModulation] (%.3f,%.3f,%.3f)",
                color ? color->x : 0.0f, color ? color->y : 0.0f, color ? color->z : 0.0f);
    } else {
        CheckMilestone("cdcRenderLayer::G2_SetVertexColorModulation", hit);
    }
}

// ===========================================================================
// 3D Visibility & Instance Draw Pipeline Hooks (src/game/Pipe3d.cpp)
// ===========================================================================

void __cdecl Hook_PIPE3D_CheckInstanceVisibility(CameraCore* camera, BaseInstance* instance, Level* level)
{
    ::PIPE3D_CheckInstanceVisibility(camera, instance, level);
    const LONG hit = InterlockedIncrement(&g_hits[T5_PIPE3D_CheckInstanceVisibility]);
    if (hit == 1) {
        HookLog("FIRST HIT [PIPE3D_CheckInstanceVisibility] inst=%p", static_cast<void*>(instance));
    } else {
        CheckMilestone("PIPE3D_CheckInstanceVisibility", hit);
    }
}

void __cdecl Hook_PIPE3D_InstanceListMarkVisible(StreamUnit* unit, GameTracker* gt, CameraCore* camera)
{
    ::PIPE3D_InstanceListMarkVisible(unit, gt, camera);
    const LONG hit = InterlockedIncrement(&g_hits[T5_PIPE3D_InstanceListMarkVisible]);
    if (hit == 1) {
        HookLog("FIRST HIT [PIPE3D_InstanceListMarkVisible] unit=%p", static_cast<void*>(unit));
    } else {
        CheckMilestone("PIPE3D_InstanceListMarkVisible", hit);
    }
}

void __cdecl Hook_PIPE3D_InstanceListTransformAndDraw(GameTracker* gt, CameraCore* camera)
{
    ::PIPE3D_InstanceListTransformAndDraw(gt, camera);
    const LONG hit = InterlockedIncrement(&g_hits[T5_PIPE3D_InstanceListTransformAndDraw]);
    if (hit == 1) {
        HookLog("FIRST HIT [PIPE3D_InstanceListTransformAndDraw]");
    } else {
        CheckMilestone("PIPE3D_InstanceListTransformAndDraw", hit);
    }
}

// ===========================================================================
// Remaining Clean PlayerLib Combat & Movement Hooks (src/game/player/playerlib.cpp)
// ===========================================================================

void __cdecl Hook_playerInvUpdateBoneset(Instance* instance)
{
    ::playerInvUpdateBoneset(instance);
    const LONG hit = InterlockedIncrement(&g_hits[T5_playerInvUpdateBoneset]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerInvUpdateBoneset] inst=%p", static_cast<void*>(instance));
    } else {
        CheckMilestone("playerInvUpdateBoneset", hit);
    }
}

bool __cdecl Hook_playerCombatMovement()
{
    const bool ret = ::playerCombatMovement();
    const LONG hit = InterlockedIncrement(&g_hits[T5_playerCombatMovement]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerCombatMovement] -> %d", ret ? 1 : 0);
    } else {
        CheckMilestone("playerCombatMovement", hit);
    }
    return ret;
}

void __cdecl Hook_UpdateGroundControlZone(int& zone, float& timer, float delay)
{
    ::UpdateGroundControlZone(zone, timer, delay);
    const LONG hit = InterlockedIncrement(&g_hits[T5_UpdateGroundControlZone]);
    if (hit == 1) {
        HookLog("FIRST HIT [UpdateGroundControlZone] zone=%d delay=%.2f", zone, delay);
    } else {
        CheckMilestone("UpdateGroundControlZone", hit);
    }
}

void __cdecl Hook_playerProcessAerialAssault()
{
    ::playerProcessAerialAssault();
    const LONG hit = InterlockedIncrement(&g_hits[T5_playerProcessAerialAssault]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerProcessAerialAssault]");
    } else {
        CheckMilestone("playerProcessAerialAssault", hit);
    }
}

void __cdecl Hook_playerProcessCombatLock()
{
    ::playerProcessCombatLock();
    const LONG hit = InterlockedIncrement(&g_hits[T5_playerProcessCombatLock]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerProcessCombatLock]");
    } else {
        CheckMilestone("playerProcessCombatLock", hit);
    }
}

} // namespace

void HooksTier5_Install()
{
    HookLog("--- Installing Tier 5 Transform/RenderLayer/Pipe3d & PlayerLib Hooks ---");

    struct HookSpec {
        Tier5Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
        const uint8_t* prologue;
        size_t prologueLen;
    };

    const HookSpec specs[T5_COUNT] = {
        { T5_TRANS_RotTransPersVectorf,          "TRANS_RotTransPersVectorf",                  0x00402710, reinterpret_cast<void*>(&Hook_TRANS_RotTransPersVectorf),          kPrologue_Arg0Fld,               sizeof(kPrologue_Arg0Fld) },
        { T5_TRANS_DisplaceMatrixf,              "TRANS_DisplaceMatrixf",                      0x004027E0, reinterpret_cast<void*>(&Hook_TRANS_DisplaceMatrixf),              kPrologue_TwoArgMov,             sizeof(kPrologue_TwoArgMov) },
        { T5_TRANS_TransToDrawVertex2D,          "TRANS_TransToDrawVertex2D",                  0x004028C0, reinterpret_cast<void*>(&Hook_TRANS_TransToDrawVertex2D),          kPrologue_FldTransformMat,       sizeof(kPrologue_FldTransformMat) },
        { T5_TRANS_TransToDrawVertex,            "TRANS_TransToDrawVertex",                    0x00402A50, reinterpret_cast<void*>(&Hook_TRANS_TransToDrawVertex),            kPrologue_FldTransformMat,       sizeof(kPrologue_FldTransformMat) },
        { T5_TRANS_RotMatrixZYXf,                "TRANS_RotMatrixZYXf",                        0x00402B60, reinterpret_cast<void*>(&Hook_TRANS_RotMatrixZYXf),                kPrologue_Arg0Fld,               sizeof(kPrologue_Arg0Fld) },
        { T5_TRANS_ScaleMatrixf,                 "TRANS_ScaleMatrixf",                         0x00402C00, reinterpret_cast<void*>(&Hook_TRANS_ScaleMatrixf),                 kPrologue_Arg0Fld,               sizeof(kPrologue_Arg0Fld) },
        { T5_TRANS_NormalizeMatrixf,             "TRANS_NormalizeMatrixf",                     0x00402C60, reinterpret_cast<void*>(&Hook_TRANS_NormalizeMatrixf),             kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T5_TRANS_InvertTransformf,             "TRANS_InvertTransformf",                     0x00402DA0, reinterpret_cast<void*>(&Hook_TRANS_InvertTransformf),             kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T5_TRANS_BuildWeightedMatrix,          "TRANS_BuildWeightedMatrix",                  0x00402E90, reinterpret_cast<void*>(&Hook_TRANS_BuildWeightedMatrix),          kPrologue_BuildWeightedMatrix,   sizeof(kPrologue_BuildWeightedMatrix) },
        { T5_RL_BeginFrame,                      "cdcRenderLayer::BeginFrame",                 0x004186B0, reinterpret_cast<void*>(&Hook_RL_BeginFrame),                      kPrologue_RL_BeginFrame,         sizeof(kPrologue_RL_BeginFrame) },
        { T5_RL_EndFrame,                        "cdcRenderLayer::EndFrame",                   0x00418700, reinterpret_cast<void*>(&Hook_RL_EndFrame),                        kPrologue_RL_EndFrame,           sizeof(kPrologue_RL_EndFrame) },
        { T5_RL_D3D_BeginScene,                  "cdcRenderLayer::D3D_BeginScene",             0x00418D60, reinterpret_cast<void*>(&Hook_RL_D3D_BeginScene),                  kPrologue_RL_D3D_BeginScene,     sizeof(kPrologue_RL_D3D_BeginScene) },
        { T5_RL_G2_SetBGColor,                   "cdcRenderLayer::G2_SetBGColor",              0x00418DD0, reinterpret_cast<void*>(&Hook_RL_G2_SetBGColor),                   kPrologue_Arg0Fld,               sizeof(kPrologue_Arg0Fld) },
        { T5_RL_G2_SetFog,                       "cdcRenderLayer::G2_SetFog",                  0x00418E10, reinterpret_cast<void*>(&Hook_RL_G2_SetFog),                       kPrologue_RL_G2_SetFog,          sizeof(kPrologue_RL_G2_SetFog) },
        { T5_RL_G2_SetGlobalAmbient,             "cdcRenderLayer::G2_SetGlobalAmbient",        0x00418E60, reinterpret_cast<void*>(&Hook_RL_G2_SetGlobalAmbient),             kPrologue_Arg0Deref,             sizeof(kPrologue_Arg0Deref) },
        { T5_RL_G2_SetVertexColorModulation,     "cdcRenderLayer::G2_SetVertexColorModulation", 0x00418EA0, reinterpret_cast<void*>(&Hook_RL_G2_SetVertexColorModulation),    kPrologue_Arg0Deref,             sizeof(kPrologue_Arg0Deref) },
        { T5_PIPE3D_CheckInstanceVisibility,     "PIPE3D_CheckInstanceVisibility",             0x00462C40, reinterpret_cast<void*>(&Hook_PIPE3D_CheckInstanceVisibility),     kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T5_PIPE3D_InstanceListMarkVisible,     "PIPE3D_InstanceListMarkVisible",             0x00462F40, reinterpret_cast<void*>(&Hook_PIPE3D_InstanceListMarkVisible),     kPrologue_PIPE3D_MarkVisible,    sizeof(kPrologue_PIPE3D_MarkVisible) },
        { T5_PIPE3D_InstanceListTransformAndDraw,"PIPE3D_InstanceListTransformAndDraw",        0x00463090, reinterpret_cast<void*>(&Hook_PIPE3D_InstanceListTransformAndDraw),kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T5_playerInvUpdateBoneset,             "playerInvUpdateBoneset",                     0x005A4370, reinterpret_cast<void*>(&Hook_playerInvUpdateBoneset),             kPrologue_playerInvUpdateBoneset,sizeof(kPrologue_playerInvUpdateBoneset) },
        { T5_playerCombatMovement,               "playerCombatMovement",                       0x005A4640, reinterpret_cast<void*>(&Hook_playerCombatMovement),               kPrologue_LoadGPlayerEcx,        sizeof(kPrologue_LoadGPlayerEcx) },
        { T5_UpdateGroundControlZone,            "UpdateGroundControlZone",                    0x005A5470, reinterpret_cast<void*>(&Hook_UpdateGroundControlZone),            kPrologue_UpdateGroundControlZone,sizeof(kPrologue_UpdateGroundControlZone) },
        { T5_playerProcessAerialAssault,         "playerProcessAerialAssault",                 0x005A58E0, reinterpret_cast<void*>(&Hook_playerProcessAerialAssault),         kPrologue_LoadGPlayerEcx,        sizeof(kPrologue_LoadGPlayerEcx) },
        { T5_playerProcessCombatLock,            "playerProcessCombatLock",                    0x005AC1B0, reinterpret_cast<void*>(&Hook_playerProcessCombatLock),            kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
    };

    int active = 0;
    for (int i = 0; i < T5_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           specs[i].prologue, specs[i].prologueLen)) {
            ++active;
        }
    }
    HookLog("--- Tier 5 Hook Install Complete: %d / %d active ---", active, static_cast<int>(T5_COUNT));
}

void HooksTier5_Remove()
{
    for (int i = 0; i < T5_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier5_LogSummary()
{
    HookLog("=== Tier 5 Transform/RenderLayer/Pipe3d & PlayerLib Summary ===");
    for (int i = 0; i < T5_COUNT; ++i) {
        HookLog("  %-42s @ 0x%08lX [%s]: %8ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hits[i]));
    }
}
