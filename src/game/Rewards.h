#pragma once

#ifndef GAME_REWARDS_H
#define GAME_REWARDS_H

#include "common.h"
#include "game/instance.h"

// PDB TI: 0xbcc0
enum RewardType {
    kBronzeReward = 0,
    kSilverReward = 1,
    kGoldReward = 2
};

// PDB TI: 0xbcc2 / size: 0x1c (28 bytes)
struct RewardIntroData : public GenericIntroData {
    /* 0x018 */ int16_t rewardType;
    /* 0x01a */ int16_t pad;
};
static_assert(sizeof(RewardIntroData) == 0x1c, "RewardIntroData size mismatch");

// 0x00464a10 (PDB: 0x004663d0)
void Reward_CollectBronze();

// 0x00464a90 (PDB: 0x00466450)
void Reward_CollectSilver();

// 0x00464b20 (PDB: 0x004664e0)
void Reward_CollectGold();

// 0x00464bb0 (PDB: 0x00466570)
int Reward_GetLevelBronzeCollected(int chapter);

// 0x00464bd0 (PDB: 0x00466590)
int Reward_GetLevelSilverCollected(int chapter);

// 0x00464bf0 (PDB: 0x004665b0)
int Reward_GetLevelGoldCollected(int chapter);

// 0x00464c10 (PDB: 0x004665d0)
int Reward_GetLevelBronzeTotal(int chapter);

// 0x00464c30 (PDB: 0x004665f0)
int Reward_GetLevelSilverTotal(int chapter);

// 0x00464c50 (PDB: 0x00466610)
int Reward_GetLevelGoldTotal(int chapter);

// 0x00464c70 (PDB: 0x00466630)
int Reward_GetPlayedBronzeCollected();

// 0x00464cc0 (PDB: 0x00466680)
int Reward_GetPlayedSilverCollected();

// 0x00464d10 (PDB: 0x004666d0)
int Reward_GetPlayedGoldCollected();

// 0x00464d60 (PDB: 0x00466720)
int Reward_GetPlayedTotalBronze();

// 0x00464db0 (PDB: 0x00466770)
int Reward_GetPlayedTotalSilver();

// 0x00464e00 (PDB: 0x004667c0)
int Reward_GetPlayedTotalGold();

// 0x00464e50 (PDB: 0x00466810)
void Reward_RefreshAllGameValues(bool onlyGlobal);

// 0x00465150 (PDB: 0x00466b10)
void Reward_Collect(Instance* instance);

#endif // GAME_REWARDS_H
