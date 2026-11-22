#include "game/Objects/modifiable.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Objects/breakable.h"
#include "game/Objects/flammable.h"
#include "game/Objects/objects.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Rewards.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/instance.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/state.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// 0x004462b0 (PDB: 0x004475d0 / ?MATH3D_RandFloat@@YAMMM@Z)
extern float MATH3D_RandFloat(float minVal, float maxVal);

// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
extern void GenericProcessIntroData(Instance* instance, void* introData);

// 0x004567c0 (PDB: 0x00457e40 / ?INSTANCE_KillInstance@@YAXPAUInstance@@@Z)
extern void INSTANCE_KillInstance(Instance* instance);

// 0x010e53d8 (GameTracker timeMult)
extern float s_timeScale;

// 0x0111707c (PDB: 0x0111822c)
extern Player* gPlayer;

// 0x00f170c0 (PDB: seg 3:0x73e8 / ?REACTION_FLAGS@@3PAIA)
unsigned int REACTION_FLAGS[MODIFIABLE_MAX_Event] = {
    0x00000000u, // MODIFIABLE_NoEvent
    0x00000001u, // MODIFIABLE_Script01Event
    0x00000002u, // MODIFIABLE_Script02Event
    0x00008000u, // MODIFIABLE_InteractEvent
    0x00004000u, // MODIFIABLE_SwimInteractEvent
    0x00002000u, // MODIFIABLE_JostleEvent
    0x00001000u, // MODIFIABLE_DamageEvent
    0x00000800u, // MODIFIABLE_FireIgnitionEvent
    0x00000400u, // MODIFIABLE_FireTransitionEvent
    0x00000200u, // MODIFIABLE_FireBurnoutEvent
    0x00000100u, // MODIFIABLE_FireSnuffEvent
    0x00000080u, // MODIFIABLE_FireDouseEvent
    0x00000040u, // MODIFIABLE_WaterEvent
    0x00000020u, // MODIFIABLE_ElectricalEvent
    0x00000010u, // MODIFIABLE_ExplosionEvent
    0x00020000u, // MODIFIABLE_MagGunPushEvent
    0x00010000u, // MODIFIABLE_MagGunPullEvent
    0x00000004u, // MODIFIABLE_TimerEvent
};

