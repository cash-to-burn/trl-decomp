#pragma once

#ifndef GAME_GAMEVALUE_H
#define GAME_GAMEVALUE_H

#include "common.h"

// PDB TI: 0x6b6b / underlying: int
enum GameValueType {
    kNoGameValue = 0,
    kSFXVolumeValue = 1,
    kMusicVolumeValue = 2,
    kVoiceVolumeValue = 3,
    kBrightnessValue = 4,
    kContrastValue = 5,
    kScreenPosXOffsetValue = 6,
    kScreenPosYOffsetValue = 7,
    kProgScanXOffsetValue = 8,
    kProgScanYOffsetValue = 9,
    kHintsValue = 10,
    kSubtitlesValue = 11,
    kCameraXInvertedValue = 12,
    kCameraYInvertedValue = 13,
    kAimXInvertedValue = 14,
    kAimYInvertedValue = 15,
    kPadshockValue = 16,
    kCombatModeValue = 17,
    kWideScreenValue = 18,
    kControllerConfigValue = 19,
    kVehicleConfigValue = 20,
    kProgressiveScanMode = 21,
    kNextGenContent = 22,
    kFullscreenEffects = 23,
    kShadows = 24,
    kFullscreenAntiAliasing = 25,
    kDepthOfField = 26,
    kReflections = 27,
    kWaterEffect = 28,
    kDisplayWidth = 29,
    kDisplayHeight = 30,
    kDisplayRefreshRate = 31,
    kSaveGameMRGEnabled = 32,
    kPAL60HzMode = 33,
    kGameDifficultyValue = 34,
    kCurrentMissionValue = 35,
    kNextMissionValue = 36,
    kCompletedMissionValue = 37,
    kReplayMissionValue = 38,
    kViewedCostumeValue = 39,
    kPlayerCostumeValue = 40,
    kPlayerHasHandguns = 41,
    kPlayerHandgunsValue = 42,
    kPlayerHeavyWeaponValue = 43,
    kPlayerHealthValue = 44,
    kPlayerMaxHealthValue = 45,
    kPlayerBreathValue = 46,
    kPlayerVehicleProgressValue = 47,
    kPlayerWpnAmmoInfinte = 48,
    kPlayerWpnAmmoTotalValue = 49,
    kPlayerWpnAmmoClipValue = 50,
    kPlayerWpnAmmoClip0_1Value = 51,
    kPlayerWpnLeftAmmoClipValue = 52,
    kPlayerWpnLeftAmmoClip0_1Value = 53,
    kPlayerWpnHandgunsAmmo = 54,
    kPlayerWpnShotgunAmmo = 55,
    kPlayerWpnMachineGunAmmo = 56,
    kPlayerWpnGrenadeLnchrAmmo = 57,
    kPlayerWpnRocketLnchrAmmo = 58,
    kPlayerWpnRifleAmmo = 59,
    kHeavyWpnPickupAmmo = 60,
    kPlayerGearAmmoValue = 61,
    kPlayerGearHealthPacks = 62,
    kPlayerGearGrenades = 63,
    kPlayerGearFlares = 64,
    kPlayerGearDoorCrank = 65,
    kPlayerGearKeyCard = 66,
    kPlayerGotGrenadesValue = 67,
    kPlayerLightChargeValue = 68,
    kCameraZoomPercentValue = 69,
    kCameraPitchDegreeValue = 70,
    kCameraYawDegreeValue = 71,
    kSaveGameSizeValue = 72,
    kChapterLoadedAmount = 73,
    kChapterMaxLoadedAmount = 74,
    kTimeTrialTimerValue = 75,
    kTimeTrialTimerDisplayValue = 76,
    kMapRoomNumberValue = 77,
    kBossHealthValue = 78,
    kBossHealthMaxValue = 79,
    kAnalyzerProgressValue = 80,
    kAnalyzerIsMovableValue = 81,
    kAnalyzerIsPickupValue = 82,
    kAnalyzerIsObjectiveValue = 83,
    kAnalyzerIsInfoValue = 84,
    kAnalyzerIsBurnValue = 85,
    kAnalyzerIsTechnicalValue = 86,
    kAnalyzerIsKeystoneValue = 87,
    kAnalyzerIsPhysUnstableValue = 88,
    kAnalyzerIsChemUnstableValue = 89,
    kAnalyzerIsGrappleValue = 90,
    kRewardCompletedBronzeHaveValue = 91,
    kRewardCompletedBronzeTotalValue = 92,
    kRewardCompletedSilverHaveValue = 93,
    kRewardCompletedSilverTotalValue = 94,
    kRewardCompletedGoldHaveValue = 95,
    kRewardCompletedGoldTotalValue = 96,
    kRewardBronzeHaveValue = 97,
    kRewardBronzeTotalValue = 98,
    kRewardSilverHaveValue = 99,
    kRewardSilverTotalValue = 100,
    kRewardGoldHaveValue = 101,
    kRewardGoldTotalValue = 102,
    kRewardBronzeSumHave = 103,
    kRewardBronzeSumTotal = 104,
    kRewardSilverSumHave = 105,
    kRewardSilverSumTotal = 106,
    kRewardGoldSumHave = 107,
    kRewardGoldSumTotal = 108,
    kRewardBronze1Value = 109,
    kRewardBronze2Value = 110,
    kRewardBronze3Value = 111,
    kRewardBronze4Value = 112,
    kRewardBronze5Value = 113,
    kRewardBronze6Value = 114,
    kRewardBronze7Value = 115,
    kRewardBronze8Value = 116,
    kRewardBronze9Value = 117,
    kRewardBronze10Value = 118,
    kRewardBronze11Value = 119,
    kRewardBronze12Value = 120,
    kRewardBronze13Value = 121,
    kRewardBronze14Value = 122,
    kRewardBronze15Value = 123,
    kRewardBronze16Value = 124,
    kRewardBronze17Value = 125,
    kRewardBronze18Value = 126,
    kRewardBronze19Value = 127,
    kRewardBronze1Total = 128,
    kRewardBronze2Total = 129,
    kRewardBronze3Total = 130,
    kRewardBronze4Total = 131,
    kRewardBronze5Total = 132,
    kRewardBronze6Total = 133,
    kRewardBronze7Total = 134,
    kRewardBronze8Total = 135,
    kRewardBronze9Total = 136,
    kRewardBronze10Total = 137,
    kRewardBronze11Total = 138,
    kRewardBronze12Total = 139,
    kRewardBronze13Total = 140,
    kRewardBronze14Total = 141,
    kRewardBronze15Total = 142,
    kRewardBronze16Total = 143,
    kRewardBronze17Total = 144,
    kRewardBronze18Total = 145,
    kRewardBronze19Total = 146,
    kRewardSilver1Value = 147,
    kRewardSilver2Value = 148,
    kRewardSilver3Value = 149,
    kRewardSilver4Value = 150,
    kRewardSilver5Value = 151,
    kRewardSilver6Value = 152,
    kRewardSilver7Value = 153,
    kRewardSilver8Value = 154,
    kRewardSilver9Value = 155,
    kRewardSilver10Value = 156,
    kRewardSilver11Value = 157,
    kRewardSilver12Value = 158,
    kRewardSilver13Value = 159,
    kRewardSilver14Value = 160,
    kRewardSilver15Value = 161,
    kRewardSilver16Value = 162,
    kRewardSilver17Value = 163,
    kRewardSilver18Value = 164,
    kRewardSilver19Value = 165,
    kRewardSilver1Total = 166,
    kRewardSilver2Total = 167,
    kRewardSilver3Total = 168,
    kRewardSilver4Total = 169,
    kRewardSilver5Total = 170,
    kRewardSilver6Total = 171,
    kRewardSilver7Total = 172,
    kRewardSilver8Total = 173,
    kRewardSilver9Total = 174,
    kRewardSilver10Total = 175,
    kRewardSilver11Total = 176,
    kRewardSilver12Total = 177,
    kRewardSilver13Total = 178,
    kRewardSilver14Total = 179,
    kRewardSilver15Total = 180,
    kRewardSilver16Total = 181,
    kRewardSilver17Total = 182,
    kRewardSilver18Total = 183,
    kRewardSilver19Total = 184,
    kRewardGold1Value = 185,
    kRewardGold2Value = 186,
    kRewardGold3Value = 187,
    kRewardGold4Value = 188,
    kRewardGold5Value = 189,
    kRewardGold6Value = 190,
    kRewardGold7Value = 191,
    kRewardGold8Value = 192,
    kRewardGold9Value = 193,
    kRewardGold10Value = 194,
    kRewardGold11Value = 195,
    kRewardGold12Value = 196,
    kRewardGold13Value = 197,
    kRewardGold14Value = 198,
    kRewardGold15Value = 199,
    kRewardGold16Value = 200,
    kRewardGold17Value = 201,
    kRewardGold18Value = 202,
    kRewardGold19Value = 203,
    kRewardGold1Total = 204,
    kRewardGold2Total = 205,
    kRewardGold3Total = 206,
    kRewardGold4Total = 207,
    kRewardGold5Total = 208,
    kRewardGold6Total = 209,
    kRewardGold7Total = 210,
    kRewardGold8Total = 211,
    kRewardGold9Total = 212,
    kRewardGold10Total = 213,
    kRewardGold11Total = 214,
    kRewardGold12Total = 215,
    kRewardGold13Total = 216,
    kRewardGold14Total = 217,
    kRewardGold15Total = 218,
    kRewardGold16Total = 219,
    kRewardGold17Total = 220,
    kRewardGold18Total = 221,
    kRewardGold19Total = 222,
    kTimeToCompleteLevel = 223,
    kCompletedTimeToCompleteLevel = 224,
    kTotalPlayTimeValue = 225,
    kTimeToCompleteLevel1 = 226,
    kTimeToCompleteLevel2 = 227,
    kTimeToCompleteLevel3 = 228,
    kTimeToCompleteLevel4 = 229,
    kTimeToCompleteLevel5 = 230,
    kTimeToCompleteLevel6 = 231,
    kTimeToCompleteLevel7 = 232,
    kTimeToCompleteLevel8 = 233,
    kTimeToCompleteLevel9 = 234,
    kTimeToCompleteLevel10 = 235,
    kTimeToCompleteLevel11 = 236,
    kTimeToCompleteLevel12 = 237,
    kTimeToCompleteLevel13 = 238,
    kTimeToCompleteLevel14 = 239,
    kTimeToCompleteLevel15 = 240,
    kTimeToCompleteLevel16 = 241,
    kTimeToCompleteLevel17 = 242,
    kTimeToCompleteLevel18 = 243,
    kTimeToCompleteLevel19 = 244,
    kSaveGameExists = 245,
    kSaveGameMRGExists = 246,
    kSaveGameMRGCompletedValue = 247,
    kSaveGame1CompletedValue = 248,
    kSaveGame2CompletedValue = 249,
    kSaveGame3CompletedValue = 250,
    kSaveGame4CompletedValue = 251,
    kSaveGameMRGLevelValue = 252,
    kSaveGame1LevelValue = 253,
    kSaveGame2LevelValue = 254,
    kSaveGame3LevelValue = 255,
    kSaveGame4LevelValue = 256,
    kSaveGameMRGPlayTimeValue = 257,
    kSaveGame1PlayTimeValue = 258,
    kSaveGame2PlayTimeValue = 259,
    kSaveGame3PlayTimeValue = 260,
    kSaveGame4PlayTimeValue = 261,
    kSaveGameMRGPercentCompleteValue = 262,
    kSaveGame1PercentCompleteValue = 263,
    kSaveGame2PercentCompleteValue = 264,
    kSaveGame3PercentCompleteValue = 265,
    kSaveGame4PercentCompleteValue = 266,
    kSaveGameMRGUnlockedItemsCount = 267,
    kSaveGame1UnlockedItemsCount = 268,
    kSaveGame2UnlockedItemsCount = 269,
    kSaveGame3UnlockedItemsCount = 270,
    kSaveGame4UnlockedItemsCount = 271,
    kUnlockNextUpgradeCatMaxPercent = 272,
    kDataListEnabledItemCount = 273,
    kDataListTotalItemCount = 274,
    kXboxLiveSignInStatus = 275,
    kXboxLiveAppearsOnline = 276,
    kXboxLiveVoiceThroughTV = 277,
    kXboxLiveVoiceMessage = 278,
    kXboxLiveVoiceMessageLength = 279,
    kXboxLivePasscode = 280,
    kXboxLiveFriendStatus = 281,
    kXboxLiveFriendOnlineStatus = 282,
    kXboxLiveDownloadProgress = 283,
    kXboxLiveDownloadSize = 284,
    kXboxLiveFriendsIngameAdornment = 285,
    kXboxLiveFriendsMenuAdornment = 286,
    kXboxPcSaveLocation = 287,
    kXboxPcSavePlayTime = 288,
    kXboxPcSavePercentComplete = 289,
    kPcTestDisplayTimeout = 290,
    kLanguageValue = 291,
    kMouseSensitivity = 292,
    kGamepadXInvertedValue = 293,
    kGamepadYInvertedValue = 294,
    kGameValueCount = 295
};

