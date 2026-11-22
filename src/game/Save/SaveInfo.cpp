#include "game/Save/SaveInfo.h"

#include "game/GameValue.h"
#include "game/Rewards.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/Stream/stream.h"
#include "game/camera/camera.h"
#include "game/camera/cameracollide.h"
#include "game/chronicle.h"
#include "game/collide.h"
#include "game/globalinfo.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/player/player.h"
#include "game/state.h"
#include "game/stats.h"
#include "game/unlocks.h"
#include <cstdint>
#include <cstring>

namespace {

// External helpers called by SaveInfo.obj (matching exact retail addresses)
// 0x0040eea0: Retail C-heap allocator used by SaveDataWorkSpace / SAVE_ClearInstancesAndUnits
inline void* GameMalloc(size_t size)
{
    return reinterpret_cast<void* (*)(size_t)>(0x0040eea0)(size);
}

// 0x005d9b70: Retail C-heap free used by SaveDataWorkSpace / SAVE_ClearInstancesAndUnits
inline void GameFree(void* ptr)
{
    reinterpret_cast<void (*)(void*)>(0x005d9b70)(ptr);
}

// 0x00420e60 (PDB: 0x0041fe80 / ?CHRONICLE_SetChapterInfo@@YAXH_N@Z)
// Declared in chronicle.h; also local wrappers for remaining cross-module calls
// 0x0042e6d0 (PDB: 0x0042f610 / ?EVENT_GetMusic@@YAPADXZ)
inline const char* EVENT_GetMusic()
{
    return reinterpret_cast<const char* (*)()>(0x0042e6d0)();
}

// 0x00465320 (PDB: 0x00466ce0 / ?SCRIPT_GetSplineFrameNumber@@YAHPAUMultiSpline@@@Z)
inline int SCRIPT_GetSplineFrameNumber(MultiSpline* multiSpline)
{
    return reinterpret_cast<int (*)(MultiSpline*)>(0x00465320)(multiSpline);
}

// 0x00465330 (PDB: 0x00466cf0 / ?SCRIPT_GetMultiSpline@@YAPAUMultiSpline@@PAUInstance@@@Z)
inline MultiSpline* SCRIPT_GetMultiSpline(Instance* instance)
{
    return reinterpret_cast<MultiSpline* (*)(Instance*)>(0x00465330)(instance);
}

// 0x004eae60 (PDB: 0x004ec6a0 / ?UIFadeGroupTrigger@@YAXW4FadeGroupEnum@@@Z)
inline void UIFadeGroupTrigger(int group)
{
    reinterpret_cast<void (*)(int)>(0x004eae60)(group);
}

// 0x004e5d00: Menu condition dispatch table lookup (0x14 = IsMansionChapter, 0x26 = IsTimeTrialOrFrontend?)
using MenuConditionFn = bool (*)();
inline MenuConditionFn GetMenuConditionFn(int conditionId)
{
    return reinterpret_cast<MenuConditionFn (*)(int)>(0x004e5d00)(conditionId);
}

// 0x0054faf0 (PDB: 0x00551af0 / ?PADSHOCK_VibrationEnabled@@YA_NXZ)
inline bool PADSHOCK_VibrationEnabled()
{
    return reinterpret_cast<bool (*)()>(0x0054faf0)();
}

// 0x005a1740 (PDB: 0x005a4010 / ?PLAYER_GetNextHeavyWeapon@@YAHXZ)
inline int PLAYER_GetNextHeavyWeapon()
{
    return reinterpret_cast<int (*)()>(0x005a1740)();
}

// 0x005a1780 (PDB: 0x005a4050 / ?PLAYER_GetInvHeavyWeaponClipAmmo@@YAHXZ)
inline int PLAYER_GetInvHeavyWeaponClipAmmo()
{
    return reinterpret_cast<int (*)()>(0x005a1780)();
}

// 0x005a17d0 (PDB: 0x005a40a0 / ?PLAYER_GetInvHeavyWeaponBankAmmo@@YAHXZ)
inline int PLAYER_GetInvHeavyWeaponBankAmmo()
{
    return reinterpret_cast<int (*)()>(0x005a17d0)();
}

// 0x005c92c0 (PDB: 0x005cb990 / ?SOUND_GetMusicVolume@@YAHXZ)
inline int SOUND_GetMusicVolume()
{
    return reinterpret_cast<int (*)()>(0x005c92c0)();
}

// 0x005c9340 (PDB: 0x005cba10 / ?SOUND_GetSfxVolume@@YAHXZ)
inline int SOUND_GetSfxVolume()
{
    return reinterpret_cast<int (*)()>(0x005c9340)();
}

// 0x005c93b0 (PDB: 0x005cba80 / ?SOUND_GetSpeechVolume@@YAHXZ)
inline int SOUND_GetSpeechVolume()
{
    return reinterpret_cast<int (*)()>(0x005c93b0)();
}

// 0x005c95a0 (PDB: 0x005cbc70 / ?SOUND_SetSFXReverb@@YAXHH@Z)
inline void SOUND_SetSFXReverb(int reverbType, int reverbVolume)
{
    reinterpret_cast<void (*)(int, int)>(0x005c95a0)(reverbType, reverbVolume);
}

// 0x005c95d0 (PDB: 0x005cbca0 / ?SOUND_GetSFXReverbTarget@@YAXPAH0@Z)
inline void SOUND_GetSFXReverbTarget(int* reverbType, int* reverbVolume)
{
    reinterpret_cast<void (*)(int*, int*)>(0x005c95d0)(reverbType, reverbVolume);
}

// 0x005cfce0 (PDB: 0x005d27a0 / ?STREAM_AttackWaveNumActiveAttackers@@YAHPAUAttackWaveRuntime@@@Z)
inline int STREAM_AttackWaveNumActiveAttackers(void* runtime)
{
    return reinterpret_cast<int (*)(void*)>(0x005cfce0)(runtime);
}

// Static SaveInfo storage (matching retail addresses)
SaveInfo s_currentSaveBuffer;                                            // 0x011056b0 (in retail BSS)
SaveInfo s_savedSaveBuffer;                                              // backup buffer
SavedBasic* bufferSavedIntroArray[416];                                  // 0x01139080
SavedInfoTracker g_savedInfoTracker;                                     // 0x01139700
uint8_t s_savedDeadBits[SaveInfo::kDeadBitBytes];                        // 0x01139710
uint32_t s_checkpointEventVars[SaveInfo::kEventVarCount];                // 0x01139b90
int s_savedLoadoutChapterIndex = -1;                                     // 0x0113c750
uint32_t s_savedEventVars[SaveInfo::kEventVarCount];                     // 0x0113c758
uint8_t s_checkpointDeadBits[SaveInfo::kDeadBitBytes];                   // 0x0113f318
int numbufferedIntros = 0;                                               // 0x0113f79c

// 0x00458c90 (PDB: 0x0045a310 / ?INSTANCE_IntroduceSavedInstanceWithIntro@@YAPAUInstance@@PAUSavedIntroWithIntro@@PAUStreamUnit@@PAH@Z)
inline Instance* INSTANCE_IntroduceSavedInstanceWithIntro(SavedIntroWithIntro* saved, StreamUnit* unit, int* pOut)
{
    return reinterpret_cast<Instance* (*)(SavedIntroWithIntro*, StreamUnit*, int*)>(0x00458c90)(saved, unit, pOut);
}

// External engine globals referenced in SaveInfo.obj
uint32_t s_levelStartTimeHi = 0;                                         // 0x010e5764
uint32_t s_levelStartTimeLo = 0;                                         // 0x010e5760
Instance*& g_playerInstanceRef = *reinterpret_cast<Instance**>(0x010e52bc);
int& g_currentCostumeObjectID = *reinterpret_cast<int*>(0x010e56e4);
uint8_t& g_timeTrialActiveFlag = *reinterpret_cast<uint8_t*>(0x010e537c);
GameTracker& g_saveGameTracker = *reinterpret_cast<GameTracker*>(0x010e52b0);

// Sentinel floats checked against waterZ (0xcb7a0000 = -16384000.0f? wait: -1000000.0f? Wait hex float)
constexpr float kNoWaterZ = -16384000.0f;  // 0xcb7a0000 -> -1.6384e7f
constexpr float kAltWaterZ = 16384000.0f;  // 0x4b7a0000 -> +1.6384e7f

struct SavedBSPDelta {
    float x;
    float y;
    float z;
    int index;
};

struct SavedAttackWaveEntry {
    uint32_t waveID;
    uint8_t flags;
    uint8_t bornDoneCount;
    uint8_t deadDone;
    uint8_t pad;
};

inline SavedBasic* AsSavedBasic(void* p)
{
    return reinterpret_cast<SavedBasic*>(p);
}

inline int BlockByteSize(const SavedBasic* block)
{
    return static_cast<int>(block->shiftedSaveSize) * 4;
}

inline uint8_t* NextBlock(SavedBasic* block)
{
    return reinterpret_cast<uint8_t*>(block) + BlockByteSize(block);
}

inline cdc::Vector3 MakeZeroVec3()
{
    cdc::Vector3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    v.w = 0.0f;
    return v;
}

inline int16_t ActiveChapterIndex(const GlobalSaveTracker* tracker)
{
    return (tracker->header.replayChapter != 0)
        ? tracker->header.replayChapter
        : tracker->header.currentChapter;
}

inline cdc::Vector3 GetLevelSceneOffset(const Level* level)
{
    if (level != nullptr && level->terrain != nullptr) {
        return level->sceneCenterOffset;
    }
    return MakeZeroVec3();
}

} // namespace

// Global pointers / workspace
GlobalSaveTracker* GlobalSave = &s_currentSaveBuffer.globalSave;         // 0x0113f794
GlobalSaveTracker* GlobalSaved = &s_savedSaveBuffer.globalSave;          // 0x0113f798
SaveDataWorkSpace gSaveDataWorkSpace;                                    // 0x0113f7a0

// 0x005bd940 (PDB: 0x005c00b0 / ?GetStorage@SaveDataWorkSpace@@QAEPAUevControlSaveDataData@@H@Z)
evControlSaveDataData* SaveDataWorkSpace::GetStorage(int size)
{
    const int requiredSize = size + static_cast<int>(sizeof(evControlSaveDataData));
    if (requiredSize > m_size) {
        GameFree(m_storage);
        m_size = requiredSize;
        m_storage = reinterpret_cast<evControlSaveDataData*>(GameMalloc(static_cast<size_t>(requiredSize)));
    }
    m_storage->length = size;
    m_storage->data = m_storage + 1;
    return m_storage;
}

// 0x005bd980 (PDB: 0x005c00f0 / ?SAVE_GetBuffer@@YAPAEXZ)
uint8_t* SAVE_GetBuffer()
{
    return reinterpret_cast<uint8_t*>(g_savedInfoTracker.savedSaveInfo);
}

// 0x005bd990 (PDB: 0x005c0100 / ?SAVE_GetCurrentChapter@@YAHXZ)
int SAVE_GetCurrentChapter()
{
    return ActiveChapterIndex(GlobalSave);
}

