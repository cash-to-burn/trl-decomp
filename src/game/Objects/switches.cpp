#include "game/Objects/switches.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/g2/instncg2.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/state.h"
#include <cmath>

// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
extern void GenericProcessIntroData(Instance* instance, void* introData);

// 0x004f90d0 (PDB: 0x004fac00 / ?MON_GetTime@@YAIPAUInstance@@@Z)
extern unsigned int MON_GetTime(Instance* instance);

// 0x010e53d8 (GameTracker timeMult)
extern float s_timeScale;

namespace {

constexpr float kPiOver2 = 1.5707964f;
constexpr float kTwoPi = 6.2831855f;
constexpr float kMsPerFrame = 33.333332f;

void PlaySwitchAnimSection0(Instance* instance, uint8_t anim, float speed, int mode)
{
    G2EmulationInstanceSetAnimSpeed(instance, 0, speed);
    G2EmulationInstanceSetAnimation(instance, 0, anim, 0, 0);
    G2EmulationInstanceSetMode(instance, 0, mode);
}

void PlayLastFrameSwitchAnim(Instance* instance, uint8_t anim)
{
    G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
    G2EmulationInstanceSetAnimationLastFrame(instance, anim);
    G2EmulationInstanceSetMode(instance, 0, 1);
    G2EmulationInstancePlayAnimation(instance);
}

void DeactivateSwitch(Instance* instance, const _SwitchProp* prop, _SwitchData* data, float accum7)
{
    if ((data->mode & 0x2) != 0) {
        data->mode = (data->mode & ~0x1) | 0x8;
        data->state.mode |= 0x800u;
        PlaySwitchAnimSection0(instance, prop->offAnim, 1.0f, 1);
        instance->rotation.z += data->accumulator;
        data->accumulator = (prop->switchClass == 7) ? accum7 : 0.0f;
        instance->iflags2 |= 0x8;
        data->onTimer = 0u;
    } else if (prop->failedOffAnim != 0xffu) {
        PlaySwitchAnimSection0(instance, prop->failedOffAnim, 1.0f, 1);
        data->state.mode |= 0x800u;
    } else {
        data->state.mode &= ~0x800u;
    }
}

} // namespace