namespace {

constexpr uint16_t kModStateVersion = 0x2714u;
constexpr uint16_t kModReactionVersion = 0x2776u;

float ComputeReactionExcess(const ModObjState& modState, const _ModObjReactionProp* reaction, float stimulus)
{
    const float singleExcess = stimulus - reaction->threshold;
    const float cumulativeExcess = (reaction->thresholdCumulative > 0.0f)
        ? (modState.accumulatedEffect - reaction->thresholdCumulative)
        : -1000000.0f;
    return std::max(singleExcess, cumulativeExcess);
}

void ApplyExplosionAndFlags(Instance* instance, const _ModObjReactionProp* reaction)
{
    const _ModObjExplosionProp* exp = reaction->explosion;
    if (exp != nullptr) {
        BREAKABLE_ApplySplashDamage(
            instance,
            static_cast<float>(exp->splashDamage),
            exp->splashKnockBackDist,
            exp->splashKnockBackFrames,
            exp->splashRadius,
            instance->flammableData != nullptr,
            0,
            0,
            static_cast<int16_t>(exp->throwEnergy),
            exp->throwAngle,
            nullptr,
            0,
            nullptr,
            kDamageType_Unstoppable,
            static_cast<float>(exp->minSplashDamage),
            static_cast<float>(exp->minThrowEnergy)
        );
    }

    if ((reaction->flags & 0x8u) != 0) {
        instance->iflags3 |= 0x2;
    } else {
        instance->iflags3 &= ~0x2;
    }
}

void CommitReactionTransition(
    ModObjState* modState,
    Instance* instance,
    _ModObjReactionProp* reaction,
    unsigned int matchedFlags,
    bool clearDamageTypes)
{
    modState->transitionFlags = matchedFlags;
    modState->listenFlags = 0u;
    if (clearDamageTypes) {
        modState->muDamageTypes = 0u;
    }
    modState->targetState = reaction->resultantState;
    modState->lastReaction = reaction;

    OBJ_PlayAnimOnce(instance, reaction->transitionAnim);
    ApplyExplosionAndFlags(instance, reaction);
}

template <typename PropT>
uint32_t ScanUsedReactionOrStateBits(PropT* first, uint16_t version, int& outNeedIDCount, bool packedStride)
{
    uint32_t usedBits = 0u;
    outNeedIDCount = 0;
    PropT* cur = first;
    while (cur->version == version) {
        if (cur->id < 0) {
            ++outNeedIDCount;
        } else if (cur->id < 32) {
            usedBits |= (1u << cur->id);
        }
        cur = packedStride
            ? reinterpret_cast<PropT*>(reinterpret_cast<_ModObjStateProp*>(cur)->NextPacked())
            : (cur + 1);
    }
    return usedBits;
}

template <typename PropT>
void AssignMissingReactionOrStateIDs(PropT* first, uint16_t version, uint32_t usedBits, int needCount, bool packedStride)
{
    int nextBit = 0;
    PropT* cur = first;
    while (needCount > 0 && nextBit < 32 && cur->version == version) {
        while (nextBit < 32 && (usedBits & (1u << nextBit)) != 0) {
            ++nextBit;
        }
        if (nextBit >= 32) {
            break;
        }
        if (cur->id < 0) {
            cur->id = static_cast<int16_t>(nextBit);
            usedBits |= (1u << nextBit);
            --needCount;
        }
        cur = packedStride
            ? reinterpret_cast<PropT*>(reinterpret_cast<_ModObjStateProp*>(cur)->NextPacked())
            : (cur + 1);
    }
}

} // namespace

// 0x0052f810 (PDB: 0x005314f0 / ?MODIFIABLE_VerifyState@@YAXPAUInstance@@PAU_ModObjStateProp@@@Z)
void MODIFIABLE_VerifyState(Instance* instance, _ModObjStateProp* state)
{
    if (state->version != kModStateVersion) {
        OBJ_ReportInvalidObject(instance);
    }
}

// 0x0052f830 (PDB: 0x00531510 / ??0ModObjState@@QAE@XZ)
ModObjState::ModObjState()
    : initialState(nullptr)
    , currentState(nullptr)
    , targetState(nullptr)
    , listenFlags(0u)
    , transitionFlags(0u)
    , accumulatedEffect(0.0f)
    , fFrameDamage(0.0f)
    , timeInState(0.0f)
    , lastReaction(nullptr)
    , muDamageTypes(0u)
{
    std::memset(accumulatedStimulus, 0, sizeof(accumulatedStimulus));
}

// 0x0052f870 (PDB: 0x00531550 / ?MODIFIABLE_InvokeTransition@ModObjState@@QAE_NPAUInstance@@I@Z)
bool ModObjState::MODIFIABLE_InvokeTransition(Instance* instance, unsigned int flags)
{
    _ModObjReactionProp* chosen = nullptr;
    int matchCount = 0;

    for (int i = 0; i < currentState->numReactions; ++i) {
        _ModObjReactionProp* reaction = currentState->reactionPtr[i];
        if ((reaction->flags & flags) != 0) {
            ++matchCount;
            if (matchCount == 1 || MATH3D_RandFloat(0.0f, static_cast<float>(matchCount)) <= 1.0f) {
                chosen = reaction;
            }
        }
    }

    if (chosen == nullptr) {
        return false;
    }

    CommitReactionTransition(this, instance, chosen, flags, true);
    return true;
}

