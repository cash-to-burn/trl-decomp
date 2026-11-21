#pragma once

#ifndef GAME_OBJECTS_CHUCKABLE_H
#define GAME_OBJECTS_CHUCKABLE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/flammable.h"
#include "game/Objects/zipline.h"
#include "game/Physics/MultibodyClient.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;
struct RigidBodyProp;

// PDB: BlastWaveData (TI: 0x96cf, size: 0xf0)
struct BlastWaveData {
    /* 0x000 */ int blastWaveHitRecord[16];
    /* 0x040 */ cdc::Vector3 blastOrigin;
    /* 0x050 */ cdc::Vector3 blastLastPos;
    /* 0x060 */ cdc::Vector3 blastVel;
    /* 0x070 */ float blastLastWidth;
    /* 0x074 */ float blastBendFactor;
    /* 0x078 */ bool blastPosValid[8];
    /* 0x080 */ int blastMarkerID[16];
    /* 0x0c0 */ bool blastWaveReflected;
    /* 0x0c1 */ uint8_t padC1[3];
    /* 0x0c4 */ InstanceHandle blastWaveReflectedInstance;
    /* 0x0cc */ uint8_t padCC[4];
    /* 0x0d0 */ cdc::Vector3 blastWaveReflectedDir;
    /* 0x0e0 */ cdc::Vector3 blastWaveReflectedPos;
};
static_assert(sizeof(BlastWaveData) == 0xf0, "BlastWaveData size mismatch");
static_assert(offsetof(BlastWaveData, blastOrigin) == 0x40, "BlastWaveData::blastOrigin offset mismatch");
static_assert(offsetof(BlastWaveData, blastPosValid) == 0x78, "BlastWaveData::blastPosValid offset mismatch");
static_assert(offsetof(BlastWaveData, blastMarkerID) == 0x80, "BlastWaveData::blastMarkerID offset mismatch");
static_assert(offsetof(BlastWaveData, blastWaveReflected) == 0xc0, "BlastWaveData::blastWaveReflected offset mismatch");
static_assert(offsetof(BlastWaveData, blastWaveReflectedInstance) == 0xc4, "BlastWaveData::blastWaveReflectedInstance offset mismatch");
static_assert(offsetof(BlastWaveData, blastWaveReflectedDir) == 0xd0, "BlastWaveData::blastWaveReflectedDir offset mismatch");
static_assert(offsetof(BlastWaveData, blastWaveReflectedPos) == 0xe0, "BlastWaveData::blastWaveReflectedPos offset mismatch");