// 0x005bd9b0 (PDB: 0x005c0120 / ?SAVE_ClearMemory@@YAX_N@Z)
void SAVE_ClearMemory(bool setDefaultValues)
{
    SaveInfo* cur = g_savedInfoTracker.currentSaveInfo;
    g_savedInfoTracker.InfoEnd = cur->InfoStart;
    std::memset(cur, 0, sizeof(SaveInfo));
    cur->magicNumber = SaveInfo::kMagicNumber;

    GlobalSave = &cur->globalSave;
    std::memset(bufferSavedIntroArray, 0, sizeof(bufferSavedIntroArray));
    GlobalSaved = &g_savedInfoTracker.savedSaveInfo->globalSave;

    cur->globalSave.header.replayChapter = 0;
    GlobalSave->header.currentTime = 0;
    g_savedInfoTracker.EndOfMemory = &cur->magicNumber;
    GlobalSave->header.checkPoint.checkPointID = 0;
    GlobalSave->header.playTimeSec = 0;
    numbufferedIntros = 0;
    s_levelStartTimeLo = 0;
    s_levelStartTimeHi = 0;
    SetGameValue(kTimeTrialTimerValue, 0.0f, true);
    GlobalSave->header.mansionPuzzleComplete = 0;
    GlobalSave->header.replayCheckPoint.checkPointID = 0;
    GlobalSave->header.mansionCheckPoint.checkPointID = 0;

    for (int i = 0; i < 18; ++i) {
        GlobalSave->saveChapter[i].bronzeRewards = 0;
        GlobalSave->saveChapter[i].silverRewards = 0;
        GlobalSave->saveChapter[i].goldRewards = 0;
        GlobalSave->saveChapter[i].isLevelCompleted = 0;
        GlobalSave->saveChapter[i].timeTrialCompleted = 0;
        GlobalSave->saveChapter[i].completedHard = 0;
        GlobalSave->saveChapter[i].levelStartTime = 0;
        GlobalSave->saveChapter[i].replayLevelStartTime = 0;
        GlobalSave->saveChapter[i].playTime = 0;
        GlobalSave->saveChapter[i].replayTime = 0;
    }

    if (globalInfo != nullptr && globalInfo->chapterList != nullptr) {
        std::strncpy(
            GlobalSave->header.mansionCheckPoint.checkPointUnitName,
            globalInfo->chapterList[2].unit,
            sizeof(GlobalSave->header.mansionCheckPoint.checkPointUnitName));
        GlobalSave->header.mansionCheckPoint.checkPointID = globalInfo->chapterList[2].checkPointID;
        GlobalSave->mansionPlayerObjectID = globalInfo->chapterList[2].playerObjectID;
        GlobalSave->mansionFlow.currentGoal = -1;
        GlobalSave->mansionFlow.currentSubGoal1 = -1;
        GlobalSave->mansionFlow.currentSubGoal2 = -1;
        GlobalSave->mansionFlow.currentSubGoal3 = -1;
        GlobalSave->mansionFlow.currentSubGoal4 = -1;
        GlobalSave->mansionFlow.currentSubGoal5 = -1;
        GlobalSave->mansionFlow.currentSubGoal6 = -1;
        GlobalSave->mansionFlow.currentSubGoal7 = -1;
        GlobalSave->mansionFlow.currentSubGoal8 = -1;
        GlobalSave->mansionFlow.currentSubGoal9 = -1;
        GlobalSave->mansionFlow.goalCompletedFlags = 0;
        GlobalSave->mansionMusicName[0] = '\0';
        GlobalSave->mansionFlow.levelDialogue.dialogueCount = 0;
        GlobalSave->mansionFlow.levelDialogue.textBlock[0] = '\0';
        GlobalSave->mansionFlow.levelDialogue.lineStartIndex[0] = 0;
    }

    GlobalSave->pickedUpRewardCount = 0;
    GlobalSave->loadoutChapterIndex = -1;
    GlobalSave->header.currentChapter = 1;
    GlobalSave->nextChapterIndex = 1;
    GlobalSave->goalpoint = 0;
    GlobalSave->chronicle = 0;
    GlobalSave->darkChronicleFlags1 = 0;
    GlobalSave->darkChronicleFlags2 = 0;
    GlobalSave->musicName[0] = '\0';
    GlobalSave->replayMusicName[0] = '\0';

    if (setDefaultValues) {
        GlobalSave->mansionPlayerCostume = 100;
        GlobalSave->replayPlayerCostume = 100;
        GlobalSave->playerCostume = 100;
        CAMERA_SetAxisInversionX(false);
        CAMERA_SetAimAxisInversionX(false);
        SetGameValue(kGameDifficultyValue, 1.0f, true);
        CAMERA_SetAxisInversionY(false);
        CAMERA_SetAimAxisInversionY(false);
        SetGameValue(kCombatModeValue, 0.0f, true);
        SetGameValue(kSubtitlesValue, -1.0f, true);
        SetGameValue(kWideScreenValue, 0.0f, true);
        SetGameValue(kSFXVolumeValue, 128.0f, true);
        SetGameValue(kMusicVolumeValue, 128.0f, true);
        SetGameValue(kVoiceVolumeValue, 128.0f, true);
    }

    GlobalSave->playerSaveData.valid = 0;
    GlobalSave->playerSaveData.abilities = 0;
    GlobalSave->playerSaveData.inventory.uInvLoadout = 0;
    GlobalSave->playerSaveData.inventory.iInvHandguns = -1;
    GlobalSave->playerSaveData.inventory.iInvHeavyWeapon = -1;
    GlobalSave->playerSaveData.inventory.holdingHeavyWeapon = 0;
    GlobalSave->playerSaveData.inventory.heavyWeaponClipAmmo = 0;
    GlobalSave->playerSaveData.inventory.heavyWeaponBankAmmo = 0;
    GlobalSave->playerSaveData.inventory.uInvGrenades = 0;
    GlobalSave->playerSaveData.inventory.uInvHealthpacks = 0;

    GlobalSave->playerSaveData.completedLevelInventory = GlobalSave->playerSaveData.inventory;
    GlobalSave->playerSaveData.mansionInventory = GlobalSave->playerSaveData.inventory;
    GlobalSave->playerSaveData.backupInventory = GlobalSave->playerSaveData.inventory;

    GlobalSave->mainFlow.currentGoal = -1;
    GlobalSave->mainFlow.currentSubGoal1 = -1;
    GlobalSave->mainFlow.currentSubGoal2 = -1;
    GlobalSave->mainFlow.currentSubGoal3 = -1;
    GlobalSave->mainFlow.currentSubGoal4 = -1;
    GlobalSave->mainFlow.currentSubGoal5 = -1;
    GlobalSave->mainFlow.currentSubGoal6 = -1;
    GlobalSave->mainFlow.currentSubGoal7 = -1;
    GlobalSave->mainFlow.currentSubGoal8 = -1;
    GlobalSave->mainFlow.currentSubGoal9 = -1;
    GlobalSave->mainFlow.goalCompletedFlags = 0;
    GlobalSave->mainFlow.levelDialogue.dialogueCount = 0;
    GlobalSave->mainFlow.levelDialogue.textBlock[0] = '\0';
    GlobalSave->mainFlow.levelDialogue.lineStartIndex[0] = 0;

    GlobalSave->replayFlow = GlobalSave->mainFlow;

    if (globalInfo != nullptr && globalInfo->unlockableTable != nullptr) {
        globalInfo->unlockableTable->UpdateGameValues();
    }
    Reward_RefreshAllGameValues(true);
    STATS_UpdateCurrentPercentComplete(true);

    std::memcpy(g_savedInfoTracker.savedSaveInfo, g_savedInfoTracker.currentSaveInfo, sizeof(SaveInfo));
}

// 0x005bdd10 (PDB: 0x005c0480 / ?SAVE_Init@@YAXXZ)
void SAVE_Init()
{
    g_savedInfoTracker.currentSaveInfo = &s_currentSaveBuffer;
    g_savedInfoTracker.savedSaveInfo = &s_savedSaveBuffer;
    SAVE_ClearMemory(true);
    g_savedInfoTracker.EndOfMemory = &s_currentSaveBuffer.magicNumber;
    GlobalSave = &g_savedInfoTracker.currentSaveInfo->globalSave;
    GlobalSaved = &g_savedInfoTracker.savedSaveInfo->globalSave;
    g_saveGameTracker.playTime = 0;
    g_savedInfoTracker.InfoEnd = g_savedInfoTracker.currentSaveInfo->InfoStart;
}

// 0x005bdd90 (PDB: 0x005c0500 / ?SAVE_UpdateSavedIntro@@YAPAUSavedIntro@@PAUInstance@@PAULevel@@PAU1@PAUevControlSaveDataData@@@Z)
SavedIntro* SAVE_UpdateSavedIntro(Instance* instance, Level* level, SavedIntro* savedIntro, evControlSaveDataData* extraData)
{
    const cdc::Vector3 offset = GetLevelSceneOffset(level);

    if (savedIntro != nullptr) {
        savedIntro->objectID = static_cast<uint16_t>(instance->object->uniqueID);
        savedIntro->savedID = kSavedIntro;
        savedIntro->introUniqueID = static_cast<uint16_t>(instance->introUniqueID);
        savedIntro->streamUnitID = static_cast<uint16_t>(instance->currentStreamUnitID);
        savedIntro->birthUnitID = static_cast<uint16_t>(instance->birthStreamUnitID);
        savedIntro->position.x = instance->position.x - offset.x;
        savedIntro->position.y = instance->position.y - offset.y;
        savedIntro->position.z = instance->position.z - offset.z;
        savedIntro->rotation.x = instance->rotation.x;
        savedIntro->rotation.y = instance->rotation.y;
        savedIntro->rotation.z = instance->rotation.z;
        savedIntro->flags = instance->iflags;
        savedIntro->flags2 = instance->iflags2;
        savedIntro->attachedUniqueID = static_cast<uint16_t>(instance->attachedID);
        if (extraData != nullptr) {
            std::memcpy(savedIntro + 1, extraData->data, static_cast<size_t>(extraData->length));
        }
    }
    return savedIntro;
}

// 0x005bde90 (PDB: 0x005c0600 / ?SAVE_UpdateSavedIntroWithIntro@@YAPAUSavedIntroWithIntro@@PAUInstance@@PAULevel@@PAU1@PAUevControlSaveDataData@@@Z)
SavedIntroWithIntro* SAVE_UpdateSavedIntroWithIntro(Instance* instance, Level* level, SavedIntroWithIntro* savedIntro, evControlSaveDataData* extraData)
{
    if (savedIntro == nullptr) {
        return nullptr;
    }

    const cdc::Vector3 offset = GetLevelSceneOffset(level);
    cdc::Vector3 relPos;
    relPos.x = instance->position.x - offset.x;
    relPos.y = instance->position.y - offset.y;
    relPos.z = instance->position.z - offset.z;
    relPos.w = 0.0f;

    const Intro* intro = instance->intro;
    const bool hasPos = (relPos.x != intro->position.x || relPos.y != intro->position.y || relPos.z != intro->position.z);
    const bool hasRot = (instance->rotation.x != intro->rotation.x || instance->rotation.y != intro->rotation.y || instance->rotation.z != intro->rotation.z);

    auto* basic = AsSavedBasic(savedIntro);
    basic->savedID = kSavedIntroWithIntro;
    basic->streamUnitID = static_cast<uint16_t>(instance->currentStreamUnitID);
    savedIntro->flags = instance->iflags;
    savedIntro->flags2 = instance->iflags2;
    savedIntro->attachedUniqueID = static_cast<unsigned int>(instance->attachedID);
    savedIntro->introUniqueID = static_cast<unsigned int>(instance->introUniqueID);
    savedIntro->bHasPosition = hasPos ? 1u : 0u;
    savedIntro->bHasRotation = hasRot ? 1u : 0u;

    auto* dst = reinterpret_cast<float*>(savedIntro + 1);
    if (hasPos) {
        dst[0] = relPos.x;
        dst[1] = relPos.y;
        dst[2] = relPos.z;
        dst += 3;
    }
    if (hasRot) {
        dst[0] = instance->rotation.x;
        dst[1] = instance->rotation.y;
        dst[2] = instance->rotation.z;
        dst += 3;
    }
    if (extraData != nullptr) {
        std::memcpy(dst, extraData->data, static_cast<size_t>(extraData->length));
    }
    return savedIntro;
}