// 0x0052fa00 (PDB: 0x005316e0 / ?MODIFIABLE_TransitionPossible@ModObjState@@QBE_NPAUInstance@@I@Z)
// Note: Retail entry at 0x0052fa00 is wrapped by a SecuROM VM jump stub (ds:0x1bf5ab8).
bool ModObjState::MODIFIABLE_TransitionPossible(Instance* instance, unsigned int flags) const
{
    (void)instance;
    if (currentState == nullptr || targetState != nullptr || (listenFlags & flags) == 0) {
        return false;
    }

    for (int i = 0; i < currentState->numReactions; ++i) {
        const _ModObjReactionProp* reaction = currentState->reactionPtr[i];
        if ((reaction->flags & flags) != 0) {
            return true;
        }
    }
    return false;
}

// 0x0052fa50 (PDB: 0x00531730 / ?MODIFIABLE_ConsiderTransition@ModObjState@@QAE_NPAUInstance@@IM@Z)
bool ModObjState::MODIFIABLE_ConsiderTransition(Instance* instance, unsigned int flags, float stimulus)
{
    if ((listenFlags & flags) == 0) {
        return false;
    }

    _ModObjReactionProp* chosen = nullptr;
    _ModObjReactionProp* bestImmune = nullptr;
    float weightSum = 0.0f;
    float bestImmuneExcess = 0.0f;
    int matchCount = 0;

    for (int i = 0; i < currentState->numReactions; ++i) {
        _ModObjReactionProp* reaction = currentState->reactionPtr[i];
        if ((reaction->flags & flags) == 0 || targetState != nullptr || reaction->uNumDamageTypes != 0u) {
            continue;
        }

        const float excess = ComputeReactionExcess(*this, reaction, stimulus);
        if (excess >= 0.0f) {
            weightSum += excess;
            ++matchCount;
            if (matchCount <= 1 || MATH3D_RandFloat(0.0f, weightSum) <= excess) {
                chosen = reaction;
            }
        } else if (bestImmune == nullptr || excess > bestImmuneExcess) {
            bestImmune = reaction;
            bestImmuneExcess = excess;
        }
    }

    if (chosen != nullptr) {
        CommitReactionTransition(this, instance, chosen, chosen->flags & flags, true);
        return true;
    }

    if (bestImmune != nullptr) {
        OBJ_PlayAnimOnce(instance, bestImmune->immuneAnim);
    }
    return false;
}

// 0x0052fcb0 (PDB: 0x00531990 / ?MODIFIABLE_ConsiderTransitionExact@ModObjState@@QAE_NPAUInstance@@IMI@Z)
bool ModObjState::MODIFIABLE_ConsiderTransitionExact(
    Instance* instance,
    unsigned int flags,
    float stimulus,
    unsigned int interpFrames)
{
    if ((listenFlags & flags) == 0) {
        return false;
    }

    _ModObjReactionProp* chosen = nullptr;
    float bestDelta = 0.0f;
    int tieCount = 0;

    for (int i = 0; i < currentState->numReactions; ++i) {
        _ModObjReactionProp* reaction = currentState->reactionPtr[i];
        if ((reaction->flags & flags) == 0 || targetState != nullptr || reaction->uNumDamageTypes != 0u) {
            continue;
        }

        const float delta = (reaction->threshold == 0.0f) ? 0.1f : std::fabs(stimulus - reaction->threshold);
        if (chosen == nullptr || delta < bestDelta) {
            bestDelta = delta;
            tieCount = 1;
            chosen = reaction;
        } else if (delta == bestDelta) {
            ++tieCount;
            if (MATH3D_RandFloat(0.0f, static_cast<float>(tieCount)) <= 1.0f) {
                chosen = reaction;
            }
        }
    }

    if (chosen == nullptr) {
        return false;
    }

    transitionFlags = chosen->flags & flags;

    if (bestDelta <= 0.1f) {
        listenFlags = 0u;
        muDamageTypes = 0u;
        targetState = chosen->resultantState;
        lastReaction = chosen;

        AnimBlend blend;
        blend.animFragment[0] = chosen->transitionAnim;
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

        ApplyExplosionAndFlags(instance, chosen);
        return true;
    }

    OBJ_PlayAnimOnce(instance, chosen->immuneAnim);
    return false;
}

