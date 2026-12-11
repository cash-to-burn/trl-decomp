#include "hooks_tier4_sdk.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/Draw2D.h"
#include "game/HUDMeter.h"
#include "game/font.h"
#include "game/player/playerlib.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// 1. Standard 16-byte stack align frame: push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// 2. Draw2D_FullRect @ 0x004274D0: sub esp, 0x80
const uint8_t kPrologue_Draw2D_FullRect[6] = {
    0x81, 0xEC, 0x80, 0x00, 0x00, 0x00
};
// 3. HUDMeter::DrawRectARGB @ 0x00454290: sub esp, 0x88
const uint8_t kPrologue_HUDMeter_DrawRectARGB[6] = {
    0x81, 0xEC, 0x88, 0x00, 0x00, 0x00
};
// 4. Font::SetCursor / SetCursorOffset / SetScale: mov eax, [esp+4]; mov ecx, [esp+8]
const uint8_t kPrologue_Font_TwoArgSetter[8] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x08
};
// 5. Font::GetCursor @ 0x00431340: mov eax, [esp+4]; test eax, eax
const uint8_t kPrologue_Font_GetCursor[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0
};
// 6. FONT_SetZSortValue @ 0x004315C0: mov eax, [esp+4]; fld DWORD PTR ds:0x00f145b0
const uint8_t kPrologue_FONT_SetZSortValue[10] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x05, 0xB0, 0x45, 0xF1, 0x00
};
// 7. PLAYER_DrawIndicators @ 0x005AFE90: push ecx; cmp BYTE PTR ds:0x010e5393, 6
const uint8_t kPrologue_PLAYER_DrawIndicators[8] = {
    0x51, 0x80, 0x3D, 0x93, 0x53, 0x0E, 0x01, 0x06
};

enum Tier4Slot {
    T4_Draw2D_FullRect = 0,
    T4_HUDMeter_DrawRectARGB,
    T4_Font_SetCursor,
    T4_Font_GetCursor,
    T4_Font_SetCursorOffset,
    T4_Font_SetScale,
    T4_FONT_SetZSortValue,
    T4_playerUpdateTargetPos,
    T4_razProcessIdle,
    T4_playerDrawCombatLock,
    T4_PLAYER_UpdateLowerBodyAnimation,
    T4_PLAYER_DrawIndicators,
    T4_PLAYER_GetVelocity,
    T4_playerInvProcess,
    T4_COUNT
};

InlineDetour g_detours[T4_COUNT];
volatile LONG g_hits[T4_COUNT] = {};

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
// HUD / 2D / Font Hooks
// ===========================================================================

void __cdecl Hook_Draw2D_FullRect(float z, unsigned int color)
{
    ::Draw2D_FullRect(z, color);
    const LONG hit = InterlockedIncrement(&g_hits[T4_Draw2D_FullRect]);
    if (hit == 1) {
        HookLog("FIRST HIT [Draw2D_FullRect] z=%.3f color=0x%08X", z, color);
    } else {
        CheckMilestone("Draw2D_FullRect", hit);
    }
}

void __thiscall Hook_HUDMeter_DrawRectARGB(
    HUDMeter* self,
    float x,
    float y,
    float w,
    float h,
    uint32_t color,
    void* texture,
    float z)
{
    self->DrawRectARGB(x, y, w, h, color, texture, z);
    const LONG hit = InterlockedIncrement(&g_hits[T4_HUDMeter_DrawRectARGB]);
    if (hit == 1) {
        HookLog("FIRST HIT [HUDMeter::DrawRectARGB] rect=(%.1f,%.1f,%.1f,%.1f) color=0x%08X tex=%p z=%.2f",
                x, y, w, h, color, texture, z);
    } else {
        CheckMilestone("HUDMeter::DrawRectARGB", hit);
    }
}

void __cdecl Hook_Font_SetCursor(float x, float y)
{
    Font::SetCursor(x, y);
    const LONG hit = InterlockedIncrement(&g_hits[T4_Font_SetCursor]);
    if (hit == 1) {
        HookLog("FIRST HIT [Font::SetCursor] (%.1f, %.1f)", x, y);
    } else {
        CheckMilestone("Font::SetCursor", hit);
    }
}

void __cdecl Hook_Font_GetCursor(float* x, float* y)
{
    Font::GetCursor(x, y);
    const LONG hit = InterlockedIncrement(&g_hits[T4_Font_GetCursor]);
    if (hit == 1) {
        HookLog("FIRST HIT [Font::GetCursor] -> (%.1f, %.1f)", x ? *x : -1.0f, y ? *y : -1.0f);
    } else {
        CheckMilestone("Font::GetCursor", hit);
    }
}