// 0x005bdfb0 (PDB: 0x005c0720 / ?SAVE_BufferIntro@@YAXPAUSavedBasic@@@Z)
void SAVE_BufferIntro(SavedBasic* saved)
{
    if (numbufferedIntros >= 416) {
        return;
    }

    int slot = 0;
    while (slot < 416 && bufferSavedIntroArray[slot] != nullptr) {
        ++slot;
    }

    if (slot < 416) {
        bufferSavedIntroArray[slot] = saved;
        ++numbufferedIntros;
    }
}

// 0x005be060 (PDB: 0x005c07d0 / ?SAVE_IntroduceBufferIntros@@YAXXZ)
void SAVE_IntroduceBufferIntros()
{
    int remaining = numbufferedIntros;
    for (int i = 0; i < 416 && remaining > 0; ++i) {
        SavedBasic* entry = bufferSavedIntroArray[i];
        if (entry == nullptr) {
            continue;
        }
        --remaining;

        StreamUnit* unit = STREAM_GetStreamUnitWithID(entry->streamUnitID);
        if (unit == nullptr) {
            continue;
        }

        int deleted = 0;
        if (entry->savedID == kSavedIntro) {
            INSTANCE_IntroduceSavedInstance(reinterpret_cast<SavedIntro*>(entry), unit, &deleted);
        } else if (entry->savedID == kSavedIntroWithIntro) {
            INSTANCE_IntroduceSavedInstanceWithIntro(reinterpret_cast<SavedIntroWithIntro*>(entry), unit, &deleted);
        }

        if (deleted != 0) {
            SAVE_DeleteBlock(entry);
        }
        bufferSavedIntroArray[i] = nullptr;
        --numbufferedIntros;
    }
}

// 0x005be100 (PDB: 0x005c0870 / ?SAVE_IntroForStreamID@@YAXPAUStreamUnit@@@Z)
void SAVE_IntroForStreamID(StreamUnit* streamUnit)
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);
    const int streamUnitID = streamUnit->StreamUnitID;

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        if (block->savedID == kSavedIntro && block->streamUnitID == streamUnitID) {
            int introduced = 0;
            INSTANCE_IntroduceSavedInstance(reinterpret_cast<SavedIntro*>(block), streamUnit, &introduced);
            SAVE_DeleteBlock(block);
            infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
            continue;
        }
        block = AsSavedBasic(NextBlock(block));
    }
}

// 0x005be160 (PDB: 0x005c08d0 / ?SAVE_HasSavedIntro@@YAPAUSavedIntro@@H@Z)
SavedIntro* SAVE_HasSavedIntro(int uniqueID)
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        if (block->savedID == kSavedIntro) {
            auto* intro = reinterpret_cast<SavedIntro*>(block);
            if (static_cast<int16_t>(intro->introUniqueID) == uniqueID) {
                return intro;
            }
        } else if (block->savedID == kSavedIntroWithIntro) {
            auto* withIntro = reinterpret_cast<SavedIntroWithIntro*>(block);
            if (static_cast<int>(withIntro->introUniqueID) == uniqueID) {
                return reinterpret_cast<SavedIntro*>(withIntro);
            }
        }
        block = AsSavedBasic(NextBlock(block));
    }
    return nullptr;
}

// 0x005be1d0 (PDB: 0x005c0940 / ?SAVE_HasSavedLevel@@YAPAUSavedLevel@@H@Z)
SavedLevel* SAVE_HasSavedLevel(int streamUnitID)
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        if (block->savedID == kSavedLevel && block->streamUnitID == streamUnitID) {
            return reinterpret_cast<SavedLevel*>(block);
        }
        block = AsSavedBasic(NextBlock(block));
    }
    return nullptr;
}

// 0x005be210 (PDB: 0x005c0980 / ?SAVE_DeleteBlock@@YAXPAUSavedBasic@@@Z)
void SAVE_DeleteBlock(SavedBasic* saved)
{
    const int size = BlockByteSize(saved);
    uint8_t* start = reinterpret_cast<uint8_t*>(saved);
    uint8_t* next = start + size;
    uint8_t* infoEnd = reinterpret_cast<uint8_t*>(g_savedInfoTracker.InfoEnd);

    if (numbufferedIntros > 0) {
        for (int i = 0; i < 416; ++i) {
            uint8_t* entry = reinterpret_cast<uint8_t*>(bufferSavedIntroArray[i]);
            if (entry == start) {
                bufferSavedIntroArray[i] = nullptr;
            } else if (entry > start) {
                bufferSavedIntroArray[i] = AsSavedBasic(entry - size);
            }
        }
    }

    std::memmove(start, next, static_cast<size_t>(infoEnd - next));
    g_savedInfoTracker.InfoEnd = infoEnd - size;
}

// 0x005be280 (PDB: 0x005c09f0 / ?SAVE_DeleteInstance@@YAXPAUInstance@@@Z)
void SAVE_DeleteInstance(Instance* instance)
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        const unsigned int id = block->savedID;
        bool match = false;
        if (id == kSavedIntro) {
            match = (static_cast<int16_t>(reinterpret_cast<SavedIntro*>(block)->introUniqueID) == instance->introUniqueID);
        } else if (id == kSavedIntroWithIntro) {
            match = (static_cast<int>(reinterpret_cast<SavedIntroWithIntro*>(block)->introUniqueID) == instance->introUniqueID);
        } else if (id == kSavedIntroSmall) {
            match = (reinterpret_cast<SavedIntroSmall*>(block)->introUniqueID == instance->introUniqueID);
        } else if (id == kSavedIntroSpline) {
            match = (reinterpret_cast<SavedIntroSpline*>(block)->introUniqueID == instance->introUniqueID);
        }

        if (match) {
            SAVE_DeleteBlock(block);
            return;
        }
        block = AsSavedBasic(NextBlock(block));
    }
}

// 0x005be320 (PDB: 0x005c0a90 / ?SAVE_SetDeadDeadBit@@YAXH_N@Z)
void SAVE_SetDeadDeadBit(int uniqueID, bool set)
{
    if (uniqueID < 0 || uniqueID >= 0x4000) {
        return;
    }
    const int byteIdx = uniqueID >> 3;
    if (byteIdx >= SaveInfo::kDeadBitBytes) {
        return;
    }
    const uint8_t mask = static_cast<uint8_t>(1u << (uniqueID & 7));
    if (set) {
        g_savedInfoTracker.currentSaveInfo->deadBits[byteIdx] |= mask;
    } else {
        g_savedInfoTracker.currentSaveInfo->deadBits[byteIdx] &= ~mask;
    }
}

// 0x005be380 (PDB: 0x005c0af0 / ?SAVE_IsUniqueIDDeadDead@@YAHH@Z)
int SAVE_IsUniqueIDDeadDead(int uniqueID)
{
    if (uniqueID >= 0 && uniqueID < 0x4000) {
        const int byteIdx = uniqueID >> 3;
        if (byteIdx < SaveInfo::kDeadBitBytes) {
            const int bit = 1 << (uniqueID & 7);
            if ((g_savedInfoTracker.currentSaveInfo->deadBits[byteIdx] & bit) == bit) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x005be3d0 (PDB: 0x005c0b40 / ?SAVE_IsIntroDeadDead@@YAHPAUIntro@@@Z)
int SAVE_IsIntroDeadDead(Intro* intro)
{
    return SAVE_IsUniqueIDDeadDead(intro->UniqueID);
}

// 0x005be420 (PDB: 0x005c0b90 / ?SAVE_DoInstanceDeadDead@@YAXPAUInstance@@@Z)
void SAVE_DoInstanceDeadDead(Instance* instance)
{
    SAVE_DeleteInstance(instance);
    SAVE_SetDeadDeadBit(instance->introUniqueID, true);
}

// 0x005be470 (PDB: 0x005c0be0 / ?SAVE_MarkDeadDead@@YAXPAUInstance@@@Z)
void SAVE_MarkDeadDead(Instance* instance)
{
    instance->iflags |= 0x800000;
}

// 0x005be480 (PDB: 0x005c0bf0 / ?SAVE_UndestroyInstance@@YAXPAUInstance@@@Z)
void SAVE_UndestroyInstance(Instance* instance)
{
    SAVE_SetDeadDeadBit(instance->introUniqueID, false);
}

// 0x005be4d0 (PDB: 0x005c0c40 / ?SAVE_GetSavedSmallIntro@@YAPAUSavedIntroSmall@@PAUInstance@@@Z)
SavedIntroSmall* SAVE_GetSavedSmallIntro(Instance* instance)
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        if (block->savedID == kSavedIntroSmall) {
            auto* smallIntro = reinterpret_cast<SavedIntroSmall*>(block);
            if (smallIntro->introUniqueID == instance->introUniqueID) {
                return smallIntro;
            }
        }
        block = AsSavedBasic(NextBlock(block));
    }
    return nullptr;
}

// 0x005be520 (PDB: 0x005c0c90 / ?SAVE_GetIntroSpline@@YAPAUSavedIntroSpline@@PAUInstance@@@Z)
SavedIntroSpline* SAVE_GetIntroSpline(Instance* instance)
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        if (block->savedID == kSavedIntroSpline) {
            auto* spline = reinterpret_cast<SavedIntroSpline*>(block);
            if (spline->introUniqueID == instance->introUniqueID) {
                return spline;
            }
        }
        block = AsSavedBasic(NextBlock(block));
    }
    return nullptr;
}

// 0x005be570 (PDB: 0x005c0ce0 / ?SAVE_SetLevelStartPlayTime@@YAXH_K@Z)
void SAVE_SetLevelStartPlayTime(int chapter, uint64_t playTime)
{
    const unsigned int sec = static_cast<unsigned int>(playTime / 1000000ULL);
    if (GlobalSave->header.replayChapter != 0) {
        GlobalSave->saveChapter[chapter].replayLevelStartTime = sec;
        GlobalSaved->saveChapter[chapter].replayLevelStartTime = sec;
    } else {
        GlobalSave->saveChapter[chapter].levelStartTime = sec;
        GlobalSaved->saveChapter[chapter].levelStartTime = sec;
    }
}

