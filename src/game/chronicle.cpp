#include "game/chronicle.h"
#include "game/GameValue.h"
#include "game/Rewards.h"
#include "game/Save/SaveInfo.h"
#include "game/gameloop.h"
#include "game/globalinfo.h"
#include "game/main.h"
#include "game/unlocks.h"

namespace {

using MenuConditionFn = bool (*)(void*);

MenuConditionFn GetMenuCondition(int conditionId) {
    return reinterpret_cast<MenuConditionFn (*)(int)>(0x004e5d00)(conditionId);
}

void ApplyInventoryToGameValues(const PlayerInventory& inv) {
    SetGameValue(kPlayerHandgunsValue, static_cast<float>(inv.iInvHandguns), true);
    SetGameValue(kPlayerGearGrenades, static_cast<float>(inv.uInvGrenades), true);
    SetGameValue(kPlayerGearHealthPacks, static_cast<float>(inv.uInvHealthpacks), true);
    SetGameValue(kPlayerHeavyWeaponValue, static_cast<float>(inv.iInvHeavyWeapon), true);
}

void DebugLog(const char* fmt, const char* arg) {
    reinterpret_cast<void (*)(const char*, ...)>(0x00401c00)(fmt, arg);
}

} // namespace

// 0x004207b0 (PDB: 0x0041f7d0)
void CHRONICLE_SlideShow(const char* name, UIScreen* screen) {
    char imageName[64];
    std::sprintf(imageName, "%s_%d", name, 1);

    reinterpret_cast<void (*)(int, int)>(0x00438580)(0x50, 0);
    void* image = reinterpret_cast<void* (*)(const char*)>(0x00401480)(imageName);
    reinterpret_cast<void (*)(int, int)>(0x00438580)(0, 0);

    // Input action state check: poll input/window until action bit 0x10 or key bit 2 triggers
    auto isInputDone = []() -> bool {
        void* inputMgr = *reinterpret_cast<void**>(0x011015c0);
        void* dev = *reinterpret_cast<void**>(static_cast<uint8_t*>(inputMgr) + 0x18);
        const uint8_t* state = *reinterpret_cast<const uint8_t* const*>(dev);
        return (state[0x588] & 0x10) != 0;
    };

    while (!isInputDone()) {
        if ((reinterpret_cast<uint8_t (*)(int)>(0x00405450)(1) & 2) != 0) {
            break;
        }
        if (!reinterpret_cast<bool (*)()>(0x00401ab0)()) {
            break;
        }
        reinterpret_cast<void (*)()>(0x004e0320)();
        reinterpret_cast<void (*)(int, int, int, float, float)>(0x0040c600)(0, 0, 0, 65536.0f, 65536.0f);
        reinterpret_cast<void (*)(bool)>(0x0040c6c0)(false);
        reinterpret_cast<void (*)(void*, int, int, float, float, float, float, float, float)>(0x00401910)(
            image, 0, 0, 1.0f, 1.0f, 17.0f, 1.0f, 1.0f, 1.0f);
        if (screen != nullptr) {
            reinterpret_cast<void (__thiscall*)(UIScreen*)>(0x004f6fc0)(screen);
        }
        reinterpret_cast<void (*)()>(0x00432220)();
        reinterpret_cast<void (*)(bool)>(0x0040c840)(false);
        reinterpret_cast<void (*)()>(0x005d4d50)();
    }

    reinterpret_cast<void (*)(void*)>(0x00401410)(image);

    if (screen != nullptr) {
        const int topScreenID = reinterpret_cast<int (*)()>(0x004f7140)();
        const int16_t screenID = *reinterpret_cast<const int16_t*>(screen);
        if (topScreenID == screenID) {
            reinterpret_cast<void (*)()>(0x004f71a0)();
        }
    }
}

