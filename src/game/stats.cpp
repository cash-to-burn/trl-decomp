#include "game/stats.h"
#include "game/Rewards.h"
#include "game/Save/SaveInfo.h"
#include "game/globalinfo.h"

// 0x0046ac90 (PDB: 0x0046c640)
int STATS_PlayedChapterCount() {
    int count = 0;
    const int chapterCount = globalInfo->chapterCount;
    for (int i = 1; i < chapterCount && i < 18; ++i) {
        if (i == 2) {
            continue;
        }
        if ((globalInfo->chapterList[i].chapterFlags & 2) != 0 &&
            GlobalSave->saveChapter[i].isLevelCompleted != 0) {
            ++count;
        }
    }
    return count;
}

// 0x0046ad00 (PDB: 0x0046c6b0)
int STATS_PlayableChapterCount() {
    int count = 0;
    const int chapterCount = globalInfo->chapterCount;
    for (int i = 1; i < chapterCount; ++i) {
        if (i == 2) {
            continue;
        }
        if ((globalInfo->chapterList[i].chapterFlags & 2) != 0) {
            ++count;
        }
    }
    return count;
}

// 0x0046ad40 (PDB: 0x0046c6f0)
void STATS_UpdateCurrentPercentComplete(bool updateSaved) {
    const int totalPossibleInt =
        Reward_GetPlayedTotalGold() + Reward_GetPlayedTotalSilver() + Reward_GetPlayedTotalBronze();
    const float totalPossible = static_cast<float>(totalPossibleInt);

    const float playedCollected = static_cast<float>(
        Reward_GetPlayedGoldCollected() + Reward_GetPlayedSilverCollected() + Reward_GetPlayedBronzeCollected());

    float collectedFloat = playedCollected;
    if (!SAVE_IsCurrentChapterCompleted()) {
        const int chapter = SAVE_GetCurrentChapter();
        const int curRewards =
            Reward_GetLevelGoldCollected(chapter) +
            Reward_GetLevelSilverCollected(chapter) +
            Reward_GetLevelBronzeCollected(chapter);
        collectedFloat = playedCollected + static_cast<float>(curRewards);
        if (collectedFloat > totalPossible) {
            collectedFloat = totalPossible;
        }
    }

    float rewardRatio = 0.0f;
    if (totalPossible > 0.0f) {
        rewardRatio = collectedFloat / totalPossible;
    }

    const float chapterRatio =
        static_cast<float>(STATS_PlayedChapterCount()) /
        static_cast<float>(STATS_PlayableChapterCount());

    const float ratio = globalInfo->percentCompleteRatio;
    const float pct = (1.0f - ratio) * rewardRatio + chapterRatio * ratio;

    if (rewardRatio == 1.0f && chapterRatio == 1.0f) {
        SAVE_SetCurrentChapterPercentComplete(100, updateSaved);
    } else {
        SAVE_SetCurrentChapterPercentComplete(static_cast<unsigned int>(pct * 100.0f), updateSaved);
    }
}