// 0x005be5d0 (PDB: 0x005c0d40 / ?SAVE_UpdatePlayTime@@YAXXZ)
void SAVE_UpdatePlayTime()
{
    const uint64_t totalUsec = (static_cast<uint64_t>(s_levelStartTimeHi) << 32) | s_levelStartTimeLo;
    const bool isMansion = GetMenuConditionFn(0x14)();
    const int chap = isMansion ? 2 : SAVE_GetCurrentChapter();

    const unsigned int chapStartSec = (GlobalSave->header.replayChapter != 0)
        ? GlobalSave->saveChapter[chap].replayLevelStartTime
        : GlobalSave->saveChapter[chap].levelStartTime;

    const unsigned int totalSec = static_cast<unsigned int>(totalUsec / 1000000ULL);
    const unsigned int chapterSec = static_cast<unsigned int>(
        (totalUsec - static_cast<uint64_t>(chapStartSec) * 1000000ULL) / 1000000ULL);

    GlobalSave->header.playTimeSec = totalSec;
    GlobalSaved->header.playTimeSec = totalSec;

    if (GlobalSave->header.replayChapter != 0) {
        GlobalSave->saveChapter[chap].replayTime = chapterSec;
        GlobalSaved->saveChapter[chap].replayTime = chapterSec;
    } else {
        GlobalSave->saveChapter[chap].playTime = chapterSec;
        GlobalSaved->saveChapter[chap].playTime = chapterSec;
    }

    SetGameValue(kTimeToCompleteLevel, static_cast<float>(chapterSec), true);
    SetGameValue(kTotalPlayTimeValue, static_cast<float>(totalSec), true);
}

// 0x005be6f0 (PDB: 0x005c0e60 / ?SAVE_SaveCheckpointReplayGameRewards@@YAXXZ)
void SAVE_SaveCheckpointReplayGameRewards()
{
    const bool isMansion = GetMenuConditionFn(0x14)();
    const int chap = isMansion ? 2 : SAVE_GetCurrentChapter();

    GlobalSaved->pickedUpRewardCount = GlobalSave->pickedUpRewardCount;
    for (int i = 0; i < GlobalSave->pickedUpRewardCount; ++i) {
        GlobalSaved->pickedUpRewards[i] = GlobalSave->pickedUpRewards[i];
    }

    GlobalSaved->saveChapter[chap].bronzeRewards = GlobalSave->saveChapter[chap].bronzeRewards;
    GlobalSaved->saveChapter[chap].silverRewards = GlobalSave->saveChapter[chap].silverRewards;
    GlobalSaved->saveChapter[chap].goldRewards = GlobalSave->saveChapter[chap].goldRewards;
}

// 0x0046db80 (PDB: 0x004702f0 / ?SAVE_DebugSaveGame@@YAXXZ)
void SAVE_DebugSaveGame()
{
}

// 0x005be790 (PDB: 0x005c0f00 / ?SAVE_LoadSaveGame@@YAXXZ)
void SAVE_LoadSaveGame()
{
    g_saveGameTracker.levelDone = 4;
}

// 0x005be7a0 (PDB: 0x005c0f10 / ?SAVE_SizeOfFreeSpace@@YAHXZ)
int SAVE_SizeOfFreeSpace()
{
    return reinterpret_cast<uint8_t*>(g_savedInfoTracker.EndOfMemory)
        - reinterpret_cast<uint8_t*>(g_savedInfoTracker.InfoEnd);
}

// 0x005be7b0 (PDB: 0x005c0f20 / ?SAVE_StartTimeTrial@@YAXXZ)
void SAVE_StartTimeTrial()
{
    if (GlobalSave->header.replayChapter != 0) {
        g_timeTrialActiveFlag = 1;
        SetGameValue(
            kTimeTrialTimerValue,
            static_cast<float>(globalInfo->chapterList[GlobalSave->header.replayChapter].timeTrialTimeSec),
            true);
    }
}

// 0x005be7f0 (PDB: 0x005c0f70 / ?SAVE_SetCurrentChapterPercentComplete@@YAXI_N@Z)
void SAVE_SetCurrentChapterPercentComplete(unsigned int percent, bool updateSaved)
{
    GlobalSave->header.percentComplete = static_cast<uint8_t>(percent);
    if (updateSaved) {
        GlobalSaved->header.percentComplete = static_cast<uint8_t>(percent);
    }
}

// 0x005be820 (PDB: 0x005c0fa0 / ?SAVE_IsCurrentChapterCompleted@@YA_NXZ)
bool SAVE_IsCurrentChapterCompleted()
{
    const int chap = SAVE_GetCurrentChapter();
    return GlobalSave->saveChapter[chap].isLevelCompleted != 0;
}

// 0x005be850 (PDB: 0x005c0fd0 / ?SAVE_WasChapterCompleted@@YA_NH@Z)
bool SAVE_WasChapterCompleted(int chapter)
{
    if (GlobalSave == nullptr || chapter < 0 || chapter >= 18) {
        return false;
    }
    return GlobalSave->saveChapter[chapter].isLevelCompleted != 0;
}

// 0x005be8a0 (PDB: 0x005c1020 / ?SAVE_WasChapterTimeTrialCompleted@@YA_NH@Z)
bool SAVE_WasChapterTimeTrialCompleted(int chapter)
{
    if (GlobalSave != nullptr && chapter >= 0 && chapter < 18) {
        if (GlobalSave->saveChapter[chapter].timeTrialCompleted != 0) {
            return true;
        }
    }
    return false;
}

// 0x005be900 (PDB: 0x005c1080 / ?SAVE_WereAllTimeTrialsCompleted@@YA_NXZ)
bool SAVE_WereAllTimeTrialsCompleted()
{
    for (int i = 0; i < globalInfo->chapterCount; ++i) {
        if ((globalInfo->chapterList[i].chapterFlags & 1) == 0 && !SAVE_WasChapterTimeTrialCompleted(i)) {
            return false;
        }
    }
    return true;
}

// 0x005be970 (PDB: 0x005c10f0 / ?SAVE_WasChapterCompletedOnHard@@YA_NH@Z)
bool SAVE_WasChapterCompletedOnHard(int chapter)
{
    if (GlobalSave != nullptr && chapter >= 0 && chapter < 18) {
        if (GlobalSave->saveChapter[chapter].completedHard != 0) {
            return true;
        }
    }
    return false;
}

// 0x005be9d0 (PDB: 0x005c1150 / ?SAVE_WasGameCompleted@@YA_NH@Z)
bool SAVE_WasGameCompleted(int unused)
{
    (void)unused;
    return (GlobalSave->header.flags & 0x40) != 0;
}

// 0x005be9e0 (PDB: 0x005c1160 / ?SAVE_WasMansionPuzzleCompleted@@YA_NXZ)
bool SAVE_WasMansionPuzzleCompleted()
{
    return GlobalSave->header.mansionPuzzleComplete != 0;
}

// 0x005bea00 (PDB: 0x005c1180 / ?SAVE_RememberPickedUpReward@@YA_NH@Z)
bool SAVE_RememberPickedUpReward(int uniqueID)
{
    for (int i = 0; i < GlobalSave->pickedUpRewardCount; ++i) {
        if (GlobalSave->pickedUpRewards[i] == uniqueID) {
            return true;
        }
    }
    if (GlobalSave->pickedUpRewardCount < 140) {
        GlobalSave->pickedUpRewards[GlobalSave->pickedUpRewardCount++] = static_cast<int16_t>(uniqueID);
        return true;
    }
    return false;
}

// 0x005bea50 (PDB: 0x005c11d0 / ?SAVE_RekillPickedUpRewards@@YAXXZ)
void SAVE_RekillPickedUpRewards()
{
    for (int i = 0; i < GlobalSave->pickedUpRewardCount; ++i) {
        const int16_t uid = GlobalSave->pickedUpRewards[i];
        SAVE_SetDeadDeadBit(uid, true);
        Instance* inst = INSTANCE_Find(uid);
        if (inst != nullptr) {
            SAVE_DeleteInstance(inst);
        }
    }
}

// 0x005beb00 (PDB: 0x005c1280 / ?SAVE_ClearInstancesAndUnits@@YAXHPAPBD@Z)
void SAVE_ClearInstancesAndUnits(int numPrefixes, const char** unitPrefixes)
{
    uint16_t* keptStreamIDs = reinterpret_cast<uint16_t*>(
        GameMalloc(static_cast<size_t>(g_streamObjList->numObjects * 2)));
    int numKept = 0;

    for (int i = 0; i < g_streamObjList->numObjects; ++i) {
        const char* name = g_streamObjList->objects[i].name;
        if (std::strncmp(name, "mansion", 7) == 0 && name[7] >= '0' && name[7] <= '9') {
            keptStreamIDs[numKept++] = static_cast<uint16_t>(i);
        }
    }

    for (int p = 0; p < numPrefixes; ++p) {
        const size_t len = std::strlen(unitPrefixes[p]);
        for (int i = 0; i < g_streamObjList->numObjects; ++i) {
            const char* name = g_streamObjList->objects[i].name;
            if (std::strncmp(name, unitPrefixes[p], len) == 0 && name[len] >= '0' && name[len] <= '9') {
                keptStreamIDs[numKept++] = static_cast<uint16_t>(i);
            }
        }
    }

    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);
    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        bool keep = false;
        if (block->streamUnitID != 0) {
            for (int i = 0; i < numKept; ++i) {
                if (block->streamUnitID == keptStreamIDs[i]) {
                    keep = true;
                    break;
                }
            }
        } else {
            keep = true;
        }

        if (!keep) {
            SAVE_DeleteBlock(block);
            infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
            continue;
        }
        block = AsSavedBasic(NextBlock(block));
    }

    GlobalSave->musicName[0] = '\0';
    GlobalSave->header.sizeUsedInBlock = static_cast<int>(
        reinterpret_cast<uint8_t*>(g_savedInfoTracker.InfoEnd)
        - reinterpret_cast<uint8_t*>(g_savedInfoTracker.currentSaveInfo->InfoStart));

    std::memcpy(g_savedInfoTracker.savedSaveInfo, g_savedInfoTracker.currentSaveInfo, sizeof(SaveInfo));

    if (GlobalSave->header.replayChapter != 0) {
        std::memcpy(g_savedInfoTracker.savedSaveInfo->eventVars, s_savedEventVars, sizeof(s_savedEventVars));
        std::memcpy(g_savedInfoTracker.savedSaveInfo->deadBits, s_savedDeadBits, sizeof(s_savedDeadBits));
        g_savedInfoTracker.savedSaveInfo->globalSave.loadoutChapterIndex = static_cast<int16_t>(s_savedLoadoutChapterIndex);
    }

    GameFree(keptStreamIDs);
}

// 0x005becf0 (PDB: 0x005c1470 / ?SAVE_ClearChapterForReplay@@YAXH_N@Z)
void SAVE_ClearChapterForReplay(int chapter, bool save)
{
    SaveInfo* cur = g_savedInfoTracker.currentSaveInfo;
    if (save) {
        std::memcpy(s_savedEventVars, cur->eventVars, sizeof(s_savedEventVars));
        std::memcpy(s_savedDeadBits, cur->deadBits, sizeof(s_savedDeadBits));
        s_savedLoadoutChapterIndex = g_savedInfoTracker.savedSaveInfo->globalSave.loadoutChapterIndex;
    }

    std::memset(cur->eventVars, 0, sizeof(cur->eventVars));
    std::memset(cur->deadBits, 0, sizeof(cur->deadBits));
    cur->globalSave.loadoutChapterIndex = -1;
    std::memset(bufferSavedIntroArray, 0, sizeof(bufferSavedIntroArray));

    GlobalSave->replayMusicName[0] = '\0';
    GlobalSave->saveChapter[chapter].replayTime = 0;
    numbufferedIntros = 0;
    GlobalSaved->saveChapter[chapter].replayTime = 0;

    SAVE_RekillPickedUpRewards();
}

