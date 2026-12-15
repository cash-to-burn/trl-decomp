#include "hooks_tier15_gameplay.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/GameValue.h"
#include "game/List.h"
#include "game/Rewards.h"
#include "game/TimeTrial.h"
#include "game/chronicle.h"
#include "game/stats.h"
#include "game/unlocks.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// game/List.cpp (3)
const uint8_t kPrologue_ListInsert[8] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x08
};
const uint8_t kPrologue_ListDelete[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x08
};
const uint8_t kPrologue_ListGet[7] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x40, 0x04
};

// game/GameValue.cpp (26)
const uint8_t kPrologue_FldArg0PushEsi[5] = {
    0xD9, 0x44, 0x24, 0x04, 0x56
};
const uint8_t kPrologue_FldZero[6] = {
    0xD9, 0x05, 0x8C, 0xE9, 0xF0, 0x00
};
const uint8_t kPrologue_FldArg0FcompZero[10] = {
    0xD9, 0x44, 0x24, 0x04, 0xD8, 0x1D, 0x8C, 0xE9, 0xF0, 0x00
};
const uint8_t kPrologue_SetGameValue[6] = {
    0x8A, 0x44, 0x24, 0x0C, 0x84, 0xC0
};
const uint8_t kPrologue_GetGameValue[11] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x04, 0xC5, 0x10, 0x47, 0xF1, 0x00
};
const uint8_t kPrologue_SetGameTextID[5] = {
    0x66, 0x8B, 0x44, 0x24, 0x08
};
const uint8_t kPrologue_GetGameTextID[12] = {
    0x8B, 0x44, 0x24, 0x04, 0x66, 0x8B, 0x04, 0x45, 0x2C, 0x27, 0x0C, 0x01
};
const uint8_t kPrologue_StartTimeTrialTimer[5] = {
    0x8B, 0x44, 0x24, 0x04, 0x50
};
const uint8_t kPrologue_SaveOptions[7] = {
    0xC6, 0x05, 0x48, 0x27, 0x0C, 0x01, 0x01
};
const uint8_t kPrologue_RevertOptions[6] = {
    0x51, 0xA0, 0x48, 0x27, 0x0C, 0x01
};
const uint8_t kPrologue_LoadOptionsSaved[5] = {
    0xA0, 0x48, 0x27, 0x0C, 0x01
};
const uint8_t kPrologue_SetCompletedGV[6] = {
    0x51, 0xA1, 0x28, 0x48, 0xF1, 0x00
};
const uint8_t kPrologue_UpdateChapterSaveGV[5] = {
    0x51, 0x56, 0x57, 0x33, 0xFF
};
const uint8_t kPrologue_LoadGlobalInfoEdx[6] = {
    0x8B, 0x15, 0x98, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_FldArg0PushEbx[5] = {
    0xD9, 0x44, 0x24, 0x04, 0x53
};

// game/Rewards.cpp (16)
const uint8_t kPrologue_PushEcxLoadGlobalSaveEax[6] = {
    0x51, 0xA1, 0x94, 0xF7, 0x13, 0x01
};
const uint8_t kPrologue_Arg0LoadGlobalSaveEcx[10] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x0D, 0x94, 0xF7, 0x13, 0x01
};
const uint8_t kPrologue_LoadGlobalInfoEcx[6] = {
    0x8B, 0x0D, 0x98, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_RewardRefreshAll[5] = {
    0x51, 0x56, 0x57, 0x6A, 0x00
};
const uint8_t kPrologue_LoadGlobalSaveEdx[6] = {
    0x8B, 0x15, 0x94, 0xF7, 0x13, 0x01
};

// game/stats.cpp (2)
const uint8_t kPrologue_StatsPlayed[7] = {
    0x53, 0x8B, 0x1D, 0x98, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_StatsPlayable[7] = {
    0x56, 0x8B, 0x35, 0x98, 0x09, 0x0C, 0x01
};

// game/unlocks.cpp (7)
const uint8_t kPrologue_UnlockGetPct[13] = {
    0x83, 0xEC, 0x08, 0xF7, 0x05, 0xD0, 0x52, 0x0E, 0x01, 0x00, 0x00, 0x40, 0x00
};
const uint8_t kPrologue_UnlocksGetCount[5] = {
    0x55, 0x56, 0x57, 0x8B, 0xF9
};
const uint8_t kPrologue_UnlocksByTextID[5] = {
    0x8B, 0x51, 0x14, 0x53, 0x56
};
const uint8_t kPrologue_UnlocksByUnlockID[5] = {
    0x53, 0x56, 0x8B, 0x71, 0x14
};
const uint8_t kPrologue_UnlocksCatMaxPct[7] = {
    0x51, 0x53, 0x8B, 0xD9, 0x8B, 0x43, 0x14
};
const uint8_t kPrologue_UnlocksSetupText[5] = {
    0x83, 0xEC, 0x18, 0x33, 0xC0
};
const uint8_t kPrologue_UnlocksRemember[6] = {
    0x53, 0x8B, 0xD9, 0x8B, 0x43, 0x14
};

// game/chronicle.cpp (12) & game/TimeTrial.cpp (1)
const uint8_t kPrologue_ChronSlideShow[7] = {
    0x8B, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x40
};
const uint8_t kPrologue_ChronUpdateInv[6] = {
    0x51, 0x56, 0x6A, 0x00, 0x6A, 0x14
};
const uint8_t kPrologue_ChronSwitchChap[6] = {
    0x51, 0xA1, 0x98, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_ChronSetChapVars[7] = {
    0x53, 0x56, 0x57, 0x6A, 0x00, 0x6A, 0x14
};
const uint8_t kPrologue_ChronResetFlow[5] = {
    0x8B, 0x44, 0x24, 0x04, 0x57
};
const uint8_t kPrologue_ChronSetChapInfo[5] = {
    0x53, 0x8A, 0x5C, 0x24, 0x0C
};
const uint8_t kPrologue_LoadGlobalSaveEax[5] = {
    0xA1, 0x94, 0xF7, 0x13, 0x01
};
const uint8_t kPrologue_ChronMarkCin[7] = {
    0x8B, 0x4C, 0x24, 0x04, 0x83, 0xF9, 0x20
};
const uint8_t kPrologue_ChronGetDark[5] = {
    0xA1, 0x50, 0x57, 0x0E, 0x01
};
const uint8_t kPrologue_LoadGlobalInfoEax[5] = {
    0xA1, 0x98, 0x09, 0x0C, 0x01
};

struct Tier15Entry {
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

enum Tier15Index {
    // List.cpp (3)
    T15_LIST_INSERT = 0,
    T15_LIST_DELETE,
    T15_LIST_GET,
    // GameValue.cpp (26)
    T15_GV_SFX_VOL,
    T15_GV_MUSIC_VOL,
    T15_GV_VOICE_VOL,
    T15_GV_WIDESCREEN,
    T15_GV_CTRL_CFG,
    T15_GV_CAM_INV_X,
    T15_GV_CAM_INV_Y,
    T15_GV_AIM_INV_X,
    T15_GV_AIM_INV_Y,
    T15_GV_PAD_INV_X,
    T15_GV_PAD_INV_Y,
    T15_GV_DIFFICULTY,
    T15_SET_GAME_VALUE,
    T15_GET_GAME_VALUE,
    T15_SET_GAME_TEXT_ID,
    T15_GET_GAME_TEXT_ID,
    T15_START_TT_TIMER_GV,
    T15_SAVE_OPTIONS,
    T15_REVERT_OPTIONS,
    T15_HAVE_OPTIONS_CHANGED,
    T15_HAS_OPTION_CHANGED,
    T15_SET_COMPLETED_GV,
    T15_UPDATE_CHAP_SAVE_GV,
    T15_GV_VIBRATION,
    T15_SET_COSTUME_FROM_CHAP,
    T15_GV_PLAYER_COSTUME,
    // Rewards.cpp (16)
    T15_REW_COLLECT_BRONZE,
    T15_REW_COLLECT_SILVER,
    T15_REW_COLLECT_GOLD,
    T15_REW_LVL_SILVER_COL,
    T15_REW_LVL_GOLD_COL,
    T15_REW_LVL_BRONZE_TOT,
    T15_REW_LVL_SILVER_TOT,
    T15_REW_LVL_GOLD_TOT,
    T15_REW_PLAYED_BRONZE_COL,
    T15_REW_PLAYED_SILVER_COL,
    T15_REW_PLAYED_GOLD_COL,
    T15_REW_PLAYED_BRONZE_TOT,
    T15_REW_PLAYED_SILVER_TOT,
    T15_REW_PLAYED_GOLD_TOT,
    T15_REW_REFRESH_ALL,
    T15_REW_COLLECT,
    // stats.cpp (2)
    T15_STATS_PLAYED_COUNT,
    T15_STATS_PLAYABLE_COUNT,
    // unlocks.cpp (7)
    T15_UNLOCK_GET_PCT,
    T15_UNLOCKS_GET_COUNT,
    T15_UNLOCKS_BY_TEXT_ID,
    T15_UNLOCKS_BY_UNLOCK_ID,
    T15_UNLOCKS_CAT_MAX_PCT,
    T15_UNLOCKS_SETUP_TEXT,
    T15_UNLOCKS_REMEMBER,
    // chronicle.cpp (12)
    T15_CHRON_SLIDESHOW,
    T15_CHRON_UPDATE_INV,
    T15_CHRON_SET_LOADOUT_CHAP,
    T15_CHRON_SWITCH_CHAP,
    T15_CHRON_SET_CHAP_VARS,
    T15_CHRON_RESET_FLOW,
    T15_CHRON_SET_CHAP_INFO,
    T15_CHRON_CHECK_CHAP,
    T15_CHRON_SET_GOAL_POINT,
    T15_CHRON_GET_GOAL_POINT,
    T15_CHRON_MARK_CIN,
    T15_CHRON_GET_DARK,
    // TimeTrial.cpp (1)
    T15_TT_DO_FAIL,
    T15_COUNT
};

extern Tier15Entry g_tier15Hooks[T15_COUNT];

// ============================================================================
// List.cpp detours (3)
// ============================================================================

static void __cdecl Detour_LIST_InsertFunc(NodeType* list, NodeType* node)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_LIST_INSERT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [LIST_InsertFunc]: list=%p node=%p", static_cast<void*>(list), static_cast<void*>(node));
    }
    LogMilestone("LIST_InsertFunc", hit);
    LIST_InsertFunc(list, node);
}

static void __cdecl Detour_LIST_DeleteFunc(NodeType* node)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_LIST_DELETE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [LIST_DeleteFunc]: node=%p", static_cast<void*>(node));
    }
    LogMilestone("LIST_DeleteFunc", hit);
    LIST_DeleteFunc(node);
}

