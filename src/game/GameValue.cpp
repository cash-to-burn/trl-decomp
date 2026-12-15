#include "game/GameValue.h"

#include "game/Save/SaveInfo.h"
#include "game/globalinfo.h"
#include "game/pc/pclocals.h"
#include <cstdint>

namespace {

// External sound, input, display, and menu helpers referenced by GameValue setters
// 0x005c92f0 (PDB: 0x005cb9c0 / ?SOUND_SetSfxVolume@@YAXH@Z)
inline void SOUND_SetSfxVolume(int vol)
{
    reinterpret_cast<void (*)(int)>(0x005c92f0)(vol);
}

// 0x005c9270 (PDB: 0x005cb940 / ?SOUND_SetMusicVolume@@YAXH@Z)
inline void SOUND_SetMusicVolume(int vol)
{
    reinterpret_cast<void (*)(int)>(0x005c9270)(vol);
}

// 0x005c9370 (PDB: 0x005cba40 / ?SOUND_SetSpeechVolume@@YAXH@Z)
inline void SOUND_SetSpeechVolume(int vol)
{
    reinterpret_cast<void (*)(int)>(0x005c9370)(vol);
}

// 0x0040c690 (PDB: 0x0040ce50 / ?RenderG2_SetWideScreen@@YAX_N@Z)
inline void RenderG2_SetWideScreen(bool widescreen)
{
    reinterpret_cast<void (*)(bool)>(0x0040c690)(widescreen);
}

// 0x00404ff0 (PDB: 0x00405070 / ?GAMEWINDOW_ApplyCurrentGameValues@@YAXXZ)
inline void GAMEWINDOW_ApplyCurrentGameValues()
{
    reinterpret_cast<void (*)()>(0x00404ff0)();
}

// 0x004e0420 (PDB: 0x004e1f50 / ?INPUT_IsDoneInit@@YA_NXZ)
inline bool INPUT_IsDoneInit()
{
    return reinterpret_cast<bool (*)()>(0x004e0420)();
}

// 0x004e0530 (PDB: 0x004e2060 / ?INPUT_SetConfig@@YAXH@Z)
inline void INPUT_SetConfig(int config)
{
    reinterpret_cast<void (*)(int)>(0x004e0530)(config);
}

// 0x004e12e0 (PDB: 0x004e2e10 / ?InvertAxis@InputRemapDevice@@QAEXH_N@Z)
inline void InputRemapDevice_InvertAxis(void* device, int axis, bool inverted)
{
    using Fn = void(__thiscall*)(void*, int, bool);
    reinterpret_cast<Fn>(0x004e12e0)(device, axis, inverted);
}

// 0x0054fae0 (PDB: 0x00551ae0 / ?PADSHOCK_EnableVibration@@YAXXZ)
inline void PADSHOCK_EnableVibration()
{
    reinterpret_cast<void (*)()>(0x0054fae0)();
}

// 0x0054fb00 (PDB: 0x00551b00 / ?PADSHOCK_DisableVibration@@YAXXZ)
inline void PADSHOCK_DisableVibration()
{
    reinterpret_cast<void (*)()>(0x0054fb00)();
}

// 0x0054fb90 (PDB: 0x00551b90 / ?PADSHOCK_Shock1@@YAXHH@Z)
inline void PADSHOCK_Shock1(int time, int volume)
{
    reinterpret_cast<void (*)(int, int)>(0x0054fb90)(time, volume);
}

// 0x004e5d00: Menu condition dispatch table lookup (condition 0x14 = IsMansionChapter)
using MenuConditionFn = bool (*)(void*);
inline MenuConditionFn GetMenuConditionFn(int conditionId)
{
    return reinterpret_cast<MenuConditionFn (*)(int)>(0x004e5d00)(conditionId);
}

constexpr int kSavedOptionCount = 33;

#ifdef TRL_USE_RETAIL_GLOBALS
inline GameValueEntry* GetGameValueTable()
{
    return reinterpret_cast<GameValueEntry*>(0x00f14710u);
}
#define s_gameValueTable GetGameValueTable()
#define sSavedOptions (reinterpret_cast<float*>(0x010c26a8u))
#define s_gameTextIDs (reinterpret_cast<int16_t*>(0x010c272cu))
#define g_timeTrialDisplaySeconds (*reinterpret_cast<float*>(0x010c2744u))
#define sOptionsSaved (*reinterpret_cast<bool*>(0x010c2748u))
#define g_pcContrast (*reinterpret_cast<int*>(0x00f12710u))
#define g_pcBrightness (*reinterpret_cast<int*>(0x00f48a48u))
#define g_pcMouseSensitivityInt (*reinterpret_cast<int*>(0x00f11c8cu))
#define g_pcMouseSensitivityScale (*reinterpret_cast<float*>(0x00f12730u))
#define s_currentCostumeObjectID (*reinterpret_cast<int*>(0x010e56e4u))
#else
struct GameValueTableInit {
    GameValueEntry entries[kGameValueCount];

