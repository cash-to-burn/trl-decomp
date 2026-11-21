#pragma once

#ifndef GAME_OBJECTS_GEAR_H
#define GAME_OBJECTS_GEAR_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/weapons.h"
#include "game/instance.h"
#include "game/state.h"

struct GameTracker;
struct Message;
struct RigidBodyProp;

// PDB: _GearFunctions (size: 0x10, TI: 0x9682)
struct _GearFunctions {
    /* 0x00 */ const char* name;
    /* 0x04 */ void (*processFunc)(Instance*, GameTracker*);
    /* 0x08 */ Message* (*messageFunc)(Instance*, Message*);
    /* 0x0c */ unsigned int (*queryFunc)(Instance*, unsigned int);
};
static_assert(sizeof(_GearFunctions) == 0x10, "_GearFunctions size mismatch");
static_assert(offsetof(_GearFunctions, processFunc) == 0x04, "_GearFunctions::processFunc offset mismatch");
static_assert(offsetof(_GearFunctions, messageFunc) == 0x08, "_GearFunctions::messageFunc offset mismatch");
static_assert(offsetof(_GearFunctions, queryFunc) == 0x0c, "_GearFunctions::queryFunc offset mismatch");

// PDB: _GearProp (size: 0x90, TI: 0x8892)
// Note: Retail disassembly (0x52d876, 0x52d95b, 0x52d1ad, 0x52d20a) accesses quantityMax,
// quantityPickup, iToggleDrainTime, and iToggleChargeTime as 16-bit words.
struct _GearProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ _InvItemProp invProp;
    /* 0x78 */ uint16_t gearCodeIdentity;
    /* 0x7a */ uint16_t flags;
    /* 0x7c */ int16_t quantityMax;
    /* 0x7e */ int16_t quantityPickup;
    /* 0x80 */ uint16_t refreshFrames;
    /* 0x82 */ uint16_t uPad1;
    /* 0x84 */ int16_t iToggleDrainTime;
    /* 0x86 */ int16_t iToggleChargeTime;
    /* 0x88 */ float gearSpecificValue;
    /* 0x8c */ RigidBodyProp* rigidBodyProp;
};
static_assert(sizeof(_GearProp) == 0x90, "_GearProp size mismatch");
static_assert(offsetof(_GearProp, invProp) == 0x08, "_GearProp::invProp offset mismatch");
static_assert(offsetof(_GearProp, gearCodeIdentity) == 0x78, "_GearProp::gearCodeIdentity offset mismatch");
static_assert(offsetof(_GearProp, flags) == 0x7a, "_GearProp::flags offset mismatch");
static_assert(offsetof(_GearProp, quantityMax) == 0x7c, "_GearProp::quantityMax offset mismatch");
static_assert(offsetof(_GearProp, quantityPickup) == 0x7e, "_GearProp::quantityPickup offset mismatch");
static_assert(offsetof(_GearProp, refreshFrames) == 0x80, "_GearProp::refreshFrames offset mismatch");
static_assert(offsetof(_GearProp, iToggleDrainTime) == 0x84, "_GearProp::iToggleDrainTime offset mismatch");
static_assert(offsetof(_GearProp, iToggleChargeTime) == 0x86, "_GearProp::iToggleChargeTime offset mismatch");
static_assert(offsetof(_GearProp, gearSpecificValue) == 0x88, "_GearProp::gearSpecificValue offset mismatch");
static_assert(offsetof(_GearProp, rigidBodyProp) == 0x8c, "_GearProp::rigidBodyProp offset mismatch");