static NodeType* __cdecl Detour_LIST_GetFunc(NodeType* list)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_LIST_GET].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [LIST_GetFunc]: list=%p", static_cast<void*>(list));
    }
    LogMilestone("LIST_GetFunc", hit);
    return LIST_GetFunc(list);
}

// ============================================================================
// GameValue.cpp detours (26)
// ============================================================================

#define DEFINE_GV_APPLY_DETOUR(idx, fn)                                         \
    static void __cdecl Detour_##fn(float value)                                \
    {                                                                           \
        LONG hit = InterlockedIncrement(&g_tier15Hooks[idx].hits);              \
        if (hit == 1) {                                                         \
            HookLog("FIRST HIT [" #fn "]: value=%.3f", static_cast<double>(value)); \
        }                                                                       \
        LogMilestone(#fn, hit);                                                 \
        fn(value);                                                              \
    }

DEFINE_GV_APPLY_DETOUR(T15_GV_SFX_VOL, GVApplySfxVolume)
DEFINE_GV_APPLY_DETOUR(T15_GV_MUSIC_VOL, GVApplyMusicVolume)
DEFINE_GV_APPLY_DETOUR(T15_GV_VOICE_VOL, GVApplyVoiceVolume)
DEFINE_GV_APPLY_DETOUR(T15_GV_WIDESCREEN, GVApplyWidescreen)
DEFINE_GV_APPLY_DETOUR(T15_GV_CTRL_CFG, GVApplyControllerConfig)
DEFINE_GV_APPLY_DETOUR(T15_GV_CAM_INV_X, GVApplyCameraInvertX)
DEFINE_GV_APPLY_DETOUR(T15_GV_CAM_INV_Y, GVApplyCameraInvertY)
DEFINE_GV_APPLY_DETOUR(T15_GV_AIM_INV_X, GVApplyAimInvertX)
DEFINE_GV_APPLY_DETOUR(T15_GV_AIM_INV_Y, GVApplyAimInvertY)
DEFINE_GV_APPLY_DETOUR(T15_GV_PAD_INV_X, GVApplyGamepadInvertX)
DEFINE_GV_APPLY_DETOUR(T15_GV_PAD_INV_Y, GVApplyGamepadInvertY)
DEFINE_GV_APPLY_DETOUR(T15_GV_DIFFICULTY, GVApplyDifficulty)
DEFINE_GV_APPLY_DETOUR(T15_GV_VIBRATION, GVApplyVibration)
DEFINE_GV_APPLY_DETOUR(T15_GV_PLAYER_COSTUME, GVApplyPlayerCostume)

#undef DEFINE_GV_APPLY_DETOUR

static void __cdecl Detour_SetGameValue(GameValueType type, float value, bool callSetter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_SET_GAME_VALUE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [SetGameValue]: type=%d value=%.3f callSetter=%d",
                static_cast<int>(type), static_cast<double>(value), callSetter ? 1 : 0);
    }
    LogMilestone("SetGameValue", hit);
    SetGameValue(type, value, callSetter);
}

