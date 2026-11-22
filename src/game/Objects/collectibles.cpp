#include "game/Objects/collectibles.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Save/MSSave.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/Save/SaveInfo.h"
#include "game/Stream/stream.h"
#include "game/VehicleSection/TrackStream.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/main.h"
#include "game/pc/pclocals.h"
#include "game/state.h"
#include <cstdint>
#include <cstring>
#include <strings.h>

// External helpers (cdccine.obj / animsimple.obj / saveinfo.obj / objects.obj / sound.obj)
// 0x0041e4c0 (PDB: 0x0041d490 / ?CDCCine_IsBlockingCinePlaying@@YA_NXZ)
extern bool CDCCine_IsBlockingCinePlaying();
// 0x0051f860 (PDB: 0x00521390 / ?ANIMATE_SetAnimMode@@YAXPAUBaseInstance@@H@Z)
extern void ANIMATE_SetAnimMode(BaseInstance* instance, int mode);
// 0x005c0660 (PDB: 0x005c2df0 / ?SAVE_SaveGame@@YAX_N@Z)
extern void SAVE_SaveGame(bool manualSave);
// 0x005cbc70 (PDB: ?SOUND_SetSFXReverb@@YAXHH@Z)
extern void SOUND_SetSFXReverb(int type, int volume);

// External generic object helpers (objects.obj)
// 0x00531750 (PDB: 0x00533430 / ?OBJ_Post@@YAXPAUInstance@@II@Z)
extern void OBJ_Post(Instance* instance, unsigned int message, unsigned int data);
// 0x00531850 (PDB: 0x00533530 / OBJ_AnimCallback)
extern int OBJ_AnimCallback(
    AnimProcessor* ap, int sectionID, G2AnimCallbackMsg msg, int msgData1, int msgData2, void* data);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, ObjStateHandler handler, unsigned int initMode);
// 0x00531dd0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@W4ERAD_Display@@@Z)
#include "game/Objects/objects.h"
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00532410 (PDB: 0x005340e0 / ?OBJ_DisplayRADData@@YAXPAUInstance@@@Z)
extern void OBJ_DisplayRADData(Instance* instance);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

static bool IsCheckpointType(int16_t collectClass)
{
    return collectClass == COLLECTIBLE_CheckPoint || collectClass == COLLECTIBLE_RestorePoint;
}

static CheckPoint* GetPlayerCheckPoint()
{
    Instance* player = static_cast<Instance*>(g_gameTracker.playerInstance);
    return reinterpret_cast<CheckPoint*>(INSTANCE_Query(player, 0x57));
}

// Applies bounds-checked iflags3 bitmask message (0x800150/0x800151).
// Matches retail where shift base was 0 (xor edx, edx; shl edx, cl).
static void ApplyCollectibleIflags3Mask(Instance* instance, int value, bool clearBits)
{
    if (value <= -1 || value >= 7) {
        return;
    }
    const unsigned int mask = static_cast<unsigned int>(static_cast<uint16_t>(0u << value));
    if (clearBits) {
        instance->iflags3 &= static_cast<int>(~mask);
    } else {
        instance->iflags3 |= static_cast<int>(mask);
    }
}

// 0x0052ae20 (PDB: 0x0052cad0 / CHECKPOINT_SetMusicAndWeather)
// Note: Retail body at 0x0052ae20 is wrapped in a SecuROM VM jump stub (ds:0x1bf5b2c).
// Reconstructed from CheckPointIntroData fields and GlobalSave/SOUND_SetSFXReverb.
static void CHECKPOINT_SetMusicAndWeather(Intro* checkPointIntro)
{
    if (!checkPointIntro || !checkPointIntro->data) {
        return;
    }
    const IntroData* introHdr = reinterpret_cast<const IntroData*>(checkPointIntro->data);
    if (introHdr->type != COLLECTIBLE_CheckPoint) {
        return;
    }
    const CheckPointIntroData* cpData = reinterpret_cast<const CheckPointIntroData*>(introHdr + 1);
    SOUND_SetSFXReverb(cpData->reverbType, cpData->reverbVolume);
}

// 0x0052ae60 (PDB: 0x0052cb10 / ?CHECKPOINT_HandlePlayer@@YAXPAUIntro@@0@Z)
// Note: Retail body at 0x0052ae60 is wrapped in a SecuROM VM jump stub (ds:0x1bf5d00).
// Reconstructed from PDB signature (checkPointIntro, playerIntro) and gameloop caller at 0x00451bf9.
void CHECKPOINT_HandlePlayer(Intro* checkPointIntro, Intro* playerIntro)
{
    if (!checkPointIntro || !playerIntro) {
        return;
    }
    playerIntro->position = checkPointIntro->position;
    playerIntro->rotation = checkPointIntro->rotation;
    CHECKPOINT_SetMusicAndWeather(checkPointIntro);
}

