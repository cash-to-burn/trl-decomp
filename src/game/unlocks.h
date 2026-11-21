#pragma once

#ifndef GAME_UNLOCKS_H
#define GAME_UNLOCKS_H

#include "common.h"

// PDB TI: 0x82f0
enum GameUnlockID {
    kNoGameUnlockID = 0,
    kPistolUpgrade1UnlockID = 1,
    kPistolUpgrade2UnlockID = 2,
    kPistolUpgrade3UnlockID = 3,
    kPistolUpgrade4UnlockID = 4,
    kPistolUpgrade5UnlockID = 5,
    kCostumeLaraLegend = 100,
    kCostumeLaraBiker = 101,
    kCostumeLaraBikerAlt = 102,
    kCostumeLaraWinter = 103,
    kCostumeLaraWinterAlt = 104,
    kCostumeLaraEvening = 105,
    kCostumeLaraEveningAlt = 106,
    kCostumeLaraYoung = 107,
    kCostumeLaraYoungAlt = 108,
    kCostumeLaraWinterAlt2 = 109,
    kCostumeLaraLegendAlt1 = 110,
    kCostumeLaraLegendAlt2 = 111,
    kCostumeLaraLegendAlt3 = 112,
    kCostumeLaraLegendAlt4 = 113,
    kCostumeLaraBusiness = 114,
    kCostumeLaraBusinessAlt = 115,
    kCostumeLaraCatsuit = 116,
    kCostumeLaraCatsuitSnow = 117,
    kCostumeLaraGoth = 118,
    kCostumeLaraGothAlt = 119,
    kCostumeLaraSpecialForces = 120,
    kCostumeLaraSpecialForcesAlt = 121,
    kCostumeLaraBikerNoJacket = 122,
    kCostumeLaraSwimsuit = 123,
    kCostumeLaraSwimsuitAlt = 124,
    kCostumeLaraEveningRed = 125,
    kCostumeLaraEveningAlt2 = 126,
    kCostumeLaraSport = 127,
    kCostumeLaraSportAlt = 128,
    kCostumeAmandaPlayer = 129,
    kCosutmeAmandaPlayerAlt = 130,
    kCostumeLaraWinterAlt3 = 131,
    kCostumeLaraWinterAlt4 = 132,
    kCostumeLaraWinterAlt5 = 133,
    kCostumeLaraWinterAlt6 = 134
};

// PDB TI: 0x82f5
enum UnlockCatagory {
    kUnlockCatConceptBio = 0,
    kUnlockCatCostumeVariations = 1,
    kUnlockCatGallery = 2,
    kUnlockCatModelView = 3,
    kUnlockCatSpecialCostumes = 4,
    kUnlockCatDebug = 5,
    kUnlockCatExtras = 6,
    kUnlockCatStory = 7,
    kUnlockCatUpgrades = 8,
    kUnlockCatCinematics = 9,
    kUnlockCatCount = 10
};

// PDB TI: 0x82cf / size: 0x10 (16 bytes)
struct UnlockItem {
    /* 0x000 */ int16_t nameTextID;
    /* 0x002 */ uint8_t gameUnlockID;
    /* 0x003 */ uint8_t catagory;
    /* 0x004 */ int16_t rewardLevelRule;
    /* 0x006 */ int16_t bronzeUnlockRule;
    /* 0x008 */ int16_t silverUnlockRule;
    /* 0x00a */ int16_t goldUnlockRule;
    /* 0x00c */ int specialFlags;

    // 0x0046e1c0 (PDB: 0x0046fb20 / ?IsUnlocked@UnlockItem@@QAE_NXZ)
    bool IsUnlocked();

    // 0x0046e4c0 (PDB: 0x0046fe20 / ?GetPercentUnlocked@UnlockItem@@QAEMXZ)
    float GetPercentUnlocked();
};
static_assert(sizeof(UnlockItem) == 0x10, "UnlockItem size mismatch");

// PDB TI: 0x82fb / size: 0x18 (24 bytes header + trailing unlockItems pointers)
struct UnlocksTable {
    /* 0x000 */ int16_t conceptBioCatName;
    /* 0x002 */ int16_t costumeVarCatName;
    /* 0x004 */ int16_t galleryCatName;
    /* 0x006 */ int16_t modelViewCatName;
    /* 0x008 */ int16_t specialCostumesCatName;
    /* 0x00a */ int16_t debugCatName;
    /* 0x00c */ int16_t extrasCatName;
    /* 0x00e */ int16_t storyCatName;
    /* 0x010 */ int16_t upgradesCatName;
    /* 0x012 */ int16_t cinematicsCatName;
    /* 0x014 */ int unlockCount;
    /* 0x018 */ UnlockItem* unlockItems[];

    // 0x0046e6c0 (PDB: 0x00470020)
    int GetUnlockedCount();

    // 0x0046e700 (PDB: 0x00470060)
    bool IsUnlockedByTextID(int16_t textID);

    // 0x0046e750 (PDB: 0x004700b0)
    bool IsUnlockedByUnlockID(GameUnlockID unlockID);

    // 0x0046e790 (PDB: 0x004700f0)
    float GetCatagoryMaxPercentToUnlock(UnlockCatagory catagory);

    // 0x0046e800 (PDB: 0x00470160)
    bool SetupLevelCompleteUnlocksText(bool& hasUnlockedCostume);

    // 0x0046e8f0 (PDB: 0x00470250)
    void UpdateGameValues();

    // 0x0046e910 (PDB: 0x00470270)
    void RememberUnlockedStatus();
};
static_assert(sizeof(UnlocksTable) == 0x18, "UnlocksTable header size mismatch");
static_assert(offsetof(UnlocksTable, unlockCount) == 0x14, "UnlocksTable::unlockCount offset mismatch");

#endif // GAME_UNLOCKS_H