static float __cdecl Detour_GetGameValue(GameValueType type)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_GET_GAME_VALUE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [GetGameValue]: type=%d", static_cast<int>(type));
    }
    LogMilestone("GetGameValue", hit);
    return GetGameValue(type);
}

static void __cdecl Detour_SetGameTextID(GameTextIDType type, short textID)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_SET_GAME_TEXT_ID].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [SetGameTextID]: type=%d textID=%d", static_cast<int>(type), static_cast<int>(textID));
    }
    LogMilestone("SetGameTextID", hit);
    SetGameTextID(type, textID);
}

static short __cdecl Detour_GetGameTextID(GameTextIDType type)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_GET_GAME_TEXT_ID].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [GetGameTextID]: type=%d", static_cast<int>(type));
    }
    LogMilestone("GetGameTextID", hit);
    return GetGameTextID(type);
}

static void __cdecl Detour_StartTimeTrialTimerGameValue(float value)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_START_TT_TIMER_GV].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [StartTimeTrialTimerGameValue]: value=%.3f", static_cast<double>(value));
    }
    LogMilestone("StartTimeTrialTimerGameValue", hit);
    StartTimeTrialTimerGameValue(value);
}

static void __cdecl Detour_SaveOptions()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_SAVE_OPTIONS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [SaveOptions]");
    }
    LogMilestone("SaveOptions", hit);
    SaveOptions();
}

static void __cdecl Detour_RevertOptions()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REVERT_OPTIONS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [RevertOptions]");
    }
    LogMilestone("RevertOptions", hit);
    RevertOptions();
}

static bool __cdecl Detour_HaveOptionsChanged(int unused)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_HAVE_OPTIONS_CHANGED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [HaveOptionsChanged]");
    }
    LogMilestone("HaveOptionsChanged", hit);
    return HaveOptionsChanged(unused);
}

static bool __cdecl Detour_HasOptionChanged(GameValueType type)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_HAS_OPTION_CHANGED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [HasOptionChanged]: type=%d", static_cast<int>(type));
    }
    LogMilestone("HasOptionChanged", hit);
    return HasOptionChanged(type);
}

static void __cdecl Detour_SetCompletedGameValues()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_SET_COMPLETED_GV].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [SetCompletedGameValues]");
    }
    LogMilestone("SetCompletedGameValues", hit);
    SetCompletedGameValues();
}

static void __cdecl Detour_UpdateChapterSaveGameValues()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UPDATE_CHAP_SAVE_GV].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UpdateChapterSaveGameValues]");
    }
    LogMilestone("UpdateChapterSaveGameValues", hit);
    UpdateChapterSaveGameValues();
}

static void __cdecl Detour_SetCostumeValueFromChapter(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_SET_COSTUME_FROM_CHAP].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [SetCostumeValueFromChapter]: chapter=%d", chapter);
    }
    LogMilestone("SetCostumeValueFromChapter", hit);
    SetCostumeValueFromChapter(chapter);
}

// ============================================================================
// Rewards.cpp detours (16)
// ============================================================================

static void __cdecl Detour_Reward_CollectBronze()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_COLLECT_BRONZE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_CollectBronze]");
    }
    LogMilestone("Reward_CollectBronze", hit);
    Reward_CollectBronze();
}

static void __cdecl Detour_Reward_CollectSilver()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_COLLECT_SILVER].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_CollectSilver]");
    }
    LogMilestone("Reward_CollectSilver", hit);
    Reward_CollectSilver();
}

static void __cdecl Detour_Reward_CollectGold()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_COLLECT_GOLD].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_CollectGold]");
    }
    LogMilestone("Reward_CollectGold", hit);
    Reward_CollectGold();
}