// 0x0052aed0 (PDB: 0x0052cb80 / COLLECTIBLE_Idle)
static Message* COLLECTIBLE_Idle(Instance* instance, Message* message)
{
    const _CollectibleProp* prop = static_cast<const _CollectibleProp*>(instance->data);
    _CollectibleData* data = static_cast<_CollectibleData*>(instance->extraData);

    switch (message->ID) {
    case 0x40003:
        GenericPlayHostAnimationData(reinterpret_cast<evActionPlayHostAnimationData*>(message->Data));
        return nullptr;

    case 0x40084:
        OBJ_SetRADDisplayMode(instance, static_cast<ERAD_Display>(message->Data));
        return nullptr;

    case 0x100007: {
        const evControlSaveDataData* saveWrap =
            reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const _CollectibleSaveData* saveData =
            static_cast<const _CollectibleSaveData*>(saveWrap->data);

        data->state.mode = saveData->state.mode;
        data->collected = saveData->collected;

        if (!IsCheckpointType(prop->collectClass)) {
            if (data->collected) {
                instance->iflags |= 0x800;
                instance->iflags2 |= 0x20000002;
            }
            return nullptr;
        }

        if (saveData->anim != prop->idleAnim) {
            StreamUnit* unit = STREAM_GetStreamUnitWithID(instance->currentStreamUnitID);
            const CheckPoint* playerCp = GetPlayerCheckPoint();
            if (unit != nullptr && playerCp != nullptr &&
                strcasecmp(playerCp->checkPointUnitName, unit->baseAreaName) == 0) {
                G2EmulationInstanceSetAnimation(instance, 0, saveData->anim, saveData->frame, 0);
                G2EmulationInstanceSetMode(instance, 0, saveData->animMode);
            }
        }

        const CheckPoint* playerCp = GetPlayerCheckPoint();
        if (playerCp != nullptr && instance->intro != nullptr &&
            playerCp->checkPointID != instance->intro->UniqueID) {
            INSTANCE_Post(instance, 0x800032, 0);
        }
        return nullptr;
    }

    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;

    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;

    case 0x800032:
        if (!IsCheckpointType(prop->collectClass)) {
            ANIMATE_SetAnimMode(instance, 1);
            G2EmulationInstanceSetAnimation(instance, 0, prop->collectAnim, 0, 0);
            data->flags |= 0x1;
            data->state.mode |= 0x4000000u;
            data->collected = true;
            return nullptr;
        }

        if (message->Data != 0) {
            StreamUnit* unit = STREAM_GetStreamUnitWithID(instance->currentStreamUnitID);
            CheckPoint* playerCp = GetPlayerCheckPoint();

            if (playerCp->checkPointID != 0 && playerCp->checkPointID != instance->introUniqueID) {
                Instance* prevCp = INSTANCE_Find(playerCp->checkPointID);
                if (prevCp != nullptr) {
                    INSTANCE_Post(prevCp, 0x800032, 0);
                }
            }

            const char* areaName = (unit->level->unitFlags & 0x100000)
                ? TrackStream::GetBaseUnitName()
                : unit->baseAreaName;
            std::strcpy(playerCp->checkPointUnitName, areaName);
            playerCp->checkPointID = instance->introUniqueID;

            ANIMATE_SetAnimMode(instance, 1);
            if (!CDCCine_IsBlockingCinePlaying() && !g_gameTracker.playingDarkChronicleCinematic) {
                G2EmulationInstanceSetAnimation(instance, 0, prop->collectAnim, 0, 0);
            }

            data->flags |= 0x1;
            data->state.mode |= 0x4000000u;
            data->collected = true;

            CHECKPOINT_SetMusicAndWeather(instance->intro);
            SAVE_SaveGame(false);
            if (!g_gameTracker.playingDarkChronicleCinematic) {
                MSSavePtr()->AutoSave();
            }
        } else {
            data->state.mode &= ~0x4000000u;
            ANIMATE_SetAnimMode(instance, 0);
            G2EmulationInstanceSetAnimation(instance, 0, prop->idleAnim, 0, 0);
        }
        return nullptr;

    case 0x800047:
        data->radius = static_cast<int16_t>(message->Data);
        return nullptr;

    case 0x800150:
        ApplyCollectibleIflags3Mask(instance, message->Data, false);
        return nullptr;

    case 0x800151:
        ApplyCollectibleIflags3Mask(instance, message->Data, true);
        return nullptr;

    case 0x800152:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x8000000:
        if (G2EmulationInstanceQueryAnimation(instance, 0) == prop->collectAnim) {
            ANIMATE_SetAnimMode(instance, 0);
            G2EmulationInstanceSetAnimation(instance, 0, prop->collectedAnim, 0, 0);
            data->flags |= 0x2;
        }
        return nullptr;

    case 0x8000008: {
        struct evAnimSwitchData {
            int pad00;
            int newAnim;
            int newFrame;
            int frames;
            int mode;
        };
        const evAnimSwitchData* animData = reinterpret_cast<const evAnimSwitchData*>(message->Data);
        G2EmulationInstanceSwitchAnimation(
            instance, animData->newAnim, animData->newFrame, animData->frames, animData->mode);
        return nullptr;
    }

    case 0x8000010:
        G2EmulationInstanceSetMode(instance, 0, message->Data);
        return nullptr;

    default:
        return nullptr;
    }
}