    GameValueTableInit()
    {
        for (int i = 0; i < kGameValueCount; ++i) {
            entries[i].value = 0.0f;
            entries[i].setter = &GVApplyNone;
        }
        entries[kSFXVolumeValue] = {128.0f, &GVApplySfxVolume};
        entries[kMusicVolumeValue] = {128.0f, &GVApplyMusicVolume};
        entries[kVoiceVolumeValue] = {128.0f, &GVApplyVoiceVolume};
        entries[kBrightnessValue] = {0.0f, &GVApplyBrightness};
        entries[kContrastValue] = {0.5f, &GVApplyContrast};
        entries[kSubtitlesValue] = {-1.0f, &GVApplySubtitle};
        entries[kCameraXInvertedValue] = {1.0f, &GVApplyCameraInvertX};
        entries[kCameraYInvertedValue] = {-1.0f, &GVApplyCameraInvertY};
        entries[kAimXInvertedValue] = {1.0f, &GVApplyAimInvertX};
        entries[kAimYInvertedValue] = {-1.0f, &GVApplyAimInvertY};
        entries[kPadshockValue] = {0.0f, &GVApplyVibration};
        entries[kCombatModeValue] = {0.0f, &GVApplyCombatMode};
        entries[kWideScreenValue] = {0.0f, &GVApplyWidescreen};
        entries[kControllerConfigValue] = {0.0f, &GVApplyControllerConfig};
        entries[kSaveGameMRGEnabled].value = 1.0f;
        entries[kGameDifficultyValue] = {1.0f, &GVApplyDifficulty};
        entries[kNextMissionValue].value = 1.0f;
        entries[kViewedCostumeValue].value = 100.0f;
        entries[kPlayerCostumeValue] = {100.0f, &GVApplyPlayerCostume};
        entries[kPlayerHandgunsValue].value = -1.0f;
        entries[kPlayerHeavyWeaponValue].value = -1.0f;
        entries[kPlayerMaxHealthValue].value = 1.0f;
        entries[kPlayerLightChargeValue].value = 100.0f;
        entries[kBossHealthMaxValue].value = 100.0f;
        entries[kXboxLiveAppearsOnline].value = 1.0f;
        entries[kXboxLiveVoiceMessageLength].value = 1.0f;
        entries[kXboxLiveFriendStatus].value = -1.0f;
        entries[kXboxLiveDownloadSize].value = 1.0f;
        entries[kLanguageValue] = {0.0f, &GVApplyLanguage};
        entries[kMouseSensitivity] = {10.0f, &GVApplyMouseSensitivity};
        entries[kGamepadXInvertedValue] = {0.0f, &GVApplyGamepadInvertX};
        entries[kGamepadYInvertedValue] = {0.0f, &GVApplyGamepadInvertY};
    }
};

// Retail globals (match retail addresses documented in GameValue.obj)
GameValueTableInit s_gameValueTableInit;                              // 0x00f14710
GameValueEntry* s_gameValueTable = s_gameValueTableInit.entries;      // [295]
float sSavedOptions[kSavedOptionCount];                               // 0x010c26a8
int16_t s_gameTextIDs[kGameTextIDCount];                              // 0x010c272c
float g_timeTrialDisplaySeconds = 0.0f;                               // 0x010c2744
bool sOptionsSaved = false;                                           // 0x010c2748

// Option sync globals
int g_pcContrast = 0;                                                 // 0x00f12710
int g_pcBrightness = 0;                                               // 0x00f48a48
int g_pcMouseSensitivityInt = 0;                                      // 0x00f11c8c
float g_pcMouseSensitivityScale = 3.6f;                               // 0x00f12730
int s_currentCostumeObjectID = 0;                                     // 0x010e56e4
#endif

// Retail 0x011015c0 holds InputSystem*; InputRemapDevice* is at [InputSystem + 0x08]
inline void* GetGamepadRemapDevice()
{
    void** inputSys = *reinterpret_cast<void***>(0x011015c0u);
    return inputSys[2];
}

struct CostumeSlotMapping {
    float costumeId;
    int offset;
};

constexpr CostumeSlotMapping kChapterCostumeMap[] = {
    {107.0f, 0x04},
    {103.0f, 0x06},
    {101.0f, 0x08},
    {105.0f, 0x0a},
    {106.0f, 0x0c},
    {102.0f, 0x0e},
    {118.0f, 0x10},
    {119.0f, 0x12},
    {107.0f, 0x14},
    {127.0f, 0x16},
    {116.0f, 0x18},
    {117.0f, 0x1a},
    {110.0f, 0x1c},
    {111.0f, 0x1e},
    {112.0f, 0x20},
    {113.0f, 0x22},
    {125.0f, 0x24},
    {126.0f, 0x26},
    {128.0f, 0x28},
    {108.0f, 0x2a},
    {114.0f, 0x2c},
    {104.0f, 0x2e},
    {109.0f, 0x30},
    {123.0f, 0x32},
    {120.0f, 0x34},
    {115.0f, 0x36},
    {124.0f, 0x38},
    {121.0f, 0x3a},
    {129.0f, 0x3c},
    {130.0f, 0x3e},
    {131.0f, 0x40},
    {132.0f, 0x42},
    {133.0f, 0x44},
    {122.0f, 0x46},
};

// Maps costume value (100..134) -> byte offset in PlayerObjects
constexpr int kCostumeIDToPlayerObjectOffset[35] = {
    0x02, // 100
    0x08, // 101
    0x0e, // 102
    0x06, // 103
    0x2e, // 104
    0x0a, // 105
    0x0c, // 106
    0x14, // 107
    0x2a, // 108
    0x30, // 109
    0x1c, // 110
    0x1e, // 111
    0x20, // 112
    0x22, // 113
    0x2c, // 114
    0x36, // 115
    0x18, // 116
    0x1a, // 117
    0x10, // 118
    0x12, // 119
    0x34, // 120
    0x3a, // 121
    0x46, // 122
    0x32, // 123
    0x38, // 124
    0x24, // 125
    0x26, // 126
    0x16, // 127
    0x28, // 128
    0x3c, // 129
    0x3e, // 130
    0x40, // 131
    0x42, // 132
    0x44, // 133
    0x30, // 134
};

inline int16_t ReadPlayerObjectSlot(const PlayerObjects* playerObjs, int byteOffset)
{
    const auto* raw = reinterpret_cast<const uint8_t*>(playerObjs);
    return *reinterpret_cast<const int16_t*>(raw + byteOffset);
}

} // namespace

