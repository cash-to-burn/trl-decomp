#include "game/Generic.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/markup.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/spline.h"
#include "game/state.h"
#include <cstdint>

// External helpers outside currently linked TUs
// 0x00455bb0 (PDB: 0x004571f0 / ?INSTANCE_SetModel@@YAXPAUInstance@@H@Z)
extern void INSTANCE_SetModel(Instance* instance, int model);
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x00465660 (PDB: 0x00466e30 / ?SCRIPT_InstanceSplineSet@@YAXPAUInstance@@H@Z)
extern void SCRIPT_InstanceSplineSet(Instance* instance, int mode);
// 0x005d3740 (PDB: ?STREAM_SetInstancePosition@@YAXPAUInstance@@PBVVector3@cdc@@@Z)
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3* pos);

// 0x00453110 (PDB: 0x00454650 / ?GenericInit@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GenericInit(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    AnimProcessor* mainProc = instance->animComponent->mAnimProcessor;
    Object* object = instance->object;

    if ((instance->iflags & 0x20000u) == 0) {
        instance->iflags |= 0x10000u;

        if (instance->intro == nullptr ||
            instance->intro->multiSpline == nullptr ||
            instance->intro->multiSpline->positional == nullptr) {
            instance->accl.z = -10.0f;
            instance->maxVel.x = 100.0f;
            instance->maxVel.y = 100.0f;
            instance->maxVel.z = 100.0f;
        }

        if (object != nullptr && (object->oflags2 & 0x80u) == 0) {
            G2EmulationInstanceSetTotalSections(instance, 1);
            Model* model = object->modelList[static_cast<int>(instance->currentRenderModel)];
            G2EmulationInstanceSetStartAndEndSegment(
                instance,
                0,
                0,
                static_cast<short>(static_cast<uint16_t>(model->numSegments) - 1));
            G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
            G2EmulationInstanceSetMode(instance, 0, 2);
            mainProc->SetInterpInfo();
        }
    }
}

// 0x004702f0 in retail ICF (PDB: ?GenericCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GenericCollide(Instance* instance, GameTracker* gameTracker)
{
    (void)instance;
    (void)gameTracker;
}

// 0x004531e0 (PDB: 0x00454720 / ?GenericProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GenericProcess(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    if (instance->object != nullptr && (instance->object->oflags2 & 0x80u) == 0) {
        G2EmulationInstancePlayAnimation(instance);
    }
}

// 0x00453200 (PDB: 0x00454740 / ?GenericQuery@@YAIPAUInstance@@I@Z)
unsigned int GenericQuery(Instance* instance, unsigned int query)
{
    switch (query) {
    case 1: // queryWhatAmI
        return 0x80000000u;

    case 6: // queryPosition
        return static_cast<unsigned int>(
            SetPositionData(instance->position.x, instance->position.y, instance->position.z));

    case 7: // queryOrientation
        return static_cast<unsigned int>(
            SetPositionData(instance->rotation.x, instance->rotation.y, instance->rotation.z));

    case 11: // queryLookatMatrix
        if ((instance->object->oflags & 0x1000u) == 0) {
            return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(instance->matrix));
        }
        return 0;

    case 17: // queryG2CurrentAnimation
        return static_cast<unsigned int>(G2EmulationInstanceQueryAnimation(instance, 0));

    case 18: // queryG2CurrentFrame
        return static_cast<unsigned int>(G2EmulationInstanceQueryFrame(instance, 0));

    case 23: // querySaveData
        if ((instance->iflags2 & 4u) != 0) {
            evControlSaveDataData* saveData = gSaveDataWorkSpace.GetStorage(8);
            uint32_t* savedFlags = static_cast<uint32_t*>(saveData->data);
            savedFlags[0] = instance->iflags;
            savedFlags[1] = instance->iflags2;
            return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(saveData));
        }
        return 0;

    case 85: // queryIgnore
        return (~(instance->iflags2 >> 23)) & 1u;

    case 104: // queryCurrentAttackID
        return 0xffffffffu;

    case 202: // queryEnemyType
        return (instance->object->oflags >> 12) & 1u;

    case 207: // queryTargetOffset
        return static_cast<unsigned int>(SetVectorData(cdc::Vector3::Make(0.0f, 0.0f, 0.0f)));

    case 310: // queryAttachedMarkUpID
        if (gPlayer != nullptr &&
            gPlayer->attachedMarkup != nullptr &&
            gPlayer->attachedMarkup->instance != nullptr &&
            gPlayer->attachedMarkup->instance->intro != nullptr &&
            gPlayer->attachedMarkup->instance->intro->UniqueID == instance->introUniqueID) {
            return static_cast<unsigned int>(static_cast<int>(gPlayer->attachedMarkup->markup->markupID));
        }
        return 0;

    default:
        return 0;
    }
}

