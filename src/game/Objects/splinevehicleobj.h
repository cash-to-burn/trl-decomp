#pragma once

#ifndef GAME_OBJECTS_SPLINEVEHICLEOBJ_H
#define GAME_OBJECTS_SPLINEVEHICLEOBJ_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Joint.h"
#include "game/Objects/rigidbodycompound.h"
#include "game/Objects/vehicleobj.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct Contact;
struct GameTracker;
struct LayeredSound;
struct MultiSpline;
struct RigidBodyProp;
class Body;
class VehicleSound;

// PDB: SplineWheelProp (size: 0x14, TI: 0x79eb)
struct SplineWheelProp {
    /* 0x00 */ float springLength;
    /* 0x04 */ float muForward;
    /* 0x08 */ float muLateral;
    /* 0x0c */ uint8_t rotationBoneId;
    /* 0x0d */ uint8_t suspensionBoneId;
    /* 0x0e */ uint8_t suspensionType;
    /* 0x0f */ uint8_t sphereRank;
    /* 0x10 */ uint8_t hardPointMarkerId;
    /* 0x11 */ uint8_t pad11[3];
};
static_assert(sizeof(SplineWheelProp) == 0x14, "SplineWheelProp size mismatch");
static_assert(offsetof(SplineWheelProp, rotationBoneId) == 0x0c, "SplineWheelProp::rotationBoneId offset mismatch");
static_assert(offsetof(SplineWheelProp, hardPointMarkerId) == 0x10, "SplineWheelProp::hardPointMarkerId offset mismatch");

// PDB: SplineVehicleSplineJointProp (size: 0x28, TI: 0x7686)
struct SplineVehicleSplineJointProp {
    /* 0x00 */ float splineVelocityMin;
    /* 0x04 */ float splineVelocityMax;
    /* 0x08 */ float splineVelocityChangePerSecond;
    /* 0x0c */ float splineMaxMotorForce;
    /* 0x10 */ float splineMaxLateralForce;
    /* 0x14 */ float splineMaxTorque;
    /* 0x18 */ float linearSoftness;
    /* 0x1c */ float angularSoftness;
    /* 0x20 */ float relaxation;
    /* 0x24 */ uint8_t iterations;
    /* 0x25 */ uint8_t splinePlayback;
    /* 0x26 */ uint8_t splineState;
    /* 0x27 */ uint8_t pad27;
};
static_assert(sizeof(SplineVehicleSplineJointProp) == 0x28, "SplineVehicleSplineJointProp size mismatch");
static_assert(offsetof(SplineVehicleSplineJointProp, splinePlayback) == 0x25, "SplineVehicleSplineJointProp::splinePlayback offset mismatch");
static_assert(offsetof(SplineVehicleSplineJointProp, splineState) == 0x26, "SplineVehicleSplineJointProp::splineState offset mismatch");

// PDB: SplineVehicleObjProp (size: 0xb4, TI: 0x78ba)
struct SplineVehicleObjProp {
    static const int MAX_WHEELS = 4;