// 0x005bedb0 (PDB: 0x005c1530 / ?SAVE_GetSaveFlow@@YAAAUSaveGameFlow@@H@Z)
SaveGameFlow* SAVE_GetSaveFlow(int chapter)
{
    const bool isMansion = GetMenuConditionFn(0x14)();
    bool isReplay = false;
    if (GlobalSave != nullptr && chapter < 18) {
        int c = chapter;
        if (c == -1) {
            c = ActiveChapterIndex(GlobalSave);
        }
        if (c >= 0 && GlobalSave->saveChapter[c].isLevelCompleted != 0) {
            isReplay = true;
        }
    }

    if (isMansion) {
        return &GlobalSave->mansionFlow;
    }
    return isReplay ? &GlobalSave->replayFlow : &GlobalSave->mainFlow;
}

// 0x005bee20 (PDB: 0x005c15a0 / ?SAVE_PurgeAMemoryBlock@@YAHXZ)
int SAVE_PurgeAMemoryBlock()
{
    const uint8_t* infoEnd = reinterpret_cast<const uint8_t*>(g_savedInfoTracker.InfoEnd);
    SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);

    while (reinterpret_cast<const uint8_t*>(block) < infoEnd) {
        if (block->savedID == kSavedIntro) {
            if ((reinterpret_cast<SavedIntro*>(block)->flags & 0x100) != 0) {
                SAVE_DeleteBlock(block);
                return 1;
            }
        } else if (block->savedID == kSavedIntroWithIntro) {
            if ((reinterpret_cast<SavedIntroWithIntro*>(block)->flags & 0x100) != 0) {
                SAVE_DeleteBlock(block);
                return 1;
            }
        }
        block = AsSavedBasic(NextBlock(block));
    }
    return 0;
}

// 0x005bee90 (PDB: 0x005c1610 / ?SAVE_SaveableInstance@@YAHPAUInstance@@@Z)
int SAVE_SaveableInstance(Instance* instance)
{
    Object* obj = instance->object;
    const int oflags = obj->oflags;
    int saveType = 0;

    if (oflags < 0) {
        return 0;
    }
    if ((instance->iflags2 & 0x20000) != 0) {
        return 0;
    }
    if (obj == nullptr) {
        return 0;
    }
    if ((obj->oflags2 & 0x100000) != 0 && SAVE_IsUniqueIDDeadDead(instance->introUniqueID) == 0) {
        saveType = 1;
    } else if (instance == g_playerInstanceRef) {
        saveType = 1;
    } else if ((oflags & 0x20000000) != 0) {
        saveType = 1;
        if ((oflags & 1) != 0 && INSTANCE_Query(instance, 0x52) == 0) {
            return 0;
        }
    } else if ((instance->iflags & 0x100000) == 0) {
        return 3;
    } else if (INSTANCE_Query(instance, 0x52) != 0) {
        saveType = 1;
    } else {
        return 0;
    }

    if (instance->currentStreamUnitID == instance->birthStreamUnitID
        && instance->introUniqueID < 0x4000
        && instance->intro != nullptr) {
        saveType = 2;
    }
    return saveType;
}

// 0x005bef60 (PDB: 0x005c16e0 / ?SAVE_UpdateLevelWithSave@@YAXPAUStreamUnit@@@Z)
void SAVE_UpdateLevelWithSave(StreamUnit* streamUnit)
{
    Level* level = streamUnit->level;
    float baseZ = 0.0f;
    if (level->terrain != nullptr) {
        baseZ = level->sceneCenterOffset.z;
    }

    SavedLevel* saved = SAVE_HasSavedLevel(streamUnit->StreamUnitID);
    if (saved == nullptr) {
        return;
    }

    Terrain* terrain = level->terrain;
    uint8_t* waveList = reinterpret_cast<uint8_t*>(level->attackWaveList);

    const auto* bspDeltas = reinterpret_cast<const SavedBSPDelta*>(saved + 1);
    for (int i = 0; i < saved->numberBSPTreesSaved; ++i) {
        TerrainGroup* group = &terrain->terrainGroups[bspDeltas[i].index];
        group->localOffset.x = bspDeltas[i].x;
        group->localOffset.y = bspDeltas[i].y;
        group->localOffset.z = bspDeltas[i].z;
        group->globalOffset.x += group->localOffset.x;
        group->globalOffset.y += group->localOffset.y;
        group->globalOffset.z += group->localOffset.z;
        if ((group->flags & 0x04) != 0) {
            float* waterPtr = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(group) + 0x3c);
            *waterPtr = ((group->flags & 0x80) != 0) ? 4096.0f : 0.0f;
        }
    }

    // Note: Level::waterZ is at offset 0x04 in Level (mapped as terrain/waterZ)
    float* levelWaterZ = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(level) + 0x04);
    if (saved->waterZ == kNoWaterZ || saved->waterZ == kAltWaterZ) {
        *levelWaterZ = saved->waterZ;
    } else {
        *levelWaterZ = baseZ + saved->waterZ;
    }

    level->levelCount = static_cast<unsigned int>(saved->levelCount);

    if (waveList != nullptr) {
        const int numWaves = *reinterpret_cast<const int*>(waveList);
        const int alignedIds = (numWaves + 1) & ~1;
        const auto* idArray = reinterpret_cast<const uint16_t*>(waveList + 4);
        auto** runtimes = reinterpret_cast<uint8_t**>(waveList + 4 + alignedIds * 2);

        const auto* savedWaves = reinterpret_cast<const SavedAttackWaveEntry*>(bspDeltas + saved->numberBSPTreesSaved);
        for (int i = 0; i < numWaves; ++i) {
            if (static_cast<uint32_t>(idArray[i]) == savedWaves->waveID) {
                runtimes[i][0x04] = savedWaves->flags;
                runtimes[i][0x07] = savedWaves->bornDoneCount;
                runtimes[i][0x09] = savedWaves->deadDone;
                ++savedWaves;
            }
        }
    }

    if (saved->numberVMarkerUint32sSaved != 0) {
        auto* vmList = reinterpret_cast<uint8_t*>(level->vmarkerList);
        const int numVMarkers = *reinterpret_cast<const int*>(vmList);
        const int alignedVmIds = (numVMarkers + 1) & ~1;
        uint8_t* dst = vmList + 4 + alignedVmIds * 2;
        const uint8_t* src = reinterpret_cast<const uint8_t*>(bspDeltas + saved->numberBSPTreesSaved)
            + static_cast<int>(saved->numberAttackWavesSaved) * static_cast<int>(sizeof(SavedAttackWaveEntry));
        std::memcpy(dst, src, static_cast<size_t>(saved->numberVMarkerUint32sSaved));
    }

    // Mark level->terrain? Notice 0x5bf0d4 sets low 2 bits of [terrain + 0] (UnitChangeFlags |= 3)
    if (terrain != nullptr) {
        terrain->UnitChangeFlags |= 3;
    }
}

// 0x005bf0f0 (PDB: 0x005c1870 / ?SAVE_UpdateGlobalSaveTracker@@YAXXZ)
void SAVE_UpdateGlobalSaveTracker()
{
    GlobalSave->header.saveVersion = 0x0c26;
    GlobalSave->header.currentTime = g_saveGameTracker.currentTime;
    const bool isMansion = GetMenuConditionFn(0x14)();

    if (g_playerInstanceRef != nullptr) {
        if (!GetMenuConditionFn(0x26)()) {
            const uint32_t* playerInv = reinterpret_cast<const uint32_t*>(INSTANCE_Query(g_playerInstanceRef, 0x57));
            CheckPoint* cp = nullptr;
            if (isMansion) {
                cp = &GlobalSave->header.mansionCheckPoint;
            } else if (GlobalSave->header.replayChapter != 0) {
                cp = &GlobalSave->header.replayCheckPoint;
            } else {
                cp = &GlobalSave->header.checkPoint;
            }
            if (playerInv != nullptr) {
                std::memcpy(cp, playerInv, 0x18);
            }
        }

        if (g_playerInstanceRef != nullptr) {
            PlayerInventory* targetInv = nullptr;
            if (isMansion) {
                targetInv = &GlobalSave->playerSaveData.mansionInventory;
            } else {
                const int chap = SAVE_GetCurrentChapter();
                if (GlobalSave->header.replayChapter != 0 || GlobalSave->saveChapter[chap].isLevelCompleted != 0) {
                    targetInv = &GlobalSave->playerSaveData.completedLevelInventory;
                } else {
                    targetInv = &GlobalSave->playerSaveData.inventory;
                }
            }

            targetInv->iInvHandguns = static_cast<int8_t>(GetGameValue(kPlayerHandgunsValue));
            targetInv->iInvHeavyWeapon = static_cast<int8_t>(GetGameValue(kPlayerHeavyWeaponValue));
            if (targetInv->iInvHeavyWeapon >= 0) {
                targetInv->holdingHeavyWeapon = (targetInv->iInvHeavyWeapon == PLAYER_GetNextHeavyWeapon()) ? 1 : 0;
                targetInv->heavyWeaponClipAmmo = static_cast<uint16_t>(PLAYER_GetInvHeavyWeaponClipAmmo());
                targetInv->heavyWeaponBankAmmo = static_cast<uint16_t>(PLAYER_GetInvHeavyWeaponBankAmmo());
            } else {
                targetInv->holdingHeavyWeapon = 0;
                targetInv->heavyWeaponClipAmmo = 0;
                targetInv->heavyWeaponBankAmmo = 0;
            }
            targetInv->uInvGrenades = static_cast<uint8_t>(GetGameValue(kPlayerGearGrenades));
            targetInv->uInvHealthpacks = static_cast<uint8_t>(GetGameValue(kPlayerGearHealthPacks));
        }
    }

    if (GlobalSave->header.replayChapter == 0) {
        GlobalSave->header.currentChapter = static_cast<int16_t>(GetGameValue(kCurrentMissionValue));
        GlobalSave->nextChapterIndex = static_cast<int16_t>(GetGameValue(kNextMissionValue));
        GlobalSave->chronicle = CHRONICLE_GetCurrentDarkChronicle();
    }

    GlobalSave->musicVolume = static_cast<unsigned int>(SOUND_GetMusicVolume());
    GlobalSave->soundVolume = static_cast<unsigned int>(SOUND_GetSfxVolume());
    GlobalSave->voVolume = static_cast<unsigned int>(SOUND_GetSpeechVolume());
    GlobalSave->subtitleLanguage = static_cast<int16_t>(GetGameValue(kSubtitlesValue));
    GlobalSave->combatMode = static_cast<uint8_t>(GetGameValue(kCombatModeValue));
    GlobalSave->invertCameraX = CAMERA_GetAxisInversionX() ? 1 : 0;
    GlobalSave->invertCameraY = CAMERA_GetAxisInversionY() ? 1 : 0;
    GlobalSave->invertAimX = CAMERA_GetAimAxisInversionX() ? 1 : 0;
    GlobalSave->invertAimY = CAMERA_GetAimAxisInversionY() ? 1 : 0;

    if (isMansion) {
        GlobalSave->mansionPlayerObjectID = static_cast<int16_t>(g_currentCostumeObjectID);
        std::strcpy(GlobalSave->mansionMusicName, EVENT_GetMusic());
    } else if (GlobalSave->header.replayChapter != 0) {
        GlobalSave->replayPlayerObjectID = static_cast<int16_t>(g_currentCostumeObjectID);
        std::strcpy(GlobalSave->replayMusicName, EVENT_GetMusic());
    } else {
        GlobalSave->currentPlayerObjectID = static_cast<int16_t>(g_currentCostumeObjectID);
        std::strcpy(GlobalSave->musicName, EVENT_GetMusic());
    }

    SOUND_GetSFXReverbTarget(&GlobalSave->reverbType, &GlobalSave->reverbVolume);

    if (GetGameValue(kWideScreenValue) != 0.0f) {
        GlobalSave->saveFlags |= 1u;
    } else {
        GlobalSave->saveFlags &= ~1u;
    }

    if (PADSHOCK_VibrationEnabled()) {
        GlobalSave->header.flags |= 2;
    } else {
        GlobalSave->header.flags &= ~2;
    }
}