// 0x0052aae0 (PDB: 0x0052c790 / ?COLLECTIBLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void COLLECTIBLE_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    _CollectibleData* data = static_cast<_CollectibleData*>(instance->extraData);
    if (!(data->state.mode & 0x2000u)) {
        data->flags = static_cast<int16_t>((data->flags & 0x1) << 2);
        G2EmulationInstancePlayAnimation(instance);
    }
    if (data->state.mode & 0x100000u) {
        OBJ_Post(instance, 0x8000000, 0);
        data->state.mode &= ~0x100000u;
    }
    OBJ_DisplayRADData(instance);
}

// 0x0052ab40 (PDB: 0x0052c7f0 / ?COLLECTIBLE_Query@@YAIPAUInstance@@I@Z)
unsigned int COLLECTIBLE_Query(Instance* instance, unsigned int query)
{
    const _CollectibleProp* prop = static_cast<const _CollectibleProp*>(instance->data);
    const _CollectibleData* data = static_cast<const _CollectibleData*>(instance->extraData);

    switch (query) {
    case 0x0d:
        return reinterpret_cast<uintptr_t>(&instance->matrix[prop->spatialNode]);

    case 0x17: {
        evControlSaveDataData* storage =
            gSaveDataWorkSpace.GetStorage(static_cast<int>(sizeof(_CollectibleSaveData)));
        _CollectibleSaveData* saveData = static_cast<_CollectibleSaveData*>(storage->data);
        saveData->state.mode = data->state.mode;
        saveData->anim = static_cast<int16_t>(G2EmulationInstanceQueryAnimation(instance, 0));
        saveData->frame = static_cast<int16_t>(G2EmulationInstanceQueryFrame(instance, 0));

        const uint16_t secFlags = instance->animComponent->mAnimProcessor->mSection[0].mFlags;
        if (secFlags & 0x1) {
            saveData->animMode = 0;
        } else {
            saveData->animMode = (secFlags & 0x2) ? 2 : 1;
        }
        saveData->collected = data->collected;
        return reinterpret_cast<uintptr_t>(storage);
    }

    case 0x1b:
        return (data->state.mode & 0x4002000u) ? 0u : 1u;

    case 0x2b:
        if (IsCheckpointType(prop->collectClass)) {
            return 0u;
        }
        return (G2EmulationInstanceQueryAnimation(instance, 0) == prop->collectAnim) ? 1u : 0u;

    case 0x52:
        return 1u;

    case 0x55:
        return 0u;

    case 0x58:
        return static_cast<unsigned int>(static_cast<int>(data->radius));

    case 0xb2:
        return static_cast<unsigned int>(data->flags & 0x4);

    case 0xb3:
        return static_cast<unsigned int>(data->flags & 0x2);

    case 0xc9:
        return static_cast<unsigned int>(static_cast<int>(data->height));

    case 0x12c:
        return prop->analyzerBrief != 0
            ? reinterpret_cast<uintptr_t>(localstr_get(prop->analyzerBrief))
            : 0u;

    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0052b360 (PDB: 0x0052d010 / ?COLLECTIBLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void COLLECTIBLE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (instance->iflags & 0x20000) {
        return;
    }

    instance->maxCheckeeDistance = 2048.0f;

    const _CollectibleProp* prop = static_cast<const _CollectibleProp*>(instance->data);
    _CollectibleData* data = static_cast<_CollectibleData*>(
        cdc::Alloc::Default()->Alloc(sizeof(_CollectibleData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(_CollectibleData));
    instance->extraData = data;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));

    if (GlobalSave != nullptr && GlobalSave->header.checkPoint.checkPointID == instance->introUniqueID) {
        data->state.mode |= 0x4000000u;
        ANIMATE_SetAnimMode(instance, 1);
        G2EmulationInstanceSetAnimation(instance, 0, prop->collectAnim, 0, 0);
    } else {
        ANIMATE_SetAnimMode(instance, 0);
        G2EmulationInstanceSetAnimation(instance, 0, prop->idleAnim, 0, 0);
    }

    data->state.mode = 0x1001;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, COLLECTIBLE_Idle, 0);

    data->radius = static_cast<int16_t>(prop->distance);
    data->height = 1000;
    data->collected = false;
    data->flags = 0;

    if (instance->introData != nullptr && instance->introData->type == COLLECTIBLE_CheckPoint) {
        const CheckPointIntroData* cpData =
            reinterpret_cast<const CheckPointIntroData*>(instance->introData + 1);
        if (cpData->reverbType != 0) {
            data->radius = cpData->reverbType;
        }
        if (cpData->reverbVolume != 0) {
            data->height = cpData->reverbVolume;
        }
    }

    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);

    if (instance->object->maxCheckeeDistance > 0.0f) {
        instance->maxCheckeeDistance = instance->object->maxCheckeeDistance;
    } else if (instance->maxCheckDistance > 0.0f) {
        instance->maxCheckeeDistance = instance->maxCheckDistance;
    } else {
        instance->maxCheckeeDistance = 2048.0f;
    }

    OBJ_InitRADData(instance);
}