// 0x0052ff60 (PDB: 0x00531c40 / ?MODIFIABLE_ConsiderTransitionDamageType@ModObjState@@QAE_NPAUInstance@@HM@Z)
bool ModObjState::MODIFIABLE_ConsiderTransitionDamageType(Instance* instance, int damageType, float stimulus)
{
    const unsigned int damageFlag = REACTION_FLAGS[MODIFIABLE_DamageEvent];
    _ModObjReactionProp* chosen = nullptr;
    _ModObjReactionProp* bestImmune = nullptr;
    float weightSum = 0.0f;
    float bestImmuneExcess = 0.0f;
    int matchCount = 0;

    for (int i = 0; i < currentState->numReactions; ++i) {
        _ModObjReactionProp* reaction = currentState->reactionPtr[i];
        if (reaction->uNumDamageTypes == 0u || (reaction->flags & damageFlag) == 0 || targetState != nullptr) {
            continue;
        }

        bool matchesDamageType = false;
        for (unsigned int j = 0; j < reaction->uNumDamageTypes; ++j) {
            if (reaction->pDamageTypeList[j] == damageType) {
                matchesDamageType = true;
                break;
            }
        }
        if (!matchesDamageType) {
            continue;
        }

        const float excess = ComputeReactionExcess(*this, reaction, stimulus);
        if (excess >= 0.0f) {
            weightSum += excess;
            ++matchCount;
            if (matchCount <= 1 || MATH3D_RandFloat(0.0f, weightSum) <= excess) {
                chosen = reaction;
            }
        } else if (bestImmune == nullptr || excess > bestImmuneExcess) {
            bestImmune = reaction;
            bestImmuneExcess = excess;
        }
    }

    if (chosen != nullptr) {
        CommitReactionTransition(this, instance, chosen, damageFlag, true);
        return true;
    }

    if (bestImmune != nullptr) {
        OBJ_PlayAnimOnce(instance, bestImmune->immuneAnim);
    }
    return false;
}

// 0x005301f0 (PDB: 0x00531ed0 / ?MODIFIABLE_SwitchState@ModObjState@@QAEXPAUInstance@@PAU_ModObjStateProp@@@Z)
// Note: Retail body at 0x005301f0 is wrapped by a SecuROM VM jump stub (ds:0x1bf5ac8);
// reconstructed from _ModObjStateProp / ModObjState layout and callers.
void ModObjState::MODIFIABLE_SwitchState(Instance* instance, _ModObjStateProp* newState)
{
    if (newState == nullptr) {
        newState = targetState;
        targetState = nullptr;
    }

    if (currentState != nullptr && currentState->collDisableList != nullptr) {
        for (int i = 0; i < currentState->numCollDisables; ++i) {
            COLLIDE_SegmentCollisionOn(instance, currentState->collDisableList[i]);
        }
    }

    currentState = newState;
    targetState = nullptr;
    listenFlags = 0u;
    transitionFlags = 0u;
    accumulatedEffect = 0.0f;
    std::memset(accumulatedStimulus, 0, sizeof(accumulatedStimulus));
    fFrameDamage = 0.0f;
    timeInState = 0.0f;
    muDamageTypes = 0u;

    if (currentState == nullptr) {
        return;
    }

    if (currentState->stateModel != 0xffu) {
        instance->currentRenderModel = static_cast<signed char>(currentState->stateModel);
        instance->currentBaseModel = static_cast<signed char>(currentState->stateModel);
    }

    if (currentState->idleAnim != 0xffu) {
        OBJ_PlayAnimLoop(instance, currentState->idleAnim);
    }

    if (currentState->collDisableList != nullptr) {
        for (int i = 0; i < currentState->numCollDisables; ++i) {
            COLLIDE_SegmentCollisionOff(instance, currentState->collDisableList[i]);
        }
    }

    for (int i = 0; i < currentState->numReactions; ++i) {
        const _ModObjReactionProp* reaction = currentState->reactionPtr[i];
        if (reaction == nullptr) {
            continue;
        }
        listenFlags |= reaction->flags;
        for (unsigned int j = 0; j < reaction->uNumDamageTypes; ++j) {
            const int dt = reaction->pDamageTypeList[j];
            if (dt >= 0 && dt < 32) {
                muDamageTypes |= (1u << dt);
            }
        }
    }
}