enum GameTextIDType {
    kNoGameTextID = 0,
    kMainGoalTextID = 1,
    kSubGoal1TextID = 2,
    kSubGoal2TextID = 3,
    kSubGoal3TextID = 4,
    kSubGoal4TextID = 5,
    kSubGoal5TextID = 6,
    kSubGoal6TextID = 7,
    kSubGoal7TextID = 8,
    kSubGoal8TextID = 9,
    kSubGoal9TextID = 10,
    kGameTextIDCount = 11
};

// GameValue table entry (8 bytes per entry at 0x00f14710)
struct GameValueEntry {
    float value;
    void (*setter)(float);
};
static_assert(sizeof(GameValueEntry) == 0x08, "GameValueEntry size mismatch");

// PlayerObjects costume lookup table referenced via GlobalInfo::playerObjects
// Retail SetCostumeValueFromChapter & GVApplyPlayerCostume read int16_t object IDs at +0x02..+0x46.
struct PlayerObjects {
    uint16_t numPlayerObjects;     // 0x00
    int16_t playerObjectList[35];  // 0x02..0x46
};
static_assert(sizeof(PlayerObjects) == 0x48, "PlayerObjects size mismatch");

// 0x004dee60 (PDB: 0x004702f0 / ?GVApplyNone@@YAXM@Z)
void GVApplyNone(float value);