// 0x004dee60 (PDB: 0x004702f0 / ?GVApplyNone@@YAXM@Z)
void GVApplyNone(float value)
{
    (void)value;
}

// 0x004521b0 (PDB: 0x00453710 / ?GVApplySfxVolume@@YAXM@Z)
void GVApplySfxVolume(float value)
{
    const int vol = static_cast<int>(value);
    SOUND_SetSfxVolume(vol);
    GlobalSave->soundVolume = static_cast<unsigned int>(vol);
    GlobalSaved->soundVolume = GlobalSave->soundVolume;
}

// 0x004521e0 (PDB: 0x00453740 / ?GVApplyMusicVolume@@YAXM@Z)
void GVApplyMusicVolume(float value)
{
    const int vol = static_cast<int>(value);
    SOUND_SetMusicVolume(vol);
    GlobalSave->musicVolume = static_cast<unsigned int>(vol);
    GlobalSaved->musicVolume = GlobalSave->musicVolume;
}

// 0x00452210 (PDB: 0x00453770 / ?GVApplyVoiceVolume@@YAXM@Z)
void GVApplyVoiceVolume(float value)
{
    const int vol = static_cast<int>(value);
    SOUND_SetSpeechVolume(vol);
    GlobalSave->voVolume = static_cast<unsigned int>(vol);
    GlobalSaved->voVolume = GlobalSave->voVolume;
}

// 0x00452240 (PDB: 0x004537a0 / ?GVApplyWidescreen@@YAXM@Z)
void GVApplyWidescreen(float value)
{
    const bool enabled = (value != 0.0f);
    RenderG2_SetWideScreen(enabled);
    if (value != 0.0f) {
        GlobalSave->saveFlags |= 1u;
        GlobalSaved->saveFlags |= 1u;
    } else {
        GlobalSave->saveFlags &= ~1u;
        GlobalSaved->saveFlags &= ~1u;
    }
}