// 0x004534d0 (PDB: 0x00454a10 / ?GenericMessage@@YAXPAUInstance@@II@Z)
void GenericMessage(Instance* instance, unsigned int message, unsigned int data)
{
    AnimProcessor* mainProc = instance->animComponent->mAnimProcessor;

    switch (message) {
    case 0x40002u:
        SCRIPT_InstanceSplineSet(instance, static_cast<int>(data));
        break;

    case 0x40003u: {
        const evActionPlayHostAnimationData* animData =
            reinterpret_cast<const evActionPlayHostAnimationData*>(static_cast<uintptr_t>(data));
        AnimFragmentProcessor* sec = mainProc->mSection;
        if (((sec->mFlags & 0x200u) == 0 || sec->mAnimProcessor == nullptr) &&
            animData->frames != 0) {
            mainProc->SetInterpInfo();
        }
        G2EmulationInstanceToInstanceSwitchAnimationCharacter(
            animData->instance,
            animData->host,
            animData->newAnim,
            animData->newFrame,
            animData->frames,
            animData->mode);
        break;
    }

    case 0x4000au:
        STREAM_SetInstancePosition(
            instance, reinterpret_cast<const cdc::Vector3*>(static_cast<uintptr_t>(data)));
        break;

    case 0x4000bu:
        INSTANCE_SetRotation(
            instance, *reinterpret_cast<const cdc::Euler*>(static_cast<uintptr_t>(data)));
        break;

    case 0x100007u: {
        const evControlSaveDataData* saveData =
            reinterpret_cast<const evControlSaveDataData*>(static_cast<uintptr_t>(data));
        const uint32_t* savedFlags = static_cast<const uint32_t*>(saveData->data);
        instance->iflags = savedFlags[0];
        instance->iflags2 = savedFlags[1];
        break;
    }

    case 0x8000008u: {
        const evAnimationInstanceSwitchData* switchData =
            reinterpret_cast<const evAnimationInstanceSwitchData*>(static_cast<uintptr_t>(data));
        AnimFragmentProcessor* sec = mainProc->mSection;
        if (((sec->mFlags & 0x200u) == 0 || sec->mAnimProcessor == nullptr) &&
            switchData->frames != 0) {
            mainProc->SetInterpInfo();
        }
        G2EmulationInstanceSetAnimation(
            instance, 0, switchData->anim, switchData->frame, switchData->frames);
        G2EmulationInstanceSetMode(instance, 0, switchData->mode);
        break;
    }

    case 0x8000010u:
        G2EmulationInstanceSetMode(instance, 0, static_cast<int>(data));
        break;

    default:
        break;
    }
}

// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
void GenericProcessIntroData(Instance* instance, void* introData)
{
    const GenericIntroData* gid = static_cast<const GenericIntroData*>(introData);

    if (gid->UseModel != 0 &&
        static_cast<int>(instance->object->numModels) > static_cast<int>(gid->UseModel)) {
        INSTANCE_SetModel(instance, static_cast<int>(gid->UseModel));
    }
    if (gid->InViewRemoveDist != 0.0f) {
        instance->vvRemoveDist = gid->InViewRemoveDist;
    }
    if (gid->OutOfViewRemoveDist != 0.0f) {
        instance->removeDist = gid->OutOfViewRemoveDist;
    }

    if ((gid->Flags & 0x4u) != 0) {
        if ((gid->Flags & 0x8u) != 0) {
            instance->iflags3 |= 0x40000u;
        } else {
            instance->iflags3 &= ~0x40000u;
        }

        if ((gid->Flags & 0x40u) != 0) {
            instance->iflags3 |= 0x200000u;
        } else {
            instance->iflags3 &= ~0x200000u;
        }

        if ((gid->Flags & 0x80u) != 0) {
            instance->iflags3 |= 0x400000u;
        } else {
            instance->iflags3 &= ~0x400000u;
        }

        if ((gid->Flags & 0x200u) != 0) {
            instance->iflags3 |= 0x1000000u;
        } else {
            instance->iflags3 &= ~0x1000000u;
        }
    }
}
