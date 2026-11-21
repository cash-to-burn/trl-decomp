#include "game/unlocks.h"
#include "game/GameValue.h"
#include "game/Rewards.h"
#include "game/Save/SaveInfo.h"
#include "game/globalinfo.h"
#include "game/main.h"

namespace {

const char* LocalStrGet(int textID) {
    return reinterpret_cast<const char* (*)(int)>(0x004e4050)(textID);
}

void RegisterScreenData(int slot, void* data) {
    reinterpret_cast<void (*)(int, void*)>(0x004f7570)(slot, data);
}

// 0x0046e480 (PDB: 0x0046fde0)
float PercentageUnlocked(int rule, int collected, int total) {
    const float pct = (static_cast<float>(collected) * 100.0f) / static_cast<float>(total);
    if (pct >= static_cast<float>(rule)) {
        return 100.0f;
    }
    return (pct * 100.0f) / static_cast<float>(rule);
}

bool CheckRewardRule(int rule, int collected, int total) {
    if (rule <= 0 || total == 0) {
        return true;
    }
    return rule <= (collected * 100) / total;
}

} // namespace

// 0x0046e1c0 (PDB: 0x0046fb20, SecuROM-hooked entry checks debugFlags4 & 0x400000)
bool UnlockItem::IsUnlocked() {
    if ((g_gameTracker.debugFlags4 & 0x400000) != 0) {
        return true;
    }

    if ((specialFlags & 0x1ff) != 0) {
        if ((specialFlags & 0x100) != 0 && (GlobalSave->header.flags & 0x40) != 0) {
            return true;
        }
        if ((specialFlags & 0x01) != 0 && (GlobalSave->header.flags & 0x40) == 0) {
            return false;
        }
        if ((specialFlags & 0x02) != 0 && (GlobalSave->header.flags & 0x80) == 0) {
            return false;
        }
        if (rewardLevelRule > 0 && (specialFlags & 0x10) != 0 &&
            !SAVE_WasChapterTimeTrialCompleted(rewardLevelRule)) {
            return false;
        }
        if ((specialFlags & 0x04) != 0 && !SAVE_WereAllTimeTrialsCompleted()) {
            return false;
        }
        if ((specialFlags & 0x08) != 0 && !SAVE_WasMansionPuzzleCompleted()) {
            return false;
        }
        if (rewardLevelRule > 0) {
            if ((specialFlags & 0x40) != 0 && !SAVE_WasChapterCompleted(rewardLevelRule)) {
                return false;
            }
            if ((specialFlags & 0x80) != 0 && !SAVE_WasChapterCompletedOnHard(rewardLevelRule)) {
                return false;
            }
        }
        if ((specialFlags & 0x20) != 0 && rewardLevelRule != 0) {
            const int curChapter = SAVE_GetCurrentChapter();
            if (*reinterpret_cast<int*>(0x010e57a8) == 6) {
                if (curChapter != rewardLevelRule) {
                    return false;
                }
            } else {
                const int16_t hdrChap = GlobalSave->header.currentChapter;
                if (hdrChap != rewardLevelRule) {
                    int nextChap = hdrChap + 1;
                    if (hdrChap < globalInfo->chapterCount) {
                        const ChapterSpec* spec = &globalInfo->chapterList[hdrChap];
                        if (spec->nextChapterNumber != 0) {
                            nextChap = spec->nextChapterNumber;
                        }
                    }
                    if (nextChap != rewardLevelRule || !SAVE_WasChapterCompleted(hdrChap)) {
                        return false;
                    }
                }
            }
        }
    }

    if (rewardLevelRule == 0) {
        if (!CheckRewardRule(bronzeUnlockRule, Reward_GetPlayedBronzeCollected(), Reward_GetPlayedTotalBronze())) {
            return false;
        }
        if (!CheckRewardRule(silverUnlockRule, Reward_GetPlayedSilverCollected(), Reward_GetPlayedTotalSilver())) {
            return false;
        }
        if (!CheckRewardRule(goldUnlockRule, Reward_GetPlayedGoldCollected(), Reward_GetPlayedTotalGold())) {
            return false;
        }
        return true;
    }

    if (rewardLevelRule > 0) {
        const int curChapter = SAVE_GetCurrentChapter();
        auto checkChapterTier = [&](int rule, int (*getHave)(int), int (*getTotal)(int)) -> bool {
            if (rule <= 0) {
                return true;
            }
            if (rewardLevelRule == curChapter && !SAVE_WasChapterCompleted(rewardLevelRule)) {
                return false;
            }
            return CheckRewardRule(rule, getHave(rewardLevelRule), getTotal(rewardLevelRule));
        };

        if (!checkChapterTier(bronzeUnlockRule, &Reward_GetLevelBronzeCollected, &Reward_GetLevelBronzeTotal)) {
            return false;
        }
        if (!checkChapterTier(silverUnlockRule, &Reward_GetLevelSilverCollected, &Reward_GetLevelSilverTotal)) {
            return false;
        }
        if (!checkChapterTier(goldUnlockRule, &Reward_GetLevelGoldCollected, &Reward_GetLevelGoldTotal)) {
            return false;
        }
    }

    return true;
}

