#pragma once

#ifndef GAME_SAVE_SAVEINFO_H
#define GAME_SAVE_SAVEINFO_H

#include "common.h"

// PDB TI: 0x6593 / size: 0x18 (24 bytes)
struct CheckPoint {
    /* 0x000 */ char checkPointUnitName[20];
    /* 0x014 */ int checkPointID;
};
static_assert(sizeof(CheckPoint) == 0x18, "CheckPoint size mismatch");

// PDB TI: 0x71b6 / size: 0x118 (280 bytes)
struct LevelDialogueSaveData {
    /* 0x000 */ int dialogueCount;
    /* 0x004 */ int16_t lineStartIndex[10];
    /* 0x018 */ char textBlock[256];
};
static_assert(sizeof(LevelDialogueSaveData) == 0x118, "LevelDialogueSaveData size mismatch");

// PDB TI: 0x6d52 / size: 0x0c (12 bytes)
struct PlayerInventory {
    /* 0x000 */ uint8_t uInvLoadout;
    /* 0x001 */ int8_t iInvHandguns;
    /* 0x002 */ int8_t iInvHeavyWeapon;
    /* 0x003 */ uint8_t holdingHeavyWeapon;
    /* 0x004 */ uint16_t heavyWeaponClipAmmo;
    /* 0x006 */ uint16_t heavyWeaponBankAmmo;
    /* 0x008 */ uint8_t uInvGrenades;
    /* 0x009 */ uint8_t uInvHealthpacks;
    /* 0x00a */ uint16_t pad;
};
static_assert(sizeof(PlayerInventory) == 0x0c, "PlayerInventory size mismatch");

// PDB TI: 0x6d60 / size: 0x68 (104 bytes)
struct ChapterSpec {
    /* 0x000 */ char name[32];
    /* 0x020 */ char unit[16];
    /* 0x030 */ int16_t checkPointID;
    /* 0x032 */ int16_t playerObjectID;
    /* 0x034 */ int16_t nextChapterNumber;
    /* 0x036 */ int16_t saveGameTextID;
    /* 0x038 */ int16_t saveGameTimeFormatTextID;
    /* 0x03a */ int16_t locationTextID;
    /* 0x03c */ int16_t missionTextID;
    /* 0x03e */ int16_t loadingScreenID;
    /* 0x040 */ int16_t totalBronzeRewards;
    /* 0x042 */ int16_t totalSilverRewards;
    /* 0x044 */ int16_t totalGoldRewards;
    /* 0x046 */ int16_t chapterFlags;
    /* 0x048 */ int loadAmount;
    /* 0x04c */ int timeTrialTimeSec;
    /* 0x050 */ int abilities;
    /* 0x054 */ int attackWaveValue;
    /* 0x058 */ int goalpoint;
    /* 0x05c */ PlayerInventory inventory;
};
static_assert(sizeof(ChapterSpec) == 0x68, "ChapterSpec size mismatch");
static_assert(offsetof(ChapterSpec, totalBronzeRewards) == 0x40, "ChapterSpec::totalBronzeRewards offset mismatch");
static_assert(offsetof(ChapterSpec, chapterFlags) == 0x46, "ChapterSpec::chapterFlags offset mismatch");
static_assert(offsetof(ChapterSpec, inventory) == 0x5c, "ChapterSpec::inventory offset mismatch");

// PDB TI: 0x6dc1 / size: 0x20 (32 bytes)
struct DarkChronicle {
    /* 0x000 */ int16_t chronicleName;
    /* 0x002 */ char chronicleCinematic[30];
};
static_assert(sizeof(DarkChronicle) == 0x20, "DarkChronicle size mismatch");

// PDB TI: 0x6d6e / size: 0x240 (576 bytes)
struct MenuItems {
    /* 0x000 */ uint8_t pad0[0x152];
    /* 0x152 */ int16_t dialogTimeTrialFailText;
    /* 0x154 */ uint8_t pad1[0x240 - 0x154];
};
static_assert(sizeof(MenuItems) == 0x240, "MenuItems size mismatch");
static_assert(offsetof(MenuItems, dialogTimeTrialFailText) == 0x152, "MenuItems::dialogTimeTrialFailText offset mismatch");

// PDB TI: 0x71c0 / size: 0x60 (96 bytes)
struct SaveGameHeader {
    /* 0x000 */ int16_t flags;
    /* 0x002 */ int16_t saveVersion;
    /* 0x004 */ int sizeUsedInBlock;
    /* 0x008 */ uint8_t percentComplete;
    /* 0x009 */ uint8_t mansionPuzzleComplete;
    /* 0x00a */ int16_t unlockedItemsCount;
    /* 0x00c */ int16_t currentChapter;
    /* 0x00e */ int16_t replayChapter;
    /* 0x010 */ CheckPoint checkPoint;
    /* 0x028 */ CheckPoint replayCheckPoint;
    /* 0x040 */ CheckPoint mansionCheckPoint;
    /* 0x058 */ unsigned int currentTime;
    /* 0x05c */ unsigned int playTimeSec;
};
static_assert(sizeof(SaveGameHeader) == 0x60, "SaveGameHeader size mismatch");