// 0x004521b0 (PDB: 0x00453710 / ?GVApplySfxVolume@@YAXM@Z)
void GVApplySfxVolume(float value);

// 0x004521e0 (PDB: 0x00453740 / ?GVApplyMusicVolume@@YAXM@Z)
void GVApplyMusicVolume(float value);

// 0x00452210 (PDB: 0x00453770 / ?GVApplyVoiceVolume@@YAXM@Z)
void GVApplyVoiceVolume(float value);

// 0x00452240 (PDB: 0x004537a0 / ?GVApplyWidescreen@@YAXM@Z)
void GVApplyWidescreen(float value);

// 0x004522c0 (PDB: 0x00453820 / ?GVApplyControllerConfig@@YAXM@Z)
void GVApplyControllerConfig(float value);

// 0x00452300 (PDB: 0x00453860 / ?GVApplySubtitle@@YAXM@Z)
void GVApplySubtitle(float value);

// 0x00452320 (PDB: 0x00453880 / ?GVApplyCameraInvertX@@YAXM@Z)
void GVApplyCameraInvertX(float value);

// 0x00452360 (PDB: 0x004538c0 / ?GVApplyCameraInvertY@@YAXM@Z)
void GVApplyCameraInvertY(float value);

// 0x004523a0 (PDB: 0x00453900 / ?GVApplyAimInvertX@@YAXM@Z)
void GVApplyAimInvertX(float value);

