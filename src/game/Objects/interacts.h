#pragma once

#ifndef GAME_OBJECTS_INTERACTS_H
#define GAME_OBJECTS_INTERACTS_H

#include "game/Objects/objects.h"
#include "game/Objects/vehicleobj.h"
#include "game/Objects/zipline.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;
struct Message;

// PDB: InteractionType (TI: 0x8c72)
enum InteractionType {
    INTERACT_NoInteraction  = 0,
    INTERACT_Interaction    = 1,
    INTERACT_InteractionAux = 2,
};

// PDB: InteractionState (TI: 0x9291)
enum InteractionState {
    INTERACT_IdleState        = 0,
    INTERACT_InteractState    = 1,
    INTERACT_InteractAuxState = 2,
    INTERACT_DeadState        = 3,
    INTERACT_DeadAuxState     = 4,
};

// PDB: InteractProp (TI: 0x907b, size: 0x38)
struct InteractProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ unsigned int conditions;
    /* 0x00c */ unsigned int auxConditions;
    /* 0x010 */ uint16_t flags;
    /* 0x012 */ uint8_t idleAnim;
    /* 0x013 */ uint8_t interactAnim;
    /* 0x014 */ uint8_t interactAuxAnim;
    /* 0x015 */ uint8_t deadAnim;
    /* 0x016 */ uint8_t deadAuxAnim;
    /* 0x017 */ uint8_t laraAnim;
    /* 0x018 */ uint8_t laraAuxAnim;
    /* 0x019 */ uint8_t pad19;
    /* 0x01a */ int16_t analyzerBrief;
    /* 0x01c */ EngagementProp engageProp;
};
static_assert(sizeof(InteractProp) == 0x38, "InteractProp size mismatch");
static_assert(offsetof(InteractProp, flags) == 0x10, "InteractProp::flags offset mismatch");
static_assert(offsetof(InteractProp, analyzerBrief) == 0x1a, "InteractProp::analyzerBrief offset mismatch");
static_assert(offsetof(InteractProp, engageProp) == 0x1c, "InteractProp::engageProp offset mismatch");

// PDB: InteractData (TI: 0x9293, size: 0x68)
struct InteractData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ InteractionState interactState;
    /* 0x058 */ uint16_t flags;
    /* 0x05a */ uint16_t pad5a;
    /* 0x05c */ _WasHitData wasHitData;
};
static_assert(sizeof(InteractData) == 0x68, "InteractData size mismatch");
static_assert(offsetof(InteractData, interactState) == 0x54, "InteractData::interactState offset mismatch");
static_assert(offsetof(InteractData, flags) == 0x58, "InteractData::flags offset mismatch");
static_assert(offsetof(InteractData, wasHitData) == 0x5c, "InteractData::wasHitData offset mismatch");

// PDB: InteractSaveData (TI: 0x966c, size: 0x4)
struct InteractSaveData {
    /* 0x000 */ InteractionState interactState;
};
static_assert(sizeof(InteractSaveData) == 0x04, "InteractSaveData size mismatch");

// 0x0052ef00 (PDB: 0x00530be0 / ?INTERACT_StartInteraction@@YAXPAUInstance@@PBUInteractProp@@PAUInteractData@@I@Z)
void INTERACT_StartInteraction(Instance* instance, const InteractProp* prop, InteractData* data, unsigned int interpFrames);

// 0x0052eff0 (PDB: 0x00530cd0 / ?INTERACT_EndInteraction@@YAXPAUInstance@@PBUInteractProp@@PAUInteractData@@@Z)
void INTERACT_EndInteraction(Instance* instance, const InteractProp* prop, InteractData* data);

// 0x0052f040 (PDB: 0x00530d20 / ?INTERACT_EndAuxInteraction@@YAXPAUInstance@@PBUInteractProp@@PAUInteractData@@@Z)
void INTERACT_EndAuxInteraction(Instance* instance, const InteractProp* prop, InteractData* data);

// PDB: 0x005e6180 / ?INTERACT_CheckEngagementConditions@@YA?AW4InteractionType@@PAUInstance@@@Z
InteractionType INTERACT_CheckEngagementConditions(Instance* instance);

// 0x0052f090 (PDB: 0x00530d70 / ?INTERACT_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INTERACT_Process(Instance* instance, GameTracker* gameTracker);

// 0x0052f0f0 (PDB: 0x00530dd0 / ?INTERACT_Query@@YAIPAUInstance@@I@Z)
unsigned int INTERACT_Query(Instance* instance, unsigned int query);

// 0x0052f3a0 (PDB: 0x00531080 / ?INTERACT_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* INTERACT_MessageHandler(Instance* instance, Message* message);

// 0x0052f680 (PDB: 0x00531360 / ?INTERACT_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INTERACT_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_INTERACTS_H