// PDB: _ChuckableObject (TI: 0x96c8, size: 0x98)
struct _ChuckableObject {
    /* 0x000 */ unsigned int flags;
    /* 0x004 */ uint8_t uObjCollResponse;
    /* 0x005 */ uint8_t uTerrCollResponse;
    /* 0x006 */ uint8_t uBlockCollResponse;
    /* 0x007 */ uint8_t uPad0;
    /* 0x008 */ int16_t groundAngle;
    /* 0x00a */ int16_t lineUpOnHitTime;
    /* 0x00c */ int16_t lineUpOnLandTime;
    /* 0x00e */ int16_t fadeTime;
    /* 0x010 */ int16_t travelTime;
    /* 0x012 */ uint8_t heldAnim;
    /* 0x013 */ uint8_t thrownAnim;
    /* 0x014 */ uint8_t flyAnim;
    /* 0x015 */ uint8_t hitAnim;
    /* 0x016 */ uint8_t landAnim;
    /* 0x017 */ uint8_t idleAnim;
    /* 0x018 */ uint8_t fallAnim;
    /* 0x019 */ uint8_t fizzleAnim;
    /* 0x01a */ uint8_t firstHitAnim;
    /* 0x01b */ int8_t hitLineUpAxis;
    /* 0x01c */ int8_t landLineUpAxis;
    /* 0x01d */ int8_t maxReflections;
    /* 0x01e */ uint8_t pad1E[2];
    /* 0x020 */ float minReflectVel;
    /* 0x024 */ float maxReflectVel;
    /* 0x028 */ float reflectMult;
    /* 0x02c */ float reflectGravity;
    /* 0x030 */ float minBlockVel;
    /* 0x034 */ float maxBlockVel;
    /* 0x038 */ float blockVel;
    /* 0x03c */ float blockMult;
    /* 0x040 */ float blockGravity;
    /* 0x044 */ float blockAngleOffset;
    /* 0x048 */ float blockElevationOffset;
    /* 0x04c */ int16_t upperLineOffset;
    /* 0x04e */ int16_t lowerLineOffset;
    /* 0x050 */ int16_t heightAboveGround;
    /* 0x052 */ int16_t pad52;
    /* 0x054 */ float damage;
    /* 0x058 */ float fMinSplashDamage;
    /* 0x05c */ float fMinSplashThrowEnergy;
    /* 0x060 */ int grabDamage;
    /* 0x064 */ uint8_t grabType;
    /* 0x065 */ uint8_t doGrab;
    /* 0x066 */ uint16_t maxGrabTime;
    /* 0x068 */ uint8_t grabExitButtonPresses;
    /* 0x069 */ uint8_t victimFXID;
    /* 0x06a */ uint8_t detonateAnim;
    /* 0x06b */ uint8_t uFlightAnimSpeedTimer;
    /* 0x06c */ float fFlightAnimMaxSpeed;
    /* 0x070 */ int16_t damageCylinderHeight;
    /* 0x072 */ int16_t damageCylinderRadius;
    /* 0x074 */ RigidBodyProp* rigidBodyProp;
    /* 0x078 */ RigidBodyProp* rigidBodyLMPProp;
    /* 0x07c */ Flammable* flammableProp;
    /* 0x080 */ int8_t splashDamageType;
    /* 0x081 */ uint8_t waveBlastAnim;
    /* 0x082 */ int16_t waveBlastHeight;
    /* 0x084 */ int16_t waveBlastMinWidth;
    /* 0x086 */ int16_t waveBlastMaxWidth;
    /* 0x088 */ int16_t waveBlastFullExpandPercent;
    /* 0x08a */ int16_t waveBlastBend;
    /* 0x08c */ int16_t waveBlastZDelta;
    /* 0x08e */ int16_t waveBlastZOffset;
    /* 0x090 */ int16_t waveBlastStartRadius;
    /* 0x092 */ int16_t idleOnGroundOffsetDist;
    /* 0x094 */ int16_t idleOnGroundTargetVelOffsetDist;
    /* 0x096 */ int16_t pad96;
};
static_assert(sizeof(_ChuckableObject) == 0x98, "_ChuckableObject size mismatch");
static_assert(offsetof(_ChuckableObject, fadeTime) == 0x0e, "_ChuckableObject::fadeTime offset mismatch");
static_assert(offsetof(_ChuckableObject, heldAnim) == 0x12, "_ChuckableObject::heldAnim offset mismatch");
static_assert(offsetof(_ChuckableObject, minReflectVel) == 0x20, "_ChuckableObject::minReflectVel offset mismatch");
static_assert(offsetof(_ChuckableObject, upperLineOffset) == 0x4c, "_ChuckableObject::upperLineOffset offset mismatch");
static_assert(offsetof(_ChuckableObject, damage) == 0x54, "_ChuckableObject::damage offset mismatch");
static_assert(offsetof(_ChuckableObject, rigidBodyProp) == 0x74, "_ChuckableObject::rigidBodyProp offset mismatch");
static_assert(offsetof(_ChuckableObject, splashDamageType) == 0x80, "_ChuckableObject::splashDamageType offset mismatch");
static_assert(offsetof(_ChuckableObject, idleOnGroundTargetVelOffsetDist) == 0x94, "_ChuckableObject::idleOnGroundTargetVelOffsetDist offset mismatch");

