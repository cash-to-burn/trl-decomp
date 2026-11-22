#include "game/Objects/doorplayer.h"

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Generic.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/gameloop.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/state.h"
#include <cstdint>

extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0 / ?gameTrackerX@@3UGameTracker@@A)

namespace {

void ApplyDoorIflags3Mask(Instance* instance, int bitIndex, bool clear)
{
    if (bitIndex <= -1 || bitIndex >= 7) {
        return;
    }

    // Matches retail mask construction (`0 << bitIndex`).
    const unsigned int mask = static_cast<unsigned int>(0u << bitIndex);
    if (clear) {
        instance->iflags3 &= ~mask;
    } else {
        instance->iflags3 |= mask;
    }
}

void PlayDoorAnimBlend(Instance* instance, uint8_t doorAnim, uint8_t interpFrames)
{
    if (doorAnim == 0xffu) {
        return;
    }

    AnimBlend blend;
    blend.animFragment[0] = static_cast<int16_t>(doorAnim);
    for (int i = 1; i < 9; ++i) {
        blend.animFragment[i] = -1;
    }
    blend.playSpeed = 0x1000;
    blend.playMode = 1;
    blend.blendType = 0;
    blend.rootInterpMode = 0;
    blend.interpFrames = interpFrames;
    blend.startFrame = 1;
    blend.interpOut = 0;
    blend.alphaTable = 0;
    blend.alphaTableOut = 0;
    blend.clothSection = 0;
    blend.boneSet = -1;
    blend.flags = 0;
    instance->animComponent->mAnimProcessor->PlayAnimation(&blend, true);
}

} // namespace

// 0x0052b590 (PDB: 0x0052d240 / ?DOORPLAYER_Lock@@YAXPAUInstance@@_N@Z)
void DOORPLAYER_Lock(Instance* instance, bool lock)
{
    const DoorPlayerProp* prop = static_cast<const DoorPlayerProp*>(instance->data);
    DoorPlayerData* data = static_cast<DoorPlayerData*>(instance->extraData);

    if (lock == data->locked) {
        return;
    }

    data->locked = lock;
    OBJ_PlayAnimLoop(instance, lock ? prop->doorLockedIdleAnim : prop->doorUnlockedIdleAnim);
}

// 0x0052b5e0 (PDB: 0x0052d290 / ?DOORPLAYER_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void DOORPLAYER_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    DoorPlayerData* data = static_cast<DoorPlayerData*>(instance->extraData);

    if ((data->state.mode & 0x2000u) == 0) {
        data->flags = 0u;
        G2EmulationInstancePlayAnimation(instance);
        if ((data->state.mode & 0x100000u) != 0) {
            INSTANCE_Post(instance, 0x8000000, 0);
            data->state.mode &= ~0x100000u;
        }
    }

    OBJ_DisplayRADData(instance);
}

// 0x0052b640 (PDB: 0x0052d2f0 / ?DOORPLAYER_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void DOORPLAYER_ProcessIntroData(Instance* instance, void* introData)
{
    const DoorPlayerProp* prop = static_cast<const DoorPlayerProp*>(instance->data);
    DoorPlayerData* data = static_cast<DoorPlayerData*>(instance->extraData);
    const DoorPlayerIntroData* doorIntro = static_cast<const DoorPlayerIntroData*>(introData);

    GenericProcessIntroData(instance, introData);

    const bool lock = (doorIntro->locked != 0);
    if (lock != data->locked) {
        data->locked = lock;
        OBJ_PlayAnimLoop(instance, lock ? prop->doorLockedIdleAnim : prop->doorUnlockedIdleAnim);
    }
}

// 0x0052b6a0 (PDB: 0x0052d350 / ?DOORPLAYER_PlayerIsOnEnterSide@@YA_NPAUInstance@@@Z)
bool DOORPLAYER_PlayerIsOnEnterSide(Instance* instance)
{
    const BaseInstance* player = static_cast<const BaseInstance*>(gameTrackerX.playerInstance);
    const cdc::Vector3 delta = cdc::Vector3::Make(
        player->position.x - instance->position.x,
        player->position.y - instance->position.y,
        player->position.z - instance->position.z,
        0.0f);
    const cdc::Vector& forward = instance->matrix[0].col1;
    const float dot = delta.x * forward.x + delta.y * forward.y + delta.z * forward.z;
    return dot <= 0.0f;
}

