#pragma once

#ifndef GAME_OBJECTS_MODIFIABLE_H
#define GAME_OBJECTS_MODIFIABLE_H

#include "game/Objects/vehicleobj.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;
struct Message;
struct _ModObjStateProp;

// PDB: eReactionEvent (TI: 0x7b15)
enum eReactionEvent {
    MODIFIABLE_NoEvent              = 0,
    MODIFIABLE_Script01Event        = 1,
    MODIFIABLE_Script02Event        = 2,
    MODIFIABLE_InteractEvent        = 3,
    MODIFIABLE_SwimInteractEvent    = 4,
    MODIFIABLE_JostleEvent          = 5,
    MODIFIABLE_DamageEvent          = 6,
    MODIFIABLE_FireIgnitionEvent    = 7,
    MODIFIABLE_FireTransitionEvent  = 8,
    MODIFIABLE_FireBurnoutEvent     = 9,
    MODIFIABLE_FireSnuffEvent       = 10,
    MODIFIABLE_FireDouseEvent       = 11,
    MODIFIABLE_WaterEvent           = 12,
    MODIFIABLE_ElectricalEvent      = 13,
    MODIFIABLE_ExplosionEvent       = 14,
    MODIFIABLE_MagGunPushEvent      = 15,
    MODIFIABLE_MagGunPullEvent      = 16,
    MODIFIABLE_TimerEvent           = 17,
    MODIFIABLE_MAX_Event            = 18,
};

// PDB: _ModObjExplosionProp (TI: 0x78d5, size: 0x14)
struct _ModObjExplosionProp {
    /* 0x000 */ uint16_t version;
    /* 0x002 */ uint16_t id;
    /* 0x004 */ uint16_t splashDamage;
    /* 0x006 */ uint16_t minSplashDamage;
    /* 0x008 */ uint16_t splashKnockBackDist;
    /* 0x00a */ uint16_t splashKnockBackFrames;
    /* 0x00c */ uint16_t splashRadius;
    /* 0x00e */ uint16_t throwEnergy;
    /* 0x010 */ int16_t minThrowEnergy;
    /* 0x012 */ int16_t throwAngle;
};
static_assert(sizeof(_ModObjExplosionProp) == 0x14, "_ModObjExplosionProp size mismatch");

// PDB: _ModObjReactionProp (TI: 0x76d2, size: 0x24)
struct _ModObjReactionProp {
    /* 0x000 */ uint16_t version;
    /* 0x002 */ int16_t id;
    /* 0x004 */ unsigned int flags;
    /* 0x008 */ uint8_t immuneAnim;
    /* 0x009 */ uint8_t transitionAnim;
    /* 0x00a */ uint8_t laraAnimUse;
    /* 0x00b */ uint8_t pad8;
    /* 0x00c */ float threshold;
    /* 0x010 */ float thresholdCumulative;
    /* 0x014 */ _ModObjStateProp* resultantState;
    /* 0x018 */ _ModObjExplosionProp* explosion;
    /* 0x01c */ unsigned int uNumDamageTypes;
    /* 0x020 */ int* pDamageTypeList;
};
static_assert(sizeof(_ModObjReactionProp) == 0x24, "_ModObjReactionProp size mismatch");
static_assert(offsetof(_ModObjReactionProp, resultantState) == 0x14, "_ModObjReactionProp::resultantState offset mismatch");
static_assert(offsetof(_ModObjReactionProp, explosion) == 0x18, "_ModObjReactionProp::explosion offset mismatch");
static_assert(offsetof(_ModObjReactionProp, pDamageTypeList) == 0x20, "_ModObjReactionProp::pDamageTypeList offset mismatch");

