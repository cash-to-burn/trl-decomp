#include "game/Objects/breakablestatic.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Objects/breakable.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/state.h"
#include <cmath>
#include <cstdint>
#include <cstring>

// External globals
extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0)

// External helpers
// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
extern void GenericProcessIntroData(Instance* instance, void* introData);
// 0x004551b0 (PDB: 0x004567f0 / ?INSTANCE_Broadcast@@YAXPAUInstance@@HHH@Z)
extern void INSTANCE_Broadcast(Instance* instance, int distance, int message, int data);
// 0x004bb080 (PDB: 0x004bcbf0 / ?ENEMY_RemoveFromInstanceTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveFromInstanceTracker(Instance* instance);
// 0x004bbba0 (PDB: 0x004bd710 / ?ENEMY_AddToInstanceTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_AddToInstanceTracker(Instance* instance);
// 0x004f90d0 (PDB: 0x004fac00 / ?MON_GetTime@@YAIPAUInstance@@@Z)
extern unsigned int MON_GetTime(Instance* instance);
// 0x005311c0 (PDB: 0x00532ea0 / ?OBJ_CheckLatentEffects@@YAXPAUInstance@@M@Z)
extern void OBJ_CheckLatentEffects(Instance* instance, float timeMult);
// 0x005313b0 (PDB: 0x00533090 / ?OBJ_TriggerHitReactionEffects@@YAXPAUBaseInstance@@HEHPAVVector3@cdc@@@Z)
extern void OBJ_TriggerHitReactionEffects(BaseInstance* instance, int hitEffect, uint8_t hitAtom, int hitHPrim, cdc::Vector3* vForce);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x00531dd0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@W4ERAD_Display@@@Z)
#include "game/Objects/objects.h"
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x005be470 (PDB: 0x005c0be0 / ?SAVE_MarkDeadDead@@YAXPAUInstance@@@Z)
extern void SAVE_MarkDeadDead(Instance* instance);

// 0x005233f0 (PDB: 0x00524fe0 / ?BREAKABLESTATIC_PickCurrentDamageState@@YAEEMME@Z)
uint8_t BREAKABLESTATIC_PickCurrentDamageState(
    uint8_t numDamageStates,
    float currentHitPoints,
    float maxHitPoints,
    uint8_t bIncludeDebris)
{
    int state = 0;
    if (bIncludeDebris != 0) {
        if (numDamageStates > 1) {
            const int activeStates = static_cast<int>(numDamageStates) - 1;
            const int hpStep = static_cast<int>((static_cast<float>(activeStates) / maxHitPoints) * currentHitPoints);
            state = static_cast<int>(numDamageStates) - hpStep - 2;
        }
    } else if (numDamageStates > 0) {
        const int hpStep = static_cast<int>((static_cast<float>(numDamageStates) / maxHitPoints) * currentHitPoints);
        state = static_cast<int>(numDamageStates) - hpStep - 1;
    }

    if (state < 0) {
        state = 0;
    }
    return static_cast<uint8_t>(state);
}

// 0x00523450 (PDB: 0x00525040 / ?BREAKABLESTATIC_UpdateDamageState@@YAXPAUInstance@@@Z)
void BREAKABLESTATIC_UpdateDamageState(Instance* instance)
{
    const BreakableStaticProp* prop = static_cast<const BreakableStaticProp*>(instance->data);
    BreakableStaticData* data = static_cast<BreakableStaticData*>(instance->extraData);

    if (data->previousHitPoints < data->base.currentHitPoints) {
        const uint8_t newState = BREAKABLESTATIC_PickCurrentDamageState(
            prop->numDamageStates,
            data->base.currentHitPoints,
            static_cast<float>(prop->base.hitPoints),
            static_cast<uint8_t>(prop->breakableStaticFlags & 1u));
        if (newState < data->currentDamageState) {
            OBJ_PlayAnimOnce(instance, prop->damageStates[data->currentDamageState].healAnim);
            data->currentDamageState = newState;
        }
    } else if (data->previousHitPoints > data->base.currentHitPoints) {
        OBJ_TriggerHitReactionEffects(instance, 1, 0xffu, 0, nullptr);
        const uint8_t newState = BREAKABLESTATIC_PickCurrentDamageState(
            prop->numDamageStates,
            data->base.currentHitPoints,
            static_cast<float>(prop->base.hitPoints),
            static_cast<uint8_t>(prop->breakableStaticFlags & 1u));
        if (newState > data->currentDamageState) {
            OBJ_PlayAnimOnce(instance, prop->damageStates[data->currentDamageState].breakAnim);
            data->currentDamageState = newState;
        } else {
            OBJ_PlayAnimOnce(instance, prop->damageStates[data->currentDamageState].vulnerableHitAnim);
        }
    }

    data->previousHitPoints = static_cast<float>(static_cast<uint16_t>(data->base.currentHitPoints));
}