    /* 0x00 */ ObjProp prop;
    /* 0x08 */ uint8_t vehicleType;
    /* 0x09 */ uint8_t enemyAttachID;
    /* 0x0a */ uint8_t gunnerAttachId;
    /* 0x0b */ uint8_t turretAttachID;
    /* 0x0c */ SplineWheelProp* wheelProps[4];
    /* 0x1c */ float movementPredictionTime;
    /* 0x20 */ float suspensionFrequency;
    /* 0x24 */ float suspensionDampingRatio;
    /* 0x28 */ float maxTumbleAngle;
    /* 0x2c */ float maxLeanAngle;
    /* 0x30 */ float leanSensitivity;
    /* 0x34 */ float minDistanceToKeepFromPlayer;
    /* 0x38 */ float maxDistanceToKeepFromPlayer;
    /* 0x3c */ float minDistanceToKeepFromOtherSplineVehicles;
    /* 0x40 */ float avoidanceForwardDistance;
    /* 0x44 */ float mediumCrashImpulseThreshold;
    /* 0x48 */ float hugeCrashImpulseThreshold;
    /* 0x4c */ float additionalCrashImpulseForceVehicle;
    /* 0x50 */ float additionalCrashImpulseForceEnemy;
    /* 0x54 */ uint8_t defaultAnim;
    /* 0x55 */ uint8_t endOfSplineAnim;
    /* 0x56 */ uint8_t mediumCrashAnim;
    /* 0x57 */ uint8_t hugeCrashAnim;
    /* 0x58 */ float minRPM;
    /* 0x5c */ float maxRPM;
    /* 0x60 */ float gears[6];
    /* 0x78 */ uint8_t numGears;
    /* 0x79 */ uint8_t pad79[3];
    /* 0x7c */ float upShiftRPM;
    /* 0x80 */ float downShiftRPM;
    /* 0x84 */ LayeredSound* soundDrive;
    /* 0x88 */ RigidBodyProp* rigidBodyProp;
    /* 0x8c */ SplineVehicleSplineJointProp splineJointProp;
};
static_assert(sizeof(SplineVehicleObjProp) == 0xb4, "SplineVehicleObjProp size mismatch");
static_assert(offsetof(SplineVehicleObjProp, wheelProps) == 0x0c, "SplineVehicleObjProp::wheelProps offset mismatch");
static_assert(offsetof(SplineVehicleObjProp, mediumCrashImpulseThreshold) == 0x44, "SplineVehicleObjProp::mediumCrashImpulseThreshold offset mismatch");
static_assert(offsetof(SplineVehicleObjProp, gears) == 0x60, "SplineVehicleObjProp::gears offset mismatch");
static_assert(offsetof(SplineVehicleObjProp, splineJointProp) == 0x8c, "SplineVehicleObjProp::splineJointProp offset mismatch");

// PDB: SplineWheel (size: 0x80, TI: 0x79a6)
struct alignas(16) SplineWheel {
    /* 0x00 */ cdc::Vector3 anchor;
    /* 0x10 */ cdc::Quat q;
    /* 0x20 */ cdc::Quat qns;
    /* 0x30 */ cdc::Vector3 point;
    /* 0x40 */ cdc::Vector3 normal;
    /* 0x50 */ Joint* joint;
    /* 0x54 */ Body* floor;
    /* 0x58 */ float initialLength;
    /* 0x5c */ float previousSteerAngle;
    /* 0x60 */ float radius;
    /* 0x64 */ float spinAngle;
    /* 0x68 */ float spinSpeed;
    /* 0x6c */ float length;
    /* 0x70 */ float suspensionForce;
    /* 0x74 */ bool contact;
    /* 0x75 */ uint8_t pad75[11];
};
static_assert(sizeof(SplineWheel) == 0x80, "SplineWheel size mismatch");
static_assert(offsetof(SplineWheel, joint) == 0x50, "SplineWheel::joint offset mismatch");
static_assert(offsetof(SplineWheel, contact) == 0x74, "SplineWheel::contact offset mismatch");