// 0x0046e4c0 (PDB: 0x0046fe20)
float UnlockItem::GetPercentUnlocked() {
    if ((g_gameTracker.debugFlags4 & 0x400000) != 0) {
        return 100.0f;
    }

    float pctSum = 0.0f;
    float ruleCount = 0.0f;

    auto accumulateTier = [&](int rule, int have, int total) {
        if (rule > 0 && total != 0) {
            pctSum += PercentageUnlocked(rule, have, total);
            ruleCount += 1.0f;
        }
    };

    if (rewardLevelRule == 0) {
        accumulateTier(bronzeUnlockRule, Reward_GetPlayedBronzeCollected(), Reward_GetPlayedTotalBronze());
        accumulateTier(silverUnlockRule, Reward_GetPlayedSilverCollected(), Reward_GetPlayedTotalSilver());
        accumulateTier(goldUnlockRule, Reward_GetPlayedGoldCollected(), Reward_GetPlayedTotalGold());
    } else if (rewardLevelRule > 0) {
        const int curChapter = SAVE_GetCurrentChapter();
        if (rewardLevelRule == curChapter && catagory != kUnlockCatUpgrades && !SAVE_WasChapterCompleted(curChapter)) {
            return 0.0f;
        }
        accumulateTier(bronzeUnlockRule, Reward_GetLevelBronzeCollected(rewardLevelRule), Reward_GetLevelBronzeTotal(rewardLevelRule));
        accumulateTier(silverUnlockRule, Reward_GetLevelSilverCollected(rewardLevelRule), Reward_GetLevelSilverTotal(rewardLevelRule));
        accumulateTier(goldUnlockRule, Reward_GetLevelGoldCollected(rewardLevelRule), Reward_GetLevelGoldTotal(rewardLevelRule));
    }

    if (ruleCount > 0.0f) {
        return pctSum / ruleCount;
    }
    return 0.0f;
}

// 0x0046e6c0 (PDB: 0x00470020)
int UnlocksTable::GetUnlockedCount() {
    int count = 0;
    for (int i = 0; i < unlockCount; ++i) {
        if (unlockItems[i]->IsUnlocked()) {
            ++count;
        }
    }
    return count;
}

// 0x0046e700 (PDB: 0x00470060)
bool UnlocksTable::IsUnlockedByTextID(int16_t textID) {
    for (int i = 0; i < unlockCount; ++i) {
        if (unlockItems[i]->nameTextID == textID) {
            return unlockItems[i]->IsUnlocked();
        }
    }
    (void)LocalStrGet(textID);
    return false;
}

// 0x0046e750 (PDB: 0x004700b0)
bool UnlocksTable::IsUnlockedByUnlockID(GameUnlockID unlockID) {
    for (int i = 0; i < unlockCount; ++i) {
        if (static_cast<GameUnlockID>(unlockItems[i]->gameUnlockID) == unlockID) {
            return unlockItems[i]->IsUnlocked();
        }
    }
    return false;
}

// 0x0046e790 (PDB: 0x004700f0)
float UnlocksTable::GetCatagoryMaxPercentToUnlock(UnlockCatagory catagory) {
    float maxPct = 0.0f;
    for (int i = 0; i < unlockCount; ++i) {
        UnlockItem* item = unlockItems[i];
        if (item->catagory == catagory && !item->IsUnlocked()) {
            const float pct = item->GetPercentUnlocked();
            if (pct > maxPct) {
                maxPct = pct;
            }
        }
    }
    return maxPct;
}

// 0x0046e800 (PDB: 0x00470160)
bool UnlocksTable::SetupLevelCompleteUnlocksText(bool& hasUnlockedCostume) {
    bool catSeen[kUnlockCatCount] = {};
    bool unlockedAny = false;
    int slot = 0;
    const int16_t* catNames = &conceptBioCatName;

    for (int i = 0; i < unlockCount; ++i) {
        UnlockItem* item = unlockItems[i];
        if (item->specialFlags < 0) {
            continue;
        }
        if (!item->IsUnlocked()) {
            continue;
        }
        if ((item->specialFlags & 0x20) != 0) {
            continue;
        }
        const int cat = item->catagory;
        if (!catSeen[cat]) {
            const char* catStr = LocalStrGet(catNames[cat]);
            (void)LocalStrGet(item->nameTextID);
            RegisterScreenData(slot, const_cast<char*>(catStr));
            ++slot;
            catSeen[cat] = true;
            unlockedAny = true;
        }
    }

    hasUnlockedCostume = catSeen[kUnlockCatCostumeVariations] || catSeen[kUnlockCatSpecialCostumes];

    while (slot < kUnlockCatCount) {
        RegisterScreenData(slot, nullptr);
        ++slot;
    }

    return unlockedAny;
}

// 0x0046e8f0 (PDB: 0x00470250)
void UnlocksTable::UpdateGameValues() {
    SetGameValue(kUnlockNextUpgradeCatMaxPercent, GetCatagoryMaxPercentToUnlock(kUnlockCatUpgrades), true);
}

// 0x0046e910 (PDB: 0x00470270)
void UnlocksTable::RememberUnlockedStatus() {
    for (int i = 0; i < unlockCount; ++i) {
        UnlockItem* item = unlockItems[i];
        if (item->IsUnlocked()) {
            item->specialFlags |= static_cast<int>(0x80000000u);
        } else {
            item->specialFlags &= 0x7fffffff;
        }
    }
    SetGameValue(kUnlockNextUpgradeCatMaxPercent, GetCatagoryMaxPercentToUnlock(kUnlockCatUpgrades), true);
}