static int __cdecl Detour_Reward_GetLevelSilverCollected(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_LVL_SILVER_COL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetLevelSilverCollected]: chapter=%d", chapter);
    }
    LogMilestone("Reward_GetLevelSilverCollected", hit);
    return Reward_GetLevelSilverCollected(chapter);
}

static int __cdecl Detour_Reward_GetLevelGoldCollected(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_LVL_GOLD_COL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetLevelGoldCollected]: chapter=%d", chapter);
    }
    LogMilestone("Reward_GetLevelGoldCollected", hit);
    return Reward_GetLevelGoldCollected(chapter);
}

static int __cdecl Detour_Reward_GetLevelBronzeTotal(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_LVL_BRONZE_TOT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetLevelBronzeTotal]: chapter=%d", chapter);
    }
    LogMilestone("Reward_GetLevelBronzeTotal", hit);
    return Reward_GetLevelBronzeTotal(chapter);
}

static int __cdecl Detour_Reward_GetLevelSilverTotal(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_LVL_SILVER_TOT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetLevelSilverTotal]: chapter=%d", chapter);
    }
    LogMilestone("Reward_GetLevelSilverTotal", hit);
    return Reward_GetLevelSilverTotal(chapter);
}

static int __cdecl Detour_Reward_GetLevelGoldTotal(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_LVL_GOLD_TOT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetLevelGoldTotal]: chapter=%d", chapter);
    }
    LogMilestone("Reward_GetLevelGoldTotal", hit);
    return Reward_GetLevelGoldTotal(chapter);
}

static int __cdecl Detour_Reward_GetPlayedBronzeCollected()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_PLAYED_BRONZE_COL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetPlayedBronzeCollected]");
    }
    LogMilestone("Reward_GetPlayedBronzeCollected", hit);
    return Reward_GetPlayedBronzeCollected();
}

static int __cdecl Detour_Reward_GetPlayedSilverCollected()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_PLAYED_SILVER_COL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetPlayedSilverCollected]");
    }
    LogMilestone("Reward_GetPlayedSilverCollected", hit);
    return Reward_GetPlayedSilverCollected();
}

static int __cdecl Detour_Reward_GetPlayedGoldCollected()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_PLAYED_GOLD_COL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetPlayedGoldCollected]");
    }
    LogMilestone("Reward_GetPlayedGoldCollected", hit);
    return Reward_GetPlayedGoldCollected();
}

static int __cdecl Detour_Reward_GetPlayedTotalBronze()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_PLAYED_BRONZE_TOT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetPlayedTotalBronze]");
    }
    LogMilestone("Reward_GetPlayedTotalBronze", hit);
    return Reward_GetPlayedTotalBronze();
}

static int __cdecl Detour_Reward_GetPlayedTotalSilver()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_PLAYED_SILVER_TOT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetPlayedTotalSilver]");
    }
    LogMilestone("Reward_GetPlayedTotalSilver", hit);
    return Reward_GetPlayedTotalSilver();
}

static int __cdecl Detour_Reward_GetPlayedTotalGold()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_PLAYED_GOLD_TOT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_GetPlayedTotalGold]");
    }
    LogMilestone("Reward_GetPlayedTotalGold", hit);
    return Reward_GetPlayedTotalGold();
}

static void __cdecl Detour_Reward_RefreshAllGameValues(bool onlyGlobal)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_REFRESH_ALL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_RefreshAllGameValues]: onlyGlobal=%d", onlyGlobal ? 1 : 0);
    }
    LogMilestone("Reward_RefreshAllGameValues", hit);
    Reward_RefreshAllGameValues(onlyGlobal);
}

static void __cdecl Detour_Reward_Collect(Instance* instance)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_REW_COLLECT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [Reward_Collect]: instance=%p", static_cast<void*>(instance));
    }
    LogMilestone("Reward_Collect", hit);
    Reward_Collect(instance);
}

// ============================================================================
// stats.cpp detours (2)
// ============================================================================

static int __cdecl Detour_STATS_PlayedChapterCount()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_STATS_PLAYED_COUNT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [STATS_PlayedChapterCount]");
    }
    LogMilestone("STATS_PlayedChapterCount", hit);
    return STATS_PlayedChapterCount();
}

static int __cdecl Detour_STATS_PlayableChapterCount()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_STATS_PLAYABLE_COUNT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [STATS_PlayableChapterCount]");
    }
    LogMilestone("STATS_PlayableChapterCount", hit);
    return STATS_PlayableChapterCount();
}

// ============================================================================
// unlocks.cpp detours (7)
// ============================================================================

static float __thiscall Detour_UnlockItem_GetPercentUnlocked(UnlockItem* self)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCK_GET_PCT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlockItem::GetPercentUnlocked]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("UnlockItem::GetPercentUnlocked", hit);
    return self->GetPercentUnlocked();
}

static int __thiscall Detour_UnlocksTable_GetUnlockedCount(UnlocksTable* self)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCKS_GET_COUNT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlocksTable::GetUnlockedCount]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("UnlocksTable::GetUnlockedCount", hit);
    return self->GetUnlockedCount();
}

static bool __thiscall Detour_UnlocksTable_IsUnlockedByTextID(UnlocksTable* self, int16_t textID)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCKS_BY_TEXT_ID].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlocksTable::IsUnlockedByTextID]: textID=%d", static_cast<int>(textID));
    }
    LogMilestone("UnlocksTable::IsUnlockedByTextID", hit);
    return self->IsUnlockedByTextID(textID);
}

static bool __thiscall Detour_UnlocksTable_IsUnlockedByUnlockID(UnlocksTable* self, GameUnlockID unlockID)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCKS_BY_UNLOCK_ID].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlocksTable::IsUnlockedByUnlockID]: unlockID=%d", static_cast<int>(unlockID));
    }
    LogMilestone("UnlocksTable::IsUnlockedByUnlockID", hit);
    return self->IsUnlockedByUnlockID(unlockID);
}