// 0x00523580 (PDB: 0x00525170 / ?BREAKABLESTATIC_IsActivated@@YA_NPBUBreakableData@@@Z)
bool BREAKABLESTATIC_IsActivated(const BreakableData* data)
{
    return data->breakableState != BREAKABLESTATIC_DeactivatedState;
}

// 0x00523590 (PDB: 0x00525180 / ?BREAKABLESTATIC_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
// Note: Retail prologue jumps to SecuROM VM (ds:0x1bf5b30); reconstructed from
// BREAKABLEINCIDENTAL_Process, BreakableStaticData fields, and UpdateDamageState having
// no external non-VM call sites in retail .text.
void BREAKABLESTATIC_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    BreakableStaticData* data = static_cast<BreakableStaticData*>(instance->extraData);
    if (data->base.state.mode & 0x2000u) {
        return;
    }

    OBJ_CheckLatentEffects(instance, gameTrackerX.timeMult);
    BREAKABLE_Heal(instance);
    BREAKABLESTATIC_UpdateDamageState(instance);

    if (data->base.breakableState == BREAKABLESTATIC_BrokenState) {
        if (!(instance->iflags2 & 0x20000u)) {
            SAVE_MarkDeadDead(instance);
        }
        instance->iflags |= 0x20u;
    }

    data->base.flags = (data->base.flags & 0xff000000u) << 1;
    G2EmulationInstancePlayAnimation(instance);

    if (data->base.state.mode & 0x100000u) {
        INSTANCE_Post(instance, 0x8000000, 0);
        data->base.state.mode &= ~0x100000u;
    }

    if (data->base.breakableState == BREAKABLESTATIC_TkLockedState) {
        INSTANCE_Post(instance, 0x100019, 0);
    }
}

// 0x005236c0 (PDB: 0x005252b0 / ?BREAKABLESTATIC_Query@@YAIPAUInstance@@I@Z)
unsigned int BREAKABLESTATIC_Query(Instance* instance, unsigned int query)
{
    const BreakableStaticData* data = static_cast<const BreakableStaticData*>(instance->extraData);
    const BreakableStaticProp* prop = static_cast<const BreakableStaticProp*>(instance->data);

    switch (query) {
    case 0x17u: {
        evControlSaveDataData* saveMsg = gSaveDataWorkSpace.GetStorage(sizeof(BreakableStaticSaveData));
        BreakableStaticSaveData* saveData = static_cast<BreakableStaticSaveData*>(saveMsg->data);
        const uint16_t state = data->base.breakableState;
        if (state == BREAKABLESTATIC_BrokenState || state == BREAKABLESTATIC_DebrisState) {
            saveData->breakableState = BREAKABLESTATIC_BrokenSaveDataState;
        } else if (state == BREAKABLESTATIC_IdleState) {
            saveData->breakableState = BREAKABLESTATIC_IdleSaveDataState;
        } else {
            saveData->breakableState = (state == BREAKABLESTATIC_DeactivatedState)
                                           ? BREAKABLESTATIC_DeactivatedSaveDataState
                                           : BREAKABLESTATIC_IdleSaveDataState;
        }
        saveData->currentHitPoints = data->base.currentHitPoints;
        return reinterpret_cast<unsigned int>(saveMsg);
    }
    case 0x2bu: {
        const uint16_t state = data->base.breakableState;
        return (state == BREAKABLESTATIC_DeactivatingState ||
                state == BREAKABLESTATIC_ActivatingState ||
                state == BREAKABLESTATIC_TkLockedState ||
                state == BREAKABLESTATIC_BreakingState)
                   ? 1u
                   : 0u;
    }
    case 0x52u:
        return 1u;
    case 0x6au:
        if (!(data->base.state.mode & 0x2000u) &&
            data->base.breakableState == BREAKABLESTATIC_IdleState) {
            return (prop->base.vFlags1 >> 31) & 1u;
        }
        return 0u;
    case 0xb1u: {
        const uint16_t state = data->base.breakableState;
        return (state != BREAKABLESTATIC_BreakingState &&
                state != BREAKABLESTATIC_BrokenState &&
                state != BREAKABLESTATIC_DebrisState)
                   ? 1u
                   : 0u;
    }
    case 0xb4u:
        return (data->base.breakableState != BREAKABLESTATIC_DeactivatedState) ? 1u : 0u;
    case 0xb5u:
        return (data->base.breakableState == BREAKABLESTATIC_DeactivatedState) ? 1u : 0u;
    case 0xbfu: {
        const uint16_t state = data->base.breakableState;
        return (state == BREAKABLESTATIC_BreakingState ||
                state == BREAKABLESTATIC_BrokenState ||
                state == BREAKABLESTATIC_DebrisState)
                   ? 1u
                   : 0u;
    }
    case 0x139u:
        return INSTANCE_Query(instance, 0x1du);
    case 0x13au:
    case 0x13du:
        return 0x280u;
    case 0x13bu:
        return 0xa0u;
    case 0x13cu:
        return 0x320u;
    default:
        return BREAKABLE_Query(instance, query);
    }
}