// 0x004208d0 (PDB: 0x0041f8f0)
void CHRONICLE_UpdatePlayerInventory() {
    if (GetMenuCondition(0x14)(nullptr)) {
        PlayerInventory* mansionInv = &GlobalSave->playerSaveData.mansionInventory;
        const bool isMansion99 = (std::strstr(g_gameTracker.baseAreaName, "mansion99") != nullptr);
        if (mansionInv->pad != 0) {
            const ChapterSpec& srcSpec = isMansion99 ? globalInfo->chapterList[0] : globalInfo->chapterList[2];
            *mansionInv = srcSpec.inventory;
            ApplyInventoryToGameValues(*mansionInv);
            if (!isMansion99) {
                mansionInv->pad = 0;
            }
        }
        return;
    }

    int16_t chapterIdx = GlobalSave->loadoutChapterIndex;
    if (chapterIdx < 0) {
        chapterIdx = GlobalSave->header.currentChapter;
    }

    const ChapterSpec* chapterSpec = nullptr;
    PlayerInventory* targetInv = nullptr;
    if (SAVE_IsCurrentChapterCompleted()) {
        chapterSpec = &globalInfo->chapterList[GlobalSave->header.replayChapter];
        targetInv = &GlobalSave->playerSaveData.completedLevelInventory;
    } else {
        chapterSpec = &globalInfo->chapterList[chapterIdx];
        targetInv = &GlobalSave->playerSaveData.inventory;
    }

    targetInv->iInvHandguns = chapterSpec->inventory.iInvHandguns;
    SetGameValue(kPlayerHandgunsValue, static_cast<float>(targetInv->iInvHandguns), true);

    targetInv->uInvLoadout = chapterSpec->inventory.uInvLoadout;

    if (targetInv->uInvGrenades <= chapterSpec->inventory.uInvGrenades) {
        targetInv->uInvGrenades = chapterSpec->inventory.uInvGrenades;
    }
    SetGameValue(kPlayerGearGrenades, static_cast<float>(targetInv->uInvGrenades), true);

    if (targetInv->uInvHealthpacks <= chapterSpec->inventory.uInvHealthpacks) {
        targetInv->uInvHealthpacks = chapterSpec->inventory.uInvHealthpacks;
    }
    SetGameValue(kPlayerGearHealthPacks, static_cast<float>(targetInv->uInvHealthpacks), true);

    SetGameValue(kPlayerHeavyWeaponValue, static_cast<float>(targetInv->iInvHeavyWeapon), true);
}

// 0x00420ad0 (PDB: 0x0041faf0)
void CHRONICLE_SetLoadoutChapter(int chapter) {
    if (chapter < globalInfo->chapterCount) {
        GlobalSave->loadoutChapterIndex = static_cast<int16_t>(chapter);
        CHRONICLE_UpdatePlayerInventory();
    }
}

// 0x00420af0 (PDB: 0x0041fb10)
void CHRONICLE_SwitchChapter(char* chapterName) {
    const int chapterCount = globalInfo->chapterCount;
    int foundIndex = -1;
    for (int i = 0; i < chapterCount; ++i) {
        if (::_stricmp(chapterName, globalInfo->chapterList[i].name) == 0) {
            foundIndex = i;
            break;
        }
    }

    if (foundIndex < 0) {
        DebugLog("chapter %s doesn't exist\n", chapterName);
        return;
    }

    if (SAVE_IsCurrentChapterCompleted()) {
        reinterpret_cast<void (*)()>(0x005c0720)();
        SetGameValue(kNextMissionValue, static_cast<float>(GlobalSave->nextChapterIndex), true);
        GAMELOOP_ChangeMode(8);
    } else {
        GlobalSave->nextChapterIndex = static_cast<int16_t>(foundIndex);
        GlobalSaved->nextChapterIndex = static_cast<int16_t>(foundIndex);
        SetCostumeValueFromChapter(foundIndex);
        if (GlobalSave->header.replayChapter == 0) {
            GlobalSaved->currentPlayerObjectID = GlobalSave->currentPlayerObjectID;
            GlobalSaved->playerCostume = GlobalSave->playerCostume;
        }
        GAMELOOP_ChangeMode(8);
    }

    GlobalSave->loadoutChapterIndex = -1;
    GlobalSaved->loadoutChapterIndex = -1;
}