// 0x00542db0 (PDB: 0x00544db0 / ?SWITCH_Query@@YAIPAUInstance@@I@Z)
unsigned int SWITCH_Query(Instance* instance, unsigned int query)
{
    const _SwitchProp* prop = static_cast<const _SwitchProp*>(instance->data);
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);

    switch (query) {
    case 0x3u:   // queryPhysicalMode
        return data->state.mode;
    case 0x4u:   // queryPhysicalClass
        return static_cast<unsigned int>(prop->switchClass);
    case 0x5u:   // queryPhysicalStatus
        return static_cast<unsigned int>(data->mode);
    case 0x16u:  // queryPhysicalSwitchProperties
        return reinterpret_cast<unsigned int>(prop);
    case 0x17u: { // querySaveData
        evControlSaveDataData* controlSave = gSaveDataWorkSpace.GetStorage(sizeof(_SwitchSaveData));
        _SwitchSaveData* saveData = static_cast<_SwitchSaveData*>(controlSave->data);
        saveData->mode = data->mode;
        saveData->accumulator = data->accumulator;
        saveData->state.mode = data->state.mode;
        saveData->anim = static_cast<int16_t>(G2EmulationInstanceQueryAnimation(instance, 0));
        saveData->frame = static_cast<int16_t>(G2EmulationInstanceQueryFrame(instance, 0));
        saveData->switchRot = data->switchRot;
        saveData->targetZRotation = data->targetZRotation;
        saveData->zRot = instance->rotation.z;

        const uint8_t secFlags = instance->animComponent->mAnimProcessor->mSection[0].mFlags;
        if ((secFlags & 0x1u) != 0) {
            saveData->animMode = 0;
        } else if ((secFlags & 0x2u) != 0) {
            saveData->animMode = 2;
        } else {
            saveData->animMode = 1;
        }
        return reinterpret_cast<unsigned int>(controlSave);
    }
    case 0x18u:  // queryPhysicalEnable
        return ((data->mode & 0x2) != 0) ? 1u : 0u;
    case 0x19u:  // queryPhysicalDisable
        return ((data->mode & 0x2) == 0) ? 1u : 0u;
    case 0x1au:  // queryPhysicalSwitchData
        return reinterpret_cast<unsigned int>(data);
    case 0x2bu:  // queryBlockSave
        return ((data->state.mode & 0xa00u) != 0) ? 1u : 0u;
    case 0x48u:  // queryObjectEngagement
        return reinterpret_cast<unsigned int>(&prop->engageProp);
    case 0x52u:  // queryObjectShouldSave
        return 1u;
    case 0x55u:  // queryIgnore
        return 0u;
    case 0x78u:  // querySwitchRot
        return static_cast<unsigned int>(data->switchRot);
    case 0xbeu:  // querySwitchEngageable
        if ((data->mode & 0x2) != 0 && (prop->flags & 0x2u) == 0) {
            return 1u;
        }
        return 0u;
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x00543000 (PDB: 0x00545000 / ?SWITCH_Toggle@@YAXPAUInstance@@@Z)
void SWITCH_Toggle(Instance* instance)
{
    const _SwitchProp* prop = static_cast<const _SwitchProp*>(instance->data);
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);

    data->state.mode |= 0x800u;

    if ((data->mode & 0x1) != 0) {
        if ((data->mode & 0x2) != 0) {
            data->state.mode &= ~0x200u;
        }
        DeactivateSwitch(instance, prop, data, 0.25f);
    } else if ((data->mode & 0x2) != 0) {
        data->mode |= 0x5;
        if (data->onTimeout > 0) {
            data->state.mode |= 0x200u;
        }
        G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
        G2EmulationInstanceSetAnimation(instance, 0, prop->onAnim, 0, 0);
        data->accumulator = (prop->switchClass == 7) ? 0.25f : 0.0f;
        instance->rotation.z += data->accumulator;
        instance->iflags2 |= 0x8;
        data->onTimer = MON_GetTime(instance);
        G2EmulationInstanceSetMode(instance, 0, 1);
    } else if (prop->failedOnAnim != 0xffu) {
        PlaySwitchAnimSection0(instance, prop->failedOnAnim, 1.0f, 1);
    } else {
        data->state.mode &= ~0x800u;
        G2EmulationInstanceSetMode(instance, 0, 1);
    }
}

// 0x005431b0 (PDB: 0x005451b0 / ?SWITCH_Set@@YAXPAUInstance@@H@Z)
void SWITCH_Set(Instance* instance, int on)
{
    const _SwitchProp* prop = static_cast<const _SwitchProp*>(instance->data);
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);

    if (on != 0) {
        if (prop->onAnim != 0xffu) {
            PlayLastFrameSwitchAnim(instance, prop->onAnim);
        }
        data->mode |= 0x1;
        data->onTimer = MON_GetTime(instance);
    } else {
        if (prop->offAnim != 0xffu) {
            PlayLastFrameSwitchAnim(instance, prop->offAnim);
        }
        data->mode &= ~0x1;
        data->onTimer = 0u;
    }

    instance->rotation.z += data->accumulator;
    data->accumulator = (prop->switchClass == 7) ? kPiOver2 : 0.0f;
    instance->iflags2 |= 0x8;
}

// 0x00543290 (PDB: 0x00545290 / ?SWITCH_Rotate@@YAXPAUInstance@@H@Z)
void SWITCH_Rotate(Instance* instance, int mode)
{
    const _SwitchProp* prop = static_cast<const _SwitchProp*>(instance->data);
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);

    data->state.mode |= 0x800u;
    if ((data->mode & 0x2) == 0) {
        return;
    }

    if (mode == 1 && prop->rightAnim != 0xffu) {
        PlaySwitchAnimSection0(instance, prop->rightAnim, 1.0f, 1);
        data->accumulator = 0.25f;
        data->switchRot = static_cast<int8_t>((data->switchRot + 1) % 4);
    } else if (mode == 2 && prop->leftAnim != 0xffu) {
        PlaySwitchAnimSection0(instance, prop->leftAnim, 1.0f, 1);
        data->accumulator = -0.25f;
        int rot = data->switchRot - 1;
        if (rot < 0) {
            rot += 4;
        }
        data->switchRot = static_cast<int8_t>(rot);
    } else if (instance->rotation.z == data->targetZRotation) {
        if (mode == 3) {
            data->targetZRotation = instance->rotation.z + kPiOver2;
            data->accumulator = 0.25f;
            data->switchRot = static_cast<int8_t>((data->switchRot + 1) % 4);
        } else if (mode == 4) {
            data->targetZRotation = instance->rotation.z - kPiOver2;
            data->accumulator = -0.25f;
            int rot = data->switchRot - 1;
            if (rot < 0) {
                rot += 4;
            }
            data->switchRot = static_cast<int8_t>(rot);
        }
    }
}