// PDB: _GearData (size: 0x78, TI: 0x8944)
struct _GearData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ int16_t quantityCurrent;
    /* 0x56 */ uint16_t flags;
    /* 0x58 */ float refreshFrames;
    /* 0x5c */ float gearSpecificFloat;
    /* 0x60 */ int gearSpecificInt;
    /* 0x64 */ InstanceHandle relatedInstance;
    /* 0x6c */ Instance* pOwnerInst;
    /* 0x70 */ float fToggleCharge;
    /* 0x74 */ bool bInPickupState;
    /* 0x75 */ int8_t iCurrentAnim;
    /* 0x76 */ int8_t iLastCollCat;
    /* 0x77 */ uint8_t pad77;
};
static_assert(sizeof(_GearData) == 0x78, "_GearData size mismatch");
static_assert(offsetof(_GearData, quantityCurrent) == 0x54, "_GearData::quantityCurrent offset mismatch");
static_assert(offsetof(_GearData, flags) == 0x56, "_GearData::flags offset mismatch");
static_assert(offsetof(_GearData, refreshFrames) == 0x58, "_GearData::refreshFrames offset mismatch");
static_assert(offsetof(_GearData, relatedInstance) == 0x64, "_GearData::relatedInstance offset mismatch");
static_assert(offsetof(_GearData, pOwnerInst) == 0x6c, "_GearData::pOwnerInst offset mismatch");
static_assert(offsetof(_GearData, fToggleCharge) == 0x70, "_GearData::fToggleCharge offset mismatch");
static_assert(offsetof(_GearData, bInPickupState) == 0x74, "_GearData::bInPickupState offset mismatch");

// 0x0052ce80 (PDB: 0x0052eb30 / ?GEAR_Query@@YAIPAUInstance@@I@Z)
unsigned int GEAR_Query(Instance* instance, unsigned int query);
// 0x0052d0c0 (PDB: 0x0052ed70 / ?GEAR_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GEAR_Process(Instance* instance, GameTracker* gameTracker);
// 0x0052d2a0 (PDB: 0x0052ef50 / GEAR_ThrowProjectile)
Instance* GEAR_ThrowProjectile(
    Instance* instance,
    int bSegmentFromPlayer,
    cdc::Vector3* pDir,
    float fSpeed,
    float fDamage,
    int iDamageType,
    float fLifetime,
    int iWeapon);
// 0x0052d3a0 (PDB: 0x0052f050 / GEAR_StickyBombProcess)
void GEAR_StickyBombProcess(Instance* instance, GameTracker* gameTracker);
// 0x0052d3e0 (PDB: 0x0052f090 / GEAR_BinocularsProcess)
void GEAR_BinocularsProcess(Instance* instance, GameTracker* gameTracker);
// 0x0052d5b0 (PDB: 0x0052f260 / GEAR_LaunchProjectile)
Instance* GEAR_LaunchProjectile(
    Instance* instance,
    const cdc::Vector3* rvTargetPos,
    Instance* target,
    float fSpeed,
    float fDamage,
    int16_t iDamageType,
    float fLifetime,
    int iLeadTargetID);
// 0x0052d720 (PDB: 0x0052f3d0 / GEAR_Default)
Message* GEAR_Default(Instance* instance, Message* message);
// 0x0052df40 (PDB: 0x0052fc20 / GEAR_Idle)
Message* GEAR_Idle(Instance* instance, Message* message);
// 0x0052e050 (PDB: 0x0052fd30 / GEAR_BinocularsMessage)
Message* GEAR_BinocularsMessage(Instance* instance, Message* message);
// 0x0052e1b0 (PDB: 0x0052fe90 / GEAR_FlareMessage)
Message* GEAR_FlareMessage(Instance* instance, Message* message);
// 0x0052e370 (PDB: 0x00530050 / GEAR_HealthPackMessage)
Message* GEAR_HealthPackMessage(Instance* instance, Message* message);
// 0x0052e4b0 (PDB: 0x00530190 / GEAR_GrappleMessage)
Message* GEAR_GrappleMessage(Instance* instance, Message* message);
// 0x0052e620 (PDB: 0x00530300 / GEAR_StickyBombMessage)
Message* GEAR_StickyBombMessage(Instance* instance, Message* message);
// 0x0052ea10 (PDB: 0x005306f0 / ?GEAR_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GEAR_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_GEAR_H