// 0x00530520 (PDB: 0x00532200 / ?MODIFIABLE_ForceReaction@ModObjState@@QAEXPAUInstance@@PAU_ModObjReactionProp@@@Z)
void ModObjState::MODIFIABLE_ForceReaction(Instance* instance, _ModObjReactionProp* reaction)
{
    CommitReactionTransition(this, instance, reaction, reaction->flags, false);
}

// 0x00530600 (PDB: 0x005322e0 / ?MODIFIABLE_Process@ModObjState@@QAEXPAUInstance@@PAUGameTracker@@@Z)
void ModObjState::MODIFIABLE_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    ModObjState* modObj = instance->modObjData;

    if (fFrameDamage > 0.0f) {
        modObj->accumulatedStimulus[MODIFIABLE_DamageEvent] += fFrameDamage;
        modObj->accumulatedEffect = modObj->accumulatedStimulus[MODIFIABLE_DamageEvent];
        modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_DamageEvent], fFrameDamage);
        if (instance->body != nullptr) {
            instance->body->WakeUp();
        }
        fFrameDamage = 0.0f;
    }

    timeInState += s_timeScale;
    modObj->accumulatedStimulus[MODIFIABLE_TimerEvent] += s_timeScale;
    modObj->accumulatedEffect = modObj->accumulatedStimulus[MODIFIABLE_TimerEvent];
    modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_TimerEvent], timeInState);
}

// 0x00530690 (PDB: 0x00532370 / ?MODIFIABLE_Query@ModObjState@@QAEIPAUInstance@@I@Z)
unsigned int ModObjState::MODIFIABLE_Query(Instance* instance, unsigned int query)
{
    ModObjState* modObj = instance->modObjData;
    if (modObj == nullptr) {
        return 0u;
    }

    switch (query) {
    case 0x2u: // queryPhysicalAbility
        if ((gPlayer->Mode & 0x40000) != 0) {
            return (modObj->listenFlags >> 7) & 0x80u;
        }
        return (modObj->listenFlags >> 8) & 0x80u;

    case 0x17u: { // querySaveData
        evControlSaveDataData* controlSave = gSaveDataWorkSpace.GetStorage(sizeof(ModObjSaveData));
        ModObjSaveData* saveData = static_cast<ModObjSaveData*>(controlSave->data);
        saveData->modObjState = 0;

        _ModObjStateProp* target = (targetState != nullptr) ? targetState : currentState;
        _ModObjStateProp* cur = reinterpret_cast<_ModObjStateProp*>(INSTANCE_Query(instance, 0xddu));
        while (cur < target) {
            cur = cur->NextPacked();
            ++saveData->modObjState;
        }
        return reinterpret_cast<unsigned int>(controlSave);
    }

    case 0x2bu: // queryBlockSave
    case 0x52u: // queryObjectShouldSave
        return 0u;

    case 0x48u: // queryObjectEngagement
        if (modObj->currentState == nullptr) {
            return 0u;
        }
        if ((gPlayer->Mode & 0x40000) != 0) {
            return reinterpret_cast<unsigned int>(modObj->currentState->swimEngageProp);
        }
        return reinterpret_cast<unsigned int>(modObj->currentState->engageProp);

    case 0x91u: // queryPlayerEngageAnimation
        if (modObj->lastReaction == nullptr || modObj->lastReaction->laraAnimUse == 0xffu) {
            return static_cast<unsigned int>(-1);
        }
        return modObj->lastReaction->laraAnimUse;

    case 0xdcu: // queryIsModifiableObject
        return (modObj != nullptr) ? 1u : 0u;

    case 0xdfu: // queryModifiableCurrentState
        return static_cast<unsigned int>(currentState->id);

    case 0xe0u: // queryModifiableCurrentReaction
        if (lastReaction == nullptr) {
            return static_cast<unsigned int>(-1);
        }
        return static_cast<unsigned int>(lastReaction->id);

    case 0xe4u: // queryElectrification
        return ((currentState->flags & 0x10u) != 0) ? 1u : 0u;

    case 0x13fu: // queryModifiableHasDamageTransition
        return MODIFIABLE_TransitionPossible(instance, REACTION_FLAGS[MODIFIABLE_DamageEvent]) ? 1u : 0u;

    default:
        return 0u;
    }
}