// 0x005bf400 (PDB: 0x005c1b80 / ?SAVE_RestoreFlowInfo@@YAXXZ)
void SAVE_RestoreFlowInfo()
{
    const int chap = ActiveChapterIndex(GlobalSave);
    SaveGameFlow* flow = SAVE_GetSaveFlow(chap);

    SetGameTextID(kMainGoalTextID, flow->currentGoal);
    SetGameTextID(kSubGoal1TextID, flow->currentSubGoal1);
    SetGameTextID(kSubGoal2TextID, flow->currentSubGoal2);
    SetGameTextID(kSubGoal3TextID, flow->currentSubGoal3);
    SetGameTextID(kSubGoal4TextID, flow->currentSubGoal4);
    SetGameTextID(kSubGoal5TextID, flow->currentSubGoal5);
    SetGameTextID(kSubGoal6TextID, flow->currentSubGoal6);
    SetGameTextID(kSubGoal7TextID, flow->currentSubGoal7);
    SetGameTextID(kSubGoal8TextID, flow->currentSubGoal8);
    SetGameTextID(kSubGoal9TextID, flow->currentSubGoal9);
}

// 0x005bf4c0 (PDB: 0x005c1c40 / ?SAVE_RestoreGlobalSaveTracker@@YAX_N@Z)
void SAVE_RestoreGlobalSaveTracker(bool restoreReplayState)
{
    GlobalSaveTracker* tracker = GlobalSave;
    if (tracker->header.saveVersion != 0x0c26) {
        SAVE_ClearMemory(true);
        return;
    }

    const uint64_t timeUsec = static_cast<uint64_t>(tracker->header.playTimeSec) * 1000000ULL;
    g_saveGameTracker.currentTime = tracker->header.currentTime;
    s_levelStartTimeLo = static_cast<uint32_t>(timeUsec & 0xffffffffu);
    s_levelStartTimeHi = static_cast<uint32_t>(timeUsec >> 32);

    if (restoreReplayState) {
        tracker->header.replayChapter = 0;
        GlobalSaved->header.replayChapter = 0;
        SetGameValue(kReplayMissionValue, 0.0f, true);
        SetGameValue(kTimeTrialTimerValue, 0.0f, true);
        g_timeTrialActiveFlag = 0;
    }

    const bool isMansion = GetMenuConditionFn(0x14)();
    if (isMansion) {
        SetGameValue(kCurrentMissionValue, 2.0f, true);
        SetGameValue(kNextMissionValue, static_cast<float>(GlobalSave->header.currentChapter), true);
        if (GlobalSave->header.mansionCheckPoint.checkPointUnitName[0] != '\0') {
            std::strcpy(g_saveGameTracker.baseAreaName, GlobalSave->header.mansionCheckPoint.checkPointUnitName);
        } else {
            std::strcpy(g_saveGameTracker.baseAreaName, globalInfo->chapterList[2].unit);
        }
    } else if (GlobalSave->header.replayChapter != 0) {
        SetGameValue(kReplayMissionValue, static_cast<float>(GlobalSave->header.replayChapter), false);
        SetGameValue(kCurrentMissionValue, static_cast<float>(GlobalSave->header.replayChapter), true);
        SetGameValue(kNextMissionValue, static_cast<float>(GlobalSave->header.currentChapter), true);
        if (GlobalSave->header.replayCheckPoint.checkPointUnitName[0] != '\0') {
            std::strcpy(g_saveGameTracker.baseAreaName, GlobalSave->header.replayCheckPoint.checkPointUnitName);
        } else {
            std::strcpy(g_saveGameTracker.baseAreaName, globalInfo->chapterList[0].unit);
        }
    } else {
        SetGameValue(kCurrentMissionValue, static_cast<float>(GlobalSave->header.currentChapter), true);
        if (GlobalSave->header.checkPoint.checkPointUnitName[0] != '\0') {
            std::strcpy(g_saveGameTracker.baseAreaName, GlobalSave->header.checkPoint.checkPointUnitName);
        } else {
            std::strcpy(g_saveGameTracker.baseAreaName, globalInfo->chapterList[0].unit);
        }
    }

    SetGameValue(kSFXVolumeValue, static_cast<float>(GlobalSave->soundVolume), true);
    SetGameValue(kMusicVolumeValue, static_cast<float>(GlobalSave->musicVolume), true);
    SetGameValue(kVoiceVolumeValue, static_cast<float>(GlobalSave->voVolume), true);
    SetGameValue(kSubtitlesValue, static_cast<float>(GlobalSave->subtitleLanguage), true);
    SetGameValue(kCombatModeValue, static_cast<float>(GlobalSave->combatMode), true);
    SetGameValue(kCameraXInvertedValue, GlobalSave->invertCameraX != 0 ? -1.0f : 1.0f, true);
    SetGameValue(kCameraYInvertedValue, GlobalSave->invertCameraY != 0 ? 1.0f : -1.0f, true);
    SetGameValue(kAimXInvertedValue, GlobalSave->invertAimX != 0 ? -1.0f : 1.0f, true);
    SetGameValue(kAimYInvertedValue, GlobalSave->invertAimY != 0 ? 1.0f : -1.0f, true);
    SetGameValue(kPadshockValue, (GlobalSave->header.flags & 2) != 0 ? 1.0f : 0.0f, true);
    SetGameValue(kWideScreenValue, (GlobalSave->saveFlags & 1u) != 0 ? 1.0f : 0.0f, true);

    SAVE_RestoreFlowInfo();
    SetGameValue(kControllerConfigValue, static_cast<float>(GlobalSave->controllerConfig), true);

    if (isMansion) {
        g_currentCostumeObjectID = GlobalSave->mansionPlayerObjectID;
    } else if (GlobalSave->header.replayChapter != 0) {
        g_currentCostumeObjectID = GlobalSave->replayPlayerObjectID;
    } else {
        g_currentCostumeObjectID = GlobalSave->currentPlayerObjectID;
    }

    const int16_t diff = (GlobalSave->header.replayChapter != 0)
        ? GlobalSave->replayGameDifficultyLevel
        : GlobalSave->gameDifficultyLevel;
    SetGameValue(kGameDifficultyValue, static_cast<float>(diff), true);

    if (GlobalSave->header.replayChapter == 0) {
        const int curChap = GlobalSave->header.currentChapter;
        int nextChap = curChap + 1;
        if (curChap < globalInfo->chapterCount && globalInfo->chapterList != nullptr
            && globalInfo->chapterList[curChap].nextChapterNumber != 0) {
            nextChap = globalInfo->chapterList[curChap].nextChapterNumber;
        }
        SetGameValue(kNextMissionValue, static_cast<float>(nextChap), true);
    }

    if (isMansion) {
        SetGameValue(kPlayerCostumeValue, static_cast<float>(GlobalSave->mansionPlayerCostume), true);
    } else if (GlobalSave->header.replayChapter == 0) {
        SetGameValue(
            kPlayerCostumeValue,
            static_cast<float>(GlobalSave->playerCostume),
            g_currentCostumeObjectID == 0);
    }

    SetGameValue(kPlayerGotGrenadesValue, GlobalSave->gotGrenades != 0 ? 1.0f : 0.0f, true);
    Reward_RefreshAllGameValues(false);
    UpdateChapterSaveGameValues();
    SOUND_SetSFXReverb(GlobalSave->reverbType, GlobalSave->reverbVolume);
}

// 0x005bf870 (PDB: 0x005c1ff0 / ?SAVE_RestoreGame@@YA_N_N@Z)
bool SAVE_RestoreGame(bool restoreReplayState)
{
    g_saveGameTracker.flags |= 0x200000;
    std::memcpy(g_savedInfoTracker.currentSaveInfo, g_savedInfoTracker.savedSaveInfo, sizeof(SaveInfo));
    GlobalSave = &g_savedInfoTracker.currentSaveInfo->globalSave;
    GlobalSaved = &g_savedInfoTracker.savedSaveInfo->globalSave;

    if (restoreReplayState && GlobalSave->header.replayChapter != 0) {
        std::memcpy(g_savedInfoTracker.currentSaveInfo->eventVars, s_savedEventVars, sizeof(s_savedEventVars));
        std::memcpy(g_savedInfoTracker.currentSaveInfo->deadBits, s_savedDeadBits, sizeof(s_savedDeadBits));
        GlobalSave->loadoutChapterIndex = static_cast<int16_t>(s_savedLoadoutChapterIndex);
        std::memcpy(g_savedInfoTracker.savedSaveInfo, g_savedInfoTracker.currentSaveInfo, sizeof(SaveInfo));
    }

    std::memcpy(s_checkpointEventVars, g_savedInfoTracker.currentSaveInfo->eventVars, sizeof(s_checkpointEventVars));
    std::memcpy(s_checkpointDeadBits, g_savedInfoTracker.currentSaveInfo->deadBits, sizeof(s_checkpointDeadBits));

    SAVE_RestoreGlobalSaveTracker(restoreReplayState);
    SAVE_RekillPickedUpRewards();
    if (globalInfo != nullptr && globalInfo->unlockableTable != nullptr) {
        globalInfo->unlockableTable->UpdateGameValues();
    }
    STATS_UpdateCurrentPercentComplete(false);
    CHRONICLE_SetChapterInfo(SAVE_GetCurrentChapter(), true);
    return true;
}

