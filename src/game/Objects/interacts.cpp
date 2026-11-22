#include "game/Objects/interacts.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Rewards.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/pc/pclocals.h"
#include "game/player/player.h"
#include "game/state.h"

// 0x0111707c (PDB: 0x0111822c)
extern Player* gPlayer;

namespace {

void ApplyInteractDeadCollision(Instance* instance, uint16_t propFlags, uint16_t onBit, uint16_t offBit)
{
    if ((propFlags & 0x80u) != 0) {
        return;
    }
    if ((propFlags & onBit) != 0) {
        OBJ_EnableDefensiveCollision(instance, true, false);
        OBJ_EnableOffensiveCollision(instance, false, false);
    } else if ((propFlags & offBit) != 0) {
        OBJ_EnableOffensiveCollision(instance, false, false);
        OBJ_EnableDefensiveCollision(instance, false, false);
    }
}

void ApplyInteractDeadTransition(
    Instance* instance,
    const InteractProp* prop,
    InteractData* data,
    InteractionState deadState,
    uint16_t onBit,
    uint16_t offBit,
    uint8_t anim)
{
    data->interactState = deadState;
    ApplyInteractDeadCollision(instance, prop->flags, onBit, offBit);
    OBJ_PlayAnimOnce(instance, anim);
}

void ApplyInteractIflags3Mask(Instance* instance, int value, bool clearBits)
{
    if (value <= -1 || value >= 7) {
        return;
    }
    // Retail emits `xor edx, edx; shl edx, cl` (shift base 0).
    const unsigned int mask = static_cast<unsigned int>(static_cast<uint16_t>(0u << value));
    if (clearBits) {
        instance->iflags3 &= ~mask;
    } else {
        instance->iflags3 |= mask;
    }
}

} // namespace

// 0x0052ef00 (PDB: 0x00530be0 / ?INTERACT_StartInteraction@@YAXPAUInstance@@PBUInteractProp@@PAUInteractData@@I@Z)
void INTERACT_StartInteraction(Instance* instance, const InteractProp* prop, InteractData* data, unsigned int interpFrames)
{
    if (interpFrames > 0) {
        AnimBlend blend;
        blend.animFragment[0] = prop->interactAnim;
        for (int i = 1; i < 9; ++i) {
            blend.animFragment[i] = -1;
        }
        blend.playSpeed = 0x1000;
        blend.playMode = 1;
        blend.blendType = 0;
        blend.rootInterpMode = 0;
        blend.interpFrames = static_cast<uint8_t>(interpFrames);
        blend.startFrame = 1;
        blend.interpOut = 0;
        blend.alphaTable = 0;
        blend.alphaTableOut = 0;
        blend.clothSection = 0;
        blend.boneSet = -1;
        blend.flags = 0;
        instance->animComponent->mAnimProcessor->PlayAnimation(&blend, true);
    }

    data->flags |= 0x1u;
    data->interactState = INTERACT_InteractState;

    ApplyInteractDeadCollision(instance, prop->flags, 0x08u, 0x20u);

    if (instance->introData != nullptr && instance->introData->type == 0x11) {
        Reward_Collect(instance);
    }
}

// 0x0052eff0 (PDB: 0x00530cd0 / ?INTERACT_EndInteraction@@YAXPAUInstance@@PBUInteractProp@@PAUInteractData@@@Z)
// Note: Retail entry at 0x0052eff0 is SecuROM-stealthed via ds:0x1bf5eac; behavior verified
// via identical inline expansion in INTERACT_MessageHandler (0x0052f40d..0x0052f45c, 0x4f bytes).
void INTERACT_EndInteraction(Instance* instance, const InteractProp* prop, InteractData* data)
{
    ApplyInteractDeadTransition(instance, prop, data, INTERACT_DeadState, 0x08u, 0x20u, prop->deadAnim);
}

// 0x0052f040 (PDB: 0x00530d20 / ?INTERACT_EndAuxInteraction@@YAXPAUInstance@@PBUInteractProp@@PAUInteractData@@@Z)
// Note: Retail entry at 0x0052f040 is SecuROM-stealthed via ds:0x1bf5e0c; behavior verified
// via identical inline expansion in INTERACT_MessageHandler (0x0052f46a..0x0052f4b9, 0x4f bytes).
void INTERACT_EndAuxInteraction(Instance* instance, const InteractProp* prop, InteractData* data)
{
    ApplyInteractDeadTransition(instance, prop, data, INTERACT_DeadAuxState, 0x10u, 0x40u, prop->deadAuxAnim);
}

