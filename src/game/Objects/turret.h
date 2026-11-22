#pragma once

#ifndef GAME_OBJECTS_TURRET_H
#define GAME_OBJECTS_TURRET_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/breakablestatic.h"
#include "game/Objects/vehicleobj.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Joint;
struct LayeredSound;
struct Message;

namespace cdc {

template <typename T>
struct HandleData {
    T* ptr;
    int refCount;
};

template <typename T>
struct Handle {
    HandleData<T>* data;
};

} // namespace cdc

// PDB: SenseTarget (size: 0x14, TI: 0x6875)
struct SenseTarget {
    /* 0x00 */ void* vtable;
    /* 0x04 */ InstanceHandle instanceHandle;
    /* 0x0c */ uint32_t targetId;
    /* 0x10 */ uint32_t flags;
};
static_assert(sizeof(SenseTarget) == 0x14, "SenseTarget size mismatch");
static_assert(offsetof(SenseTarget, instanceHandle) == 0x04, "SenseTarget::instanceHandle offset mismatch");
static_assert(offsetof(SenseTarget, targetId) == 0x0c, "SenseTarget::targetId offset mismatch");

// PDB: SRepelTarget (size: 0x08, TI: 0x895a)
struct SRepelTarget {
    /* 0x00 */ cdc::Handle<SenseTarget> m_hTarget;
    /* 0x04 */ float fTimer;
};
static_assert(sizeof(SRepelTarget) == 0x08, "SRepelTarget size mismatch");
static_assert(offsetof(SRepelTarget, fTimer) == 0x04, "SRepelTarget::fTimer offset mismatch");