// PDB: __ChuckableProp (TI: 0x96bf, size: 0xa4)
struct __ChuckableProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ _ChuckableObject data;
    /* 0x0a0 */ FlammableIntroData* flammableData;
};
static_assert(sizeof(__ChuckableProp) == 0xa4, "__ChuckableProp size mismatch");
static_assert(offsetof(__ChuckableProp, data) == 0x08, "__ChuckableProp::data offset mismatch");
static_assert(offsetof(__ChuckableProp, flammableData) == 0xa0, "__ChuckableProp::flammableData offset mismatch");

// PDB: _ChuckableData (TI: 0x96b8, size: 0x1b0)
struct _ChuckableData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ int type;
    /* 0x058 */ float damage;
    /* 0x05c */ int damageType;
    /* 0x060 */ int range;
    /* 0x064 */ int zDelta;
    /* 0x068 */ int knockBackDist;
    /* 0x06c */ int knockBackFrames;
    /* 0x070 */ float fadeTime;
    /* 0x074 */ float gravity;
    /* 0x078 */ uint8_t pad78[8];
    /* 0x080 */ cdc::Vector3 initUp;
    /* 0x090 */ cdc::Quat travelSrcQuat;
    /* 0x0a0 */ cdc::Quat lineUpSrcQuat;
    /* 0x0b0 */ cdc::Quat lineUpDestQuat;
    /* 0x0c0 */ float lineUpTime;
    /* 0x0c4 */ float lastLineUpTime;
    /* 0x0c8 */ float lineUpTotalTime;
    /* 0x0cc */ float trackTime;
    /* 0x0d0 */ float noTrackTime;
    /* 0x0d4 */ float trackAccl;
    /* 0x0d8 */ float travelTime;
    /* 0x0dc */ float enemyToEnemyDamageMult;
    /* 0x0e0 */ int numReflections;
    /* 0x0e4 */ InstanceHandle target;
    /* 0x0ec */ int targetSegment;
    /* 0x0f0 */ InstanceHandle lastActualHit;
    /* 0x0f8 */ InstanceHandle attachedTo;
    /* 0x100 */ cdc::Vector3 targetHitPosition;
    /* 0x110 */ bool attachedControlsPosition;
    /* 0x111 */ uint8_t pad111[3];
    /* 0x114 */ InstanceHandle hit;
    /* 0x11c */ unsigned short uHitFlags;
    /* 0x11e */ uint8_t pad11E[2];
    /* 0x120 */ cdc::Vector3 vHitNormal;
    /* 0x130 */ int iHitSegment;
    /* 0x134 */ HSphere* HitSphere;
    /* 0x138 */ uint8_t pad138[8];
    /* 0x140 */ cdc::Vector3 vHitOffset;
    /* 0x150 */ float attachTime;
    /* 0x154 */ int subset;
    /* 0x158 */ int16_t throwType;
    /* 0x15a */ int16_t throwAngle;
    /* 0x15c */ int16_t throwEnergy;
    /* 0x15e */ uint8_t pad15E[2];
    /* 0x160 */ Instance* hitAnimHost;
    /* 0x164 */ int8_t hitAnim;
    /* 0x165 */ int8_t lineUpSphereSeg;
    /* 0x166 */ uint8_t pad166[10];
    /* 0x170 */ cdc::Vector3 lineUpSpherePos;
    /* 0x180 */ HSphere* lineUpSphere;
    /* 0x184 */ int iweapon;
    /* 0x188 */ Instance* thrower;
    /* 0x18c */ unsigned int nextNearbyCheckTime;
    /* 0x190 */ float fSpeed;
    /* 0x194 */ int16_t iLeadTargetID;
    /* 0x196 */ bool bStateChangeRequest;
    /* 0x197 */ uint8_t pad197;
    /* 0x198 */ Message* (*requested_state)(Instance* instance, Message* message);
    /* 0x19c */ int iFadeOutAnim;
    /* 0x1a0 */ bool bCollisionHandled;
    /* 0x1a1 */ bool doAttach;
    /* 0x1a2 */ bool bRBContactDetonate;
    /* 0x1a3 */ uint8_t pad1A3;
    /* 0x1a4 */ BlastWaveData* blastWaveData;
    /* 0x1a8 */ uint8_t pad1A8[8];
};
static_assert(sizeof(_ChuckableData) == 0x1b0, "_ChuckableData size mismatch");
static_assert(offsetof(_ChuckableData, initUp) == 0x80, "_ChuckableData::initUp offset mismatch");
static_assert(offsetof(_ChuckableData, targetHitPosition) == 0x100, "_ChuckableData::targetHitPosition offset mismatch");
static_assert(offsetof(_ChuckableData, vHitNormal) == 0x120, "_ChuckableData::vHitNormal offset mismatch");
static_assert(offsetof(_ChuckableData, vHitOffset) == 0x140, "_ChuckableData::vHitOffset offset mismatch");
static_assert(offsetof(_ChuckableData, lineUpSpherePos) == 0x170, "_ChuckableData::lineUpSpherePos offset mismatch");
static_assert(offsetof(_ChuckableData, blastWaveData) == 0x1a4, "_ChuckableData::blastWaveData offset mismatch");