// 0x004522c0 (PDB: 0x00453820 / ?GVApplyControllerConfig@@YAXM@Z)
void GVApplyControllerConfig(float value)
{
    const int cfg = static_cast<int>(value);
    GlobalSave->controllerConfig = static_cast<int16_t>(cfg);
    GlobalSaved->controllerConfig = GlobalSave->controllerConfig;
    if (INPUT_IsDoneInit()) {
        INPUT_SetConfig(cfg);
    }
}

// 0x00452300 (PDB: 0x00453860 / ?GVApplySubtitle@@YAXM@Z)
void GVApplySubtitle(float value)
{
    GlobalSave->subtitleLanguage = static_cast<int16_t>(static_cast<int>(value));
    GlobalSaved->subtitleLanguage = GlobalSave->subtitleLanguage;
}

// 0x00452320 (PDB: 0x00453880 / ?GVApplyCameraInvertX@@YAXM@Z)
void GVApplyCameraInvertX(float value)
{
    GlobalSave->invertCameraX = (value < 0.0f) ? 1 : 0;
    GlobalSaved->invertCameraX = GlobalSave->invertCameraX;
}

// 0x00452360 (PDB: 0x004538c0 / ?GVApplyCameraInvertY@@YAXM@Z)
void GVApplyCameraInvertY(float value)
{
    GlobalSave->invertCameraY = (value > 0.0f) ? 1 : 0;
    GlobalSaved->invertCameraY = GlobalSave->invertCameraY;
}

// 0x004523a0 (PDB: 0x00453900 / ?GVApplyAimInvertX@@YAXM@Z)
void GVApplyAimInvertX(float value)
{
    GlobalSave->invertAimX = (value < 0.0f) ? 1 : 0;
    GlobalSaved->invertAimX = GlobalSave->invertAimX;
}

// 0x004523e0 (PDB: 0x00453940 / ?GVApplyAimInvertY@@YAXM@Z)
void GVApplyAimInvertY(float value)
{
    GlobalSave->invertAimY = (value > 0.0f) ? 1 : 0;
    GlobalSaved->invertAimY = GlobalSave->invertAimY;
}

// 0x00452420 (PDB: 0x00453980 / ?GVApplyLanguage@@YAXM@Z)
void GVApplyLanguage(float value)
{
    localstr_set_language(static_cast<int>(value));
}

// 0x00452440 (PDB: 0x004539a0 / ?GVApplyMouseSensitivity@@YAXM@Z)
void GVApplyMouseSensitivity(float value)
{
    g_pcMouseSensitivityInt = static_cast<int>(value);
    g_pcMouseSensitivityScale = value * 0.2f + 1.6f;
}

// 0x00452470 (PDB: 0x004539d0 / ?GVApplyGamepadInvertX@@YAXM@Z)
void GVApplyGamepadInvertX(float value)
{
    InputRemapDevice_InvertAxis(GetGamepadRemapDevice(), 2, value != 0.0f);
}

// 0x004524b0 (PDB: 0x00453a10 / ?GVApplyGamepadInvertY@@YAXM@Z)
void GVApplyGamepadInvertY(float value)
{
    InputRemapDevice_InvertAxis(GetGamepadRemapDevice(), 3, value != 0.0f);
}

// 0x004524f0 (PDB: 0x00453a50 / ?GVApplyCombatMode@@YAXM@Z)
void GVApplyCombatMode(float value)
{
    GlobalSave->combatMode = static_cast<uint8_t>(static_cast<int>(value));
    GlobalSaved->combatMode = GlobalSave->combatMode;
}

// 0x00452520 (PDB: 0x00453a80 / ?GVApplyDifficulty@@YAXM@Z)
void GVApplyDifficulty(float value)
{
    const int16_t diff = static_cast<int16_t>(static_cast<int>(value));
    if (GlobalSave->header.replayChapter != 0) {
        GlobalSave->replayGameDifficultyLevel = diff;
        GlobalSaved->replayGameDifficultyLevel = GlobalSave->replayGameDifficultyLevel;
    } else {
        GlobalSave->gameDifficultyLevel = diff;
        GlobalSaved->gameDifficultyLevel = GlobalSave->gameDifficultyLevel;
    }
}