// PDB: TurretProp (size: 0x144, TI: 0x8909)
// Field widths verified against retail trl.exe (0x543a70..0x547313) instructions
// (`movzbl`, `movswl`, `cmpb`, `movzwl`).
struct TurretProp {
    /* 0x000 */ BreakableStaticProp base;
    /* 0x048 */ int8_t firingSegment;
    /* 0x049 */ int8_t iHorizPivotSegment;
    /* 0x04a */ int8_t iVertPivotSegment;
    /* 0x04b */ int8_t bodySegment;
    /* 0x04c */ uint16_t bodyObject;
    /* 0x04e */ uint16_t bodyThrowEnergy;
    /* 0x050 */ uint16_t bodyThrowAngle;
    /* 0x052 */ int8_t bodyThrowType;
    /* 0x053 */ int8_t bodyFatalType;
    /* 0x054 */ uint8_t uFireAnim;
    /* 0x055 */ uint8_t uAttractAnim;
    /* 0x056 */ uint8_t uPowerUpAnim;
    /* 0x057 */ uint8_t uPowerDownAnim;
    /* 0x058 */ int16_t turnTime;
    /* 0x05a */ int16_t iPowerUpTime;
    /* 0x05c */ int16_t iPowerDownTime;
    /* 0x05e */ int16_t iFiringPauseTime;
    /* 0x060 */ int projectileDamage;
    /* 0x064 */ uint16_t projectileObject;
    /* 0x066 */ int16_t projectileSpeed;
    /* 0x068 */ float projectileGravity;
    /* 0x06c */ float projectileTrackingAccl;
    /* 0x070 */ int16_t projectileTrackingTime;
    /* 0x072 */ int16_t projectileThrowAngle;
    /* 0x074 */ int16_t trackingRangeFront;
    /* 0x076 */ int16_t trackingRangeBack;
    /* 0x078 */ int16_t trackingHeightTop;
    /* 0x07a */ int16_t trackingHeightBottom;
    /* 0x07c */ int16_t trackingArcStart;
    /* 0x07e */ int16_t trackingArcEnd;
    /* 0x080 */ int16_t firingRangeFront;
    /* 0x082 */ int16_t firingRangeBack;
    /* 0x084 */ int16_t firingHeightTop;
    /* 0x086 */ int16_t firingHeightBottom;
    /* 0x088 */ int16_t firingArcStart;
    /* 0x08a */ int16_t firingArcEnd;
    /* 0x08c */ LayeredSound* soundAngle;
    /* 0x090 */ LayeredSound* soundElevation;
    /* 0x094 */ int16_t projectileNoTrackingTime;
    /* 0x096 */ int16_t throwEnergy;
    /* 0x098 */ int16_t throwAngle;
    /* 0x09a */ int8_t throwType;
    /* 0x09b */ uint8_t uTurnAnim;
    /* 0x09c */ int16_t xyTargetOffset;
    /* 0x09e */ int16_t zTargetOffset;
    /* 0x0a0 */ int16_t instantHitXY;
    /* 0x0a2 */ int16_t instantHitZ;
    /* 0x0a4 */ int16_t projectileSplashRad;
    /* 0x0a6 */ int16_t offsettime;
    /* 0x0a8 */ int16_t minzoffset;
    /* 0x0aa */ int16_t maxzoffset;
    /* 0x0ac */ int16_t minzoffsetvel;
    /* 0x0ae */ int16_t maxzoffsetvel;
    /* 0x0b0 */ int16_t minzturnspeed;
    /* 0x0b2 */ int16_t maxzturnspeed;
    /* 0x0b4 */ int16_t minxoffset;
    /* 0x0b6 */ int16_t maxxoffset;
    /* 0x0b8 */ int16_t minxoffsetvel;
    /* 0x0ba */ int16_t maxxoffsetvel;
    /* 0x0bc */ int16_t minxturnspeed;
    /* 0x0be */ int16_t maxxturnspeed;
    /* 0x0c0 */ int16_t minxlimit;
    /* 0x0c2 */ int16_t maxxlimit;
    /* 0x0c4 */ int16_t camzoffset;
    /* 0x0c6 */ uint16_t uPowerReserve;
    /* 0x0c8 */ uint16_t uPowerMagRepelDrain;
    /* 0x0ca */ uint16_t uPowerMagAttractDrain;
    /* 0x0cc */ float averagefactor;
    /* 0x0d0 */ float fHAimFactor;
    /* 0x0d4 */ float fVAimFactor;
    /* 0x0d8 */ float fMagRepelStrength;
    /* 0x0dc */ float fMagRepelHightStrength;
    /* 0x0e0 */ float fMagRepelAntigravTime;
    /* 0x0e4 */ float fMagRepelHighAntigravTime;
    /* 0x0e8 */ float fMagRepelAntigravStrength;
    /* 0x0ec */ float fMagAttractTargetDist;
    /* 0x0f0 */ float fMagAttractSpeed;
    /* 0x0f4 */ float fMagAttractSpring;
    /* 0x0f8 */ float fMagAttractTrackSpeed;
    /* 0x0fc */ float fMagAttractTrackSpring;
    /* 0x100 */ float fMagAttractForce;
    /* 0x104 */ float fMagAttractReleaseDelay;
    /* 0x108 */ float fCameraAnchorOffset;
    /* 0x10c */ Vector3f vCameraBoom;
    /* 0x118 */ float fCameraInterp;
    /* 0x11c */ float fCameraProjDistFactor;
    /* 0x120 */ uint16_t uCameraProjInterpIn;
    /* 0x122 */ uint16_t uCameraProjInterpOut;
    /* 0x124 */ uint8_t flags;
    /* 0x125 */ uint8_t turretType;
    /* 0x126 */ uint16_t alarmEventVariable;
    /* 0x128 */ EngagementProp engageProp;
};
static_assert(sizeof(TurretProp) == 0x144, "TurretProp size mismatch");
static_assert(offsetof(TurretProp, firingSegment) == 0x048, "TurretProp::firingSegment offset mismatch");
static_assert(offsetof(TurretProp, projectileObject) == 0x064, "TurretProp::projectileObject offset mismatch");
static_assert(offsetof(TurretProp, soundAngle) == 0x08c, "TurretProp::soundAngle offset mismatch");
static_assert(offsetof(TurretProp, uTurnAnim) == 0x09b, "TurretProp::uTurnAnim offset mismatch");
static_assert(offsetof(TurretProp, uPowerReserve) == 0x0c6, "TurretProp::uPowerReserve offset mismatch");
static_assert(offsetof(TurretProp, fCameraAnchorOffset) == 0x108, "TurretProp::fCameraAnchorOffset offset mismatch");
static_assert(offsetof(TurretProp, flags) == 0x124, "TurretProp::flags offset mismatch");
static_assert(offsetof(TurretProp, turretType) == 0x125, "TurretProp::turretType offset mismatch");
static_assert(offsetof(TurretProp, engageProp) == 0x128, "TurretProp::engageProp offset mismatch");

