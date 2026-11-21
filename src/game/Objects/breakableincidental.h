#pragma once

#ifndef GAME_OBJECTS_BREAKABLEINCIDENTAL_H
#define GAME_OBJECTS_BREAKABLEINCIDENTAL_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/breakable.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;
struct Message;
struct evMonsterHitData;

// 0x9708 in PDB
enum BreakableIncidentalState {
    BREAKABLEINCIDENTAL_IdleState = 0,
    BREAKABLEINCIDENTAL_ThrownState = 1,
    BREAKABLEINCIDENTAL_AcquiredLockState = 2,
    BREAKABLEINCIDENTAL_AcquiredLoopState = 3,
    BREAKABLEINCIDENTAL_AcquiredUnlockState = 4,
    BREAKABLEINCIDENTAL_BreakingState = 5,
    BREAKABLEINCIDENTAL_BrokenState = 6,
};

// 0x962d in PDB / size: 0x48 (72 bytes)
struct BreakableIncidentalProp {
    /* 0x00 */ BreakableProp base;
    /* 0x2c */ uint16_t enemyImpactDamage;
    /* 0x2e */ uint16_t enemyImpactKnockBackDist;
    /* 0x30 */ uint16_t enemyImpactKnockBackFrames;
    /* 0x32 */ uint16_t tkAcquireHeight;
    /* 0x34 */ uint16_t tkAcquireRaiseTime;
    /* 0x36 */ uint16_t tkAcquireLowerTime;
    /* 0x38 */ uint16_t tkAcquireBob;
    /* 0x3a */ uint16_t tkAcquireBobRate;
    /* 0x3c */ uint16_t tkAcquireSpinRate;
    /* 0x3e */ uint16_t tkAcquireWobble;
    /* 0x40 */ uint16_t tkWeight;
    /* 0x42 */ uint8_t idleAnim;
    /* 0x43 */ uint8_t vulnerableHitAnim;
    /* 0x44 */ uint8_t invulnerableHitAnim;
    /* 0x45 */ uint8_t idleBreakAnim;
    /* 0x46 */ uint8_t throwBreakAnim;
    /* 0x47 */ int8_t rotationPivot;
};
static_assert(sizeof(BreakableIncidentalProp) == 0x48, "BreakableIncidentalProp size mismatch");
static_assert(offsetof(BreakableIncidentalProp, enemyImpactDamage) == 0x2c, "BreakableIncidentalProp::enemyImpactDamage offset mismatch");
static_assert(offsetof(BreakableIncidentalProp, tkWeight) == 0x40, "BreakableIncidentalProp::tkWeight offset mismatch");
static_assert(offsetof(BreakableIncidentalProp, rotationPivot) == 0x47, "BreakableIncidentalProp::rotationPivot offset mismatch");

// 0x962b in PDB / size: 0x100 (256 bytes)
struct BreakableIncidentalData {
    /* 0x00 */ BreakableData base;
    /* 0x74 */ int lastThrowAttackID;
    /* 0x80 */ cdc::Vector3 generalPos;
    /* 0x90 */ int calledThrowAttackID;
    /* 0x94 */ float calledThrowForwardSpeed;
    /* 0x98 */ float calledThrowInitialZSpeed;
    /* 0x9c */ int8_t calledThrowTargetType;
    /* 0x9d */ int8_t throwTargetType;
    /* 0xa0 */ cdc::Vector3 throwTargetPos;
    /* 0xb0 */ cdc::Vector3 throwInitialPos;
    /* 0xc0 */ unsigned int throwTimer;
    /* 0xc4 */ float throwForwardSpeed;
    /* 0xc8 */ float throwInitialZSpeed;
    /* 0xcc */ float throwGravity;
    /* 0xd0 */ float throwFlightTime;
    /* 0xd4 */ unsigned int acquireTime;
    /* 0xe0 */ cdc::Vector3 acquirePosition;
    /* 0xf0 */ cdc::Euler acquireRotation;
};
static_assert(sizeof(BreakableIncidentalData) == 0x100, "BreakableIncidentalData size mismatch");
static_assert(offsetof(BreakableIncidentalData, lastThrowAttackID) == 0x74, "BreakableIncidentalData::lastThrowAttackID offset mismatch");
static_assert(offsetof(BreakableIncidentalData, generalPos) == 0x80, "BreakableIncidentalData::generalPos offset mismatch");
static_assert(offsetof(BreakableIncidentalData, calledThrowAttackID) == 0x90, "BreakableIncidentalData::calledThrowAttackID offset mismatch");
static_assert(offsetof(BreakableIncidentalData, throwTargetPos) == 0xa0, "BreakableIncidentalData::throwTargetPos offset mismatch");
static_assert(offsetof(BreakableIncidentalData, acquireTime) == 0xd4, "BreakableIncidentalData::acquireTime offset mismatch");
static_assert(offsetof(BreakableIncidentalData, acquirePosition) == 0xe0, "BreakableIncidentalData::acquirePosition offset mismatch");
static_assert(offsetof(BreakableIncidentalData, acquireRotation) == 0xf0, "BreakableIncidentalData::acquireRotation offset mismatch");