// 0x004523e0 (PDB: 0x00453940 / ?GVApplyAimInvertY@@YAXM@Z)
void GVApplyAimInvertY(float value);

// 0x00452420 (PDB: 0x00453980 / ?GVApplyLanguage@@YAXM@Z)
void GVApplyLanguage(float value);

// 0x00452440 (PDB: 0x004539a0 / ?GVApplyMouseSensitivity@@YAXM@Z)
void GVApplyMouseSensitivity(float value);

// 0x00452470 (PDB: 0x004539d0 / ?GVApplyGamepadInvertX@@YAXM@Z)
void GVApplyGamepadInvertX(float value);

// 0x004524b0 (PDB: 0x00453a10 / ?GVApplyGamepadInvertY@@YAXM@Z)
void GVApplyGamepadInvertY(float value);

// 0x004524f0 (PDB: 0x00453a50 / ?GVApplyCombatMode@@YAXM@Z)
void GVApplyCombatMode(float value);

// 0x00452520 (PDB: 0x00453a80 / ?GVApplyDifficulty@@YAXM@Z)
void GVApplyDifficulty(float value);

// 0x00452890 (PDB: 0x00453dd0 / ?GVApplyContrast@@YAXM@Z)
void GVApplyContrast(float value);

// 0x004528b0 (PDB: 0x00453df0 / ?GVApplyBrightness@@YAXM@Z)
void GVApplyBrightness(float value);

