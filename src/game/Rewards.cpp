#include "game/Rewards.h"
#include "game/GameValue.h"
#include "game/globalinfo.h"
#include "game/Save/MSSave.h"
#include "game/Save/SaveInfo.h"
#include "game/stats.h"
#include "game/unlocks.h"

namespace {

using MenuConditionFn = bool (*)(void*);

// 0x004e5d00: Menu condition dispatch table lookup (condition 0x14 = IsMansionChapter)
MenuConditionFn GetMenuCondition(int conditionId) {
    return reinterpret_cast<MenuConditionFn (*)(int)>(0x004e5d00)(conditionId);
}

int GetEffectiveRewardChapter() {
    if (GetMenuCondition(0x14)(nullptr)) {
        return 2;
    }
    return SAVE_GetCurrentChapter();
}

void CollectRewardTier(int haveGameValue, int sumHaveGameValue, ptrdiff_t memberOffset) {
    if (!GlobalSave) {
        return;
    }
    const int chapter = GetEffectiveRewardChapter();
    uint8_t* field = reinterpret_cast<uint8_t*>(&GlobalSave->saveChapter[chapter]) + memberOffset;
    ++(*field);

    const float count = static_cast<float>(*field);
    SetGameValue(static_cast<GameValueType>(haveGameValue), count, true);
    SetGameValue(static_cast<GameValueType>(sumHaveGameValue + chapter), count, true);
    STATS_UpdateCurrentPercentComplete(false);
}

int GetPlayedCollectedByTier(ptrdiff_t memberOffset) {
    int total = 0;
    const int chapterCount = globalInfo->chapterCount;
    for (int i = 1; i < chapterCount; ++i) {
        if ((globalInfo->chapterList[i].chapterFlags & 2) != 0 &&
            GlobalSave->saveChapter[i].isLevelCompleted != 0) {
            const uint8_t* entry = reinterpret_cast<const uint8_t*>(&GlobalSave->saveChapter[i]);
            total += entry[memberOffset];
        }
    }
    return total;
}

int GetPlayedTotalByTier(int16_t ChapterSpec::*totalField) {
    if (!globalInfo || !GlobalSave) {
        return 0;
    }
    int total = 0;
    const int chapterCount = globalInfo->chapterCount;
    for (int i = 1; i < chapterCount; ++i) {
        if ((globalInfo->chapterList[i].chapterFlags & 2) != 0) {
            total += globalInfo->chapterList[i].*totalField;
        }
    }
    return total;
}

} // namespace

// 0x00464a10 (PDB: 0x004663d0)
void Reward_CollectBronze() {
    CollectRewardTier(kRewardBronzeHaveValue, kRewardBronze1Value - 1, offsetof(ChapterSaveData, bronzeRewards));
}

// 0x00464a90 (PDB: 0x00466450)
void Reward_CollectSilver() {
    CollectRewardTier(kRewardSilverHaveValue, kRewardSilver1Value - 1, offsetof(ChapterSaveData, silverRewards));
}

// 0x00464b20 (PDB: 0x004664e0)
void Reward_CollectGold() {
    CollectRewardTier(kRewardGoldHaveValue, kRewardGold1Value - 1, offsetof(ChapterSaveData, goldRewards));
}

// 0x00464bb0 (PDB: 0x00466570, SecuROM-hooked entry)
int Reward_GetLevelBronzeCollected(int chapter) {
    return GlobalSave->saveChapter[chapter].bronzeRewards;
}

// 0x00464bd0 (PDB: 0x00466590)
int Reward_GetLevelSilverCollected(int chapter) {
    return GlobalSave->saveChapter[chapter].silverRewards;
}

// 0x00464bf0 (PDB: 0x004665b0)
int Reward_GetLevelGoldCollected(int chapter) {
    return GlobalSave->saveChapter[chapter].goldRewards;
}

// 0x00464c10 (PDB: 0x004665d0)
int Reward_GetLevelBronzeTotal(int chapter) {
    if (chapter < globalInfo->chapterCount) {
        return globalInfo->chapterList[chapter].totalBronzeRewards;
    }
    return 0;
}

// 0x00464c30 (PDB: 0x004665f0)
int Reward_GetLevelSilverTotal(int chapter) {
    if (chapter < globalInfo->chapterCount) {
        return globalInfo->chapterList[chapter].totalSilverRewards;
    }
    return 0;
}

// 0x00464c50 (PDB: 0x00466610)
int Reward_GetLevelGoldTotal(int chapter) {
    if (chapter < globalInfo->chapterCount) {
        return globalInfo->chapterList[chapter].totalGoldRewards;
    }
    return 0;
}

// 0x00464c70 (PDB: 0x00466630)
int Reward_GetPlayedBronzeCollected() {
    return GetPlayedCollectedByTier(offsetof(ChapterSaveData, bronzeRewards));
}

// 0x00464cc0 (PDB: 0x00466680)
int Reward_GetPlayedSilverCollected() {
    return GetPlayedCollectedByTier(offsetof(ChapterSaveData, silverRewards));
}