// 0x00420bf0 (PDB: 0x0041fc10)
void CHRONICLE_SetChapterVars(int chapter) {
    const bool isMansion = GetMenuCondition(0x14)(nullptr);
    const ChapterSpec& spec = globalInfo->chapterList[chapter];

    if (GlobalSave->header.currentChapter != chapter || GlobalSave->header.replayChapter != 0) {
        SAVE_SetLevelStartPlayTime(chapter, g_gameTracker.playTime);
    }

    if (isMansion) {
        SetGameValue(kCurrentMissionValue, 2.0f, true);
        SetGameValue(kNextMissionValue, static_cast<float>(GlobalSave->header.currentChapter), true);
        GlobalSave->saveChapter[2].isLevelCompleted = 1;
        GlobalSaved->saveChapter[2].isLevelCompleted = 1;
        SAVE_RekillPickedUpRewards();
    } else if (GlobalSave->header.replayChapter == 0) {
        GlobalSave->header.currentChapter = static_cast<int16_t>(chapter);
        SetGameValue(kCurrentMissionValue, static_cast<float>(GlobalSave->header.currentChapter), true);

        const int nextMission = (spec.nextChapterNumber != 0)
            ? static_cast<int>(spec.nextChapterNumber)
            : (GlobalSave->header.currentChapter + 1);
        SetGameValue(kNextMissionValue, static_cast<float>(nextMission), true);

        if (spec.checkPointID != 0) {
            GlobalSave->header.checkPoint.checkPointID = spec.checkPointID;
            std::strcpy(GlobalSave->header.checkPoint.checkPointUnitName, spec.unit);
        }
    } else {
        SetGameValue(kCurrentMissionValue, static_cast<float>(GlobalSave->header.replayChapter), true);
        SetGameValue(kNextMissionValue, static_cast<float>(GlobalSave->header.currentChapter), true);

        if (spec.checkPointID != 0) {
            GlobalSave->header.replayCheckPoint.checkPointID = spec.checkPointID;
            std::strcpy(GlobalSave->header.replayCheckPoint.checkPointUnitName, spec.unit);
        }
    }

    GlobalSave->attackWaveVar = spec.attackWaveValue;
    GlobalSave->goalpoint = spec.goalpoint;
    Reward_RefreshAllGameValues(false);
    if (globalInfo->unlockableTable != nullptr) {
        globalInfo->unlockableTable->RememberUnlockedStatus();
    }
}

// 0x00420de0 (PDB: 0x0041fe00)
void CHRONICLE_ResetFlowInfo(int chapter) {
    SaveGameFlow* flow = SAVE_GetSaveFlow(chapter);
    std::memset(flow, 0, sizeof(SaveGameFlow));
    for (int id = kMainGoalTextID; id < kGameTextIDCount; ++id) {
        SetGameTextID(static_cast<GameTextIDType>(id), 0);
    }
}

// 0x00420e60 (PDB: 0x0041fe80)
void CHRONICLE_SetChapterInfo(int chapter, bool restart) {
    if (!restart) {
        std::strcpy(g_gameTracker.baseAreaName, globalInfo->chapterList[chapter].unit);
    }
    CHRONICLE_SetChapterVars(chapter);
    CHRONICLE_ResetFlowInfo(chapter);

    if (GetMenuCondition(0x14)(nullptr)) {
        void* uiSystem = *reinterpret_cast<void**>(0x01116140);
        if (uiSystem != nullptr) {
            const bool isMansionFlag = GetMenuCondition(0x14)(nullptr);
            // UISystemGame::LoadMansionUI(bool) at 0x004f87e0
            reinterpret_cast<void (__thiscall*)(void*, bool)>(0x004f87e0)(uiSystem, isMansionFlag);
        }
    }

    if (!restart) {
        CHRONICLE_UpdatePlayerInventory();
    }
    SAVE_SaveEverythingInMemory();
}

// 0x00420ef0 (PDB: 0x0041ff10)
int CHRONICLE_CheckChapter(char* name) {
    const ChapterSpec* currentSpec = &globalInfo->chapterList[GlobalSave->header.currentChapter];
    return ::_stricmp(name, currentSpec->name) == 0 ? 1 : 0;
}

// 0x00420f20 (PDB: 0x0041ff40)
void CHRONICLE_SetGoalPoint(int goalPoint) {
    GlobalSave->goalpoint = goalPoint;
}

// 0x00420f40 (PDB: 0x0041ff60)
int CHRONICLE_GetGoalPoint() {
    return GlobalSave->goalpoint;
}

// 0x00420f50 (PDB: 0x0041ff70)
void CHRONICLE_MarkCinematicViewed(unsigned int chronicleIndex) {
    if (chronicleIndex < 32u) {
        GlobalSave->darkChronicleFlags1 |= (1u << chronicleIndex);
    } else {
        GlobalSave->darkChronicleFlags2 |= (1u << (chronicleIndex - 32u));
    }
}

// 0x00420f80 (PDB: 0x0041ffa0)
int CHRONICLE_GetCurrentDarkChronicle() {
    return g_gameTracker.currentDarkChronicle;
}