// 0x005bf990 (PDB: 0x005c2110 / ?AdvanceDialogue@@YAXH@Z)
void AdvanceDialogue(int numToRemove)
{
    SaveGameFlow* flow = SAVE_GetSaveFlow(ActiveChapterIndex(GlobalSave));
    const int count = flow->levelDialogue.dialogueCount;

    if (numToRemove >= count) {
        flow->levelDialogue.dialogueCount = 0;
        flow->levelDialogue.lineStartIndex[0] = 0;
        flow->levelDialogue.textBlock[0] = '\0';
        return;
    }

    if (numToRemove <= 0) {
        return;
    }

    const int16_t cutOff = flow->levelDialogue.lineStartIndex[numToRemove];
    const int16_t lastStart = flow->levelDialogue.lineStartIndex[count - 1];
    const int lastLen = static_cast<int>(std::strlen(flow->levelDialogue.textBlock + lastStart));
    const int remainLen = (lastStart + lastLen) - cutOff + 1;

    if (remainLen > 0) {
        std::memmove(
            flow->levelDialogue.textBlock,
            flow->levelDialogue.textBlock + cutOff,
            static_cast<size_t>(remainLen));
    }
    flow->levelDialogue.textBlock[remainLen] = '\0';

    for (int i = numToRemove; i < count; ++i) {
        flow->levelDialogue.lineStartIndex[i - numToRemove] =
            static_cast<int16_t>(flow->levelDialogue.lineStartIndex[i] - cutOff);
    }
    flow->levelDialogue.dialogueCount -= numToRemove;
}

// 0x005bfa50 (PDB: 0x005c21d0 / ?SAVE_RememberDialogue@@YAXPBD@Z)
void SAVE_RememberDialogue(const char* text)
{
    if (GlobalSave == nullptr) {
        return;
    }

    SaveGameFlow* flow = SAVE_GetSaveFlow(ActiveChapterIndex(GlobalSave));
    int textLen = static_cast<int>(std::strlen(text)) + 1;
    if (textLen > 256) {
        textLen = 256;
    }

    int endOffset = 0;
    while (flow->levelDialogue.dialogueCount > 0) {
        const int16_t lastIdx = flow->levelDialogue.lineStartIndex[flow->levelDialogue.dialogueCount - 1];
        endOffset = lastIdx + static_cast<int>(std::strlen(flow->levelDialogue.textBlock + lastIdx)) + 1;
        if (flow->levelDialogue.dialogueCount < 10 && endOffset + textLen <= 256) {
            break;
        }
        AdvanceDialogue(1);
    }

    if (flow->levelDialogue.dialogueCount == 0) {
        endOffset = 0;
    }

    std::strncpy(flow->levelDialogue.textBlock + endOffset, text, static_cast<size_t>(textLen - 1));
    flow->levelDialogue.textBlock[endOffset + textLen - 1] = '\0';
    flow->levelDialogue.lineStartIndex[flow->levelDialogue.dialogueCount++] = static_cast<int16_t>(endOffset);
}

// 0x005bfb20 (PDB: 0x005c22a0 / ?SAVE_ForgetDialogues@@YAXXZ)
void SAVE_ForgetDialogues()
{
    if (GlobalSave == nullptr) {
        return;
    }

    const int chap = ActiveChapterIndex(GlobalSave);
    SaveGameFlow* flow = SAVE_GetSaveFlow(chap);
    flow->levelDialogue.dialogueCount = 0;
    flow->levelDialogue.lineStartIndex[0] = 0;
    flow->levelDialogue.textBlock[0] = '\0';
}

// 0x005bfc60 (PDB: 0x005c23e0 / ?SAVE_GetDialogueText@@YAPBDH@Z)
const char* SAVE_GetDialogueText(int index)
{
    if (GlobalSave == nullptr) {
        return "";
    }
    SaveGameFlow* flow = SAVE_GetSaveFlow(ActiveChapterIndex(GlobalSave));
    if (index >= flow->levelDialogue.dialogueCount || index < 0) {
        return "";
    }
    return &flow->levelDialogue.textBlock[flow->levelDialogue.lineStartIndex[index]];
}

// 0x005bfca0 (PDB: 0x005c2420 / ?SAVE_GetDialogueCount@@YAHXZ)
int SAVE_GetDialogueCount()
{
    if (GlobalSave == nullptr) {
        return 0;
    }
    SaveGameFlow* flow = SAVE_GetSaveFlow(ActiveChapterIndex(GlobalSave));
    return flow->levelDialogue.dialogueCount;
}

// 0x005bfcd0 (PDB: 0x005c2450 / ?SAVE_GetSavedBlock@@YAPAUSavedBasic@@HH@Z)
SavedBasic* SAVE_GetSavedBlock(int savedID, int sizeBytes)
{
    const int dwords = ((sizeBytes + 3) >> 2);
    if (dwords < 64) {
        const int alignedBytes = dwords * 4;
        while (true) {
            if (reinterpret_cast<uint8_t*>(g_savedInfoTracker.InfoEnd) + alignedBytes
                < reinterpret_cast<uint8_t*>(g_savedInfoTracker.EndOfMemory)) {
                SavedBasic* block = AsSavedBasic(g_savedInfoTracker.InfoEnd);
                g_savedInfoTracker.InfoEnd = reinterpret_cast<uint8_t*>(block) + alignedBytes;
                block->shiftedSaveSize = static_cast<unsigned short>(dwords);
                block->savedID = static_cast<unsigned short>(savedID);
                block->streamUnitID = 0;
                return block;
            }
            if (SAVE_PurgeAMemoryBlock() == 0) {
                break;
            }
        }
    }
    return nullptr;
}

// 0x005bfd80 (PDB: 0x005c2500 / ?SAVE_CreatedSavedLevel@@YAPAUSavedLevel@@HPAULevel@@@Z)
SavedLevel* SAVE_CreatedSavedLevel(int streamUnitID, Level* level)
{
    Terrain* terrain = level->terrain;
    uint8_t* waveList = reinterpret_cast<uint8_t*>(level->attackWaveList);
    uint8_t* vmList = reinterpret_cast<uint8_t*>(level->vmarkerList);

    int numWavesToSave = 0;
    if (waveList != nullptr) {
        const int numWaves = *reinterpret_cast<const int*>(waveList);
        const int alignedIds = (numWaves + 1) & ~1;
        auto* const* runtimes = reinterpret_cast<uint8_t* const*>(waveList + 4 + alignedIds * 2);
        auto* const* specs = reinterpret_cast<uint8_t* const*>(waveList + 4 + (alignedIds + numWaves * 2 + 2) * 2);
        for (int i = 0; i < numWaves; ++i) {
            uint8_t* rt = runtimes[i];
            if ((rt[4] & 0x40) == 0) {
                uint8_t* spec = specs[i];
                const int active = STREAM_AttackWaveNumActiveAttackers(rt);
                if (rt[4] != spec[0] || static_cast<int>(rt[7]) + active < static_cast<int>(spec[1])) {
                    ++numWavesToSave;
                }
            }
        }
    }

    int numVmUint32sToSave = 0;
    if (vmList != nullptr) {
        const int numVMarkers = *reinterpret_cast<const int*>(vmList);
        const int alignedIds = (numVMarkers + 1) & ~1;
        const int numDwords = (numVMarkers + 31) >> 5;
        const auto* bits = reinterpret_cast<const uint32_t*>(vmList + 4 + alignedIds * 2);
        const uint8_t* entries = vmList + 4 + (alignedIds + numDwords * 2 + 2) * 2;
        uint32_t word = bits[0];
        uint32_t mask = 1u;
        int bitIdx = 0;
        for (int i = 0; i < numVMarkers; ++i) {
            const uint16_t flags = *reinterpret_cast<const uint16_t*>(entries + i * 0x24 + 0x20);
            if ((flags & 0x4000) == 0) {
                const bool bitSet = (word & mask) != 0;
                const bool defSet = (flags & 0x8000) != 0;
                if (bitSet != defSet) {
                    numVmUint32sToSave = numDwords;
                    break;
                }
            }
            mask <<= 1;
            if (mask == 0) {
                ++bitIdx;
                word = bits[bitIdx];
                mask = 1u;
            }
        }
    }

    bool waterDirty = false;
    int numBSPTreesToSave = 0;
    if ((terrain->UnitChangeFlags & 3) != 0 || numWavesToSave > 0 || numVmUint32sToSave > 0) {
        if ((terrain->UnitChangeFlags & 3) != 0) {
            waterDirty = true;
        }
        for (int i = 0; i < terrain->numTerrainGroups; ++i) {
            const TerrainGroup& grp = terrain->terrainGroups[i];
            if ((grp.flags & 3) == 0 && (grp.localOffset.x != 0.0f || grp.localOffset.y != 0.0f || grp.localOffset.z != 0.0f)) {
                ++numBSPTreesToSave;
            }
        }
    }

    if (numBSPTreesToSave + numVmUint32sToSave + numWavesToSave <= 0 && !waterDirty) {
        SavedLevel* existing = SAVE_HasSavedLevel(streamUnitID);
        if (existing != nullptr) {
            SAVE_DeleteBlock(AsSavedBasic(existing));
        }
        return existing;
    }

    // Delete any existing SavedLevel block for this streamUnitID before allocating updated block
    {
        uint8_t* infoEnd = reinterpret_cast<uint8_t*>(g_savedInfoTracker.InfoEnd);
        SavedBasic* block = AsSavedBasic(g_savedInfoTracker.currentSaveInfo->InfoStart);
        while (reinterpret_cast<uint8_t*>(block) < infoEnd) {
            if (block->savedID == kSavedLevel && block->streamUnitID == streamUnitID) {
                SAVE_DeleteBlock(block);
                break;
            }
            block = AsSavedBasic(NextBlock(block));
        }
    }

    const int blockBytes = (numVmUint32sToSave + numWavesToSave * 2 + numBSPTreesToSave * 4) * 4 + static_cast<int>(sizeof(SavedLevel));
    SavedLevel* saved = reinterpret_cast<SavedLevel*>(SAVE_GetSavedBlock(kSavedLevel, blockBytes));
    if (saved == nullptr) {
        return nullptr;
    }

    saved->streamUnitID = static_cast<uint16_t>(streamUnitID);
    const float levelWaterZ = *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(level) + 0x04);
    const float sceneZ = (level->terrain != nullptr) ? level->sceneCenterOffset.z : 0.0f;
    if (levelWaterZ == kNoWaterZ || levelWaterZ == kAltWaterZ) {
        saved->waterZ = levelWaterZ;
    } else {
        saved->waterZ = levelWaterZ - sceneZ;
    }

    saved->levelCount = static_cast<int8_t>(level->levelCount);
    saved->numberBSPTreesSaved = static_cast<int8_t>(numBSPTreesToSave);

    auto* bspDst = reinterpret_cast<SavedBSPDelta*>(saved + 1);
    int bspWritten = 0;
    for (int i = 0; i < terrain->numTerrainGroups; ++i) {
        const TerrainGroup& grp = terrain->terrainGroups[i];
        if ((grp.flags & 3) == 0 && (grp.localOffset.x != 0.0f || grp.localOffset.y != 0.0f || grp.localOffset.z != 0.0f)) {
            bspDst[bspWritten].x = grp.localOffset.x;
            bspDst[bspWritten].y = grp.localOffset.y;
            bspDst[bspWritten].z = grp.localOffset.z;
            bspDst[bspWritten].index = i;
            ++bspWritten;
        }
    }

    saved->numberAttackWavesSaved = static_cast<int8_t>(numWavesToSave);
    if (numWavesToSave > 0 && waveList != nullptr) {
        const int numWaves = *reinterpret_cast<const int*>(waveList);
        const int alignedIds = (numWaves + 1) & ~1;
        const auto* idArray = reinterpret_cast<const uint16_t*>(waveList + 4);
        auto* const* runtimes = reinterpret_cast<uint8_t* const*>(waveList + 4 + alignedIds * 2);
        auto* const* specs = reinterpret_cast<uint8_t* const*>(waveList + 4 + (alignedIds + numWaves * 2 + 2) * 2);
        auto* waveDst = reinterpret_cast<SavedAttackWaveEntry*>(bspDst + numBSPTreesToSave);

        for (int i = 0; i < numWaves; ++i) {
            uint8_t* rt = runtimes[i];
            if ((rt[4] & 0x40) == 0) {
                uint8_t* spec = specs[i];
                const int active = STREAM_AttackWaveNumActiveAttackers(rt);
                if (rt[4] != spec[0] || static_cast<int>(rt[7]) + active < static_cast<int>(spec[1])) {
                    waveDst->waveID = idArray[i];
                    waveDst->flags = rt[4];
                    waveDst->bornDoneCount = static_cast<uint8_t>(static_cast<int>(rt[7]) + active);
                    waveDst->deadDone = rt[9];
                    ++waveDst;
                }
            }
        }
    }

    saved->numberVMarkerUint32sSaved = static_cast<int8_t>(numVmUint32sToSave);
    if (numVmUint32sToSave != 0 && vmList != nullptr) {
        const int numVMarkers = *reinterpret_cast<const int*>(vmList);
        const int alignedIds = (numVMarkers + 1) & ~1;
        const int numDwords = (numVMarkers + 31) >> 5;
        auto* bits = reinterpret_cast<uint32_t*>(vmList + 4 + alignedIds * 2);
        const uint8_t* entries = vmList + 4 + (alignedIds + numDwords * 2 + 2) * 2;
        uint32_t* wordPtr = bits;
        uint32_t word = *wordPtr;
        uint32_t mask = 1u;
        for (int i = 0; i < numVMarkers; ++i) {
            const uint16_t flags = *reinterpret_cast<const uint16_t*>(entries + i * 0x24 + 0x20);
            if ((flags & 0x4000) != 0) {
                if ((flags & 0x8000) != 0) {
                    word &= ~mask;
                } else {
                    word |= mask;
                }
            }
            mask <<= 1;
            if (mask == 0) {
                *wordPtr++ = word;
                word = *wordPtr;
                mask = 1u;
            }
        }
        if (mask != 1u) {
            *wordPtr = word;
        }
        void* vmDst = reinterpret_cast<uint8_t*>(bspDst + numBSPTreesToSave)
            + numWavesToSave * static_cast<int>(sizeof(SavedAttackWaveEntry));
        std::memcpy(vmDst, bits, static_cast<size_t>(numVmUint32sToSave) * 4);
    }

    return saved;
}