// 0x004702f0 (PDB: 0x004702f0 / ?BREAKABLESTATIC_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLESTATIC_Collide(Instance* instance, GameTracker* gameTracker)
{
    (void)instance;
    (void)gameTracker;
}

// 0x005239a0 (PDB: 0x00525590 / ?BREAKABLESTATIC_Break@@YAXPAUInstance@@_N@Z)
void BREAKABLESTATIC_Break(Instance* thisInstance, bool fromMessage)
{
    BreakableStaticData* data = static_cast<BreakableStaticData*>(thisInstance->extraData);
    const BreakableStaticProp* prop = static_cast<const BreakableStaticProp*>(thisInstance->data);

    data->base.flags |= 1u;
    data->base.breakableState = BREAKABLESTATIC_BreakingState;
    OBJ_TriggerHitReactionEffects(thisInstance, 2, 0xffu, 0, nullptr);

    BREAKABLE_ApplySplashDamage(
        thisInstance,
        static_cast<float>(prop->base.splashDamage),
        prop->base.splashKnockBackDist,
        prop->base.splashKnockBackFrames,
        prop->base.splashRadius,
        false,
        -1,
        0,
        static_cast<int16_t>(prop->base.throwEnergy),
        prop->base.throwAngle,
        nullptr,
        0,
        nullptr,
        kDamageType_Unstoppable,
        0.0f,
        -1.0f);

    INSTANCE_Broadcast(nullptr, 32, 0x800071, reinterpret_cast<int>(thisInstance));

    uint8_t breakAnim = 0xffu;
    if (fromMessage) {
        breakAnim = prop->damageStates[data->currentDamageState].tkBreakAnim;
    }
    if (!fromMessage || breakAnim == 0xffu) {
        const int idx = (prop->breakableStaticFlags & 1u)
                            ? (static_cast<int>(prop->numDamageStates) - 2)
                            : (static_cast<int>(prop->numDamageStates) - 1);
        breakAnim = prop->damageStates[idx].breakAnim;
    }

    OBJ_PlayAnimOnce(thisInstance, breakAnim);
    BREAKABLE_SetupCollisionForBreakingState(thisInstance);
}

// 0x00523a90 (PDB: 0x00525680 / ?BREAKABLESTATIC_AttemptToInflictDamage@@YAXPAUInstance@@PBUevMonsterHitData@@H_N2@Z)
// Note: Retail prologue jumps to SecuROM stub (ds:0x1bf5e20) for BreakableStaticProp lookup
// and stores hitModel/invul anim tail via 0x45eefb; full hit dispatch matches Breakable_HitMeOneTime.
void BREAKABLESTATIC_AttemptToInflictDamage(
    Instance* thisInstance,
    const evMonsterHitData* hitData,
    int messageId,
    bool forceDamage,
    bool inflictOnlyOneHitPointOfDamage)
{
    const BreakableStaticProp* prop = static_cast<const BreakableStaticProp*>(thisInstance->data);
    const BreakableStaticData* data = static_cast<const BreakableStaticData*>(thisInstance->extraData);

    switch (BREAKABLE_HitMeOneTime(thisInstance, hitData, messageId, forceDamage, inflictOnlyOneHitPointOfDamage)) {
    case BREAKABLE_BreakHitResult:
        BREAKABLESTATIC_Break(thisInstance, false);
        break;
    case BREAKABLE_TkBreakHitResult:
        BREAKABLESTATIC_Break(thisInstance, true);
        break;
    case BREAKABLE_InvulnerableResult:
        OBJ_PlayAnimOnce(thisInstance, prop->damageStates[data->currentDamageState].invulnerableHitAnim);
        break;
    default:
        break;
    }
}