static float __thiscall Detour_UnlocksTable_GetCatagoryMaxPercentToUnlock(UnlocksTable* self, UnlockCatagory catagory)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCKS_CAT_MAX_PCT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlocksTable::GetCatagoryMaxPercentToUnlock]: cat=%d", static_cast<int>(catagory));
    }
    LogMilestone("UnlocksTable::GetCatagoryMaxPercentToUnlock", hit);
    return self->GetCatagoryMaxPercentToUnlock(catagory);
}

static bool __thiscall Detour_UnlocksTable_SetupLevelCompleteUnlocksText(UnlocksTable* self, bool& hasUnlockedCostume)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCKS_SETUP_TEXT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlocksTable::SetupLevelCompleteUnlocksText]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("UnlocksTable::SetupLevelCompleteUnlocksText", hit);
    return self->SetupLevelCompleteUnlocksText(hasUnlockedCostume);
}

static void __thiscall Detour_UnlocksTable_RememberUnlockedStatus(UnlocksTable* self)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_UNLOCKS_REMEMBER].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UnlocksTable::RememberUnlockedStatus]: self=%p", static_cast<void*>(self));
    }
    LogMilestone("UnlocksTable::RememberUnlockedStatus", hit);
    self->RememberUnlockedStatus();
}

// ============================================================================
// chronicle.cpp detours (12) & TimeTrial.cpp (1)
// ============================================================================

static void __cdecl Detour_CHRONICLE_SlideShow(const char* name, UIScreen* screen)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_SLIDESHOW].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_SlideShow]: name=%s", name ? name : "(null)");
    }
    LogMilestone("CHRONICLE_SlideShow", hit);
    CHRONICLE_SlideShow(name, screen);
}

static void __cdecl Detour_CHRONICLE_UpdatePlayerInventory()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_UPDATE_INV].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_UpdatePlayerInventory]");
    }
    LogMilestone("CHRONICLE_UpdatePlayerInventory", hit);
    CHRONICLE_UpdatePlayerInventory();
}

static void __cdecl Detour_CHRONICLE_SetLoadoutChapter(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_SET_LOADOUT_CHAP].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_SetLoadoutChapter]: chapter=%d", chapter);
    }
    LogMilestone("CHRONICLE_SetLoadoutChapter", hit);
    CHRONICLE_SetLoadoutChapter(chapter);
}

static void __cdecl Detour_CHRONICLE_SwitchChapter(char* chapterName)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_SWITCH_CHAP].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_SwitchChapter]: name=%s", chapterName ? chapterName : "(null)");
    }
    LogMilestone("CHRONICLE_SwitchChapter", hit);
    CHRONICLE_SwitchChapter(chapterName);
}

static void __cdecl Detour_CHRONICLE_SetChapterVars(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_SET_CHAP_VARS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_SetChapterVars]: chapter=%d", chapter);
    }
    LogMilestone("CHRONICLE_SetChapterVars", hit);
    CHRONICLE_SetChapterVars(chapter);
}

static void __cdecl Detour_CHRONICLE_ResetFlowInfo(int chapter)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_RESET_FLOW].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_ResetFlowInfo]: chapter=%d", chapter);
    }
    LogMilestone("CHRONICLE_ResetFlowInfo", hit);
    CHRONICLE_ResetFlowInfo(chapter);
}

static void __cdecl Detour_CHRONICLE_SetChapterInfo(int chapter, bool restart)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_SET_CHAP_INFO].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_SetChapterInfo]: chapter=%d restart=%d", chapter, restart ? 1 : 0);
    }
    LogMilestone("CHRONICLE_SetChapterInfo", hit);
    CHRONICLE_SetChapterInfo(chapter, restart);
}

static int __cdecl Detour_CHRONICLE_CheckChapter(char* name)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_CHECK_CHAP].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_CheckChapter]: name=%s", name ? name : "(null)");
    }
    LogMilestone("CHRONICLE_CheckChapter", hit);
    return CHRONICLE_CheckChapter(name);
}

static void __cdecl Detour_CHRONICLE_SetGoalPoint(int goalPoint)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_SET_GOAL_POINT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_SetGoalPoint]: goalPoint=%d", goalPoint);
    }
    LogMilestone("CHRONICLE_SetGoalPoint", hit);
    CHRONICLE_SetGoalPoint(goalPoint);
}

static int __cdecl Detour_CHRONICLE_GetGoalPoint()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_GET_GOAL_POINT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_GetGoalPoint]");
    }
    LogMilestone("CHRONICLE_GetGoalPoint", hit);
    return CHRONICLE_GetGoalPoint();
}

static void __cdecl Detour_CHRONICLE_MarkCinematicViewed(unsigned int chronicleIndex)
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_MARK_CIN].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_MarkCinematicViewed]: idx=%u", chronicleIndex);
    }
    LogMilestone("CHRONICLE_MarkCinematicViewed", hit);
    CHRONICLE_MarkCinematicViewed(chronicleIndex);
}

static int __cdecl Detour_CHRONICLE_GetCurrentDarkChronicle()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_CHRON_GET_DARK].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [CHRONICLE_GetCurrentDarkChronicle]");
    }
    LogMilestone("CHRONICLE_GetCurrentDarkChronicle", hit);
    return CHRONICLE_GetCurrentDarkChronicle();
}