// PDB: TurretData (size: 0x160, TI: 0x88cf)
struct alignas(16) TurretData {
    /* 0x000 */ BreakableStaticData base;
    /* 0x0a0 */ cdc::Vector3 vTargetInstPos;
    /* 0x0b0 */ cdc::Matrix mInitialMat;
    /* 0x0f0 */ float fInitialZRot;
    /* 0x0f4 */ float fZOffset;
    /* 0x0f8 */ float fXOffset;
    /* 0x0fc */ uint8_t uTurretState;
    /* 0x0fd */ uint8_t uTargetTypes;
    /* 0x0fe */ uint16_t uPowerReserve;
    /* 0x100 */ float fStateTimer;
    /* 0x104 */ float fFireTimer;
    /* 0x108 */ float fTurnTimer;
    /* 0x10c */ Instance* pTargetInst;
    /* 0x110 */ Instance* pUserInst;
    /* 0x114 */ SenseTarget* pAttractTarget;
    /* 0x118 */ Joint* pAttractJoint;
    /* 0x11c */ float fReleaseTimer;
    /* 0x120 */ SRepelTarget RepelList[4];
    /* 0x140 */ float pivotSpeed;
    /* 0x144 */ float offsetTimer;
    /* 0x148 */ float zoffset;
    /* 0x14c */ float xoffset;
    /* 0x150 */ int hmarkerID;
    /* 0x154 */ InstanceHandle unmannedTurretTarget;
    /* 0x15c */ bool bUnmannedTurretFires;
    /* 0x15d */ bool bEnabled;
    /* 0x15e */ bool bWasMovingAngle;
    /* 0x15f */ bool bWasMovingElevation;
};
static_assert(sizeof(TurretData) == 0x160, "TurretData size mismatch");
static_assert(offsetof(TurretData, vTargetInstPos) == 0x0a0, "TurretData::vTargetInstPos offset mismatch");
static_assert(offsetof(TurretData, mInitialMat) == 0x0b0, "TurretData::mInitialMat offset mismatch");
static_assert(offsetof(TurretData, fInitialZRot) == 0x0f0, "TurretData::fInitialZRot offset mismatch");
static_assert(offsetof(TurretData, uTurretState) == 0x0fc, "TurretData::uTurretState offset mismatch");
static_assert(offsetof(TurretData, uPowerReserve) == 0x0fe, "TurretData::uPowerReserve offset mismatch");
static_assert(offsetof(TurretData, pTargetInst) == 0x10c, "TurretData::pTargetInst offset mismatch");
static_assert(offsetof(TurretData, pAttractJoint) == 0x118, "TurretData::pAttractJoint offset mismatch");
static_assert(offsetof(TurretData, RepelList) == 0x120, "TurretData::RepelList offset mismatch");
static_assert(offsetof(TurretData, hmarkerID) == 0x150, "TurretData::hmarkerID offset mismatch");
static_assert(offsetof(TurretData, unmannedTurretTarget) == 0x154, "TurretData::unmannedTurretTarget offset mismatch");

// 0x00543a70 (PDB: 0x00545a70 / TURRET_UpdateTurnAnimTimer)
void TURRET_UpdateTurnAnimTimer(Instance* instance, GameTracker* gameTracker);
// 0x00543af0 (PDB: 0x00545af0 / TURRET_GetUser)
Instance* TURRET_GetUser(Instance* instance);
// 0x00543b10 (PDB: 0x00545b10 / TURRET_MannedByPlayer)
bool TURRET_MannedByPlayer(Instance* instance);
// 0x00543b40 (PDB: 0x00545b40 / TURRET_ReadyToFire)
bool TURRET_ReadyToFire(Instance* instance);
// 0x00543b90 (PDB: 0x00545b90 / TURRET_MagGunKillMotors)
void TURRET_MagGunKillMotors(Instance* instance);
// 0x00543bc0 (PDB: 0x00545bc0 / TURRET_AttractEnd)
void TURRET_AttractEnd(Instance* instance);
// 0x00543c50 (PDB: 0x00545c50 / ?TURRET_Query@@YAIPAUInstance@@I@Z)
unsigned int TURRET_Query(Instance* instance, unsigned int query);
// 0x00543e70 (PDB: 0x00545e70 / TURRET_TurnByAmount)
bool TURRET_TurnByAmount(Instance* instance, float zDelta, float xDelta);
// 0x00544560 (PDB: 0x00546560 / TURRET_TargetPosInRange)
bool TURRET_TargetPosInRange(Instance* instance, const cdc::Vector3* targetPos, bool useFiringRange);
// 0x00544730 (PDB: 0x00546730 / TURRET_TargetInRange)
bool TURRET_TargetInRange(
    Instance* instance,
    bool useFiringRange,
    float* outAbsAngleDiff,
    float* outDistToSeg,
    Instance* targetInst);