// 0x005256f0 in PDB / COMDAT no-op
void BREAKABLESTATIC_CommonUninit(Instance* instance)
{
    (void)instance;
}

// 0x00523b10 (PDB: 0x00525700 / ?BREAKABLESTATIC_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void BREAKABLESTATIC_ProcessIntroData(Instance* instance, void* voidData)
{
    GenericProcessIntroData(instance, voidData);
    const BreakableStaticIntroData* introData = static_cast<const BreakableStaticIntroData*>(voidData);
    BreakableStaticData* data = static_cast<BreakableStaticData*>(instance->extraData);
    const BreakableStaticProp* prop = static_cast<const BreakableStaticProp*>(instance->data);

    if (introData->artifactId > 0u) {
        data->artifactId = introData->artifactId;
    }
    if (introData->startActivated == 0) {
        data->base.breakableState = BREAKABLESTATIC_DeactivatedState;
        INSTANCE_SetModel(instance, prop->deactivatedModel);
        BREAKABLE_SetupCollisionForIdleState(instance);
    }
}

// 0x00523b70 (PDB: 0x00525760 / ?BREAKABLESTATIC_ProceduralTKAcquireAnimation@@YAXPAUInstance@@@Z)
void BREAKABLESTATIC_ProceduralTKAcquireAnimation(Instance* thisInstance)
{
    const BreakableStaticProp* prop = static_cast<const BreakableStaticProp*>(thisInstance->data);
    const BreakableStaticData* data = static_cast<const BreakableStaticData*>(thisInstance->extraData);

    const float elapsedSec = static_cast<float>(MON_GetTime(thisInstance) - data->timer) * 0.00100000005f;
    const float radius = std::sin(prop->offsetFrequency * elapsedSec) * prop->offsetAmplitude;
    const float angle = prop->rotationRate * 57.2957764f * elapsedSec;

    const cdc::Vector3 offset = cdc::Vector3::Make(
        std::cos(angle) * radius,
        std::sin(angle) * radius,
        0.0f,
        0.0f);
    thisInstance->position = data->acquirePos + offset;
}