// PDB TI: 0x71c2 / size: 0x44 (68 bytes)
struct PlayerSaveData {
    /* 0x000 */ unsigned int valid;
    /* 0x004 */ unsigned int abilities;
    /* 0x008 */ unsigned int playerEventHistory;
    /* 0x00c */ unsigned int playerEventHistory2;
    /* 0x010 */ unsigned int RADHistory;
    /* 0x014 */ PlayerInventory inventory;
    /* 0x020 */ PlayerInventory completedLevelInventory;
    /* 0x02c */ PlayerInventory mansionInventory;
    /* 0x038 */ PlayerInventory backupInventory;
};
static_assert(sizeof(PlayerSaveData) == 0x44, "PlayerSaveData size mismatch");

// PDB TI: 0x71c4 / size: 0x18 (24 bytes)
struct ChapterSaveData {
    /* 0x000 */ uint8_t bronzeRewards;
    /* 0x001 */ uint8_t silverRewards;
    /* 0x002 */ uint8_t goldRewards;
    /* 0x003 */ uint8_t isLevelCompleted;
    /* 0x004 */ uint8_t timeTrialCompleted;
    /* 0x005 */ uint8_t completedHard;
    /* 0x006 */ uint8_t pad1;
    /* 0x007 */ uint8_t pad2;
    /* 0x008 */ unsigned int levelStartTime;
    /* 0x00c */ unsigned int replayLevelStartTime;
    /* 0x010 */ unsigned int playTime;
    /* 0x014 */ unsigned int replayTime;
};
static_assert(sizeof(ChapterSaveData) == 0x18, "ChapterSaveData size mismatch");

// PDB TI: 0x71ce / size: 0x130 (304 bytes)
struct SaveGameFlow {
    /* 0x000 */ int16_t currentGoal;
    /* 0x002 */ int16_t currentSubGoal1;
    /* 0x004 */ int16_t currentSubGoal2;
    /* 0x006 */ int16_t currentSubGoal3;
    /* 0x008 */ int16_t currentSubGoal4;
    /* 0x00a */ int16_t currentSubGoal5;
    /* 0x00c */ int16_t currentSubGoal6;
    /* 0x00e */ int16_t currentSubGoal7;
    /* 0x010 */ int16_t currentSubGoal8;
    /* 0x012 */ int16_t currentSubGoal9;
    /* 0x014 */ int16_t goalCompletedFlags;
    /* 0x016 */ int16_t pad;
    /* 0x018 */ LevelDialogueSaveData levelDialogue;
};
static_assert(sizeof(SaveGameFlow) == 0x130, "SaveGameFlow size mismatch");

// PDB TI: 0x71be / size: 0x818 (2072 bytes)
struct GlobalSaveTracker {
    /* 0x000 */ SaveGameHeader header;
    /* 0x060 */ int16_t nextChapterIndex;
    /* 0x062 */ int16_t controllerConfig;
    /* 0x064 */ int16_t loadoutChapterIndex;
    /* 0x066 */ int16_t language;
    /* 0x068 */ int16_t subtitleLanguage;
    /* 0x06a */ int16_t voiceLanguage;
    /* 0x06c */ int16_t currentPlayerObjectID;
    /* 0x06e */ int16_t mansionPlayerObjectID;
    /* 0x070 */ int16_t replayPlayerObjectID;
    /* 0x072 */ int16_t gameDifficultyLevel;
    /* 0x074 */ int16_t replayGameDifficultyLevel;
    /* 0x076 */ int16_t pad;
    /* 0x078 */ int16_t CurrentBirthID;
    /* 0x07a */ uint8_t invertCameraX;
    /* 0x07b */ uint8_t invertCameraY;
    /* 0x07c */ uint8_t invertAimX;
    /* 0x07d */ uint8_t invertAimY;
    /* 0x07e */ uint8_t combatMode;
    /* 0x07f */ uint8_t swimMode;
    /* 0x080 */ uint8_t gotGrenades;
    /* 0x081 */ uint8_t pad81;
    /* 0x082 */ int16_t playerCostume;
    /* 0x084 */ int16_t mansionPlayerCostume;
    /* 0x086 */ int16_t replayPlayerCostume;
    /* 0x088 */ unsigned int saveFlags;
    /* 0x08c */ SaveGameFlow mainFlow;
    /* 0x1bc */ SaveGameFlow mansionFlow;
    /* 0x2ec */ SaveGameFlow replayFlow;
    /* 0x41c */ int chronicle;
    /* 0x420 */ unsigned int darkChronicleFlags1;
    /* 0x424 */ unsigned int darkChronicleFlags2;
    /* 0x428 */ char musicName[64];
    /* 0x468 */ char replayMusicName[64];
    /* 0x4a8 */ char mansionMusicName[64];
    /* 0x4e8 */ unsigned int musicVolume;
    /* 0x4ec */ unsigned int soundVolume;
    /* 0x4f0 */ unsigned int voVolume;
    /* 0x4f4 */ int reverbType;
    /* 0x4f8 */ int reverbVolume;
    /* 0x4fc */ PlayerSaveData playerSaveData;
    /* 0x540 */ ChapterSaveData saveChapter[18];
    /* 0x6f0 */ int16_t pickedUpRewardCount;
    /* 0x6f2 */ int16_t pickedUpRewards[140];
    /* 0x80c */ int attackWaveVar;
    /* 0x810 */ int goalpoint;
    /* 0x814 */ unsigned int hintretired;
};
static_assert(sizeof(GlobalSaveTracker) == 0x818, "GlobalSaveTracker size mismatch");
static_assert(offsetof(GlobalSaveTracker, darkChronicleFlags1) == 0x420, "GlobalSaveTracker::darkChronicleFlags1 offset mismatch");
static_assert(offsetof(GlobalSaveTracker, playerSaveData) == 0x4fc, "GlobalSaveTracker::playerSaveData offset mismatch");
static_assert(offsetof(GlobalSaveTracker, saveChapter) == 0x540, "GlobalSaveTracker::saveChapter offset mismatch");
static_assert(offsetof(GlobalSaveTracker, goalpoint) == 0x810, "GlobalSaveTracker::goalpoint offset mismatch");