// PDB: 0x005e6180 / ?INTERACT_CheckEngagementConditions@@YA?AW4InteractionType@@PAUInstance@@@Z
InteractionType INTERACT_CheckEngagementConditions(Instance* instance)
{
    (void)instance;
    return INTERACT_Interaction;
}

// 0x0052f090 (PDB: 0x00530d70 / ?INTERACT_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INTERACT_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    InteractData* data = static_cast<InteractData*>(instance->extraData);
    const InteractProp* prop = static_cast<const InteractProp*>(instance->data);

    data->flags &= 0xf000u;

    if ((data->state.mode & 0x2000u) == 0) {
        if ((prop->prop.type & 0x8000u) != 0) {
            G2EmulationInstancePlayAnimation(instance);
        }
        if ((data->state.mode & 0x100000u) != 0) {
            INSTANCE_Post(instance, 0x8000000, 0);
            data->state.mode &= ~0x100000u;
        }
    }
}

// 0x0052f0f0 (PDB: 0x00530dd0 / ?INTERACT_Query@@YAIPAUInstance@@I@Z)
unsigned int INTERACT_Query(Instance* instance, unsigned int query)
{
    const InteractProp* prop = static_cast<const InteractProp*>(instance->data);
    const InteractData* data = static_cast<const InteractData*>(instance->extraData);

    switch (query) {
    case 0x2u:   // queryPhysicalAbility
        return (~(gPlayer->Mode >> 11)) & 0x80u;
    case 0x4u:   // queryPhysicalClass
    case 0x55u:  // queryIgnore
        return 0u;
    case 0x14u:  // queryPhysicalInteractProperties
        return reinterpret_cast<unsigned int>(prop);
    case 0x17u: { // querySaveData
        InteractSaveData* saveData = reinterpret_cast<InteractSaveData*>(
            gSaveDataWorkSpace.GetStorage(sizeof(InteractSaveData))
        );
        saveData->interactState = data->interactState;
        return 0u;
    }
    case 0x18u:  // queryPhysicalEnable
        if ((data->state.mode & 0x2000u) == 0 &&
            data->interactState != INTERACT_DeadState &&
            data->interactState != INTERACT_DeadAuxState) {
            return 1u;
        }
        return 0u;
    case 0x19u:  // queryPhysicalDisable
        if ((data->state.mode & 0x2000u) != 0 ||
            data->interactState == INTERACT_DeadState ||
            data->interactState == INTERACT_DeadAuxState) {
            return 1u;
        }
        return 0u;
    case 0x2bu:  // queryBlockSave
        if (data->interactState == INTERACT_InteractState ||
            data->interactState == INTERACT_InteractAuxState) {
            return 1u;
        }
        return 0u;
    case 0x48u:  // queryObjectEngagement
        return reinterpret_cast<unsigned int>(&prop->engageProp);
    case 0x52u:  // queryObjectShouldSave
        return 1u;
    case 0x91u:  // queryPlayerEngageAnimation
        if (prop->laraAnim == 0xffu) {
            return static_cast<unsigned int>(-1);
        }
        return prop->laraAnim;
    case 0xb6u:  // queryInteractStart
        return data->flags & 0x1u;
    case 0xb7u:  // queryInteractEnd
        return data->flags & 0x2u;
    case 0xb8u:  // queryInteractAuxStart
        return data->flags & 0x4u;
    case 0xb9u:  // queryInteractAuxEnd
        return data->flags & 0x8u;
    case 0xebu:  // queryWasHit
        return QueryWasHit(data->wasHitData) ? 1u : 0u;
    case 0xecu:  // queryLastHitType
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));
    case 0xedu:  // queryLastHitAtom
        return static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));
    case 0xeeu:  // queryLastHitHPrim
        return static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));
    case 0x12cu: // queryAnalyzerBrief
        if (prop->analyzerBrief == 0) {
            return 0u;
        }
        return reinterpret_cast<unsigned int>(PCLOCALS_GetFixedIDLocal(prop->analyzerBrief));
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0052f3a0 (PDB: 0x00531080 / ?INTERACT_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* INTERACT_MessageHandler(Instance* instance, Message* message)
{
    InteractData* data = static_cast<InteractData*>(instance->extraData);
    const InteractProp* prop = static_cast<const InteractProp*>(instance->data);

    switch (message->ID) {
    case 0x40003u:
        if ((prop->prop.type & 0x8000u) != 0) {
            GenericPlayHostAnimationData(reinterpret_cast<evActionPlayHostAnimationData*>(message->Data));
        }
        break;
    case 0x40084u:
        OBJ_SetRADScanTarget(instance, message->Data != 0);
        break;
    case 0x100007u: {
        const evControlSaveDataData* controlSave = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const InteractSaveData* saveData = static_cast<const InteractSaveData*>(controlSave->data);
        if (saveData->interactState == INTERACT_DeadState) {
            INTERACT_EndInteraction(instance, prop, data);
        } else if (saveData->interactState == INTERACT_DeadAuxState) {
            INTERACT_EndAuxInteraction(instance, prop, data);
        }
        break;
    }
    case 0x800021u:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        break;
    case 0x800022u:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        break;
    case 0x800077u:
        if ((data->state.mode & 0x2000u) == 0) {
            INTERACT_StartInteraction(instance, prop, data, static_cast<unsigned int>(message->Data));
        }
        break;
    case 0x800078u:
        instance->iflags |= 0x8;
        break;
    case 0x800150u:
        ApplyInteractIflags3Mask(instance, message->Data, false);
        break;
    case 0x800151u:
        ApplyInteractIflags3Mask(instance, message->Data, true);
        break;
    case 0x800152u:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        break;
    case 0x1000000u:
        SetWasHitData(message, data->wasHitData);
        break;
    case 0x8000000u:
        if (data->interactState == INTERACT_InteractState) {
            INTERACT_EndInteraction(instance, prop, data);
        } else if (data->interactState == INTERACT_InteractAuxState) {
            INTERACT_EndAuxInteraction(instance, prop, data);
        }
        break;
    case 0x8000008u:
        if ((prop->prop.type & 0x8000u) != 0) {
            struct evAnimSwitchData {
                int pad00;
                int newAnim;
                int newFrame;
                int frames;
                int mode;
            };
            const evAnimSwitchData* animData = reinterpret_cast<const evAnimSwitchData*>(message->Data);
            G2EmulationInstanceSwitchAnimation(
                instance,
                animData->newAnim,
                animData->newFrame,
                animData->frames,
                animData->mode
            );
        }
        break;
    case 0x8000010u:
        if ((prop->prop.type & 0x8000u) != 0) {
            G2EmulationInstanceSetMode(instance, 0, message->Data);
        }
        break;
    default:
        break;
    }

    return nullptr;
}

// 0x0052f680 (PDB: 0x00531360 / ?INTERACT_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INTERACT_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000) != 0) {
        return;
    }

    const InteractProp* prop = static_cast<const InteractProp*>(instance->data);
    InteractData* data = static_cast<InteractData*>(
        cdc::Alloc::Default()->Alloc(sizeof(InteractData), static_cast<cdc::MemTag>(0))
    );
    instance->extraData = data;
    data->state.mode = 0x1001u;

    if ((prop->prop.type & 0x8000u) != 0) {
        G2EmulationInstanceSetTotalSections(instance, 1);
        const int numSegs = instance->object->modelList[instance->currentBaseModel]->numSegments;
        G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(numSegs - 1));
        G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
        G2EmulationInstanceSetMode(instance, 0, 2);
        OBJ_PlayAnimLoop(instance, prop->idleAnim);
        G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
        instance->animComponent->mAnimProcessor->SetInterpInfo();
    }

    data->interactState = INTERACT_IdleState;
    data->flags = 0;
    data->wasHitData.lastHitTime = 0;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;

    OBJ_SwitchState(instance, INTERACT_MessageHandler, 0u);

    if (instance->object->modelList != nullptr && (prop->flags & 0x80u) == 0) {
        if ((prop->flags & 0x04u) != 0) {
            OBJ_EnableOffensiveCollision(instance, false, false);
            OBJ_EnableDefensiveCollision(instance, false, false);
        } else {
            OBJ_EnableDefensiveCollision(instance, true, false);
            OBJ_EnableOffensiveCollision(instance, false, false);
        }
    }

    if (instance->object->maxCheckeeDistance > 0.0f) {
        instance->maxCheckeeDistance = instance->object->maxCheckeeDistance;
    } else if (instance->maxCheckDistance > 0.0f) {
        instance->maxCheckeeDistance = instance->maxCheckDistance;
    } else {
        instance->maxCheckeeDistance = 2048.0f;
    }

    OBJ_InitRADData(instance);
}
