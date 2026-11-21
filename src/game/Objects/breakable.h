#pragma once

#ifndef GAME_OBJECTS_BREAKABLE_H
#define GAME_OBJECTS_BREAKABLE_H

#include "common.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include "game/state.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// 0x62f6 in PDB
enum DamageType {
    kDamageType_Light = 0,
    kDamageType_Medium = 1,
    kDamageType_Heavy = 2,
    kDamageType_Unstoppable = 3,
    kDamageType_AltUnstoppable = 4,
    kDamageType_LightBeam = 5,
    kDamageType_Explosion = 6,
    kDamageType_Script = 7,
    kDamageType_RigidBody = 8,
    kDamageType_Electricity = 9,
    kDamageType_Falling = 10,
    kDamageType_BlastWave = 11,
    kDamageType_AltBlastWave = 12,
    kDamageType_ElectricityNoThrow = 13,
};

// 0x96f5 in PDB
enum BreakableHitResult {
    BREAKABLE_BreakHitResult = 0,
    BREAKABLE_TkBreakHitResult = 1,
    BREAKABLE_VulnerableResult = 2,
    BREAKABLE_InvulnerableResult = 3,
    BREAKABLE_DuplicateAttackResult = 4,
    BREAKABLE_DisabledResult = 5,
};

// 0x88d1 in PDB / size: 0x2c (44 bytes)
struct BreakableProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ unsigned int vFlags1;
    /* 0x0c */ unsigned int vFlags2;
    /* 0x10 */ uint16_t flags;
    /* 0x12 */ uint16_t hitPoints;
    /* 0x14 */ uint16_t healingFactor;
    /* 0x16 */ uint16_t thrownEnemyDamage;
    /* 0x18 */ uint16_t thrownEnemyKnockBackDist;
    /* 0x1a */ uint16_t thrownEnemyKnockBackFrames;
    /* 0x1c */ uint16_t breakableImpactDamage;
    /* 0x1e */ uint16_t splashDamage;
    /* 0x20 */ uint16_t splashKnockBackDist;
    /* 0x22 */ uint16_t splashKnockBackFrames;
    /* 0x24 */ uint16_t splashRadius;
    /* 0x26 */ uint16_t throwEnergy;
    /* 0x28 */ int16_t throwAngle;
    /* 0x2a */ int8_t tkFxJoint;
    /* 0x2b */ int8_t throwTargetJoint;
};
static_assert(sizeof(BreakableProp) == 0x2c, "BreakableProp size mismatch");
static_assert(offsetof(BreakableProp, vFlags1) == 0x08, "BreakableProp::vFlags1 offset mismatch");
static_assert(offsetof(BreakableProp, hitPoints) == 0x12, "BreakableProp::hitPoints offset mismatch");
static_assert(offsetof(BreakableProp, throwTargetJoint) == 0x2b, "BreakableProp::throwTargetJoint offset mismatch");

// 0x8883 in PDB / size: 0x74 (116 bytes)
struct BreakableData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ uint16_t breakableState;
    /* 0x56 */ uint16_t pad56;
    /* 0x58 */ unsigned int flags;
    /* 0x5c */ float currentHitPoints;
    /* 0x60 */ int lastAttackId;
    /* 0x64 */ unsigned int healingTimer;
    /* 0x68 */ _WasHitData wasHitData;
};
static_assert(sizeof(BreakableData) == 0x74, "BreakableData size mismatch");
static_assert(offsetof(BreakableData, breakableState) == 0x54, "BreakableData::breakableState offset mismatch");
static_assert(offsetof(BreakableData, flags) == 0x58, "BreakableData::flags offset mismatch");
static_assert(offsetof(BreakableData, currentHitPoints) == 0x5c, "BreakableData::currentHitPoints offset mismatch");
static_assert(offsetof(BreakableData, wasHitData) == 0x68, "BreakableData::wasHitData offset mismatch");

// 0x005214c0 (PDB: 0x005230b0 / ?BREAKABLE_SetupCollisionForIdleState@@YAXPAUInstance@@@Z)
void BREAKABLE_SetupCollisionForIdleState(Instance* thisInstance);

// 0x005214e0 (PDB: 0x005230d0 / ?BREAKABLE_SetupCollisionForThrownState@@YAXPAUInstance@@@Z)
void BREAKABLE_SetupCollisionForThrownState(Instance* thisInstance);

// 0x00521500 (PDB: 0x005230f0 / ?BREAKABLE_SetupCollisionForBreakingState@@YAXPAUInstance@@@Z)
void BREAKABLE_SetupCollisionForBreakingState(Instance* thisInstance);

// 0x005215a0 (PDB: 0x00523190 / ?BREAKABLE_HitMeOneTime@@YA?AW4BreakableHitResult@@PAUInstance@@PBUevMonsterHitData@@H_N2@Z)
BreakableHitResult BREAKABLE_HitMeOneTime(
    Instance* thisInstance,
    const evMonsterHitData* hitData,
    int messageId,
    bool FORCEDAMAGE,
    bool INFLICTONLYONEHITPOINTOFDAMAGE);

// 0x00521660 (PDB: 0x00523250 / ?BREAKABLE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* BREAKABLE_MessageHandler(Instance* instance, Message* message);

// 0x00521730 (PDB: 0x00523320 / ?BREAKABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int BREAKABLE_Query(Instance* instance, unsigned int query);

// 0x00521a50 (PDB: 0x00523640 / ?BREAKABLE_Heal@@YAXPAUInstance@@@Z)
void BREAKABLE_Heal(Instance* thisInstance);

// 0x00521af0 (PDB: 0x005236e0 / ?BREAKABLE_ApplySplashDamage@@YAXPAUInstance@@MGGG_NFFFF0H0W4DamageType@@MM@Z)
void BREAKABLE_ApplySplashDamage(
    Instance* thisInstance,
    float fMaxSplashDamage,
    uint16_t splashKnockBackDist,
    uint16_t splashKnockBackFrames,
    uint16_t splashRadius,
    bool immolate,
    int16_t splashZDelta,
    int16_t throwType,
    int16_t throwEnergy,
    int16_t throwAngle,
    Instance* hitInst,
    int iweapon,
    Instance* notifyParent,
    DamageType damageType,
    float fMinSplashDamage,
    float fMinSplashThrowEnergy);

#endif // GAME_OBJECTS_BREAKABLE_H