// 0x005433b0 (PDB: 0x005453b0 / ?SWITCH_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void SWITCH_ProcessIntroData(Instance* instance, void* introData)
{
    GenericProcessIntroData(instance, introData);
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);
    const SwitchIntroData* switchIntro = static_cast<const SwitchIntroData*>(introData);
    data->onTimeout = switchIntro->onTimeout;
}

// 0x005433e0 (PDB: 0x005453e0 / ?SWITCH_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SWITCH_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);
    const _SwitchProp* prop = static_cast<const _SwitchProp*>(instance->data);

    if ((data->state.mode & 0xa00u) != 0) {
        G2EmulationInstancePlayAnimation(instance);
    }

    if ((data->state.mode & 0x100000u) != 0) {
        if ((data->state.mode & 0x200u) != 0) {
            if (prop->timeoutAnim != 0xffu) {
                const unsigned int curTime = MON_GetTime(instance);
                const int timeoutMs = static_cast<int>(static_cast<float>(data->onTimeout) * -kMsPerFrame);
                const int remainingMs = static_cast<int>(data->onTimer) - timeoutMs - static_cast<int>(curTime);
                const AnimFragment* keylist = G2Instance_GetKeylist(instance, prop->timeoutAnim);
                const int animMs = static_cast<int>(static_cast<float>(keylist->mKeyCount - 1) * kMsPerFrame);
                const float speed = (static_cast<float>(animMs) / static_cast<float>(remainingMs)) * 0.95f;
                PlaySwitchAnimSection0(instance, prop->timeoutAnim, speed, 1);
            } else {
                data->state.mode &= ~0x200u;
            }
        }

        data->mode &= ~0xc;
        data->state.mode &= ~0x100800u;

        if (prop->switchClass == 9) {
            instance->rotation.z += data->accumulator;
            if (instance->rotation.z > kTwoPi) {
                instance->rotation.z -= kTwoPi;
            }
            data->targetZRotation += data->accumulator;
            if (data->targetZRotation > kTwoPi) {
                data->targetZRotation -= kTwoPi;
            }
            data->accumulator = 0.0f;
            G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
            G2EmulationInstanceSetAnimation(instance, 0, prop->startAnim, 0, 0);
        }
    }

    if (instance->rotation.z != data->targetZRotation) {
        float diff = MATH3D_AngleDifff(instance->rotation.z, data->targetZRotation);
        const float maxStep = s_timeScale * 0.01f;
        if (std::fabs(diff) > maxStep) {
            diff = (diff < 0.0f) ? -maxStep : maxStep;
        }
        instance->rotation.z += diff;
        data->state.mode &= ~0x800u;
    }

    if ((data->mode & 0x1) != 0 && data->onTimeout > 0 && data->onTimer > 0u) {
        const unsigned int curTime = MON_GetTime(instance);
        const unsigned int durationMs = static_cast<unsigned int>(
            static_cast<int>(static_cast<float>(data->onTimeout) * -kMsPerFrame)
        );
        if (data->onTimer - durationMs < curTime) {
            DeactivateSwitch(instance, prop, data, kPiOver2);
            data->state.mode &= ~0x200u;
            data->onTimer = 0u;
        }
    }
}