// 0x00530900 (PDB: 0x005325e0 / ?MODIFIABLE_Query@@YAIPAUInstance@@I@Z)
// Note: Retail entry at 0x00530900 is wrapped by a SecuROM jump stub (ds:0x1bf5d90).
unsigned int MODIFIABLE_Query(Instance* instance, unsigned int query)
{
    return instance->modObjData->MODIFIABLE_Query(instance, query);
}

// 0x00530920 (PDB: 0x00532600 / ?MODIFIABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
// Note: Retail entry at 0x00530920 is wrapped by a SecuROM jump stub (ds:0x1bf5f20).
void MODIFIABLE_Process(Instance* instance, GameTracker* gameTracker)
{
    instance->modObjData->MODIFIABLE_Process(instance, gameTracker);
}

// 0x00530940 (PDB: 0x00532620 / ?MODIFIABLE_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
// Note: Retail entry at 0x00530940 is wrapped by a SecuROM jump stub (ds:0x1bf59ec).
void MODIFIABLE_ProcessIntroData(Instance* instance, void* introData)
{
    GenericProcessIntroData(instance, introData);
}

// 0x00530960 (PDB: 0x00532640 / ?MODIFIABLE_Clear@ModObjState@@QAEXPAUInstance@@@Z)
// Note: Retail entry at 0x00530960 is wrapped by a SecuROM jump stub (ds:0x1bf5bd0).
void ModObjState::MODIFIABLE_Clear(Instance* instance)
{
    initialState = reinterpret_cast<_ModObjStateProp*>(INSTANCE_Query(instance, 0xddu));
    if (initialState != nullptr) {
        MODIFIABLE_VerifyState(instance, initialState);
        MODIFIABLE_SwitchState(instance, initialState);
    } else {
        currentState = nullptr;
        targetState = nullptr;
        listenFlags = 0u;
        transitionFlags = 0u;
        accumulatedEffect = 0.0f;
        std::memset(accumulatedStimulus, 0, sizeof(accumulatedStimulus));
        fFrameDamage = 0.0f;
        timeInState = 0.0f;
        lastReaction = nullptr;
        muDamageTypes = 0u;
    }
}