// 0x00452570 (PDB: 0x00453ad0 / ?SetGameValue@@YAXW4GameValueType@@M_N@Z)
void SetGameValue(GameValueType type, float value, bool callSetter)
{
    if (callSetter) {
        s_gameValueTable[type].setter(value);
    }
    s_gameValueTable[type].value = value;
}

// 0x004525b0 (PDB: 0x00453b10 / ?GetGameValue@@YAMW4GameValueType@@@Z)
float GetGameValue(GameValueType type)
{
    return s_gameValueTable[type].value;
}

// 0x004525c0 (PDB: 0x00453b20 / ?SetGameTextID@@YAXW4GameTextIDType@@F@Z)
void SetGameTextID(GameTextIDType type, short textID)
{
    s_gameTextIDs[type] = textID;
}

// 0x004525e0 (PDB: 0x00453b40 / ?GetGameTextID@@YAFW4GameTextIDType@@@Z)
short GetGameTextID(GameTextIDType type)
{
    return s_gameTextIDs[type];
}

// 0x004525f0 (PDB: 0x00453b50 / ?StartTimeTrialTimerGameValue@@YAXM@Z)
void StartTimeTrialTimerGameValue(float value)
{
    s_gameValueTable[kTimeTrialTimerDisplayValue].setter(value);
    s_gameValueTable[kTimeTrialTimerValue].value = value;
    g_timeTrialDisplaySeconds = 10.0f;
}

// 0x00452620 (PDB: 0x00453b80 / ?SaveOptions@@YAXXZ)
void SaveOptions()
{
    sOptionsSaved = true;
    for (int i = 0; i < kSavedOptionCount; ++i) {
        sSavedOptions[i] = s_gameValueTable[i + 1].value;
    }
}

// 0x00452650 (PDB: 0x00453bb0 / ?RevertOptions@@YAXXZ)
void RevertOptions()
{
    if (!sOptionsSaved) {
        return;
    }

    // Pre-assign [16], [29], [30], [31] before setters run so GVApplyVibration skips shock test
    s_gameValueTable[kPadshockValue].value = sSavedOptions[kPadshockValue - 1];
    s_gameValueTable[kDisplayWidth].value = sSavedOptions[kDisplayWidth - 1];
    s_gameValueTable[kDisplayHeight].value = sSavedOptions[kDisplayHeight - 1];
    s_gameValueTable[kDisplayRefreshRate].value = sSavedOptions[kDisplayRefreshRate - 1];

    for (int i = 0; i < kSavedOptionCount; ++i) {
        SetGameValue(static_cast<GameValueType>(i + 1), sSavedOptions[i], true);
    }

    sOptionsSaved = false;
}

// 0x004526c0 (PDB: 0x00453c00 / ?HaveOptionsChanged@@YA_NH@Z)
bool HaveOptionsChanged(int unused)
{
    (void)unused;
    if (!sOptionsSaved) {
        return false;
    }
    for (int i = 0; i < kSavedOptionCount; ++i) {
        if (sSavedOptions[i] != s_gameValueTable[i + 1].value) {
            return true;
        }
    }
    return false;
}

// 0x00452700 (PDB: 0x00453c40 / ?HasOptionChanged@@YA_NW4GameValueType@@@Z)
bool HasOptionChanged(GameValueType type)
{
    if (!sOptionsSaved || type > kPAL60HzMode) {
        return false;
    }
    return sSavedOptions[type - 1] != s_gameValueTable[type].value;
}

// 0x00452740 (PDB: 0x00453c80 / ?SetCompletedGameValues@@YAXXZ)
void SetCompletedGameValues()
{
    SetGameValue(kCompletedMissionValue, GetGameValue(kCurrentMissionValue), true);
    SetGameValue(kCompletedTimeToCompleteLevel, GetGameValue(kTimeToCompleteLevel), true);
    SetGameValue(kRewardCompletedBronzeHaveValue, GetGameValue(kRewardBronzeHaveValue), true);
    SetGameValue(kRewardCompletedBronzeTotalValue, GetGameValue(kRewardBronzeTotalValue), true);
    SetGameValue(kRewardCompletedSilverHaveValue, GetGameValue(kRewardSilverHaveValue), true);
    SetGameValue(kRewardCompletedSilverTotalValue, GetGameValue(kRewardSilverTotalValue), true);
    SetGameValue(kRewardCompletedGoldHaveValue, GetGameValue(kRewardGoldHaveValue), true);
    SetGameValue(kRewardCompletedGoldTotalValue, GetGameValue(kRewardGoldTotalValue), true);
}