void __cdecl Hook_Font_SetCursorOffset(float x, float y)
{
    Font::SetCursorOffset(x, y);
    const LONG hit = InterlockedIncrement(&g_hits[T4_Font_SetCursorOffset]);
    if (hit == 1) {
        HookLog("FIRST HIT [Font::SetCursorOffset] (%.1f, %.1f)", x, y);
    } else {
        CheckMilestone("Font::SetCursorOffset", hit);
    }
}

void __cdecl Hook_Font_SetScale(float sx, float sy)
{
    Font::SetScale(sx, sy);
    const LONG hit = InterlockedIncrement(&g_hits[T4_Font_SetScale]);
    if (hit == 1) {
        HookLog("FIRST HIT [Font::SetScale] (%.3f, %.3f)", sx, sy);
    } else {
        CheckMilestone("Font::SetScale", hit);
    }
}

float __cdecl Hook_FONT_SetZSortValue(float z)
{
    const float prev = ::FONT_SetZSortValue(z);
    const LONG hit = InterlockedIncrement(&g_hits[T4_FONT_SetZSortValue]);
    if (hit == 1) {
        HookLog("FIRST HIT [FONT_SetZSortValue] z=%.3f (prev=%.3f)", z, prev);
    } else {
        CheckMilestone("FONT_SetZSortValue", hit);
    }
    return prev;
}

// ===========================================================================
// Player Library Hooks (non-SecuROM, retail-verified)
// ===========================================================================

void __cdecl Hook_playerUpdateTargetPos(bool resetYaw)
{
    ::playerUpdateTargetPos(resetYaw);
    const LONG hit = InterlockedIncrement(&g_hits[T4_playerUpdateTargetPos]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerUpdateTargetPos] resetYaw=%d", resetYaw ? 1 : 0);
    } else {
        CheckMilestone("playerUpdateTargetPos", hit);
    }
}

void __cdecl Hook_razProcessIdle()
{
    ::razProcessIdle();
    const LONG hit = InterlockedIncrement(&g_hits[T4_razProcessIdle]);
    if (hit == 1) {
        HookLog("FIRST HIT [razProcessIdle]");
    } else {
        CheckMilestone("razProcessIdle", hit);
    }
}

void __cdecl Hook_playerDrawCombatLock()
{
    ::playerDrawCombatLock();
    const LONG hit = InterlockedIncrement(&g_hits[T4_playerDrawCombatLock]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerDrawCombatLock]");
    } else {
        CheckMilestone("playerDrawCombatLock", hit);
    }
}

void __cdecl Hook_PLAYER_UpdateLowerBodyAnimation(
    const cdc::Vector3& desiredVel,
    cdc::Vector3& currentVel,
    const LowerBodyTuneData& tuneData)
{
    ::PLAYER_UpdateLowerBodyAnimation(desiredVel, currentVel, tuneData);
    const LONG hit = InterlockedIncrement(&g_hits[T4_PLAYER_UpdateLowerBodyAnimation]);
    if (hit == 1) {
        HookLog("FIRST HIT [PLAYER_UpdateLowerBodyAnimation] desired=(%.2f,%.2f,%.2f) pushSpeed=%.2f",
                desiredVel.x, desiredVel.y, desiredVel.z, tuneData.PushSpeed);
    } else {
        CheckMilestone("PLAYER_UpdateLowerBodyAnimation", hit);
    }
}

void __cdecl Hook_PLAYER_DrawIndicators()
{
    ::PLAYER_DrawIndicators();
    const LONG hit = InterlockedIncrement(&g_hits[T4_PLAYER_DrawIndicators]);
    if (hit == 1) {
        HookLog("FIRST HIT [PLAYER_DrawIndicators]");
    } else {
        CheckMilestone("PLAYER_DrawIndicators", hit);
    }
}

void __cdecl Hook_PLAYER_GetVelocity(cdc::Vector3* outVel)
{
    ::PLAYER_GetVelocity(outVel);
    const LONG hit = InterlockedIncrement(&g_hits[T4_PLAYER_GetVelocity]);
    if (hit == 1) {
        HookLog("FIRST HIT [PLAYER_GetVelocity] -> (%.2f,%.2f,%.2f)",
                outVel ? outVel->x : 0.0f, outVel ? outVel->y : 0.0f, outVel ? outVel->z : 0.0f);
    } else {
        CheckMilestone("PLAYER_GetVelocity", hit);
    }
}