// PDB: SplineVehicleObjData (size: 0x350, TI: 0x7a48)
struct alignas(16) SplineVehicleObjData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ uint8_t pad054[0x0c];
    /* 0x060 */ SplineWheel wheel[4];
    /* 0x260 */ SplineJointData splineJointData;
    /* 0x274 */ _WasHitData wasHitData;
    /* 0x280 */ int splineVehicleState;
    /* 0x284 */ int drivingDecision;
    /* 0x288 */ uint8_t pad288[8];
    /* 0x290 */ cdc::Vector3 surfaceContactPosition;
    /* 0x2a0 */ cdc::Vector3 surfaceContactNormal;
    /* 0x2b0 */ cdc::Vector3 currentVelocityPerSec;
    /* 0x2c0 */ float previousFacingAngle;
    /* 0x2c4 */ uint8_t pad2c4[12];
    /* 0x2d0 */ cdc::Vector3 hoverOffset;
    /* 0x2e0 */ float hoverIncrement;
    /* 0x2e4 */ VehicleSound* sound;
    /* 0x2e8 */ float mph;
    /* 0x2ec */ float relativemph;
    /* 0x2f0 */ float rpm;
    /* 0x2f4 */ float brakestrength;
    /* 0x2f8 */ int gear;
    /* 0x2fc */ MultiSpline* spline;
    /* 0x300 */ int splineIntroNum;
    /* 0x304 */ InstanceHandle enemyInstance;
    /* 0x30c */ InstanceHandle gunnerInstance;
    /* 0x314 */ Instance* turretInstance;
    /* 0x318 */ Joint* joint;
    /* 0x31c */ Joint* conicalJoint;
    /* 0x320 */ float timeSinceLastPlayerUpdate;
    /* 0x324 */ float m_posSpline_T;
    /* 0x328 */ float leanAmount;
    /* 0x32c */ float leanRatio;
    /* 0x330 */ int16_t currentStreamUnitID;
    /* 0x332 */ uint8_t pad332[2];
    /* 0x334 */ int* pDeathCounter;
    /* 0x338 */ int* pMinDistance;
    /* 0x33c */ int* pMaxDistance;
    /* 0x340 */ int* pVelocityOverride;
    /* 0x344 */ uint8_t flags;
    /* 0x345 */ uint8_t numWheels;
    /* 0x346 */ uint8_t surfaceMaterialType;
    /* 0x347 */ uint8_t pad347[9];
};
static_assert(sizeof(SplineVehicleObjData) == 0x350, "SplineVehicleObjData size mismatch");
static_assert(offsetof(SplineVehicleObjData, wheel) == 0x060, "SplineVehicleObjData::wheel offset mismatch");
static_assert(offsetof(SplineVehicleObjData, splineJointData) == 0x260, "SplineVehicleObjData::splineJointData offset mismatch");
static_assert(offsetof(SplineVehicleObjData, wasHitData) == 0x274, "SplineVehicleObjData::wasHitData offset mismatch");
static_assert(offsetof(SplineVehicleObjData, splineVehicleState) == 0x280, "SplineVehicleObjData::splineVehicleState offset mismatch");
static_assert(offsetof(SplineVehicleObjData, currentVelocityPerSec) == 0x2b0, "SplineVehicleObjData::currentVelocityPerSec offset mismatch");
static_assert(offsetof(SplineVehicleObjData, sound) == 0x2e4, "SplineVehicleObjData::sound offset mismatch");
static_assert(offsetof(SplineVehicleObjData, spline) == 0x2fc, "SplineVehicleObjData::spline offset mismatch");
static_assert(offsetof(SplineVehicleObjData, joint) == 0x318, "SplineVehicleObjData::joint offset mismatch");
static_assert(offsetof(SplineVehicleObjData, flags) == 0x344, "SplineVehicleObjData::flags offset mismatch");
static_assert(offsetof(SplineVehicleObjData, surfaceMaterialType) == 0x346, "SplineVehicleObjData::surfaceMaterialType offset mismatch");

// PDB: SplineVehicleSplineData (size: 0x08, TI: 0x9544)
struct SplineVehicleSplineData {
    /* 0x00 */ MultiSpline* pSpline;
    /* 0x04 */ int introNum;
};
static_assert(sizeof(SplineVehicleSplineData) == 0x08, "SplineVehicleSplineData size mismatch");

// PDB: evBirthSplineVehicleData (size: 0x28, TI: 0xc09d)
struct evBirthSplineVehicleData {
    /* 0x00 */ char* vehicleName;
    /* 0x04 */ char* enemyName;
    /* 0x08 */ char* gunnerName;
    /* 0x0c */ char* turretName;
    /* 0x10 */ int* pDeathCounter;
    /* 0x14 */ int* pMinDistance;
    /* 0x18 */ int* pMaxDistance;
    /* 0x1c */ int* pVelocityOverride;
    /* 0x20 */ int xGunnerDir;
    /* 0x24 */ int yGunnerDir;
};
static_assert(sizeof(evBirthSplineVehicleData) == 0x28, "evBirthSplineVehicleData size mismatch");