// 0x00452830 (PDB: 0x00453d70 / ?UpdateChapterSaveGameValues@@YAXXZ)
void UpdateChapterSaveGameValues()
{
    // Retail loops 19 slots starting at saveChapter[1].playTime (+0x568) into kTimeToCompleteLevel1..19
    const auto* playTimePtr = &GlobalSave->saveChapter[1].playTime;
    for (int i = 0; i < 19; ++i) {
        const unsigned int playTime = *reinterpret_cast<const unsigned int*>(
            reinterpret_cast<const uint8_t*>(playTimePtr) + i * sizeof(ChapterSaveData));
        SetGameValue(
            static_cast<GameValueType>(kTimeToCompleteLevel1 + i),
            static_cast<float>(playTime),
            true);
    }
}

// 0x00452890 (PDB: 0x00453dd0 / ?GVApplyContrast@@YAXM@Z)
void GVApplyContrast(float value)
{
    g_pcContrast = static_cast<int>(value);
    s_gameValueTable[kContrastValue].value = value;
    GAMEWINDOW_ApplyCurrentGameValues();
}

// 0x004528b0 (PDB: 0x00453df0 / ?GVApplyBrightness@@YAXM@Z)
void GVApplyBrightness(float value)
{
    g_pcBrightness = static_cast<int>(value);
    s_gameValueTable[kBrightnessValue].value = value;
    GAMEWINDOW_ApplyCurrentGameValues();
}

// 0x004528d0 (PDB: 0x00453e10 / ?GVApplyVibration@@YAXM@Z)
void GVApplyVibration(float value)
{
    if (value != 0.0f) {
        PADSHOCK_EnableVibration();
        if (value != s_gameValueTable[kPadshockValue].value) {
            PADSHOCK_Shock1(180, 0xf000);
        }
        GlobalSave->header.flags |= 2;
        GlobalSaved->header.flags |= 2;
    } else {
        PADSHOCK_DisableVibration();
        GlobalSave->header.flags &= ~2;
        GlobalSaved->header.flags &= ~2;
    }
}

// 0x00452940 (PDB: 0x00453e80 / ?SetCostumeValueFromChapter@@YAXH@Z)
void SetCostumeValueFromChapter(int chapter)
{
    if (chapter >= globalInfo->chapterCount) {
        return;
    }

    ChapterSpec* spec = &globalInfo->chapterList[chapter];
    if (spec == nullptr) {
        return;
    }

    const int16_t targetObjID = spec->playerObjectID;
    const PlayerObjects* playerObjs = globalInfo->playerObjects;

    for (const auto& entry : kChapterCostumeMap) {
        if (targetObjID == ReadPlayerObjectSlot(playerObjs, entry.offset)) {
            SetGameValue(kPlayerCostumeValue, entry.costumeId, true);
            return;
        }
    }

    SetGameValue(kPlayerCostumeValue, 100.0f, true);
}

// 0x00452d90 (PDB: 0x004542d0 / ?GVApplyPlayerCostume@@YAXM@Z)
void GVApplyPlayerCostume(float value)
{
    const int costumeVal = static_cast<int>(value);
    const MenuConditionFn isMansionFn = GetMenuConditionFn(0x14);
    const bool isMansion = isMansionFn(nullptr);

    if (isMansion) {
        GlobalSave->mansionPlayerCostume = static_cast<int16_t>(costumeVal);
    } else if (GlobalSave->header.replayChapter != 0) {
        GlobalSave->replayPlayerCostume = static_cast<int16_t>(costumeVal);
    } else {
        GlobalSave->playerCostume = static_cast<int16_t>(costumeVal);
    }

    SetGameValue(kViewedCostumeValue, value, true);

    const unsigned int idx = static_cast<unsigned int>(costumeVal - 100);
    if (idx >= 35u) {
        return;
    }

    const int objID = ReadPlayerObjectSlot(
        globalInfo->playerObjects, kCostumeIDToPlayerObjectOffset[idx]);
    if (objID == 0) {
        return;
    }

    s_currentCostumeObjectID = objID;
    if (isMansion) {
        GlobalSave->mansionPlayerObjectID = static_cast<int16_t>(objID);
    } else if (GlobalSave->header.replayChapter != 0) {
        GlobalSave->replayPlayerObjectID = static_cast<int16_t>(objID);
    } else {
        GlobalSave->currentPlayerObjectID = static_cast<int16_t>(objID);
    }
}