// 0x005c03a0 (PDB: 0x005c2b30 / ?SAVE_Instance@@YAXPAUInstance@@PAULevel@@@Z)
void SAVE_Instance(Instance* instance, Level* level)
{
    const int saveType = SAVE_SaveableInstance(instance);
    if (saveType == 0) {
        return;
    }

    if ((instance->iflags2 & 0x04) != 0) {
        SAVE_DeleteInstance(instance);
        auto* extraData = reinterpret_cast<evControlSaveDataData*>(INSTANCE_Query(instance, 0x17));
        if (extraData == nullptr) {
            return;
        }
        auto* smallBlock = reinterpret_cast<SavedIntroSmall*>(
            SAVE_GetSavedBlock(kSavedIntroSmall, static_cast<int>(sizeof(SavedIntroSmall)) + extraData->length));
        if (smallBlock != nullptr) {
            smallBlock->introUniqueID = static_cast<int16_t>(instance->introUniqueID);
            std::memcpy(smallBlock + 1, extraData->data, static_cast<size_t>(extraData->length));
        }
        return;
    }

    if (saveType == 1) {
        SAVE_DeleteInstance(instance);
        auto* extraData = reinterpret_cast<evControlSaveDataData*>(INSTANCE_Query(instance, 0x17));
        const int extraLen = (extraData != nullptr) ? extraData->length : 0;
        auto* saved = reinterpret_cast<SavedIntro*>(
            SAVE_GetSavedBlock(kSavedIntro, static_cast<int>(sizeof(SavedIntro)) + extraLen));
        if (saved != nullptr) {
            SAVE_UpdateSavedIntro(instance, level, saved, extraData);
        }
    } else if (saveType == 2) {
        SAVE_DeleteInstance(instance);
        auto* extraData = reinterpret_cast<evControlSaveDataData*>(INSTANCE_Query(instance, 0x17));
        int totalBytes = (extraData != nullptr) ? extraData->length : 0;
        const cdc::Vector3 offset = GetLevelSceneOffset(level);
        cdc::Vector3 relPos;
        relPos.x = instance->position.x - offset.x;
        relPos.y = instance->position.y - offset.y;
        relPos.z = instance->position.z - offset.z;
        relPos.w = 0.0f;
        const Intro* intro = instance->intro;
        if (relPos.x != intro->position.x || relPos.y != intro->position.y || relPos.z != intro->position.z) {
            totalBytes += 12;
        }
        if (instance->rotation.x != intro->rotation.x || instance->rotation.y != intro->rotation.y || instance->rotation.z != intro->rotation.z) {
            totalBytes += 12;
        }
        totalBytes += static_cast<int>(sizeof(SavedIntroWithIntro));
        auto* saved = reinterpret_cast<SavedIntroWithIntro*>(SAVE_GetSavedBlock(kSavedIntroWithIntro, totalBytes));
        if (saved != nullptr) {
            SAVE_UpdateSavedIntroWithIntro(instance, level, saved, extraData);
        }
    } else if (saveType == 3) {
        SAVE_DeleteInstance(instance);
        auto* savedSpline = reinterpret_cast<SavedIntroSpline*>(
            SAVE_GetSavedBlock(kSavedIntroSpline, static_cast<int>(sizeof(SavedIntroSpline))));
        if (savedSpline == nullptr) {
            return;
        }
        MultiSpline* multiSpline = SCRIPT_GetMultiSpline(instance);
        if (multiSpline == nullptr) {
            return;
        }

        uint16_t* splineFlags16 = reinterpret_cast<uint16_t*>(&instance->splineFlags);
        *splineFlags16 &= 0xfcffu;
        if ((instance->iflags & 0x1000000) != 0) {
            *splineFlags16 |= 0x100u;
        }
        if ((instance->iflags & 0x2000000) != 0) {
            *splineFlags16 |= 0x200u;
        }

        auto* basic = AsSavedBasic(savedSpline);
        basic->savedID = kSavedIntroSpline;
        savedSpline->introUniqueID = static_cast<int16_t>(instance->introUniqueID);
        savedSpline->splineFlags = *splineFlags16;
        savedSpline->splineKeyFrame = static_cast<uint16_t>(SCRIPT_GetSplineFrameNumber(multiSpline));
        savedSpline->splineClipBeg = *reinterpret_cast<const uint16_t*>(&instance->clipBeg);
        savedSpline->splineClipEnd = *reinterpret_cast<const uint16_t*>(&instance->clipEnd);
    }
}

// 0x005c05f0 (PDB: 0x005c2d80 / ?SAVE_SaveEverythingInMemory@@YAXXZ)
void SAVE_SaveEverythingInMemory()
{
    for (Instance* inst = gInstanceList.first; inst != nullptr;) {
        Instance* next = inst->next;
        Level* level = STREAM_GetLevelWithID(inst->currentStreamUnitID);
        if (level != nullptr) {
            SAVE_Instance(inst, level);
        }
        inst = next;
    }

    for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
        if (StreamUnitList[i].used == 2) {
            SAVE_CreatedSavedLevel(StreamUnitList[i].StreamUnitID, StreamUnitList[i].level);
        }
    }
}

// 0x005c0660 (PDB: 0x005c2df0 / ?SAVE_SaveGame@@YAX_N@Z)
void SAVE_SaveGame(bool autosave)
{
    if (!autosave) {
        UIFadeGroupTrigger(0x0c);
    }

    SAVE_SaveEverythingInMemory();
    SAVE_UpdateGlobalSaveTracker();
    GlobalSave->header.sizeUsedInBlock = static_cast<int>(
        reinterpret_cast<uint8_t*>(g_savedInfoTracker.InfoEnd)
        - reinterpret_cast<uint8_t*>(g_savedInfoTracker.currentSaveInfo->InfoStart));

    std::memcpy(g_savedInfoTracker.savedSaveInfo, g_savedInfoTracker.currentSaveInfo, sizeof(SaveInfo));
    std::memcpy(s_checkpointEventVars, g_savedInfoTracker.currentSaveInfo->eventVars, sizeof(s_checkpointEventVars));
    std::memcpy(s_checkpointDeadBits, g_savedInfoTracker.currentSaveInfo->deadBits, sizeof(s_checkpointDeadBits));
    std::memcpy(&g_savedInfoTracker.savedSaveInfo->globalSave, GlobalSave, sizeof(GlobalSaveTracker));
    GlobalSaved = &g_savedInfoTracker.savedSaveInfo->globalSave;
}

// 0x005c0720 (PDB: 0x005c2eb0 / ?SAVE_UpdateChapterCompleted@@YAXXZ)
void SAVE_UpdateChapterCompleted()
{
    if (GlobalSave->header.replayChapter == 0) {
        const int chap = GlobalSave->header.currentChapter;
        GlobalSave->saveChapter[chap].isLevelCompleted = 1;
        GlobalSaved->saveChapter[chap].isLevelCompleted = 1;
    }

    if (GetGameValue(kGameDifficultyValue) == 2.0f) {
        const int chap = ActiveChapterIndex(GlobalSave);
        GlobalSave->saveChapter[chap].completedHard = 1;
        GlobalSaved->saveChapter[chap].completedHard = 1;
    }

    if (g_timeTrialActiveFlag != 0 && GetGameValue(kTimeTrialTimerValue) > 0.0f) {
        const int chap = ActiveChapterIndex(GlobalSave);
        GlobalSave->saveChapter[chap].timeTrialCompleted = 1;
        GlobalSaved->saveChapter[chap].timeTrialCompleted = 1;
    }

    if (GetGameValue(kTimeTrialTimerValue) > 0.0f) {
        SetGameValue(kGameDifficultyValue, 1.0f, true);
        SetGameValue(kTimeTrialTimerValue, 0.0f, true);
    }

    if (GlobalSave->header.replayChapter != 0) {
        ChapterSaveData& chapData = GlobalSave->saveChapter[GlobalSave->header.replayChapter];
        if (chapData.replayTime < chapData.playTime) {
            chapData.playTime = chapData.replayTime;
        }
        GlobalSaved->saveChapter[GlobalSave->header.replayChapter].playTime = chapData.playTime;
    }

    UpdateChapterSaveGameValues();
    SAVE_SaveCheckpointReplayGameRewards();
    SAVE_ForgetDialogues();
}

// 0x005c08e0 (PDB: 0x005c3070 / ?SAVE_UpdateGameCompleted@@YAXXZ)
void SAVE_UpdateGameCompleted()
{
    GlobalSave->header.flags |= 0x40;
    GlobalSaved->header.flags |= 0x40;
    for (int i = 0; i < globalInfo->chapterCount; ++i) {
        GlobalSave->saveChapter[i].isLevelCompleted = 1;
        GlobalSaved->saveChapter[i].isLevelCompleted = 1;
    }
    SAVE_UpdateChapterCompleted();
}