// 0x005448a0 (PDB: 0x005468a0 / TURRET_SetUser)
void TURRET_SetUser(Instance* instance, Instance* user);
// 0x00544910 (PDB: 0x00546910 / TURRET_GetBestTarget)
Instance* TURRET_GetBestTarget(Instance* instance);
// 0x005449e0 (PDB: 0x005469e0 / TURRET_GetPosForUser)
void TURRET_GetPosForUser(Instance* instance, cdc::Vector3* outPos, cdc::Euler* outRot);
// 0x00544bd0 (PDB: 0x00546bd0 / ?TURRET_MagGunJointDestroyCallback@@YAXPAXPAVJoint@@@Z)
void TURRET_MagGunJointDestroyCallback(void* clientData, Joint* joint);
// 0x00544c40 (PDB: 0x00546c40 / TURRET_MagGunAttractUpdatePhysics)
void TURRET_MagGunAttractUpdatePhysics(Instance* instance, Joint* joint);
// 0x00544fa0 (PDB: 0x00546fa0 / TURRET_Turn)
bool TURRET_Turn(Instance* instance, float targetYaw, float targetPitch, bool clamp);
// 0x00545400 (PDB: 0x00547400 / TURRET_Aim)
void TURRET_Aim(Instance* instance, GameTracker* gameTracker);
// 0x005454c0 (PDB: 0x005474c0 / TURRET_UpdateUser)
void TURRET_UpdateUser(Instance* instance);
// 0x00545660 (PDB: 0x00547660 / TURRET_MagGunCreateMotors)
void TURRET_MagGunCreateMotors(Instance* instance);
// 0x00545820 (PDB: 0x00547820 / TURRET_MagGunRepelPhysics)
void TURRET_MagGunRepelPhysics(Instance* instance, cdc::Handle<SenseTarget>* targetHandle, Instance* targetInst);
// 0x00545b70 (PDB: 0x00547b70 / TURRET_MagGunRepel)
void TURRET_MagGunRepel(Instance* instance);
// 0x00545c50 (PDB: 0x00547c50 / TURRET_Fire)
void TURRET_Fire(Instance* instance);
// 0x005460c0 (PDB: 0x005480c0 / TURRET_SetState)
void TURRET_SetState(Instance* instance, uint8_t newState);
// 0x00546300 (PDB: 0x00548300 / TURRET_AIFiringStateProcess)
void TURRET_AIFiringStateProcess(Instance* instance);
// 0x00546530 (PDB: 0x00548530 / TURRET_MagGunAttractUpdate)
void TURRET_MagGunAttractUpdate(Instance* instance);
// 0x00546670 (PDB: 0x00548670 / TURRET_FireStart)
void TURRET_FireStart(Instance* instance);
// 0x005466c0 (PDB: 0x005486c0 / TURRET_FireEnd)
void TURRET_FireEnd(Instance* instance);
// 0x005466f0 (PDB: 0x005486f0 / TURRET_AttractStart)
void TURRET_AttractStart(Instance* instance);
// 0x00546720 (PDB: 0x00548720 / TURRET_Enable)
void TURRET_Enable(Instance* instance);
// 0x00546750 (PDB: 0x00548750 / TURRET_ProcessStates)
void TURRET_ProcessStates(Instance* instance);
// 0x005468e0 (PDB: 0x005488e0 / ?TURRET_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void TURRET_Process(Instance* instance, GameTracker* gameTracker);
// 0x00546de0 (PDB: 0x00548de0 / ?TURRET_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* TURRET_MessageHandler(Instance* instance, Message* message);
// 0x00547050 (PDB: 0x00549050 / ?TURRET_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void TURRET_Init(Instance* instance, GameTracker* gameTracker);
// 0x005472a0 (PDB: 0x005492a0 / ?TURRET_ProcessIntroData@@YAXPAUInstance@@PAUGenericIntroData@@@Z)
void TURRET_ProcessIntroData(Instance* instance, GenericIntroData* introData);

#endif // GAME_OBJECTS_TURRET_H