// 0x00523c40 (PDB: 0x00525830 / ?BREAKABLESTATIC_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* BREAKABLESTATIC_MessageHandler(Instance* instance, Message* message)
{
    BreakableStaticData* data = static_cast<BreakableStaticData*>(instance->extraData);
    BreakableStaticProp* prop = static_cast<BreakableStaticProp*>(instance->data);
    const int msgId = message->ID;

    if (msgId <= 0x800075) {
        if (msgId == 0x800075) {
            INSTANCE_SetModel(instance, prop->deactivatedModel);
            BREAKABLE_SetupCollisionForIdleState(instance);
            data->base.breakableState = BREAKABLESTATIC_DeactivatedState;
            return nullptr;
        }

        if (msgId == 0x800052) {
            if (message->Data != 0) {
                data->base.currentHitPoints = static_cast<float>(message->Data);
                if (data->base.currentHitPoints <= 0.0f) {
                    BREAKABLESTATIC_Break(instance, true);
                }
            }
            return nullptr;
        }

        if (msgId == 0x800053) {
            if (std::strncmp(instance->object->name, "collectableholder", 17) != 0 &&
                !(data->base.state.mode & 0x2000u) &&
                data->base.breakableState != BREAKABLESTATIC_DeactivatedState) {
                if (prop->base.flags & 1u) {
                    INSTANCE_Post(instance, 0x80004f, 0);
                } else {
                    evMonsterHitData impactHit = *reinterpret_cast<const evMonsterHitData*>(message->Data);
                    impactHit.power = static_cast<float>(prop->base.breakableImpactDamage);
                    impactHit.elementType = 666;
                    INSTANCE_Post(instance, 0x1000000, reinterpret_cast<int>(&impactHit));
                }
            }
            return nullptr;
        }

        if (msgId == 0x80006b) {
            if (!(data->base.state.mode & 0x2000u) &&
                data->base.breakableState == BREAKABLESTATIC_DeactivatedState) {
                INSTANCE_SetModel(instance, prop->activatedModel);
                BREAKABLE_SetupCollisionForIdleState(instance);
                data->base.breakableState = BREAKABLESTATIC_ActivatingState;
                OBJ_PlayAnimOnce(instance, prop->activateAnim);
            }
            return nullptr;
        }

        if (msgId == 0x80006c) {
            if (!(data->base.state.mode & 0x2000u) &&
                data->base.breakableState != BREAKABLESTATIC_DeactivatedState) {
                data->base.breakableState = BREAKABLESTATIC_DeactivatingState;
                OBJ_PlayAnimOnce(instance, prop->deactivateAnim);
            }
            return nullptr;
        }

        if (msgId == 0x800074) {
            if (!(data->base.state.mode & 0x2000u) &&
                data->base.breakableState == BREAKABLESTATIC_DeactivatedState) {
                INSTANCE_SetModel(instance, prop->activatedModel);
                BREAKABLE_SetupCollisionForIdleState(instance);
                OBJ_PlayAnimLoop(instance, prop->damageStates[data->currentDamageState].idleAnim);
                data->base.breakableState = BREAKABLESTATIC_IdleState;
            }
            return nullptr;
        }

        if (msgId == 0x100007) {
            const evControlSaveDataData* saveMsg = reinterpret_cast<const evControlSaveDataData*>(message->Data);
            const BreakableStaticSaveData* saveData = static_cast<const BreakableStaticSaveData*>(saveMsg->data);
            data->base.currentHitPoints = saveData->currentHitPoints;
            INSTANCE_SetModel(instance, prop->activatedModel);

            if (saveData->breakableState == BREAKABLESTATIC_BrokenSaveDataState) {
                data->base.breakableState = BREAKABLESTATIC_BrokenState;
                if (prop->breakableStaticFlags & 1u) {
                    data->base.currentHitPoints = 0.0f;
                    OBJ_PlayAnimLoop(instance, prop->damageStates[prop->numDamageStates - 1].idleAnim);
                    BREAKABLE_SetupCollisionForBreakingState(instance);
                } else {
                    instance->iflags2 |= 0x20000002u;
                    instance->iflags |= 0x800u;
                }
            } else if (saveData->breakableState == BREAKABLESTATIC_IdleSaveDataState) {
                const uint8_t stateIdx = BREAKABLESTATIC_PickCurrentDamageState(
                    prop->numDamageStates,
                    data->base.currentHitPoints,
                    static_cast<float>(prop->base.hitPoints),
                    static_cast<uint8_t>(prop->breakableStaticFlags & 1u));
                data->currentDamageState = stateIdx;
                OBJ_PlayAnimLoop(instance, prop->damageStates[stateIdx].idleAnim);
                data->base.breakableState = BREAKABLESTATIC_IdleState;
            } else if (saveData->breakableState == BREAKABLESTATIC_DeactivatedSaveDataState) {
                const uint8_t stateIdx = BREAKABLESTATIC_PickCurrentDamageState(
                    prop->numDamageStates,
                    data->base.currentHitPoints,
                    static_cast<float>(prop->base.hitPoints),
                    static_cast<uint8_t>(prop->breakableStaticFlags & 1u));
                data->currentDamageState = stateIdx;
                data->base.breakableState = BREAKABLESTATIC_DeactivatedState;
                INSTANCE_SetModel(instance, prop->deactivatedModel);
                BREAKABLE_SetupCollisionForIdleState(instance);
            }
            return nullptr;
        }

        if (msgId == 0x40084) {
            OBJ_SetRADDisplayMode(instance, static_cast<ERAD_Display>(message->Data));
            return nullptr;
        }

        if (msgId == 0x100019) {
            if (data->base.breakableState == BREAKABLESTATIC_TkLockedState &&
                !(prop->breakableStaticFlags & 2u)) {
                BREAKABLESTATIC_ProceduralTKAcquireAnimation(instance);
            }
            return nullptr;
        }

        if (msgId == 0x200007) {
            return nullptr;
        }

        if (msgId == 0x80004f) {
            if (!(data->base.state.mode & 0x2000u) &&
                data->base.breakableState != BREAKABLESTATIC_DeactivatedState) {
                BREAKABLESTATIC_Break(instance, true);
            }
            return nullptr;
        }

        return BREAKABLE_MessageHandler(instance, message);
    }

    if (msgId <= 0x800150) {
        if (msgId == 0x800150) {
            const int bit = message->Data;
            if (bit > -1 && bit < 7) {
                instance->iflags2 |= static_cast<int>(static_cast<uint16_t>(0u << bit));
            }
            return nullptr;
        }

        if (msgId == 0x800076) {
            if (data->artifactId > 0u) {
                Instance* sender = reinterpret_cast<Instance*>(message->Data);
                if (data->artifactId == INSTANCE_Query(sender, 0xafu)) {
                    INSTANCE_Post(instance, 0x80006b, 0);
                }
            }
            return nullptr;
        }

        if (msgId == 0x800080) {
            const uint16_t state = data->base.breakableState;
            if (state == BREAKABLESTATIC_BrokenState || state == BREAKABLESTATIC_DebrisState) {
                INSTANCE_SetModel(instance, prop->activatedModel);
                data->base.breakableState = BREAKABLESTATIC_IdleState;
                data->base.currentHitPoints = static_cast<float>(prop->base.hitPoints);
                data->currentDamageState = 0;
                data->previousHitPoints = static_cast<float>(prop->base.hitPoints);
                data->base.healingTimer = MON_GetTime(instance);
                data->artifactId = 0u;

                G2EmulationInstanceSetTotalSections(instance, 1);
                const Model* model = instance->object->modelList[instance->currentRenderModel];
                G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));
                G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
                OBJ_PlayAnimLoop(instance, prop->damageStates[0].idleAnim);
                BREAKABLE_SetupCollisionForIdleState(instance);
                instance->iflags |= 0x1000u;

                if (prop->breakableStaticFlags & 4u) {
                    const int activeCount = (prop->breakableStaticFlags & 1u)
                                                ? (static_cast<int>(prop->numDamageStates) - 1)
                                                : static_cast<int>(prop->numDamageStates);
                    const float countF = static_cast<float>(activeCount);
                    prop->base.hitPoints = static_cast<uint16_t>(countF);
                    const float adj = countF - 0.00999999978f;
                    data->base.currentHitPoints = adj;
                    data->previousHitPoints = adj;
                }
            }
            return nullptr;
        }

        if (msgId == 0x800088) {
            instance->iflags2 |= 2;
            return nullptr;
        }

        if (msgId == 0x800089) {
            instance->iflags2 &= ~2;
            return nullptr;
        }

        return BREAKABLE_MessageHandler(instance, message);
    }

    if (msgId == 0x800151) {
        const int bit = message->Data;
        if (bit > -1 && bit < 7) {
            instance->iflags2 &= ~static_cast<int>(static_cast<uint16_t>(0u << bit));
        }
        return nullptr;
    }

    if (msgId == 0x800152) {
        instance->iflags2 &= static_cast<int>(0xfe03ffffu);
        return nullptr;
    }

    if (msgId == 0x1000000) {
        if (!(data->base.state.mode & 0x2000u) &&
            data->base.breakableState == BREAKABLESTATIC_IdleState &&
            message->Data != 0) {
            if (instance->body != nullptr) {
                instance->body->WakeUp();
            }
            const evMonsterHitData* hitData = reinterpret_cast<const evMonsterHitData*>(message->Data);
            const bool oneHitOnly = ((prop->breakableStaticFlags >> 2) & 1u) != 0;
            if (hitData->elementType == 666) {
                if (!(data->base.flags & 0xc0000000u)) {
                    BREAKABLESTATIC_AttemptToInflictDamage(instance, hitData, msgId, true, oneHitOnly);
                    const int hitOffset = SetMonsterHitData(
                        instance,
                        nullptr,
                        nullptr,
                        static_cast<float>(prop->base.thrownEnemyDamage),
                        static_cast<int>(prop->base.thrownEnemyKnockBackDist),
                        static_cast<int>(prop->base.thrownEnemyKnockBackFrames),
                        nullptr,
                        -1,
                        3,
                        0,
                        0,
                        0,
                        nullptr,
                        nullptr,
                        -1,
                        -1,
                        static_cast<DamageCategory>(0),
                        nullptr,
                        false);
                    INSTANCE_Post(hitData->sender, 0x1000000, hitOffset);
                }
                data->base.flags |= 0x40000000u;
            } else {
                BREAKABLESTATIC_AttemptToInflictDamage(instance, hitData, msgId, false, oneHitOnly);
            }
        }
        return nullptr;
    }

    if (msgId == 0x8000000) {
        const uint16_t state = data->base.breakableState;
        if (state == BREAKABLESTATIC_IdleState) {
            OBJ_PlayAnimLoop(instance, prop->damageStates[data->currentDamageState].idleAnim);
        } else if (state == BREAKABLESTATIC_BreakingState) {
            data->base.flags |= 2u;
            data->base.breakableState = BREAKABLESTATIC_BrokenState;
        } else if (state == BREAKABLESTATIC_ActivatingState) {
            OBJ_PlayAnimLoop(instance, prop->damageStates[data->currentDamageState].idleAnim);
            data->base.breakableState = BREAKABLESTATIC_IdleState;
        } else if (state == BREAKABLESTATIC_DeactivatingState) {
            INSTANCE_SetModel(instance, prop->deactivatedModel);
            BREAKABLE_SetupCollisionForIdleState(instance);
            data->base.breakableState = BREAKABLESTATIC_DeactivatedState;
        }
        return nullptr;
    }

    return BREAKABLE_MessageHandler(instance, message);
}