// PDB: _ModObjStateProp (TI: 0x76af, base header size: 0x1c; followed by reactionPtr[numReactions])
struct _ModObjStateProp {
    /* 0x000 */ uint16_t version;
    /* 0x002 */ int16_t id;
    /* 0x004 */ uint16_t flags;
    /* 0x006 */ uint8_t stateModel;
    /* 0x007 */ uint8_t idleAnim;
    /* 0x008 */ EngagementProp* engageProp;
    /* 0x00c */ EngagementProp* swimEngageProp;
    /* 0x010 */ int numCollDisables;
    /* 0x014 */ int* collDisableList;
    /* 0x018 */ int numReactions;
    /* 0x01c */ _ModObjReactionProp* reactionPtr[1]; // flexible array in packed DTP stream

    _ModObjStateProp* NextPacked()
    {
        return reinterpret_cast<_ModObjStateProp*>(
            reinterpret_cast<uint8_t*>(this) + 0x1c + static_cast<size_t>(numReactions) * sizeof(_ModObjReactionProp*)
        );
    }

    const _ModObjStateProp* NextPacked() const
    {
        return reinterpret_cast<const _ModObjStateProp*>(
            reinterpret_cast<const uint8_t*>(this) + 0x1c + static_cast<size_t>(numReactions) * sizeof(_ModObjReactionProp*)
        );
    }
};
static_assert(offsetof(_ModObjStateProp, flags) == 0x04, "_ModObjStateProp::flags offset mismatch");
static_assert(offsetof(_ModObjStateProp, engageProp) == 0x08, "_ModObjStateProp::engageProp offset mismatch");
static_assert(offsetof(_ModObjStateProp, numReactions) == 0x18, "_ModObjStateProp::numReactions offset mismatch");
static_assert(offsetof(_ModObjStateProp, reactionPtr) == 0x1c, "_ModObjStateProp::reactionPtr offset mismatch");

// PDB: ModObjSaveData (TI: 0x9667, size: 0x4)
struct ModObjSaveData {
    /* 0x000 */ int modObjState;
};
static_assert(sizeof(ModObjSaveData) == 0x04, "ModObjSaveData size mismatch");

// PDB: ModObjState (TI: 0x798a, size: 0x70)
struct ModObjState {
    /* 0x000 */ _ModObjStateProp* initialState;
    /* 0x004 */ _ModObjStateProp* currentState;
    /* 0x008 */ _ModObjStateProp* targetState;
    /* 0x00c */ unsigned int listenFlags;
    /* 0x010 */ unsigned int transitionFlags;
    /* 0x014 */ float accumulatedEffect;
    /* 0x018 */ float accumulatedStimulus[MODIFIABLE_MAX_Event];
    /* 0x060 */ float fFrameDamage;
    /* 0x064 */ float timeInState;
    /* 0x068 */ _ModObjReactionProp* lastReaction;
    /* 0x06c */ unsigned int muDamageTypes;

    // 0x0052f830 (PDB: 0x00531510 / ??0ModObjState@@QAE@XZ)
    ModObjState();
    // PDB: 0x004702f0 / ??1ModObjState@@QAE@XZ
    ~ModObjState() = default;

    // 0x0052f870 (PDB: 0x00531550 / ?MODIFIABLE_InvokeTransition@ModObjState@@QAE_NPAUInstance@@I@Z)
    bool MODIFIABLE_InvokeTransition(Instance* instance, unsigned int flags);

    // 0x0052fa00 (PDB: 0x005316e0 / ?MODIFIABLE_TransitionPossible@ModObjState@@QBE_NPAUInstance@@I@Z)
    bool MODIFIABLE_TransitionPossible(Instance* instance, unsigned int flags) const;

    // 0x0052fa50 (PDB: 0x00531730 / ?MODIFIABLE_ConsiderTransition@ModObjState@@QAE_NPAUInstance@@IM@Z)
    bool MODIFIABLE_ConsiderTransition(Instance* instance, unsigned int flags, float stimulus);

    // 0x0052fcb0 (PDB: 0x00531990 / ?MODIFIABLE_ConsiderTransitionExact@ModObjState@@QAE_NPAUInstance@@IMI@Z)
    bool MODIFIABLE_ConsiderTransitionExact(Instance* instance, unsigned int flags, float stimulus, unsigned int interpFrames);