// 0x005309b0 (PDB: 0x00532690 / ?MODIFIABLE_MessageHandler@ModObjState@@QAEPAUMessage@@PAUInstance@@PAU2@@Z)
Message* ModObjState::MODIFIABLE_MessageHandler(Instance* instance, Message* message)
{
    ModObjState* modObj = instance->modObjData;
    if (modObj == nullptr) {
        return message;
    }

    switch (static_cast<unsigned int>(message->ID)) {
    case 0x100007u: {
        const evControlSaveDataData* controlSave = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const ModObjSaveData* saveData = static_cast<const ModObjSaveData*>(controlSave->data);
        _ModObjStateProp* state = reinterpret_cast<_ModObjStateProp*>(INSTANCE_Query(instance, 0xddu));
        int count = saveData->modObjState;
        while (count > 0) {
            state = state->NextPacked();
            --count;
        }
        MODIFIABLE_VerifyState(instance, state);
        modObj->MODIFIABLE_SwitchState(instance, state);
        return message;
    }

    case 0x200007u: {
        const evMonsterHitData* hit = reinterpret_cast<const evMonsterHitData*>(message->Data);
        modObj->accumulatedStimulus[MODIFIABLE_JostleEvent] += hit->power;
        modObj->accumulatedEffect = modObj->accumulatedStimulus[MODIFIABLE_JostleEvent];
        modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_JostleEvent], hit->power);
        return nullptr;
    }

    case 0x800023u:
    case 0x800077u: {
        const unsigned int interactFlag = ((gPlayer->Mode & 0x40000) != 0)
            ? REACTION_FLAGS[MODIFIABLE_SwimInteractEvent]
            : REACTION_FLAGS[MODIFIABLE_InteractEvent];
        modObj->MODIFIABLE_ConsiderTransitionExact(
            instance,
            interactFlag,
            0.0f,
            static_cast<unsigned int>(message->Data)
        );
        if (instance->introData != nullptr && instance->introData->type == 0x11) {
            Reward_Collect(instance);
        }
        return nullptr;
    }

    case 0x800078u:
        if (modObj->targetState != nullptr) {
            modObj->MODIFIABLE_SwitchState(instance, nullptr);
        }
        return nullptr;

    case 0x800083u: {
        const evMonsterHitData* hit = reinterpret_cast<const evMonsterHitData*>(message->Data);
        if (hit != nullptr) {
            const int eventIdx = (hit->attackType == 9) ? MODIFIABLE_MagGunPushEvent : MODIFIABLE_JostleEvent;
            unsigned int flags = REACTION_FLAGS[eventIdx];
            if (hit->attackType == kDamageType_Explosion) {
                flags |= REACTION_FLAGS[MODIFIABLE_ExplosionEvent];
            }
            const float mag = hit->attackPos.Len3();
            modObj->accumulatedStimulus[eventIdx] += mag;
            modObj->accumulatedEffect = modObj->accumulatedStimulus[eventIdx];
            modObj->MODIFIABLE_ConsiderTransition(instance, flags, mag);
        }
        return nullptr;
    }

    case 0x800090u: {
        _ModObjStateProp* state = reinterpret_cast<_ModObjStateProp*>(INSTANCE_Query(instance, 0xddu));
        const int targetID = message->Data;
        while (state->id != targetID && state->version == kModStateVersion) {
            state = state->NextPacked();
        }
        MODIFIABLE_VerifyState(instance, state);
        if (state->id == targetID) {
            modObj->MODIFIABLE_SwitchState(instance, state);
        }
        return nullptr;
    }

    case 0x800091u: {
        _ModObjReactionProp* reaction = reinterpret_cast<_ModObjReactionProp*>(INSTANCE_Query(instance, 0xdeu));
        const int targetID = message->Data;
        while (reaction->id != targetID && reaction->version == kModReactionVersion) {
            ++reaction;
        }
        if (reaction->version != kModReactionVersion) {
            OBJ_ReportInvalidObject(instance);
        }
        if (reaction->id == targetID) {
            modObj->MODIFIABLE_ForceReaction(instance, reaction);
        }
        return nullptr;
    }

    case 0x800092u: {
        const evModifiableStimulusData* stim = reinterpret_cast<const evModifiableStimulusData*>(message->Data);
        const unsigned int flags = REACTION_FLAGS[stim->stimulusEvent] | stim->stimulusFlags;
        if (targetState == nullptr) {
            if (stim->magnitude < 0) {
                modObj->MODIFIABLE_InvokeTransition(instance, flags);
            } else {
                modObj->MODIFIABLE_ConsiderTransition(instance, flags, static_cast<float>(stim->magnitude));
            }
        }
        return nullptr;
    }

    case 0x800094u: {
        if ((instance->object->oflags & 0x400000) != 0 &&
            (FLAMMABLE_IsPendingBurn(instance) || FLAMMABLE_IsBurning(instance))) {
            return nullptr;
        }
        const evFlammableSpreadData* spread = reinterpret_cast<const evFlammableSpreadData*>(message->Data);
        const Flammable* flam = spread->sender->flammableData;
        if (flam != nullptr && cdc::Dist3(instance->position, spread->position) <= spread->radius) {
            modObj->accumulatedStimulus[MODIFIABLE_FireIgnitionEvent] += flam->heat;
            modObj->accumulatedEffect = modObj->accumulatedStimulus[MODIFIABLE_FireIgnitionEvent];
            modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_FireIgnitionEvent], flam->heat);
        }
        return nullptr;
    }

    case 0x800095u: {
        const evElectrificationData* elec = reinterpret_cast<const evElectrificationData*>(message->Data);
        const float amount = static_cast<float>(elec->electrification);
        modObj->accumulatedStimulus[MODIFIABLE_ElectricalEvent] += amount;
        modObj->accumulatedEffect = modObj->accumulatedStimulus[MODIFIABLE_ElectricalEvent];
        modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_ElectricalEvent], amount);
        return nullptr;
    }

    case 0x800115u:
        modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_MagGunPullEvent], 0.0f);
        return nullptr;

    case 0x800300u:
        if ((listenFlags & REACTION_FLAGS[MODIFIABLE_JostleEvent]) != 0) {
            const evContactNotifyData* contactData = reinterpret_cast<const evContactNotifyData*>(message->Data);
            for (int i = 0; i < contactData->numContacts; ++i) {
                const Contact* contact = &contactData->contact[i];
                if (contact->velocity.Len3Squared() > 25.0f) {
                    const float impulse = std::fabs(MULTIBODY_ComputeApproxImpulse(contact));
                    modObj->accumulatedStimulus[MODIFIABLE_JostleEvent] += impulse;
                    modObj->accumulatedEffect = modObj->accumulatedStimulus[MODIFIABLE_JostleEvent];
                    modObj->MODIFIABLE_ConsiderTransition(instance, REACTION_FLAGS[MODIFIABLE_JostleEvent], impulse);
                }
            }
        }
        return nullptr;

    case 0x1000000u: {
        const evMonsterHitData* hit = reinterpret_cast<const evMonsterHitData*>(message->Data);
        if ((muDamageTypes & (1u << hit->attackType)) != 0) {
            MODIFIABLE_ConsiderTransitionDamageType(instance, hit->attackType, hit->power);
        }
        fFrameDamage += hit->power;
        return nullptr;
    }

    case 0x8000000u:
    case 0x8000001u:
        if ((transitionFlags & REACTION_FLAGS[MODIFIABLE_FireTransitionEvent]) != 0) {
            INSTANCE_KillInstance(instance);
        }
        if (modObj->targetState != nullptr) {
            modObj->MODIFIABLE_SwitchState(instance, nullptr);
        }
        return nullptr;

    default:
        return message;
    }
}