// 0x00524490 (PDB: 0x00526080 / ?BREAKABLESTATIC_CommonInit@@YAXPAUInstance@@PAUBreakableStaticData@@@Z)
void BREAKABLESTATIC_CommonInit(Instance* instance, BreakableStaticData* data)
{
    BreakableStaticProp* prop = static_cast<BreakableStaticProp*>(instance->data);
    instance->extraData = data;
    instance->maxCheckeeDistance = 6000.0f;

    INSTANCE_SetModel(instance, prop->activatedModel);
    data->base.state.mode = 0x1001u;
    OBJ_SwitchState(instance, BREAKABLESTATIC_MessageHandler, 0u);

    data->base.breakableState = BREAKABLESTATIC_IdleState;
    data->base.currentHitPoints = static_cast<float>(prop->base.hitPoints);
    data->currentDamageState = 0;
    data->previousHitPoints = static_cast<float>(prop->base.hitPoints);
    data->base.healingTimer = MON_GetTime(instance);
    data->artifactId = 0u;
    data->base.wasHitData.lastHitTime = 0u;
    data->base.wasHitData.lastHitType = 0;
    data->base.wasHitData.iLastHitAtom = -1;
    data->base.wasHitData.iLastHitHPrim = -1;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
    OBJ_PlayAnimLoop(instance, prop->damageStates[0].idleAnim);
    BREAKABLE_SetupCollisionForIdleState(instance);
    instance->iflags |= 0x1000u;

    if (prop->breakableStaticFlags & 4u) {
        const int activeCount = (prop->breakableStaticFlags & 1u)
                                    ? (static_cast<int>(prop->numDamageStates) - 1)
                                    : static_cast<int>(prop->numDamageStates);
        const float countF = static_cast<float>(activeCount);
        prop->base.hitPoints = static_cast<uint16_t>(countF);
        const float adj = countF - 0.00999999978f;
        data->base.currentHitPoints = adj;
        data->previousHitPoints = adj;
    }

    if (prop->base.splashDamage > 0) {
        ENEMY_AddToInstanceTracker(instance);
    }

    OBJ_InitRADData(instance);
}

// 0x005245e0 (PDB: 0x005261d0 / ?BREAKABLESTATIC_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLESTATIC_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (instance->iflags & 0x20000u) {
        ENEMY_RemoveFromInstanceTracker(instance);
        return;
    }

    BreakableStaticData* data = static_cast<BreakableStaticData*>(
        cdc::Alloc::Default()->Alloc(sizeof(BreakableStaticData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(BreakableStaticData));
    BREAKABLESTATIC_CommonInit(instance, data);
}