void __cdecl Hook_playerInvProcess(Instance* instance)
{
    ::playerInvProcess(instance);
    const LONG hit = InterlockedIncrement(&g_hits[T4_playerInvProcess]);
    if (hit == 1) {
        HookLog("FIRST HIT [playerInvProcess] inst=%p", static_cast<void*>(instance));
    } else {
        CheckMilestone("playerInvProcess", hit);
    }
}

} // namespace

void HooksTier4_Install()
{
    HookLog("--- Installing Tier 4 HUD/Font & PlayerLib Hooks ---");

    struct HookSpec {
        Tier4Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
        const uint8_t* prologue;
        size_t prologueLen;
    };

    const HookSpec specs[T4_COUNT] = {
        { T4_Draw2D_FullRect,                 "Draw2D_FullRect",                 0x004274D0, reinterpret_cast<void*>(&Hook_Draw2D_FullRect),                 kPrologue_Draw2D_FullRect,       sizeof(kPrologue_Draw2D_FullRect) },
        { T4_HUDMeter_DrawRectARGB,           "HUDMeter::DrawRectARGB",          0x00454290, reinterpret_cast<void*>(&Hook_HUDMeter_DrawRectARGB),           kPrologue_HUDMeter_DrawRectARGB, sizeof(kPrologue_HUDMeter_DrawRectARGB) },
        { T4_Font_SetCursor,                  "Font::SetCursor",                 0x00431320, reinterpret_cast<void*>(&Hook_Font_SetCursor),                  kPrologue_Font_TwoArgSetter,     sizeof(kPrologue_Font_TwoArgSetter) },
        { T4_Font_GetCursor,                  "Font::GetCursor",                 0x00431340, reinterpret_cast<void*>(&Hook_Font_GetCursor),                  kPrologue_Font_GetCursor,        sizeof(kPrologue_Font_GetCursor) },
        { T4_Font_SetCursorOffset,            "Font::SetCursorOffset",           0x00431370, reinterpret_cast<void*>(&Hook_Font_SetCursorOffset),            kPrologue_Font_TwoArgSetter,     sizeof(kPrologue_Font_TwoArgSetter) },
        { T4_Font_SetScale,                   "Font::SetScale",                  0x00431510, reinterpret_cast<void*>(&Hook_Font_SetScale),                   kPrologue_Font_TwoArgSetter,     sizeof(kPrologue_Font_TwoArgSetter) },
        { T4_FONT_SetZSortValue,              "FONT_SetZSortValue",              0x004315C0, reinterpret_cast<void*>(&Hook_FONT_SetZSortValue),              kPrologue_FONT_SetZSortValue,    sizeof(kPrologue_FONT_SetZSortValue) },
        { T4_playerUpdateTargetPos,           "playerUpdateTargetPos",           0x005A7920, reinterpret_cast<void*>(&Hook_playerUpdateTargetPos),           kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T4_razProcessIdle,                  "razProcessIdle",                  0x005A80B0, reinterpret_cast<void*>(&Hook_razProcessIdle),                  kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T4_playerDrawCombatLock,            "playerDrawCombatLock",            0x005ABB00, reinterpret_cast<void*>(&Hook_playerDrawCombatLock),            kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T4_PLAYER_UpdateLowerBodyAnimation, "PLAYER_UpdateLowerBodyAnimation", 0x005AF1E0, reinterpret_cast<void*>(&Hook_PLAYER_UpdateLowerBodyAnimation), kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T4_PLAYER_DrawIndicators,           "PLAYER_DrawIndicators",           0x005AFE90, reinterpret_cast<void*>(&Hook_PLAYER_DrawIndicators),           kPrologue_PLAYER_DrawIndicators, sizeof(kPrologue_PLAYER_DrawIndicators) },
        { T4_PLAYER_GetVelocity,              "PLAYER_GetVelocity",              0x005B0690, reinterpret_cast<void*>(&Hook_PLAYER_GetVelocity),              kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
        { T4_playerInvProcess,                "playerInvProcess",                0x005B1600, reinterpret_cast<void*>(&Hook_playerInvProcess),                kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16) },
    };

    int active = 0;
    for (int i = 0; i < T4_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           specs[i].prologue, specs[i].prologueLen)) {
            ++active;
        }
    }
    HookLog("--- Tier 4 Hook Install Complete: %d / %d active ---", active, static_cast<int>(T4_COUNT));
}

void HooksTier4_Remove()
{
    for (int i = 0; i < T4_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier4_LogSummary()
{
    HookLog("=== Tier 4 HUD/Font & PlayerLib Summary ===");
    for (int i = 0; i < T4_COUNT; ++i) {
        HookLog("  %-32s @ 0x%08lX [%s]: %8ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hits[i]));
    }
}