// 0x00530ed0 (PDB: 0x00532bb0 / ?MODIFIABLE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
// Note: Retail entry at 0x00530ed0 is wrapped by a SecuROM jump stub (ds:0x1bf5934).
Message* MODIFIABLE_MessageHandler(Instance* instance, Message* message)
{
    return instance->modObjData->MODIFIABLE_MessageHandler(instance, message);
}

// 0x00530ef0 (PDB: 0x00532bd0 / ?MODIFIABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void MODIFIABLE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000) != 0 || instance->modObjData != nullptr) {
        return;
    }

    void* mem = cdc::Alloc::Default()->Alloc(sizeof(ModObjState), static_cast<cdc::MemTag>(0));
    ModObjState* state = (mem != nullptr) ? new (mem) ModObjState() : nullptr;
    instance->modObjData = state;
    state->MODIFIABLE_Clear(instance);

    _ModObjStateProp* stateList = reinterpret_cast<_ModObjStateProp*>(INSTANCE_Query(instance, 0xddu));
    int needStates = 0;
    const uint32_t usedStates = ScanUsedReactionOrStateBits(stateList, kModStateVersion, needStates, true);
    AssignMissingReactionOrStateIDs(stateList, kModStateVersion, usedStates, needStates, true);

    _ModObjReactionProp* reactionList = reinterpret_cast<_ModObjReactionProp*>(INSTANCE_Query(instance, 0xdeu));
    int needReactions = 0;
    const uint32_t usedReactions = ScanUsedReactionOrStateBits(reactionList, kModReactionVersion, needReactions, false);
    AssignMissingReactionOrStateIDs(reactionList, kModReactionVersion, usedReactions, needReactions, false);
}