// 0x00522020 (PDB: 0x00523c10 / ?BREAKABLEINCIDENTAL_Break@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_Break(Instance* thisInstance);

// 0x00522120 (PDB: 0x00523d10 / ?BREAKABLEINCIDENTAL_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLEINCIDENTAL_Process(Instance* instance, GameTracker* gameTracker);

// 0x005221e0 (PDB: 0x00523dd0 / ?BREAKABLEINCIDENTAL_SetSpeedAndGravityFromTarget@@YAXPAVVector3@cdc@@0MMMMMMAAM111@Z)
void BREAKABLEINCIDENTAL_SetSpeedAndGravityFromTarget(
    cdc::Vector3* initialPos,
    cdc::Vector3* targetPos,
    float minSpeed,
    float maxSpeed,
    float maxGravity,
    float preferredTime,
    float preferredZVel,
    float preferredGravity,
    float& outForwardSpeed,
    float& outInitialZSpeed,
    float& outGravity,
    float& outFlightTime);

// 0x005222d0 (PDB: 0x00523ec0 / ?BREAKABLEINCIDENTAL_Throw@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_Throw(Instance* thisInstance);

// 0x005223f0 (PDB: 0x00523fe0 / ?BREAKABLEINCIDENTAL_AttemptToInflictDamage@@YAXPAUInstance@@PBUevMonsterHitData@@H_N@Z)
void BREAKABLEINCIDENTAL_AttemptToInflictDamage(
    Instance* thisInstance,
    const evMonsterHitData* hitData,
    int messageId,
    bool forceDamage);

// 0x00522470 (PDB: 0x00524060 / ?BREAKABLEINCIDENTAL_Query@@YAIPAUInstance@@I@Z)
unsigned int BREAKABLEINCIDENTAL_Query(Instance* instance, unsigned int query);

// 0x00522650 (PDB: 0x00524240 / ?BREAKABLEINCIDENTAL_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLEINCIDENTAL_Collide(Instance* instance, GameTracker* gameTracker);

// 0x005226f0 (PDB: 0x005242e0 / ?BREAKABLEINCIDENTAL_LookForTarget@@YA_NPAUInstance@@MMMMM@Z)
bool BREAKABLEINCIDENTAL_LookForTarget(
    Instance* thisInstance,
    float fSearchAngle,
    float fSearchAngleDelta,
    float fThrowEnergy,
    float fThrowAngle,
    float fSearchElevationDelta);

// 0x005228f0 (PDB: 0x005244e0 / ?BREAKABLEINCIDENTAL_SetVelAndPosForThrow@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_SetVelAndPosForThrow(Instance* thisInstance);

// 0x005229d0 (PDB: 0x005245c0 / ?BREAKABLEINCIDENTAL_MakeThrowTargetPos@@YAXPAUInstance@@MMM@Z)
void BREAKABLEINCIDENTAL_MakeThrowTargetPos(
    Instance* thisInstance,
    float zAngle,
    float fThrowEnergy,
    float fThrowAngle);

// 0x00522b00 (PDB: 0x005246f0 / ?BREAKABLEINCIDENTAL_PrepLaunchBObjChooseTarget@@YAXPAUInstance@@MMMMMH@Z)
void BREAKABLEINCIDENTAL_PrepLaunchBObjChooseTarget(
    Instance* thisInstance,
    float searchAngleDelta,
    float searchThrowEnergy,
    float throwEnergy,
    float throwDir,
    float throwAngle,
    int attackID);

// 0x00522b40 (PDB: 0x00524730 / ?BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot@@YAXPAUInstance@@PBVVector3@cdc@@PBVEuler@3@@Z)
void BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot(
    Instance* thisInstance,
    const cdc::Vector3* newPos,
    const cdc::Euler* newRot);

// 0x00522c60 (PDB: 0x00524850 / ?BREAKABLEINCIDENTAL_ProceduralTKAcquireAnimation@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_ProceduralTKAcquireAnimation(Instance* thisInstance);

// 0x00522f50 (PDB: 0x00524b40 / ?BREAKABLEINCIDENTAL_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* BREAKABLEINCIDENTAL_MessageHandler(Instance* instance, Message* message);

// 0x005232d0 (PDB: 0x00524ec0 / ?BREAKABLEINCIDENTAL_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLEINCIDENTAL_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_BREAKABLEINCIDENTAL_H