// 0x0053e3a0 (PDB: 0x005403a0 / ?SPLINEVEHICLEOBJ_KillEnemy@@YAXPAUInstance@@PBUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_KillEnemy(Instance* enemy, const SplineVehicleObjData* data, const SplineVehicleObjProp* prop);

// 0x0053e560 (PDB: 0x00540560 / ?SPLINEVEHICLEOBJ_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_Collide(Instance* instance, GameTracker* gameTracker);

// 0x0053e620 (PDB: 0x00540620 / ?SPLINEVEHICLEOBJ_SnapToTerrain@@YAXAAVVector3@cdc@@PAV12@PAE@Z)
void SPLINEVEHICLEOBJ_SnapToTerrain(cdc::Vector3& pos, cdc::Vector3* outNormal, uint8_t* outMaterial);

// 0x0053ea50 (PDB: 0x00540a50 / ?SPLINEVEHICLEOBJ_CheckForCrash@@YAXPAUInstance@@PBUContact@@HPAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_CheckForCrash(
    Instance* instance,
    const Contact* contacts,
    int numContacts,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop);

// 0x0053ec60 (PDB: 0x00540c60 / ?SPLINEVEHICLEOBJ_AddWheel@@YAXPAUInstance@@MABVVector3@cdc@@MM@Z)
void SPLINEVEHICLEOBJ_AddWheel(
    Instance* instance,
    float springLength,
    const cdc::Vector3& anchor,
    float initialLength,
    float radius);

// 0x0053eda0 (PDB: 0x00540da0 / ?SPLINEVEHICLEOBJ_DoLineSegmentsIntersectOnXYPlane@@YA_NABVVector3@cdc@@000@Z)
bool SPLINEVEHICLEOBJ_DoLineSegmentsIntersectOnXYPlane(
    const cdc::Vector3& p1,
    const cdc::Vector3& p2,
    const cdc::Vector3& p3,
    const cdc::Vector3& p4);

// 0x0053f3b0 (PDB: 0x005413b0 / ?SPLINEVEHICLEOBJ_UpdateWheelsAndSuspension@@YAXPAUInstance@@PAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_UpdateWheelsAndSuspension(
    Instance* instance,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop);

// 0x0053fb80 (PDB: 0x00541b80 / ?SPLINEVEHICLEOBJ_UpdateSpline@@YAXPAUInstance@@PAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_UpdateSpline(
    Instance* instance,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop);

// 0x0053fc60 (PDB: 0x00541c60 / ?SPLINEVEHICLEOBJ_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_Process(Instance* instance, GameTracker* gameTracker);

// 0x0053feb0 (PDB: 0x00541eb0 / ?SPLINEVEHICLEOBJ_CalcLean@@YAXPAUInstance@@MMM@Z)
void SPLINEVEHICLEOBJ_CalcLean(Instance* instance, float leanAmount, float minLean, float maxLean);

// 0x0053ff50 (PDB: 0x00541f50 / ?SPLINEVEHICLEOBJ_SplineJointCallback@@YAXPAUSplineJointParams@@PBVJoint@@M@Z)
void SPLINEVEHICLEOBJ_SplineJointCallback(SplineJointParams* params, const Joint* joint, float dt);

// 0x00541cf0 (PDB: 0x00543cf0 / ?SPLINEVEHICLEOBJ_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_Init(Instance* instance, GameTracker* gameTracker);

// 0x00542210 (PDB: 0x00544210 / ?SPLINEVEHICLEOBJ_AdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_AdditionalCollide(Instance* instance, GameTracker* gameTracker);

// 0x00542700 (PDB: 0x00544700 / ?SPLINEVEHICLEOBJ_Query@@YAIPAUInstance@@I@Z)
unsigned int SPLINEVEHICLEOBJ_Query(Instance* instance, unsigned int query);

#endif // GAME_OBJECTS_SPLINEVEHICLEOBJ_H
