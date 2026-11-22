#include "game/Objects/animatedsimple.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/Stream/relocateworld.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/state.h"
#include <cstdint>

// 0x0051f860 (PDB: 0x00521390 / ?ANIMATE_SetAnimMode@@YAXPAUBaseInstance@@H@Z; COMDAT-folded with ANIMATEDSIMPLE_SetAnimMode)
extern void ANIMATE_SetAnimMode(BaseInstance* instance, int mode);

// 0x00520eb0 (PDB: 0x00522aa0 / ?ANIMATEDSIMPLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATEDSIMPLE_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const AnimatedSimpleProp* prop = static_cast<const AnimatedSimpleProp*>(instance->data);
    AnimatedSimpleData* data = static_cast<AnimatedSimpleData*>(instance->extraData);

    if ((instance->object->oflags & 0x80) != 0) {
        return;
    }

    if ((data->state.mode & 0x2000u) == 0) {
        G2EmulationInstancePlayAnimation(instance);
    }

    if ((data->state.mode & 0x100000u) != 0) {
        INSTANCE_Post(instance, 0x8000000, 0);
        if (prop->startAnimMode == 3) {
            instance->iflags |= 0x20;
        }
        if ((data->flags & 0x1u) != 0 && prop->idleAnim != 0xffu) {
            data->flags &= ~0x1u;
            G2EmulationInstanceSwitchAnimation(instance, prop->idleAnim, 0, 0, 2);
        }
        data->state.mode &= ~0x100000u;
    }
}

// 0x00520f40 (PDB: 0x00522b30 / ?ANIMATEDSIMPLE_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* ANIMATEDSIMPLE_Idle(Instance* instance, Message* message)
{
    const AnimatedSimpleProp* prop = static_cast<const AnimatedSimpleProp*>(instance->data);
    AnimatedSimpleData* data = static_cast<AnimatedSimpleData*>(instance->extraData);

    switch (static_cast<unsigned int>(message->ID)) {
    case 0x40003u:
        GenericPlayHostAnimationData(reinterpret_cast<evActionPlayHostAnimationData*>(message->Data));
        return nullptr;

    case 0x4000au:
        STREAM_SetInstancePosition(instance, *reinterpret_cast<const cdc::Vector3*>(message->Data));
        return nullptr;

    case 0x4000bu:
        INSTANCE_SetRotation(instance, *reinterpret_cast<const cdc::Euler*>(message->Data));
        return nullptr;

    case 0x40018u: {
        const float angle = MATH3D_AngleFromPosToPosf(
            &instance->position, reinterpret_cast<const cdc::Vector3*>(message->Data));
        instance->rotation.x = 0.0f;
        instance->rotation.y = 0.0f;
        instance->rotation.z = angle;
        instance->rotation.w = 0.0f;
        return nullptr;
    }

    case 0x100007u: {
        const evControlSaveDataData* controlSave = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const _AnimatedSimpleSaveData* saveData = static_cast<const _AnimatedSimpleSaveData*>(controlSave->data);
        data->state.mode = saveData->state.mode;
        if ((instance->object->oflags & 0x80) == 0) {
            G2EmulationInstanceSetAnimation(instance, 0, saveData->anim, saveData->frame, 0);
            G2EmulationInstanceSetMode(instance, 0, saveData->animMode);
        }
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

    case 0x80007eu:
        if (prop->triggeredAnim != 0xffu && (instance->object->oflags & 0x80) == 0) {
            G2EmulationInstanceSwitchAnimation(instance, prop->triggeredAnim, 0, 0, 1);
            if (prop->idleAnim != 0xffu) {
                data->flags |= 0x1u;
            }
            data->state.mode &= ~0x100000u;
        }
        return nullptr;

    case 0x1000000u:
        SetWasHitData(message, data->wasHitData);
        return nullptr;

    case 0x8000008u:
        if ((instance->object->oflags & 0x80) == 0) {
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
        }
        return nullptr;

    case 0x8000010u:
        if ((instance->object->oflags & 0x80) == 0) {
            G2EmulationInstanceSetMode(instance, 0, message->Data);
        }
        return nullptr;

    default:
        return message;
    }
}

// 0x00521160 (PDB: 0x00522d50 / ?ANIMATEDSIMPLE_Query@@YAIPAUInstance@@I@Z)
unsigned int ANIMATEDSIMPLE_Query(Instance* instance, unsigned int query)
{
    const AnimatedSimpleData* data = static_cast<const AnimatedSimpleData*>(instance->extraData);

    switch (query) {
    case 0x01u:
        return 0x20u;

    case 0x17u: {
        evControlSaveDataData* controlSave = gSaveDataWorkSpace.GetStorage(sizeof(_AnimatedSimpleSaveData));
        _AnimatedSimpleSaveData* saveData = static_cast<_AnimatedSimpleSaveData*>(controlSave->data);
        saveData->state.mode = data->state.mode & ~0x400u;
        if ((instance->object->oflags & 0x80) == 0) {
            saveData->anim = static_cast<int16_t>(G2EmulationInstanceQueryAnimation(instance, 0));
            saveData->frame = static_cast<int16_t>(G2EmulationInstanceQueryFrame(instance, 0));

            const uint16_t flags = instance->animComponent->mAnimProcessor->mSection[0].mFlags;
            if ((flags & 0x1u) != 0) {
                saveData->animMode = 0;
            } else {
                saveData->animMode = ((flags & 0x2u) != 0) ? 2 : 1;
            }
        }
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(controlSave));
    }

    case 0x52u:
        return 1u;

    case 0x55u:
        return 0u;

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

// 0x00521390 (PDB: 0x00522f80 / ?ANIMATEDSIMPLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATEDSIMPLE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const AnimatedSimpleProp* prop = static_cast<const AnimatedSimpleProp*>(instance->data);

    if ((instance->iflags & 0x20000) != 0) {
        COLLIDE_DeleteDynamicMarkerList(instance);
        return;
    }

    instance->maxCheckeeDistance = -1.0f;

    AnimatedSimpleData* data = static_cast<AnimatedSimpleData*>(
        cdc::Alloc::Default()->Alloc(sizeof(AnimatedSimpleData), static_cast<cdc::MemTag>(0)));
    instance->extraData = data;

    if ((instance->object->oflags & 0x80) == 0) {
        G2EmulationInstanceSetTotalSections(instance, 1);
        const int numSegs = instance->object->modelList[instance->currentBaseModel]->numSegments;
        G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(numSegs - 1));
        G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
        instance->animComponent->mAnimProcessor->SetInterpInfo();
        ANIMATE_SetAnimMode(instance, prop->startAnimMode);
        if (prop->startAnim != 0xffu) {
            G2EmulationInstanceSetAnimation(instance, 0, prop->startAnim, 0, 0);
        }
    }

    data->state.mode = 0x1001u;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, ANIMATEDSIMPLE_Idle, 0u);

    data->flags = 0u;
    data->wasHitData.lastHitTime = 0u;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = static_cast<uint16_t>(-1);
    data->wasHitData.iLastHitHPrim = static_cast<uint16_t>(-1);

    if ((instance->object->oflags & 0x80) == 0) {
        G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
    }
}