// 0x00464d10 (PDB: 0x004666d0)
int Reward_GetPlayedGoldCollected() {
    return GetPlayedCollectedByTier(offsetof(ChapterSaveData, goldRewards));
}

// 0x00464d60 (PDB: 0x00466720)
int Reward_GetPlayedTotalBronze() {
    return GetPlayedTotalByTier(&ChapterSpec::totalBronzeRewards);
}

// 0x00464db0 (PDB: 0x00466770)
int Reward_GetPlayedTotalSilver() {
    return GetPlayedTotalByTier(&ChapterSpec::totalSilverRewards);
}

// 0x00464e00 (PDB: 0x004667c0)
int Reward_GetPlayedTotalGold() {
    return GetPlayedTotalByTier(&ChapterSpec::totalGoldRewards);
}

// 0x00464e50 (PDB: 0x00466810)
void Reward_RefreshAllGameValues(bool onlyGlobal) {
    const int chapter = GetEffectiveRewardChapter();
    const ChapterSpec& spec = globalInfo->chapterList[chapter];

    SetGameValue(kRewardBronzeTotalValue, static_cast<float>(spec.totalBronzeRewards), true);
    SetGameValue(kRewardSilverTotalValue, static_cast<float>(spec.totalSilverRewards), true);
    SetGameValue(kRewardGoldTotalValue, static_cast<float>(spec.totalGoldRewards), true);

    const ChapterSaveData& chSave = GlobalSave->saveChapter[chapter];
    SetGameValue(kRewardBronzeHaveValue, static_cast<float>(chSave.bronzeRewards), true);
    SetGameValue(kRewardSilverHaveValue, static_cast<float>(chSave.silverRewards), true);
    SetGameValue(kRewardGoldHaveValue, static_cast<float>(chSave.goldRewards), true);

    SetGameValue(kRewardBronzeSumTotal, static_cast<float>(Reward_GetPlayedTotalBronze()), true);
    SetGameValue(kRewardSilverSumTotal, static_cast<float>(Reward_GetPlayedTotalSilver()), true);
    SetGameValue(kRewardGoldSumTotal, static_cast<float>(Reward_GetPlayedTotalGold()), true);

    SetGameValue(kRewardBronzeSumHave, static_cast<float>(Reward_GetPlayedBronzeCollected()), true);
    SetGameValue(kRewardSilverSumHave, static_cast<float>(Reward_GetPlayedSilverCollected()), true);
    SetGameValue(kRewardGoldSumHave, static_cast<float>(Reward_GetPlayedGoldCollected()), true);

    if (onlyGlobal) {
        return;
    }

    int maxChapter = globalInfo->chapterCount;
    if (maxChapter >= 18) {
        maxChapter = 18;
    }
    for (int i = 1; i < maxChapter; ++i) {
        const ChapterSaveData& saveData = GlobalSave->saveChapter[i];
        const ChapterSpec& chSpec = globalInfo->chapterList[i];
        const int idxOffset = i - 1;
        SetGameValue(static_cast<GameValueType>(kRewardBronze1Value + idxOffset), static_cast<float>(saveData.bronzeRewards), true);
        SetGameValue(static_cast<GameValueType>(kRewardSilver1Value + idxOffset), static_cast<float>(saveData.silverRewards), true);
        SetGameValue(static_cast<GameValueType>(kRewardGold1Value + idxOffset), static_cast<float>(saveData.goldRewards), true);
        SetGameValue(static_cast<GameValueType>(kRewardBronze1Total + idxOffset), static_cast<float>(chSpec.totalBronzeRewards), true);
        SetGameValue(static_cast<GameValueType>(kRewardSilver1Total + idxOffset), static_cast<float>(chSpec.totalSilverRewards), true);
        SetGameValue(static_cast<GameValueType>(kRewardGold1Total + idxOffset), static_cast<float>(chSpec.totalGoldRewards), true);
    }
}

// 0x00465150 (PDB: 0x00466b10)
void Reward_Collect(Instance* instance) {
    if (!GlobalSave || !instance->introData || instance->introData->type != 0x11) {
        return;
    }

    const RewardIntroData* rewardData = reinterpret_cast<const RewardIntroData*>(instance->introData->AsGeneric());
    if (rewardData != nullptr && SAVE_RememberPickedUpReward(instance->introUniqueID)) {
        switch (rewardData->rewardType) {
        case kBronzeReward:
            Reward_CollectBronze();
            break;
        case kSilverReward:
            Reward_CollectSilver();
            break;
        case kGoldReward:
            Reward_CollectGold();
            break;
        default:
            break;
        }
    }

    globalInfo->unlockableTable->UpdateGameValues();

    const bool isMansion = GetMenuCondition(0x14)(nullptr);
    if (GlobalSave->header.replayChapter != 0 || isMansion) {
        SAVE_SaveCheckpointReplayGameRewards();
        // 0x005bbee0 sets autosave dirty/request flag at +0x9896 (m_DoAutosave in retail MSSave)
        reinterpret_cast<void (__thiscall*)(MSSave*)>(0x005bbee0)(MSSavePtr());
    }
}