extern GlobalSaveTracker* GlobalSave;  // 0x0113f794 (PDB: 0x011425f4)
extern GlobalSaveTracker* GlobalSaved; // 0x0113f798 (PDB: 0x011425f8)

// SaveInfo functions (retail 0x005bd990..0x005c0e60)
// 0x005bd990 (PDB: 0x005c0100 / ?SAVE_GetCurrentChapter@@YAHXZ)
int SAVE_GetCurrentChapter();

// 0x005bd9b0..0x005be570? Retail 0x005becf0 (SAVE_ClearChapterForReplay / SAVE_ClearMemory)
void SAVE_ClearMemory(int chapter, bool save);

// 0x005be570 (PDB: 0x005c0ce0 / ?SAVE_SetLevelStartPlayTime@@YAXH_K@Z)
void SAVE_SetLevelStartPlayTime(int chapter, uint64_t playTime);

// 0x005be6f0 (PDB: 0x005c0e60 / ?SAVE_SaveCheckpointReplayGameRewards@@YAXXZ)
void SAVE_SaveCheckpointReplayGameRewards();

// 0x005be7f0 (PDB: 0x005c0f70 / ?SAVE_SetCurrentChapterPercentComplete@@YAXI_N@Z)
void SAVE_SetCurrentChapterPercentComplete(unsigned int percent, bool updateSaved);

// 0x005be820 (PDB: 0x005c0fa0 / ?SAVE_IsCurrentChapterCompleted@@YA_NXZ)
bool SAVE_IsCurrentChapterCompleted();

// 0x005be850 (PDB: 0x005c0fd0 / ?SAVE_WasChapterCompleted@@YA_NH@Z)
bool SAVE_WasChapterCompleted(int chapter);

// 0x005be8a0 (PDB: 0x005c1020 / ?SAVE_WasChapterTimeTrialCompleted@@YA_NH@Z)
bool SAVE_WasChapterTimeTrialCompleted(int chapter);

// 0x005be900 (PDB: 0x005c1080 / ?SAVE_WereAllTimeTrialsCompleted@@YA_NXZ)
bool SAVE_WereAllTimeTrialsCompleted();

// 0x005be970 (PDB: 0x005c10f0 / ?SAVE_WasChapterCompletedOnHard@@YA_NH@Z)
bool SAVE_WasChapterCompletedOnHard(int chapter);

// 0x005be9e0 (PDB: 0x005c1160 / ?SAVE_WasMansionPuzzleCompleted@@YA_NXZ)
bool SAVE_WasMansionPuzzleCompleted();

// 0x005bea00 (PDB: 0x005c1180 / ?SAVE_RememberPickedUpReward@@YA_NH@Z)
bool SAVE_RememberPickedUpReward(int uniqueID);

// 0x005bea50 (PDB: 0x005c11d0 / ?SAVE_RekillPickedUpRewards@@YAXXZ)
void SAVE_RekillPickedUpRewards();

// 0x005bedb0 (PDB: 0x005c1530 / ?SAVE_GetSaveFlow@@YAPAUSaveGameFlow@@H@Z)
SaveGameFlow* SAVE_GetSaveFlow(int chapter);

// 0x005bfb20 (PDB: 0x005c2b90? Update / Clear)
void SAVE_SaveEverythingInMemory();

// 0x005c0720 (PDB: 0x005c22c0? SAVE_RestoreChapter?)
void SAVE_ClearInstancesAndUnits();

#endif // GAME_SAVE_SAVEINFO_H