// 0x0052b700 (PDB: 0x0052d3b0 / ?DOORPLAYER_Query@@YAIPAUInstance@@I@Z)
unsigned int DOORPLAYER_Query(Instance* instance, unsigned int query)
{
    const DoorPlayerProp* prop = static_cast<const DoorPlayerProp*>(instance->data);
    const DoorPlayerData* data = static_cast<const DoorPlayerData*>(instance->extraData);

    switch (query) {
    case 0x02u:
        return 0x400000u;

    case 0x17u: {
        evControlSaveDataData* controlSave = static_cast<evControlSaveDataData*>(
            CIRC_Alloc(sizeof(evControlSaveDataData) + sizeof(DoorPlayerSaveData)));
        DoorPlayerSaveData* saveData = reinterpret_cast<DoorPlayerSaveData*>(controlSave + 1);
        controlSave->length = sizeof(DoorPlayerSaveData);
        controlSave->data = saveData;
        saveData->locked = data->locked ? 1u : 0u;
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(controlSave));
    }

    case 0x18u:
        return ((data->state.mode & 0x2000u) == 0) ? 1u : 0u;

    case 0x19u:
        return (data->state.mode >> 13) & 0x1u;

    case 0x2bu:
    case 0x55u:
    case 0x84u:
        return 0u;

    case 0x48u:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&prop->engageProp));

    case 0x7au:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(prop));

    case 0x7bu:
        return (data->doorState == DOORPLAYER_ClosedState) ? 1u : 0u;

    case 0x7cu:
        return data->locked ? 1u : 0u;

    case 0x7du:
        return !DOORPLAYER_PlayerIsOnEnterSide(instance) ? 1u : 0u;

    case 0x7eu:
        return data->flags & 0x1u;

    case 0x7fu:
        return data->flags & 0x2u;

    case 0x80u:
        return data->flags & 0x4u;

    case 0x81u:
        return data->flags & 0x8u;

    case 0x85u:
        return 1u;

    case 0x91u: {
        const DoorPlayerAnims& anims =
            DOORPLAYER_PlayerIsOnEnterSide(instance) ? prop->enterAnims : prop->exitAnims;
        const uint8_t anim = data->locked ? anims.razielFailureAnim : anims.razielAnim;
        return (anim != 0xffu) ? static_cast<unsigned int>(anim) : static_cast<unsigned int>(-1);
    }

    case 0xebu:
        return QueryWasHit(data->wasHitData) ? 1u : 0u;

    case 0xecu:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));

    case 0xedu:
        return static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));

    case 0xeeu:
        return static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));

    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0052b9a0 (PDB: 0x0052d650 / ?DOORPLAYER_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* DOORPLAYER_MessageHandler(Instance* instance, Message* message)
{
    const DoorPlayerProp* prop = static_cast<const DoorPlayerProp*>(instance->data);
    DoorPlayerData* data = static_cast<DoorPlayerData*>(instance->extraData);

    switch (static_cast<unsigned int>(message->ID)) {
    case 0x40003u:
        GenericPlayHostAnimationData(reinterpret_cast<evActionPlayHostAnimationData*>(message->Data));
        return nullptr;

    case 0x40084u:
        OBJ_SetRADScanTarget(instance, message->Data != 0);
        return nullptr;

    case 0x100007u: {
        const evControlSaveDataData* controlSave = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const DoorPlayerSaveData* saveData = static_cast<const DoorPlayerSaveData*>(controlSave->data);
        DOORPLAYER_Lock(instance, saveData->locked != 0);
        return nullptr;
    }

    case 0x800021u:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;

    case 0x800022u:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;

    case 0x800054u: {
        if (data->doorState != DOORPLAYER_ClosedState) {
            return nullptr;
        }

        const DoorPlayerAnims& anims =
            DOORPLAYER_PlayerIsOnEnterSide(instance) ? prop->enterAnims : prop->exitAnims;
        uint8_t doorAnim;
        if (!data->locked) {
            data->flags |= 0x1u;
            data->doorState = DOORPLAYER_OpeningState;
            GAMELOOP_SetScreenWipe(6, 100, 10);
            gameTrackerX.gameFlags |= 0x4000;
            doorAnim = anims.doorRazielAnim;
        } else {
            data->flags |= 0x4u;
            data->doorState = DOORPLAYER_OpeningFailureState;
            gameTrackerX.gameFlags |= 0x4000;
            doorAnim = anims.doorRazielFailureAnim;
        }

        PlayDoorAnimBlend(instance, doorAnim, static_cast<uint8_t>(message->Data));
        return nullptr;
    }

    case 0x800055u:
        DOORPLAYER_Lock(instance, message->Data != 0);
        return nullptr;

    case 0x800150u:
        ApplyDoorIflags3Mask(instance, message->Data, false);
        return nullptr;

    case 0x800151u:
        ApplyDoorIflags3Mask(instance, message->Data, true);
        return nullptr;

    case 0x800152u:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x1000000u:
        SetWasHitData(message, data->wasHitData);
        return nullptr;

    case 0x8000000u:
        if (data->doorState == DOORPLAYER_OpeningState || data->doorState == DOORPLAYER_OpeningFailureState) {
            if (data->doorState == DOORPLAYER_OpeningState) {
                data->flags |= 0x2u;
            } else {
                data->flags |= 0x8u;
            }
            GAMELOOP_SetScreenWipe(6, 0, 10);
            gameTrackerX.gameFlags &= ~0x4000;
            data->doorState = DOORPLAYER_ClosedState;
            OBJ_PlayAnimLoop(instance, data->locked ? prop->doorLockedIdleAnim : prop->doorUnlockedIdleAnim);
        }
        return nullptr;

    case 0x8000008u: {
        struct evAnimSwitchData {
            int section;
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

    case 0x8000010u:
        G2EmulationInstanceSetMode(instance, 0, message->Data);
        return nullptr;

    default:
        return message;
    }
}

// 0x0052bd10 (PDB: 0x0052d9c0 / ?DOORPLAYER_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void DOORPLAYER_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000) != 0) {
        return;
    }

    instance->maxCheckeeDistance = 2048.0f;

    DoorPlayerData* data = static_cast<DoorPlayerData*>(
        cdc::Alloc::Default()->Alloc(sizeof(DoorPlayerData), static_cast<cdc::MemTag>(0)));
    instance->extraData = data;
    data->state.mode = 0x1001u;
    data->state.handler = nullptr;

    OBJ_SwitchState(instance, DOORPLAYER_MessageHandler, 0u);

    G2EmulationInstanceSetTotalSections(instance, 1);
    const int numSegs = instance->object->modelList[instance->currentBaseModel]->numSegments;
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(numSegs - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
    instance->animComponent->mAnimProcessor->SetInterpInfo();

    data->flags = 0u;
    data->doorState = DOORPLAYER_ClosedState;
    data->wasHitData.lastHitTime = 0u;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = static_cast<uint16_t>(-1);
    data->wasHitData.iLastHitHPrim = static_cast<uint16_t>(-1);

    DOORPLAYER_Lock(instance, false);
    OBJ_InitRADData(instance);
}