static void __cdecl Detour_TimeTrial_DoFail()
{
    LONG hit = InterlockedIncrement(&g_tier15Hooks[T15_TT_DO_FAIL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [TimeTrial_DoFail]");
    }
    LogMilestone("TimeTrial_DoFail", hit);
    TimeTrial_DoFail();
}

Tier15Entry g_tier15Hooks[T15_COUNT] = {
    // List.cpp (3)
    { "LIST_InsertFunc",                             0x0045B990, reinterpret_cast<void*>(&Detour_LIST_InsertFunc),                             kPrologue_ListInsert,             sizeof(kPrologue_ListInsert),             {}, 0 },
    { "LIST_DeleteFunc",                             0x0045B9B0, reinterpret_cast<void*>(&Detour_LIST_DeleteFunc),                             kPrologue_ListDelete,             sizeof(kPrologue_ListDelete),             {}, 0 },
    { "LIST_GetFunc",                                0x0045BA00, reinterpret_cast<void*>(&Detour_LIST_GetFunc),                                kPrologue_ListGet,                sizeof(kPrologue_ListGet),                {}, 0 },
    // GameValue.cpp (26)
    { "GVApplySfxVolume",                            0x004521B0, reinterpret_cast<void*>(&Detour_GVApplySfxVolume),                            kPrologue_FldArg0PushEsi,         sizeof(kPrologue_FldArg0PushEsi),         {}, 0 },
    { "GVApplyMusicVolume",                          0x004521E0, reinterpret_cast<void*>(&Detour_GVApplyMusicVolume),                          kPrologue_FldArg0PushEsi,         sizeof(kPrologue_FldArg0PushEsi),         {}, 0 },
    { "GVApplyVoiceVolume",                          0x00452210, reinterpret_cast<void*>(&Detour_GVApplyVoiceVolume),                          kPrologue_FldArg0PushEsi,         sizeof(kPrologue_FldArg0PushEsi),         {}, 0 },
    { "GVApplyWidescreen",                           0x00452240, reinterpret_cast<void*>(&Detour_GVApplyWidescreen),                           kPrologue_FldZero,                sizeof(kPrologue_FldZero),                {}, 0 },
    { "GVApplyControllerConfig",                     0x004522C0, reinterpret_cast<void*>(&Detour_GVApplyControllerConfig),                     kPrologue_FldArg0PushEsi,         sizeof(kPrologue_FldArg0PushEsi),         {}, 0 },
    { "GVApplyCameraInvertX",                        0x00452320, reinterpret_cast<void*>(&Detour_GVApplyCameraInvertX),                        kPrologue_FldArg0FcompZero,       sizeof(kPrologue_FldArg0FcompZero),       {}, 0 },
    { "GVApplyCameraInvertY",                        0x00452360, reinterpret_cast<void*>(&Detour_GVApplyCameraInvertY),                        kPrologue_FldArg0FcompZero,       sizeof(kPrologue_FldArg0FcompZero),       {}, 0 },
    { "GVApplyAimInvertX",                           0x004523A0, reinterpret_cast<void*>(&Detour_GVApplyAimInvertX),                           kPrologue_FldArg0FcompZero,       sizeof(kPrologue_FldArg0FcompZero),       {}, 0 },
    { "GVApplyAimInvertY",                           0x004523E0, reinterpret_cast<void*>(&Detour_GVApplyAimInvertY),                           kPrologue_FldArg0FcompZero,       sizeof(kPrologue_FldArg0FcompZero),       {}, 0 },
    { "GVApplyGamepadInvertX",                       0x00452470, reinterpret_cast<void*>(&Detour_GVApplyGamepadInvertX),                       kPrologue_FldZero,                sizeof(kPrologue_FldZero),                {}, 0 },
    { "GVApplyGamepadInvertY",                       0x004524B0, reinterpret_cast<void*>(&Detour_GVApplyGamepadInvertY),                       kPrologue_FldZero,                sizeof(kPrologue_FldZero),                {}, 0 },
    { "GVApplyDifficulty",                           0x00452520, reinterpret_cast<void*>(&Detour_GVApplyDifficulty),                           kPrologue_FldArg0PushEsi,         sizeof(kPrologue_FldArg0PushEsi),         {}, 0 },
    { "SetGameValue",                                0x00452570, reinterpret_cast<void*>(&Detour_SetGameValue),                                kPrologue_SetGameValue,           sizeof(kPrologue_SetGameValue),           {}, 0 },
    { "GetGameValue",                                0x004525B0, reinterpret_cast<void*>(&Detour_GetGameValue),                                kPrologue_GetGameValue,           sizeof(kPrologue_GetGameValue),           {}, 0 },
    { "SetGameTextID",                               0x004525C0, reinterpret_cast<void*>(&Detour_SetGameTextID),                               kPrologue_SetGameTextID,          sizeof(kPrologue_SetGameTextID),          {}, 0 },
    { "GetGameTextID",                               0x004525E0, reinterpret_cast<void*>(&Detour_GetGameTextID),                               kPrologue_GetGameTextID,          sizeof(kPrologue_GetGameTextID),          {}, 0 },
    { "StartTimeTrialTimerGameValue",                0x004525F0, reinterpret_cast<void*>(&Detour_StartTimeTrialTimerGameValue),                kPrologue_StartTimeTrialTimer,    sizeof(kPrologue_StartTimeTrialTimer),    {}, 0 },
    { "SaveOptions",                                 0x00452620, reinterpret_cast<void*>(&Detour_SaveOptions),                                 kPrologue_SaveOptions,            sizeof(kPrologue_SaveOptions),            {}, 0 },
    { "RevertOptions",                               0x00452650, reinterpret_cast<void*>(&Detour_RevertOptions),                               kPrologue_RevertOptions,          sizeof(kPrologue_RevertOptions),          {}, 0 },
    { "HaveOptionsChanged",                          0x004526C0, reinterpret_cast<void*>(&Detour_HaveOptionsChanged),                          kPrologue_LoadOptionsSaved,       sizeof(kPrologue_LoadOptionsSaved),       {}, 0 },
    { "HasOptionChanged",                            0x00452700, reinterpret_cast<void*>(&Detour_HasOptionChanged),                            kPrologue_LoadOptionsSaved,       sizeof(kPrologue_LoadOptionsSaved),       {}, 0 },
    { "SetCompletedGameValues",                      0x00452740, reinterpret_cast<void*>(&Detour_SetCompletedGameValues),                      kPrologue_SetCompletedGV,         sizeof(kPrologue_SetCompletedGV),         {}, 0 },
    { "UpdateChapterSaveGameValues",                 0x00452830, reinterpret_cast<void*>(&Detour_UpdateChapterSaveGameValues),                 kPrologue_UpdateChapterSaveGV,    sizeof(kPrologue_UpdateChapterSaveGV),    {}, 0 },
    { "GVApplyVibration",                            0x004528D0, reinterpret_cast<void*>(&Detour_GVApplyVibration),                            kPrologue_FldZero,                sizeof(kPrologue_FldZero),                {}, 0 },
    { "SetCostumeValueFromChapter",                  0x00452940, reinterpret_cast<void*>(&Detour_SetCostumeValueFromChapter),                  kPrologue_LoadGlobalInfoEdx,      sizeof(kPrologue_LoadGlobalInfoEdx),      {}, 0 },
    { "GVApplyPlayerCostume",                        0x00452D90, reinterpret_cast<void*>(&Detour_GVApplyPlayerCostume),                        kPrologue_FldArg0PushEbx,         sizeof(kPrologue_FldArg0PushEbx),         {}, 0 },
    // Rewards.cpp (16)
    { "Reward_CollectBronze",                        0x00464A10, reinterpret_cast<void*>(&Detour_Reward_CollectBronze),                        kPrologue_PushEcxLoadGlobalSaveEax, sizeof(kPrologue_PushEcxLoadGlobalSaveEax), {}, 0 },
    { "Reward_CollectSilver",                        0x00464A90, reinterpret_cast<void*>(&Detour_Reward_CollectSilver),                        kPrologue_PushEcxLoadGlobalSaveEax, sizeof(kPrologue_PushEcxLoadGlobalSaveEax), {}, 0 },
    { "Reward_CollectGold",                          0x00464B20, reinterpret_cast<void*>(&Detour_Reward_CollectGold),                          kPrologue_PushEcxLoadGlobalSaveEax, sizeof(kPrologue_PushEcxLoadGlobalSaveEax), {}, 0 },
    { "Reward_GetLevelSilverCollected",              0x00464BD0, reinterpret_cast<void*>(&Detour_Reward_GetLevelSilverCollected),              kPrologue_Arg0LoadGlobalSaveEcx,  sizeof(kPrologue_Arg0LoadGlobalSaveEcx),  {}, 0 },
    { "Reward_GetLevelGoldCollected",                0x00464BF0, reinterpret_cast<void*>(&Detour_Reward_GetLevelGoldCollected),                kPrologue_Arg0LoadGlobalSaveEcx,  sizeof(kPrologue_Arg0LoadGlobalSaveEcx),  {}, 0 },
    { "Reward_GetLevelBronzeTotal",                  0x00464C10, reinterpret_cast<void*>(&Detour_Reward_GetLevelBronzeTotal),                  kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetLevelSilverTotal",                  0x00464C30, reinterpret_cast<void*>(&Detour_Reward_GetLevelSilverTotal),                  kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetLevelGoldTotal",                    0x00464C50, reinterpret_cast<void*>(&Detour_Reward_GetLevelGoldTotal),                    kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetPlayedBronzeCollected",             0x00464C70, reinterpret_cast<void*>(&Detour_Reward_GetPlayedBronzeCollected),             kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetPlayedSilverCollected",             0x00464CC0, reinterpret_cast<void*>(&Detour_Reward_GetPlayedSilverCollected),             kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetPlayedGoldCollected",               0x00464D10, reinterpret_cast<void*>(&Detour_Reward_GetPlayedGoldCollected),               kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetPlayedTotalBronze",                 0x00464D60, reinterpret_cast<void*>(&Detour_Reward_GetPlayedTotalBronze),                 kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetPlayedTotalSilver",                 0x00464DB0, reinterpret_cast<void*>(&Detour_Reward_GetPlayedTotalSilver),                 kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_GetPlayedTotalGold",                   0x00464E00, reinterpret_cast<void*>(&Detour_Reward_GetPlayedTotalGold),                   kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "Reward_RefreshAllGameValues",                 0x00464E50, reinterpret_cast<void*>(&Detour_Reward_RefreshAllGameValues),                 kPrologue_RewardRefreshAll,       sizeof(kPrologue_RewardRefreshAll),       {}, 0 },
    { "Reward_Collect",                              0x00465150, reinterpret_cast<void*>(&Detour_Reward_Collect),                              kPrologue_LoadGlobalSaveEdx,      sizeof(kPrologue_LoadGlobalSaveEdx),      {}, 0 },
    // stats.cpp (2)
    { "STATS_PlayedChapterCount",                    0x0046AC90, reinterpret_cast<void*>(&Detour_STATS_PlayedChapterCount),                    kPrologue_StatsPlayed,            sizeof(kPrologue_StatsPlayed),            {}, 0 },
    { "STATS_PlayableChapterCount",                  0x0046AD00, reinterpret_cast<void*>(&Detour_STATS_PlayableChapterCount),                  kPrologue_StatsPlayable,          sizeof(kPrologue_StatsPlayable),          {}, 0 },
    // unlocks.cpp (7)
    { "UnlockItem::GetPercentUnlocked",              0x0046E4C0, reinterpret_cast<void*>(&Detour_UnlockItem_GetPercentUnlocked),               kPrologue_UnlockGetPct,           sizeof(kPrologue_UnlockGetPct),           {}, 0 },
    { "UnlocksTable::GetUnlockedCount",              0x0046E6C0, reinterpret_cast<void*>(&Detour_UnlocksTable_GetUnlockedCount),               kPrologue_UnlocksGetCount,        sizeof(kPrologue_UnlocksGetCount),        {}, 0 },
    { "UnlocksTable::IsUnlockedByTextID",            0x0046E700, reinterpret_cast<void*>(&Detour_UnlocksTable_IsUnlockedByTextID),             kPrologue_UnlocksByTextID,        sizeof(kPrologue_UnlocksByTextID),        {}, 0 },
    { "UnlocksTable::IsUnlockedByUnlockID",          0x0046E750, reinterpret_cast<void*>(&Detour_UnlocksTable_IsUnlockedByUnlockID),           kPrologue_UnlocksByUnlockID,      sizeof(kPrologue_UnlocksByUnlockID),      {}, 0 },
    { "UnlocksTable::GetCatagoryMaxPercentToUnlock", 0x0046E790, reinterpret_cast<void*>(&Detour_UnlocksTable_GetCatagoryMaxPercentToUnlock),  kPrologue_UnlocksCatMaxPct,       sizeof(kPrologue_UnlocksCatMaxPct),       {}, 0 },
    { "UnlocksTable::SetupLevelCompleteUnlocksText", 0x0046E800, reinterpret_cast<void*>(&Detour_UnlocksTable_SetupLevelCompleteUnlocksText),  kPrologue_UnlocksSetupText,       sizeof(kPrologue_UnlocksSetupText),       {}, 0 },
    { "UnlocksTable::RememberUnlockedStatus",        0x0046E910, reinterpret_cast<void*>(&Detour_UnlocksTable_RememberUnlockedStatus),         kPrologue_UnlocksRemember,        sizeof(kPrologue_UnlocksRemember),        {}, 0 },
    // chronicle.cpp (12)
    { "CHRONICLE_SlideShow",                         0x004207B0, reinterpret_cast<void*>(&Detour_CHRONICLE_SlideShow),                         kPrologue_ChronSlideShow,         sizeof(kPrologue_ChronSlideShow),         {}, 0 },
    { "CHRONICLE_UpdatePlayerInventory",             0x004208D0, reinterpret_cast<void*>(&Detour_CHRONICLE_UpdatePlayerInventory),             kPrologue_ChronUpdateInv,         sizeof(kPrologue_ChronUpdateInv),         {}, 0 },
    { "CHRONICLE_SetLoadoutChapter",                 0x00420AD0, reinterpret_cast<void*>(&Detour_CHRONICLE_SetLoadoutChapter),                 kPrologue_LoadGlobalInfoEcx,      sizeof(kPrologue_LoadGlobalInfoEcx),      {}, 0 },
    { "CHRONICLE_SwitchChapter",                     0x00420AF0, reinterpret_cast<void*>(&Detour_CHRONICLE_SwitchChapter),                     kPrologue_ChronSwitchChap,        sizeof(kPrologue_ChronSwitchChap),        {}, 0 },
    { "CHRONICLE_SetChapterVars",                    0x00420BF0, reinterpret_cast<void*>(&Detour_CHRONICLE_SetChapterVars),                    kPrologue_ChronSetChapVars,       sizeof(kPrologue_ChronSetChapVars),       {}, 0 },
    { "CHRONICLE_ResetFlowInfo",                     0x00420DE0, reinterpret_cast<void*>(&Detour_CHRONICLE_ResetFlowInfo),                     kPrologue_ChronResetFlow,         sizeof(kPrologue_ChronResetFlow),         {}, 0 },
    { "CHRONICLE_SetChapterInfo",                    0x00420E60, reinterpret_cast<void*>(&Detour_CHRONICLE_SetChapterInfo),                    kPrologue_ChronSetChapInfo,       sizeof(kPrologue_ChronSetChapInfo),       {}, 0 },
    { "CHRONICLE_CheckChapter",                      0x00420EF0, reinterpret_cast<void*>(&Detour_CHRONICLE_CheckChapter),                      kPrologue_LoadGlobalSaveEax,      sizeof(kPrologue_LoadGlobalSaveEax),      {}, 0 },
    { "CHRONICLE_SetGoalPoint",                      0x00420F20, reinterpret_cast<void*>(&Detour_CHRONICLE_SetGoalPoint),                      kPrologue_Arg0LoadGlobalSaveEcx,  sizeof(kPrologue_Arg0LoadGlobalSaveEcx),  {}, 0 },
    { "CHRONICLE_GetGoalPoint",                      0x00420F40, reinterpret_cast<void*>(&Detour_CHRONICLE_GetGoalPoint),                      kPrologue_LoadGlobalSaveEax,      sizeof(kPrologue_LoadGlobalSaveEax),      {}, 0 },
    { "CHRONICLE_MarkCinematicViewed",               0x00420F50, reinterpret_cast<void*>(&Detour_CHRONICLE_MarkCinematicViewed),               kPrologue_ChronMarkCin,           sizeof(kPrologue_ChronMarkCin),           {}, 0 },
    { "CHRONICLE_GetCurrentDarkChronicle",           0x00420F80, reinterpret_cast<void*>(&Detour_CHRONICLE_GetCurrentDarkChronicle),           kPrologue_ChronGetDark,           sizeof(kPrologue_ChronGetDark),           {}, 0 },
    // TimeTrial.cpp (1)
    { "TimeTrial_DoFail",                            0x0046E180, reinterpret_cast<void*>(&Detour_TimeTrial_DoFail),                            kPrologue_LoadGlobalInfoEax,      sizeof(kPrologue_LoadGlobalInfoEax),      {}, 0 },
};

} // namespace

void HooksTier15_Install()
{
    HookLog("--- Installing Tier 15 Core Gameplay Systems (List/GameValue/Rewards/Stats/Unlocks/Chronicle/TimeTrial) Hooks ---");
    int installed = 0;
    for (int i = 0; i < T15_COUNT; ++i) {
        Tier15Entry& e = g_tier15Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 15 Hook Install Complete: %d / %d active ---", installed, T15_COUNT);
}

void HooksTier15_Remove()
{
    for (int i = T15_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier15Hooks[i].hook);
    }
}

void HooksTier15_LogSummary()
{
    HookLog("=== Tier 15 Core Gameplay Systems Summary ===");
    for (int i = 0; i < T15_COUNT; ++i) {
        const Tier15Entry& e = g_tier15Hooks[i];
        HookLog("  %-46s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