// 0x005246d0 (PDB: 0x005262c0 / ?CHUCKABLE_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_Collide(Instance* instance, GameTracker* gameTracker);

// 0x00524940 (PDB: 0x00526530 / ?CHUCKABLE_KillChuckableObject@@YAXPAUInstance@@@Z)
void CHUCKABLE_KillChuckableObject(Instance* instance);

// 0x005249b0 (PDB: 0x005265a0 / ?CHUCKABLE_CheckNearbyInstances@@YAXPAUInstance@@ABVVector3@cdc@@1ABUGameTracker@@@Z)
void CHUCKABLE_CheckNearbyInstances(
    Instance* instance,
    const cdc::Vector3& startPos,
    const cdc::Vector3& endPos,
    const GameTracker& gameTracker);

// 0x00524db0 (PDB: 0x005269a0 / ?CHUCKABLE_ApplyWaveBlastDamageToInstance@@YAXPAUInstance@@0ABVVector3@cdc@@1MGG_NFFF0H0H@Z)
void CHUCKABLE_ApplyWaveBlastDamageToInstance(
    Instance* instance,
    Instance* hitInst,
    const cdc::Vector3& origin,
    const cdc::Vector3& dir,
    float fDamage,
    uint16_t splashKnockBackDist,
    uint16_t splashKnockBackFrames,
    bool immolate,
    int16_t throwType,
    int16_t throwEnergy,
    int16_t throwAngle,
    Instance* notifyInst,
    int iweapon,
    Instance* attacker,
    int damageType);

// 0x00524fa0 (PDB: 0x00526b90 / ?CHUCKABLE_UpdateWaveBlastWorldMarkers@@YAXPAUInstance@@PBVVector3@cdc@@@Z)
void CHUCKABLE_UpdateWaveBlastWorldMarkers(Instance* instance, const cdc::Vector3* positions);

// 0x00525020 (PDB: 0x00526c10 / ?CHUCKABLE_CheckBlastWaveIntersectionWithTerrain@@YAXPA_NPAUInstance@@PBVVector3@cdc@@ABV23@@Z)
void CHUCKABLE_CheckBlastWaveIntersectionWithTerrain(
    bool* posValid,
    Instance* instance,
    const cdc::Vector3* points,
    const cdc::Vector3& vel);

// 0x005250c0 (PDB: 0x00526cb0 / ?CHUCKABLE_TriggerEffects@@YAXPAUInstance@@HEH@Z)
void CHUCKABLE_TriggerEffects(Instance* instance, int eventType, uint8_t fxId, int unused);