// 0x004528d0 (PDB: 0x00453e10 / ?GVApplyVibration@@YAXM@Z)
void GVApplyVibration(float value);

// 0x00452d90 (PDB: 0x004542d0 / ?GVApplyPlayerCostume@@YAXM@Z)
void GVApplyPlayerCostume(float value);

// 0x00452570 (PDB: 0x00453ad0 / ?SetGameValue@@YAXW4GameValueType@@M_N@Z)
void SetGameValue(GameValueType type, float value, bool callSetter);

// 0x004525b0 (PDB: 0x00453b10 / ?GetGameValue@@YAMW4GameValueType@@@Z)
float GetGameValue(GameValueType type);

// 0x004525c0 (PDB: 0x00453b20 / ?SetGameTextID@@YAXW4GameTextIDType@@F@Z)
void SetGameTextID(GameTextIDType type, short textID);

// 0x004525e0 (PDB: 0x00453b40 / ?GetGameTextID@@YAFW4GameTextIDType@@@Z)
short GetGameTextID(GameTextIDType type);

// 0x004525f0 (PDB: 0x00453b50 / ?StartTimeTrialTimerGameValue@@YAXM@Z)
void StartTimeTrialTimerGameValue(float value);

// 0x00452620 (PDB: 0x00453b80 / ?SaveOptions@@YAXXZ)
void SaveOptions();

// 0x00452650 (PDB: 0x00453bb0 / ?RevertOptions@@YAXXZ)
void RevertOptions();

// 0x004526c0 (PDB: 0x00453c00 / ?HaveOptionsChanged@@YA_NH@Z)
bool HaveOptionsChanged(int unused);

// 0x00452700 (PDB: 0x00453c40 / ?HasOptionChanged@@YA_NW4GameValueType@@@Z)
bool HasOptionChanged(GameValueType type);

// 0x00452740 (PDB: 0x00453c80 / ?SetCompletedGameValues@@YAXXZ)
void SetCompletedGameValues();

// 0x00452830 (PDB: 0x00453d70 / ?UpdateChapterSaveGameValues@@YAXXZ)
void UpdateChapterSaveGameValues();

// 0x00452940 (PDB: 0x00453e80 / ?SetCostumeValueFromChapter@@YAXH@Z)
void SetCostumeValueFromChapter(int chapter);

#endif // GAME_GAMEVALUE_H