// 0x005436e0 (PDB: 0x005456e0 / ?SWITCH_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* SWITCH_Idle(Instance* instance, Message* message)
{
    _SwitchData* data = static_cast<_SwitchData*>(instance->extraData);
    const _SwitchProp* prop = static_cast<const _SwitchProp*>(instance->data);

    switch (message->ID) {
    case 0x100001u:
        data->state.mode = 0x1001u;
        break;
    case 0x100007u: {
        const evControlSaveDataData* controlSave = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const _SwitchSaveData* saveData = static_cast<const _SwitchSaveData*>(controlSave->data);
        data->state.mode = saveData->state.mode;
        data->mode = saveData->mode;
        data->targetZRotation = saveData->targetZRotation;
        data->accumulator = saveData->accumulator;
        data->switchRot = saveData->switchRot;
        instance->rotation.z = saveData->zRot;
        if ((prop->prop.type & 0x8000u) != 0) {
            G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
            G2EmulationInstanceSetAnimation(instance, 0, saveData->anim, saveData->frame, 0);
            G2EmulationInstanceSetMode(instance, 0, saveData->animMode);
        }
        instance->animComponent->mAnimProcessor->ResetCache();
        G2Instance_RebuildTransforms(instance);
        break;
    }
    case 0x800020u:
        if (prop->switchClass == 9) {
            SWITCH_Rotate(instance, message->Data);
        } else {
            SWITCH_Toggle(instance);
        }
        break;
    case 0x800021u:
        data->mode |= 0x2;
        instance->iflags2 &= ~0x2;
        break;
    case 0x800022u:
        data->mode &= ~0x2;
        instance->iflags2 |= 0x2;
        break;
    case 0x80002du:
        break;
    case 0x80002fu: {
        const cdc::Vector3* axis = reinterpret_cast<const cdc::Vector3*>(message->Data);
        data->axis = *axis;
        data->axis.w = 0.0f;
        break;
    }
    case 0x800032u:
        SWITCH_Set(instance, message->Data);
        break;
    case 0x80007fu:
        instance->rotation.z += static_cast<float>(message->Data) * kPiOver2;
        if (instance->rotation.z > kTwoPi) {
            instance->rotation.z -= kTwoPi;
        }
        data->targetZRotation = instance->rotation.z;
        G2Instance_RebuildTransforms(instance);
        break;
    case 0x800088u:
        instance->iflags3 |= 0x2;
        break;
    case 0x800089u:
        instance->iflags3 &= ~0x2;
        break;
    case 0x1000000u:
        if ((data->state.mode & 0x2000u) == 0 && (prop->flags & 0x1u) != 0) {
            if (prop->switchClass == 9) {
                data->state.mode |= 0x800u;
            } else {
                SWITCH_Toggle(instance);
            }
        }
        break;
    default:
        break;
    }

    return nullptr;
}

// 0x00543900 (PDB: 0x00545900 / ?SWITCH_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SWITCH_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000) != 0) {
        return;
    }

    instance->maxCheckeeDistance = 2048.0f;
    _SwitchProp* prop = static_cast<_SwitchProp*>(instance->data);
    _SwitchData* data = static_cast<_SwitchData*>(
        cdc::Alloc::Default()->Alloc(sizeof(_SwitchData), static_cast<cdc::MemTag>(0))
    );
    instance->extraData = data;
    data->state.mode = 0x1001u;
    data->targetZRotation = instance->rotation.z;

    prop->prop.type |= 0x8000u;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const int numSegs = instance->object->modelList[instance->currentBaseModel]->numSegments;
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(numSegs - 1));
    G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
    G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
    G2EmulationInstanceSetMode(instance, 0, 2);

    data->mode = prop->startMode;
    data->state.handler = nullptr;
    data->switchRot = 0;
    data->onTimeout = prop->onTimeout;
    OBJ_SwitchState(instance, SWITCH_Idle, 0u);
    data->accumulator = 0.0f;

    if (prop->startAnim == 0xffu) {
        prop->startAnim = 0u;
    }

    G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
    const uint8_t initAnim =
        (prop->switchClass == 4 || prop->switchClass == 5) ? prop->offAnim : prop->startAnim;
    G2EmulationInstanceSetAnimationLastFrame(instance, initAnim);
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);

    if (prop->switchClass == 7) {
        data->accumulator = 0.25f;
        G2EmulationInstanceSetAnimSpeed(instance, 0, 1.0f);
        G2EmulationInstanceSetAnimation(instance, 0, prop->startAnim, 0x5a, 0);
        G2EmulationInstanceSetMode(instance, 0, 1);
        G2EmulationInstancePlayAnimation(instance);
    }
}