// 0x005251d0 (PDB: 0x00526dc0 / ?CHUCKABLE_BirthChuckable@@YAPAUInstance@@PAU1@HHH@Z)
Instance* CHUCKABLE_BirthChuckable(Instance* spawner, int objectId, int modelIndex, int flags);

// 0x00525270 (PDB: 0x00526e60 / ?CHUCKABLE_CreateProjectile@@YAPAUInstance@@PAU1@HH@Z)
Instance* CHUCKABLE_CreateProjectile(Instance* spawner, int objectId, int modelIndex);

// 0x00525d30 (PDB: 0x00527920 / ?CHUCKABLE_GetLaunchVel@@YA?AVVector3@cdc@@ABV12@0MM@Z)
cdc::Vector3 CHUCKABLE_GetLaunchVel(
    const cdc::Vector3& startPos,
    const cdc::Vector3& targetPos,
    float speed,
    float gravity);

// 0x00525e50 (PDB: 0x00527a40 / ?CHUCKABLE_FireProjectile@@YAPAUInstance@@PAU1@0PAVVector3@cdc@@HHMMHHHHMH_NM0MFFF2@Z)
Instance* CHUCKABLE_FireProjectile(
    Instance* thrower,
    Instance* target,
    cdc::Vector3* startPos,
    int objectId,
    int modelIndex,
    float speed,
    float gravity,
    int targetSegment,
    int leadFrames,
    int targetOffsetZ,
    int damageType,
    float damage,
    int iweapon,
    bool leadTarget,
    float range,
    cdc::Vector3* fixedDir,
    float trackAccl,
    int16_t throwType,
    int16_t throwEnergy,
    int16_t throwAngle,
    bool immolate);

// 0x005263e0 (PDB: 0x00527fd0 / ?CHUCKABLE_ApplyWaveBlastDamage@@YA_NPAVVector3@cdc@@PA_NHPAHHPAUInstance@@MGGABV12@44MMMMM_NFFF3H3H5@Z)
bool CHUCKABLE_ApplyWaveBlastDamage(
    cdc::Vector3* positions,
    bool* posValid,
    int count,
    int* hitRecord,
    int hitRecordCount,
    Instance* owner,
    float fDamage,
    uint16_t knockBackDist,
    uint16_t knockBackFrames,
    const cdc::Vector3& lastPos,
    const cdc::Vector3& curPos,
    const cdc::Vector3& dir,
    float minWidth,
    float maxWidth,
    float fullExpandPercent,
    float bend,
    float height,
    bool immolate,
    int16_t throwType,
    int16_t throwEnergy,
    int16_t throwAngle,
    Instance* notifyInst,
    int iweapon,
    Instance* attacker,
    int damageType,
    bool checkReflect);

// 0x00527340 (PDB: 0x00528f30 / ?CHUCKABLE_GetVelocity@@YA?AVVector3@cdc@@PAUInstance@@@Z)
cdc::Vector3 CHUCKABLE_GetVelocity(Instance* instance);

// 0x00527910 (PDB: 0x00529500 / ?CHUCKABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int CHUCKABLE_Query(Instance* instance, unsigned int query);

// 0x00527ac0 (PDB: 0x005296b0 / ?CHUCKABLE_AdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_AdditionalCollide(Instance* instance, GameTracker* gameTracker);

// 0x00527d80 (PDB: 0x00529970 / ?CHUCKABLE_ReleaseGrapple@@YAXPAUInstance@@@Z)
void CHUCKABLE_ReleaseGrapple(Instance* instance);

// 0x00529720 (PDB: 0x0052b3d0 / ?CHUCKABLE_LaunchProjectile@@YAXPAUInstance@@@Z)
void CHUCKABLE_LaunchProjectile(Instance* instance);

// 0x0052a5d0 (PDB: 0x0052c280 / ?CHUCKABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_Init(Instance* instance, GameTracker* gameTracker);

// 0x0052a9a0 (PDB: 0x0052c650 / ?CHUCKABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_Process(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_CHUCKABLE_H