    // 0x0052ff60 (PDB: 0x00531c40 / ?MODIFIABLE_ConsiderTransitionDamageType@ModObjState@@QAE_NPAUInstance@@HM@Z)
    bool MODIFIABLE_ConsiderTransitionDamageType(Instance* instance, int damageType, float stimulus);

    // 0x005301f0 (PDB: 0x00531ed0 / ?MODIFIABLE_SwitchState@ModObjState@@QAEXPAUInstance@@PAU_ModObjStateProp@@@Z)
    void MODIFIABLE_SwitchState(Instance* instance, _ModObjStateProp* newState);

    // 0x00530520 (PDB: 0x00532200 / ?MODIFIABLE_ForceReaction@ModObjState@@QAEXPAUInstance@@PAU_ModObjReactionProp@@@Z)
    void MODIFIABLE_ForceReaction(Instance* instance, _ModObjReactionProp* reaction);

    // 0x00530600 (PDB: 0x005322e0 / ?MODIFIABLE_Process@ModObjState@@QAEXPAUInstance@@PAUGameTracker@@@Z)
    void MODIFIABLE_Process(Instance* instance, GameTracker* gameTracker);

    // 0x00530690 (PDB: 0x00532370 / ?MODIFIABLE_Query@ModObjState@@QAEIPAUInstance@@I@Z)
    unsigned int MODIFIABLE_Query(Instance* instance, unsigned int query);

    // 0x00530960 (PDB: 0x00532640 / ?MODIFIABLE_Clear@ModObjState@@QAEXPAUInstance@@@Z)
    void MODIFIABLE_Clear(Instance* instance);

    // 0x005309b0 (PDB: 0x00532690 / ?MODIFIABLE_MessageHandler@ModObjState@@QAEPAUMessage@@PAUInstance@@PAU2@@Z)
    Message* MODIFIABLE_MessageHandler(Instance* instance, Message* message);
};
static_assert(sizeof(ModObjState) == 0x70, "ModObjState size mismatch");
static_assert(offsetof(ModObjState, listenFlags) == 0x0c, "ModObjState::listenFlags offset mismatch");
static_assert(offsetof(ModObjState, accumulatedStimulus) == 0x18, "ModObjState::accumulatedStimulus offset mismatch");
static_assert(offsetof(ModObjState, fFrameDamage) == 0x60, "ModObjState::fFrameDamage offset mismatch");
static_assert(offsetof(ModObjState, lastReaction) == 0x68, "ModObjState::lastReaction offset mismatch");
static_assert(offsetof(ModObjState, muDamageTypes) == 0x6c, "ModObjState::muDamageTypes offset mismatch");

// 0x0052f810 (PDB: 0x005314f0 / ?MODIFIABLE_VerifyState@@YAXPAUInstance@@PAU_ModObjStateProp@@@Z)
void MODIFIABLE_VerifyState(Instance* instance, _ModObjStateProp* state);

// 0x00530900 (PDB: 0x005325e0 / ?MODIFIABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int MODIFIABLE_Query(Instance* instance, unsigned int query);

// 0x00530920 (PDB: 0x00532600 / ?MODIFIABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void MODIFIABLE_Process(Instance* instance, GameTracker* gameTracker);

// 0x00530940 (PDB: 0x00532620 / ?MODIFIABLE_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void MODIFIABLE_ProcessIntroData(Instance* instance, void* introData);

// 0x00530ed0 (PDB: 0x00532bb0 / ?MODIFIABLE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* MODIFIABLE_MessageHandler(Instance* instance, Message* message);

// 0x00530ef0 (PDB: 0x00532bd0 / ?MODIFIABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void MODIFIABLE_Init(Instance* instance, GameTracker* gameTracker);

// 0x00f170c0 (PDB: seg 3:0x73e8 / ?REACTION_FLAGS@@3PAIA)
extern unsigned int REACTION_FLAGS[MODIFIABLE_MAX_Event];

#endif // GAME_OBJECTS_MODIFIABLE_H
