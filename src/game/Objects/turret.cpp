#include "game/Objects/turret.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Objects/chuckable.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/g2/quatg2.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/player/player.h"
#include "game/state.h"
#include <algorithm>
#include <cmath>
#include <cstring>

struct InstanceList;
struct SoundContact;

struct PhysicsSoundSystem {
    // 0x005c7040 (PDB: 0x005c95f0 / ?NewContact@PhysicsSoundSystem@@QAEPAVSoundContact@@PBVBody@@0PAULayeredSound@@@Z)
    SoundContact* NewContact(const Body* body1, const Body* body2, LayeredSound* sound);
    // 0x005c7170 (PDB: 0x005c9720 / ?ReportInstanceMotion@PhysicsSoundSystem@@QAE_NABUInstanceReport@@PAULayeredSound@@@Z)
    bool ReportInstanceMotion(const float* speed, LayeredSound* sound);
};

struct CSenseManager {
    // 0x00563010 (Deactivate rule set slot)
    void DeactivateRuleSet(int senseType);
    // 0x00563030 (Set sense origin / direction)
    void SetOrigin(int senseType, const cdc::Vector3& pos, const cdc::Vector3& dir);
    // 0x0059c5a0 (Activate rule set slot)
    void ActivateRuleSet(int senseType);
    // 0x0059d570 (GetBestTarget wrapper for sense slot -> PDB: CSenseUnit::GetBestTarget)
    SenseTarget* GetBestTarget(int senseType);
};

// External globals
extern Instance* s_playerInstance;                   // 0x010e52bc (PDB: 0x010e646c)
extern float s_timeScale;                            // 0x010e53d8
extern unsigned int gRndSeed;                        // 0x010e591c
extern Player* gPlayer;                              // 0x0111707c (PDB: 0x0111822c)
extern MultibodySystem* gMultibodySystem;            // 0x01116f50
extern CSenseManager* gSenseManager;                 // 0x01117490 (PDB: 0x01118640)
extern PhysicsSoundSystem gPhysicsSoundSystem;       // 0x0114d1a4
extern Instance* g_activeInstanceListFirst;          // 0x010c59e4 (InstanceList.first)
extern unsigned int INSTANCE_QueryArg;               // 0x010c5e40
extern uint32_t* g_eventVariables;                   // 0x010769a8
extern Object* g_turretFlashObject;                  // 0x00f1546c
extern cdc::HandleData<SenseTarget>* g_senseHandleFreeList; // 0x0115a528

// External subsystem helpers
// 0x00453620 (PDB: 0x00454c50 / ?GENERIC_ProcessIntroData@@YAXPAUInstance@@PAUGenericIntroData@@@Z)
extern void GENERIC_ProcessIntroData(Instance* instance, GenericIntroData* introData);
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455150 (PDB: 0x00456790 / ?INSTANCE_Query@@YAIPAUInstance@@II@Z)
extern unsigned int INSTANCE_QueryEx(Instance* instance, unsigned int query, unsigned int arg);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x00455430 (PDB: 0x00456a70 / ?INSTANCE_GetFromHandle@@YAPAUBaseInstance@@PAUInstanceHandle@@@Z)
extern BaseInstance* INSTANCE_GetFromHandle(InstanceHandle* handle);
// 0x00455450 (PDB: 0x00456a90 / ?INSTANCE_SetHandle@@YAXPAUInstanceHandle@@PAUBaseInstance@@@Z)
extern void INSTANCE_SetHandle(InstanceHandle* handle, BaseInstance* instance);
// 0x00455f20 (PDB: 0x004575a0 / INSTANCE_GetPosFromSegment)
extern void INSTANCE_GetPosFromSegment(Instance* inst, int seg, cdc::Vector3* outPos);
// 0x004560a0 (PDB: 0x00457720 / INSTANCE_GetFromBaseInstance)
extern Instance* INSTANCE_GetFromBaseInstance(BaseInstance* base);
// 0x00458750 (PDB: 0x00459dd0 / ?INSTANCE_BirthObject@@YAPAUInstance@@PAU1@PAUObject@@HH@Z)
extern Instance* INSTANCE_BirthObject(Instance* parent, Object* obj, int modelNum, int flag);
// 0x0045f800 (PDB: 0x00460fb0 / MATH3D_FastAtan2)
extern float MATH3D_FastAtan2(const cdc::Vector3* vec);
// 0x0045f900 (PDB: 0x004610b0 / MATH3D_ElevationAngle)
extern float MATH3D_ElevationAngle(const cdc::Vector3* vec);
// 0x004bb080 (PDB: 0x004bcbf0 / ?ENEMY_RemoveFromInstanceTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveFromInstanceTracker(Instance* instance);
// 0x004bb0c0 (PDB: 0x004bcc30 / ENEMY_MoveStationaryGunInTracker)
extern void ENEMY_MoveStationaryGunInTracker(Instance* instance, const cdc::Vector3* userPos);
// 0x004bb110 (PDB: 0x004bcc80 / ENEMY_RemoveStationaryGunFromTracker)
extern void ENEMY_RemoveStationaryGunFromTracker(Instance* instance);
// 0x004bb170 (Enemy manager alarm broadcast)
extern void ENEMY_BroadcastAlarm(Instance* unused, int message, int data);
// 0x004bbbc0 (ENEMY_AddStationaryGunToTracker)
extern void ENEMY_AddStationaryGunToTracker(Instance* instance, const cdc::Vector3* userPos);
// 0x004de8b0 (PDB: 0x004e0110 / ?G2EmulationInstanceSetAnimation@@YAXPAUInstance@@HHHH@Z)
extern void G2EmulationInstanceSetAnimation(Instance* instance, int section, int anim, int frame, int speed);
// 0x004dead0 (PDB: 0x004e0330 / G2EmulationInstanceQueryAnimation)
extern int G2EmulationInstanceQueryAnimation(Instance* instance, int section);
// 0x004f9100 (INSTANCE_GetChildObjectInstance)
extern Instance* INSTANCE_GetChildObjectInstance(Instance* parent, int markerID, int objectID);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x00531eb0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@_N@Z)
extern void OBJ_SetRADDisplayMode(Instance* instance, bool enable);
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00532410 (PDB: 0x005340e0 / ?OBJ_ProcessRAD@@YAXPAUInstance@@@Z)
extern void OBJ_ProcessRAD(Instance* instance);

namespace {

constexpr float kPiF = 3.1415927f;
constexpr float kTwoPiF = 6.2831855f;
constexpr float kInvTwoPiF = 0.15915494f;
constexpr float kDegToRadF = 0.017453292f;
constexpr float kTenthDegToRadF = 0.0017453292f;
constexpr float kEpsilonF = 0.001f;
constexpr float kRepelHighRadius = 50.0f;
constexpr float kUnreachableDist = 100000.0f;
constexpr float kAntigravScale = 3.0f;
constexpr float kInvShortMaxF = 1.0f / 32767.0f;

cdc::Vector3 ToVec3(const cdc::Vector& v)
{
    return cdc::Vector3::Make(v.x, v.y, v.z, v.w);
}

// 0x005de480 (cdc::RotX)
cdc::Vector3 RotateX(const cdc::Vector3& v, float angle)
{
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    return cdc::Vector3::Make(v.x, c * v.y - s * v.z, c * v.z + s * v.y, v.w);
}

float WrapAngleSigned(float angle)
{
    const float turns = std::floor(static_cast<double>(angle * kInvTwoPiF));
    float wrapped = (angle * kInvTwoPiF - turns) * kTwoPiF;
    if (wrapped > kPiF) {
        wrapped -= kTwoPiF;
    }
    return wrapped;
}

float TurretRandFloat(float minVal, float maxVal, bool* outNegative)
{
    gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
    const uint32_t magBits = (gRndSeed >> 16) & 0x7fffu;
    const float t = static_cast<float>(magBits) * kInvShortMaxF;
    float value = minVal + t * (maxVal - minVal);
    gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
    if (outNegative != nullptr) {
        *outNegative = (gRndSeed & 0x10000u) != 0;
    }
    if ((gRndSeed & 0x10000u) != 0) {
        value = -value;
    }
    return value;
}

float TurretRandRange(float minVal, float maxVal)
{
    gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
    const uint32_t magBits = (gRndSeed >> 16) & 0x7fffu;
    return minVal + static_cast<float>(magBits) * kInvShortMaxF * (maxVal - minVal);
}

cdc::Vector3 GetTurretSegmentWorldPos(const Instance* instance, int8_t seg)
{
    if (instance->matrix != nullptr && seg > 0) {
        return ToVec3(instance->matrix[seg].col3);
    }
    return instance->position;
}

void GetFiringOriginAndDir(
    Instance* instance,
    const TurretProp* prop,
    const TurretData* data,
    cdc::Vector3* outOrigin,
    cdc::Vector3* outDir)
{
    if (prop->firingSegment >= 0) {
        *outOrigin = ToVec3(instance->matrix[prop->firingSegment].col3);
        *outDir = ToVec3(instance->matrix[prop->firingSegment].col1) * -1.0f;
    } else {
        cdc::Matrix markerMat;
        COLLIDE_GetHMarkerTransformFromID(instance, -static_cast<int>(prop->firingSegment), &markerMat, false);
        *outOrigin = ToVec3(markerMat.col3);
        const cdc::Vector3 localFwd = cdc::Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
        *outDir = cdc::RotZ(RotateX(localFwd, data->fXOffset), data->fZOffset);
    }
}

void SetTurretSegmentEulerOffset(Instance* instance, int8_t seg, float pitchX, float yawZ)
{
    if (instance->animComponent == nullptr || instance->animComponent->mAnimProcessor == nullptr) {
        return;
    }
    cdc::Euler euler;
    euler.x = pitchX;
    euler.y = 0.0f;
    euler.z = yawZ;
    euler.w = 0.0f;

    cdc::Matrix mat;
    mat.Build(euler);

    _G2EulerAngles_Type g2Euler;
    G2EulerAngles_FromMatrixf(&g2Euler, &mat, 0x15);

    cdc::Vector3 vec = cdc::Vector3::Make(
        static_cast<float>(g2Euler.x),
        static_cast<float>(g2Euler.y),
        static_cast<float>(g2Euler.z),
        0.0f);
    instance->animComponent->mAnimProcessor->SetController_Vector(static_cast<int>(seg), 10, &vec);
}

Instance* ResolveSenseTargetInstance(const SenseTarget* senseTarget, int* outSubTargetID = nullptr)
{
    if (senseTarget == nullptr) {
        return nullptr;
    }
    if (outSubTargetID != nullptr) {
        *outSubTargetID = static_cast<int>(senseTarget->targetId);
    }
    BaseInstance* base = INSTANCE_GetFromHandle(const_cast<InstanceHandle*>(&senseTarget->instanceHandle));
    return INSTANCE_GetFromBaseInstance(base);
}

void ReleaseSenseHandle(cdc::Handle<SenseTarget>* handle, cdc::HandleData<SenseTarget>** freeListHead)
{
    cdc::HandleData<SenseTarget>* hd = handle->data;
    if (hd != nullptr) {
        if (--hd->refCount == 0) {
            *reinterpret_cast<cdc::HandleData<SenseTarget>**>(hd) = *freeListHead;
            *freeListHead = hd;
        }
        handle->data = nullptr;
    }
}

} // namespace

// 0x00543a70 (PDB: 0x00545a70 / TURRET_UpdateTurnAnimTimer)
void TURRET_UpdateTurnAnimTimer(Instance* instance, GameTracker* gameTracker)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    if (data->base.base.breakableState != BREAKABLESTATIC_IdleState || data->uTurretState == 1) {
        return;
    }

    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    if (G2EmulationInstanceQueryAnimation(instance, 0) == static_cast<int>(prop->uTurnAnim)) {
        data->fTurnTimer -= gameTracker->timeMult;
        if (data->fTurnTimer <= 0.0f) {
            INSTANCE_Post(instance, 0x8000000, 0);
        }
    } else {
        data->fTurnTimer = 0.0f;
    }
}

// 0x00543af0 (PDB: 0x00545af0 / TURRET_GetUser)
Instance* TURRET_GetUser(Instance* instance)
{
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    return data->pUserInst;
}

// 0x00543b10 (PDB: 0x00545b10 / TURRET_MannedByPlayer)
// Retail wraps this entry with a SecuROM VM stub; returns whether the turret user is s_playerInstance.
bool TURRET_MannedByPlayer(Instance* instance)
{
    if (instance == nullptr || instance->extraData == nullptr) {
        return false;
    }
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    return data->pUserInst != nullptr && data->pUserInst == s_playerInstance;
}

// 0x00543b40 (PDB: 0x00545b40 / TURRET_ReadyToFire)
bool TURRET_ReadyToFire(Instance* instance)
{
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    if (!data->bEnabled || data->uPowerReserve == 0) {
        return false;
    }
    if (data->uTurretState == 5 && data->fReleaseTimer <= 0.0f) {
        return true;
    }
    return data->uTurretState == 0;
}

// 0x00543b90 (PDB: 0x00545b90 / TURRET_MagGunKillMotors)
// Retail wraps this entry with a SecuROM VM stub; destroys the active magnetic-attract joint.
void TURRET_MagGunKillMotors(Instance* instance)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    if (data != nullptr && data->pAttractJoint != nullptr) {
        data->pAttractJoint->SetDestructionCallback(nullptr);
        if (gMultibodySystem != nullptr) {
            gMultibodySystem->DestroyJoint(data->pAttractJoint);
        }
        data->pAttractJoint = nullptr;
    }
}

// 0x00543bc0 (PDB: 0x00545bc0 / TURRET_AttractEnd)
void TURRET_AttractEnd(Instance* instance)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    if (prop->turretType == 2 && data->uTurretState == 5 && data->fReleaseTimer <= 0.0f) {
        data->fReleaseTimer = prop->fMagAttractReleaseDelay;
    }
}

// 0x00543c50 (PDB: 0x00545c50 / ?TURRET_Query@@YAIPAUInstance@@I@Z)
unsigned int TURRET_Query(Instance* instance, unsigned int query)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);

    switch (query) {
    case 0x02:
        return 0x40000000u;

    case 0x0f: {
        const Object* obj = instance->object;
        if (obj != nullptr && obj->modelList != nullptr &&
            instance->currentBaseModel < obj->numModels) {
            const Model* model = obj->modelList[instance->currentBaseModel];
            if (model != nullptr && model->numSegments > 1) {
                return 1;
            }
        }
        return 0;
    }

    case 0x1d:
        return (data->base.base.breakableState == BREAKABLESTATIC_IdleState && data->uTurretState != 1) ? 1u : 0u;

    case 0x48:
        return reinterpret_cast<unsigned int>(&prop->engageProp);

    case 0x6e:
        return (data->bEnabled && data->pUserInst == nullptr) ? 1u : 0u;

    case 0x120:
        return data->bEnabled ? 1u : 0u;

    case 0x121:
        return TURRET_MannedByPlayer(instance) ? 1u : 0u;

    case 0x122:
        return (data->uTurretState > 1) ? 1u : 0u;

    case 0x123:
        return static_cast<unsigned int>(static_cast<int>(
            (static_cast<float>(data->uPowerReserve) / static_cast<float>(prop->uPowerReserve)) * 100.0f));

    case 0x139:
        return 1;

    case 0x13a:
        return 0xa0;

    case 0x13b:
        return 0x320;

    case 0x13c:
        return 0x280;

    case 0x13d: {
        Instance* targetInst = ResolveSenseTargetInstance(data->pAttractTarget);
        if (targetInst != nullptr) {
            return static_cast<unsigned int>(targetInst->introUniqueID);
        }
        return 0;
    }

    default:
        return BREAKABLESTATIC_Query(instance, query);
    }
}

// 0x00543e70 (PDB: 0x00545e70 / TURRET_TurnByAmount)
bool TURRET_TurnByAmount(Instance* instance, float zDelta, float xDelta)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    const float oldZOffset = data->fZOffset;
    const float oldXOffset = data->fXOffset;
    float newZ = WrapAngleSigned(oldZOffset + zDelta);
    float newX = oldXOffset + xDelta;

    bool clampMinZ = false;
    bool yawMoved = true;
    const float minZRad = static_cast<float>(prop->trackingArcStart) * kDegToRadF;
    const float maxZRad = static_cast<float>(prop->trackingArcEnd) * kDegToRadF;

    if (newZ < minZRad) {
        newZ = minZRad;
        clampMinZ = true;
        if (!data->bWasMovingAngle) {
            yawMoved = false;
        }
    } else if (newZ > maxZRad) {
        newZ = maxZRad;
        clampMinZ = false;
        if (!data->bWasMovingAngle) {
            yawMoved = false;
        }
    }

    float yawSpeed = 0.0f;
    if (yawMoved || data->bWasMovingAngle) {
        yawSpeed = zDelta / s_timeScale;
    }
    data->bWasMovingAngle = yawMoved && (zDelta != 0.0f);

    bool pitchMoved = true;
    const float minXRad = static_cast<float>(prop->minxlimit) * kDegToRadF;
    const float maxXRad = static_cast<float>(prop->maxxlimit) * kDegToRadF;
    if (newX < minXRad) {
        newX = minXRad;
        if (!data->bWasMovingElevation) {
            pitchMoved = false;
        }
    } else if (newX > maxXRad) {
        newX = maxXRad;
        if (!data->bWasMovingElevation) {
            pitchMoved = false;
        }
    }

    float pitchSpeed = 0.0f;
    if (pitchMoved || data->bWasMovingElevation) {
        pitchSpeed = xDelta / s_timeScale;
    }
    data->bWasMovingElevation = pitchMoved && (xDelta != 0.0f);
    (void)clampMinZ;

    if (prop->uTurnAnim != 0xffu) {
        if (std::fabs(newZ - oldZOffset) > kEpsilonF || std::fabs(newX - oldXOffset) > kEpsilonF) {
            if (data->fTurnTimer <= 0.0f) {
                OBJ_PlayAnimLoop(instance, prop->uTurnAnim);
            }
            data->fTurnTimer = static_cast<float>(prop->turnTime);
        }
    } else if (data->bEnabled) {
        if (prop->soundAngle != nullptr) {
            gPhysicsSoundSystem.ReportInstanceMotion(&yawSpeed, prop->soundAngle);
        }
        if (prop->soundElevation != nullptr) {
            gPhysicsSoundSystem.ReportInstanceMotion(&pitchSpeed, prop->soundElevation);
        }
    }

    if (prop->iHorizPivotSegment == prop->iVertPivotSegment) {
        SetTurretSegmentEulerOffset(instance, prop->iHorizPivotSegment, newX, newZ);
    } else {
        if (prop->iHorizPivotSegment > 0) {
            SetTurretSegmentEulerOffset(instance, prop->iHorizPivotSegment, 0.0f, newZ);
        }
        if (prop->iVertPivotSegment > 0) {
            SetTurretSegmentEulerOffset(instance, prop->iVertPivotSegment, newX, 0.0f);
        }
    }

    if (yawMoved && std::fabs(oldZOffset - newZ) < kDegToRadF) {
        yawMoved = true;
    }

    data->fXOffset = newX;
    data->fZOffset = newZ;
    return yawMoved && pitchMoved;
}

// 0x00544560 (PDB: 0x00546560 / TURRET_TargetPosInRange)
bool TURRET_TargetPosInRange(Instance* instance, const cdc::Vector3* targetPos, bool useFiringRange)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    (void)useFiringRange;

    const cdc::Vector3 segPos = GetTurretSegmentWorldPos(instance, prop->iHorizPivotSegment);
    cdc::Matrix invMat;
    cdc::OrthonormalInverse3x3(&invMat, data->mInitialMat);
    const cdc::Vector3 localOffset = cdc::Mul3x3(invMat, *targetPos - segPos);

    if (localOffset.z < static_cast<float>(prop->trackingHeightBottom) ||
        localOffset.z > static_cast<float>(prop->trackingHeightTop)) {
        return false;
    }

    const float distSq = localOffset.x * localOffset.x + localOffset.y * localOffset.y + localOffset.z * localOffset.z;
    const float front = static_cast<float>(prop->trackingRangeFront);
    const float back = static_cast<float>(prop->trackingRangeBack);
    if (distSq > front * front || distSq < back * back) {
        return false;
    }

    const float angle = MATH3D_FastAtan2(&localOffset);
    const float absAngle = cdc::Limit180(angle);
    if (absAngle < static_cast<float>(prop->trackingArcStart) * kDegToRadF ||
        absAngle > static_cast<float>(prop->trackingArcEnd) * kDegToRadF) {
        return false;
    }

    return true;
}

// 0x00544730 (PDB: 0x00546730 / TURRET_TargetInRange)
bool TURRET_TargetInRange(
    Instance* instance,
    bool useFiringRange,
    float* outAbsAngleDiff,
    float* outDistToSeg,
    Instance* targetInst)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    cdc::Vector3 targetPos;
    if (targetInst != nullptr) {
        targetPos = targetInst->position;
    } else {
        targetInst = data->pTargetInst;
        targetPos = data->vTargetInstPos;
    }

    if (targetInst == nullptr) {
        return false;
    }

    if (!TURRET_TargetPosInRange(instance, &targetPos, useFiringRange)) {
        return false;
    }

    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    const cdc::Vector3 vertPos = GetTurretSegmentWorldPos(instance, prop->iVertPivotSegment);

    if (outAbsAngleDiff != nullptr) {
        cdc::Matrix invMat;
        cdc::OrthonormalInverse3x3(&invMat, data->mInitialMat);
        cdc::Vector3 delta = targetPos - vertPos;
        const cdc::Vector3 dir = delta + ToVec3(invMat.col3);
        *outAbsAngleDiff = MATH3D_ElevationAngle(&dir);
    }

    if (outDistToSeg != nullptr) {
        if (instance->matrix != nullptr && instance->oldMatrix != nullptr) {
            *outDistToSeg = (ToVec3(instance->matrix[0].col3) - ToVec3(instance->oldMatrix[0].col3)).Len3() / s_timeScale;
        } else {
            *outDistToSeg = kUnreachableDist;
        }
    }

    return true;
}

// 0x005448a0 (PDB: 0x005468a0 / TURRET_SetUser)
void TURRET_SetUser(Instance* instance, Instance* user)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);

    data->pUserInst = user;
    data->xoffset = 0.0f;
    data->zoffset = 0.0f;

    if (user == nullptr && prop->turretType == 2 && data->uTurretState == 5 && data->fReleaseTimer <= 0.0f) {
        data->fReleaseTimer = prop->fMagAttractReleaseDelay;
    }
}

// 0x00544910 (PDB: 0x00546910 / TURRET_GetBestTarget)
Instance* TURRET_GetBestTarget(Instance* instance)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    Instance* forced = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->unmannedTurretTarget));
    if (forced != nullptr) {
        return forced;
    }

    Instance* best = nullptr;
    float bestScore = 3.4028235e38f;
    for (Instance* cur = g_activeInstanceListFirst; cur != nullptr; cur = cur->next) {
        const unsigned int q1 = INSTANCE_Query(cur, 1);
        const unsigned int q0 = INSTANCE_Query(cur, 0);
        if ((q0 & 0x44000000u) != 0) {
            continue;
        }

        bool match = false;
        if ((data->uTargetTypes & 1u) != 0 && (q1 & 0x1u) != 0) {
            match = true;
        } else if ((data->uTargetTypes & 2u) != 0 && (q1 & 0x300u) != 0) {
            match = true;
        }
        if (!match) {
            continue;
        }

        float angleDiff = 0.0f;
        float distSeg = 0.0f;
        if (TURRET_TargetInRange(instance, false, &angleDiff, &distSeg, cur)) {
            const float score = angleDiff + distSeg;
            if (score <= bestScore) {
                bestScore = score;
                best = cur;
            }
        }
    }
    return best;
}

// 0x005449e0 (PDB: 0x005469e0 / TURRET_GetPosForUser)
void TURRET_GetPosForUser(Instance* instance, cdc::Vector3* outPos, cdc::Euler* outRot)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);

    cdc::Matrix invMat = data->mInitialMat;
    cdc::Matrix markerMat;
    cdc::Vector3 offset;

    if (COLLIDE_GetHMarkerTransformFromID(instance, 3, &markerMat, false) != 0) {
        cdc::Matrix markerInv;
        cdc::OrthonormalInverse3x3(&markerInv, invMat);
        offset = cdc::Mul3x3(markerInv, ToVec3(markerMat.col3) - instance->position);
    } else {
        offset = cdc::Vector3::Make(0.0f, 200.0f, 0.0f, 0.0f);
    }

    if (prop->turretType == 2) {
        *outPos = ToVec3(instance->matrix[0].col3);
    } else {
        cdc::Euler userRot;
        userRot.x = 0.0f;
        userRot.y = 0.0f;
        userRot.z = data->fZOffset;
        userRot.w = 0.0f;
        cdc::Matrix rotMat;
        rotMat.Build(userRot);
        cdc::Matrix combined;
        cdc::Mul4x4(&combined, rotMat, invMat);
        combined.SetTrans(cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f));
        *outPos = instance->position + cdc::Mul3x3(combined, offset);
    }

    if (outRot != nullptr) {
        outRot->x = 0.0f;
        outRot->y = 0.0f;
        outRot->z = data->fZOffset;
        outRot->w = 0.0f;
    }
}

// 0x00544bd0 (PDB: 0x00546bd0 / ?TURRET_MagGunJointDestroyCallback@@YAXPAXPAVJoint@@@Z)
void TURRET_MagGunJointDestroyCallback(void* clientData, Joint* joint)
{
    (void)joint;
    Instance* instance = static_cast<Instance*>(clientData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    data->pAttractJoint = nullptr;
    data->pAttractTarget = nullptr;
    if (data->uTurretState == 5) {
        data->fReleaseTimer = 0.0f;
        if (prop->turretType == 2 && data->uTurretState == 5 && data->fReleaseTimer <= 0.0f) {
            data->fReleaseTimer = prop->fMagAttractReleaseDelay;
        }
    }
}

// 0x00544c40 (PDB: 0x00546c40 / TURRET_MagGunAttractUpdatePhysics)
void TURRET_MagGunAttractUpdatePhysics(Instance* instance, Joint* joint)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);

    cdc::Vector3 desiredLocalFwd;
    if (prop->firingSegment >= 0) {
        desiredLocalFwd = ToVec3(instance->matrix[prop->firingSegment].col1) * -1.0f;
    } else {
        const cdc::Vector3 localFwd = cdc::Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
        desiredLocalFwd = cdc::RotZ(RotateX(localFwd, data->fXOffset), data->fZOffset);
    }

    cdc::Vector3 firingPos;
    INSTANCE_GetPosFromSegment(instance, static_cast<int>(prop->firingSegment), &firingPos);
    const cdc::Vector3 targetPoint = firingPos + desiredLocalFwd * prop->fMagAttractTargetDist;

    Body* body2 = joint->GetBody2();
    body2->WakeUp();

    const cdc::Vector3 bodyPos = joint->GetBody2()->GetPosition();
    const cdc::Vector3 toPoint = targetPoint - bodyPos;
    const float proj = desiredLocalFwd.x * toPoint.x + desiredLocalFwd.y * toPoint.y + desiredLocalFwd.z * toPoint.z;
    const cdc::Vector3 alongAxis = desiredLocalFwd * proj;
    cdc::Vector3 perpVec = (toPoint - alongAxis) * prop->fMagAttractTrackSpring;
    const float perpLen = perpVec.Len3();
    if (perpLen > prop->fMagAttractTrackSpeed) {
        perpVec = perpVec * (prop->fMagAttractTrackSpeed / perpLen);
    }

    cdc::Vector3 finalVel = perpVec;
    if (data->fReleaseTimer <= 0.0f) {
        cdc::Vector3 pullVel = alongAxis * prop->fMagAttractSpring;
        const float pullLen = pullVel.Len3();
        if (pullLen > prop->fMagAttractSpeed) {
            pullVel = pullVel * (prop->fMagAttractSpeed / pullLen);
        }
        finalVel = perpVec + pullVel;
    }

    joint->SetMotor(0, finalVel.x);
    joint->SetMotor(1, finalVel.y);
    joint->SetMotor(2, finalVel.z);
}

// 0x00544fa0 (PDB: 0x00546fa0 / TURRET_Turn)
bool TURRET_Turn(Instance* instance, float targetYaw, float targetPitch, bool clamp)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    const float minZOff = static_cast<float>(prop->minzoffset) * kTenthDegToRadF;
    const float maxZOff = static_cast<float>(prop->maxzoffset) * kTenthDegToRadF;
    const float minZOffVel = static_cast<float>(prop->minzoffsetvel) * kTenthDegToRadF;
    const float maxZOffVel = static_cast<float>(prop->maxzoffsetvel) * kTenthDegToRadF;
    const float minZTurn = static_cast<float>(prop->minzturnspeed) * kTenthDegToRadF;
    const float maxZTurn = static_cast<float>(prop->maxzturnspeed) * kTenthDegToRadF;

    const float minXOff = static_cast<float>(prop->minxoffset) * kTenthDegToRadF;
    const float maxXOff = static_cast<float>(prop->maxxoffset) * kTenthDegToRadF;
    const float minXOffVel = static_cast<float>(prop->minxoffsetvel) * kTenthDegToRadF;
    const float maxXOffVel = static_cast<float>(prop->maxxoffsetvel) * kTenthDegToRadF;
    const float minXTurn = static_cast<float>(prop->minxturnspeed) * kTenthDegToRadF;
    const float maxXTurn = static_cast<float>(prop->maxxturnspeed) * kTenthDegToRadF;

    float minX = clamp ? minXOff : minZOffVel;
    float maxX = clamp ? maxXOff : maxZOffVel;
    float turnX = minXTurn + ((std::min(maxX, std::max(minX, targetPitch)) - minX) / (maxX - minX)) * (maxXTurn - minXTurn);

    float minZ = minZOffVel;
    float maxZ = maxZOffVel;
    float clampedPitch = std::min(maxXOffVel, std::max(minZOffVel, targetPitch));
    float turnZ = minZTurn + ((clampedPitch - minZ) / (maxZ - minZ)) * (maxZTurn - minZTurn);
    (void)minXOff;
    (void)maxXOff;
    (void)minXOffVel;

    if (prop->averagefactor > 0.0f) {
        data->offsetTimer -= s_timeScale;
        if (data->offsetTimer <= 0.0f || data->pUserInst == s_playerInstance) {
            bool negZ = false;
            float rZ = TurretRandFloat(minZOff, maxZOff, &negZ);
            data->zoffset = data->zoffset * (1.0f - prop->averagefactor) + rZ * prop->averagefactor;

            float rX = TurretRandRange(static_cast<float>(prop->minxoffset) * kTenthDegToRadF,
                                       static_cast<float>(prop->maxxoffset) * kTenthDegToRadF);
            gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
            if ((gRndSeed & 0x10000u) != 0) {
                rX = -rX;
            }
            data->xoffset = data->xoffset * (1.0f - prop->averagefactor) + rX * prop->averagefactor;
            data->offsetTimer = static_cast<float>(prop->offsettime);
        }
    }

    float nextYaw = data->fZOffset;
    MATH3D_AngleMoveTowardf(&nextYaw, targetYaw + data->zoffset, turnZ * s_timeScale);
    nextYaw = WrapAngleSigned(nextYaw);
    const float deltaYaw = WrapAngleSigned(nextYaw - data->fZOffset);

    float nextPitch = data->fXOffset;
    MATH3D_AngleMoveTowardf(&nextPitch, targetPitch + data->xoffset, turnX * s_timeScale);
    nextPitch = WrapAngleSigned(nextPitch);
    const float deltaPitch = WrapAngleSigned(nextPitch - data->fXOffset);

    return TURRET_TurnByAmount(instance, deltaYaw, deltaPitch);
}

// 0x00545400 (PDB: 0x00547400 / TURRET_Aim)
void TURRET_Aim(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    float elev = 0.0f;
    float azimuth = 0.0f;
    float dist = 0.0f;
    if (TURRET_TargetInRange(instance, false, &elev, &dist, nullptr)) {
        TURRET_Turn(instance, elev, azimuth, true);
    } else if (prop->averagefactor > 0.0f) {
        data->offsetTimer = static_cast<float>(prop->offsettime);
        data->zoffset = static_cast<float>(prop->maxzoffset) * kTenthDegToRadF;
        data->xoffset = static_cast<float>(prop->maxxoffset) * kTenthDegToRadF;
    }
}

// 0x005454c0 (PDB: 0x005474c0 / TURRET_UpdateUser)
void TURRET_UpdateUser(Instance* instance)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    if (data->pUserInst != nullptr && data->pUserInst->instanceID == 0) {
        data->pUserInst = nullptr;
    }

    if (data->pUserInst == nullptr || data->pUserInst != s_playerInstance) {
        return;
    }

    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    cdc::Vector3 firingOrigin;
    cdc::Vector3 firingDir;
    GetFiringOriginAndDir(instance, prop, data, &firingOrigin, &firingDir);

    const float probeDist = -static_cast<float>(prop->firingRangeBack);
    const cdc::Vector3 rayEnd = firingOrigin + firingDir * probeDist;

    PCollideInfo cinfo;
    std::memset(&cinfo, 0, sizeof(cinfo));
    cinfo.startPoint = firingOrigin;
    cinfo.endPoint = rayEnd;
    cinfo.collideType = 0x17;
    cinfo.instance = instance;

    const unsigned int flags = (prop->turretType != 0) ? 0x45ac1983u : 0x472c19a3u;
    MULTIBODY_LegacyLineProbe(flags, &cinfo, instance);

    gPlayer->lastBulletHitPos = cinfo.endPoint;
}

// 0x00545660 (PDB: 0x00547660 / TURRET_MagGunCreateMotors)
void TURRET_MagGunCreateMotors(Instance* instance)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    if (data->pAttractJoint != nullptr) {
        gMultibodySystem->DestroyJoint(data->pAttractJoint);
        data->pAttractJoint = nullptr;
    }

    Joint* joint = gMultibodySystem->CreateJoint();
    data->pAttractJoint = joint;
    if (joint == nullptr) {
        return;
    }

    cdc::Vector3 segWorldPos;
    INSTANCE_GetPosFromSegment(instance, static_cast<int>(prop->firingSegment), &segWorldPos);

    Instance* targetInst = ResolveSenseTargetInstance(data->pAttractTarget);
    INSTANCE_QueryArg = static_cast<unsigned int>(data->pAttractTarget->targetId);
    Instance* subInst = reinterpret_cast<Instance*>(INSTANCE_Query(targetInst, 0x13e));
    if (subInst != nullptr && subInst->body != nullptr) {
        targetInst = subInst;
    }

    targetInst->body->WakeUp();

    cdc::Vector3 worldComOffset = cdc::Mul3x3(*targetInst->matrix, targetInst->centerOfMass);
    cdc::Vector3 anchorWorld = targetInst->position + worldComOffset;

    joint->SetPointMotor(nullptr, targetInst->body, anchorWorld, anchorWorld);
    joint->SetCollideConnected(true);

    for (int axis = 0; axis < 3; ++axis) {
        joint->EnableMotor(axis, true);
        joint->SetMotor(axis, 0.0f);
        joint->SetMotorMaxForce(axis, prop->fMagAttractForce);
    }

    joint->SetDestructionCallback(&TURRET_MagGunJointDestroyCallback);
    joint->SetClientData(instance);
}

// 0x00545820 (PDB: 0x00547820 / TURRET_MagGunRepelPhysics)
void TURRET_MagGunRepelPhysics(Instance* instance, cdc::Handle<SenseTarget>* targetHandle, Instance* targetInst)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    INSTANCE_QueryArg = (*reinterpret_cast<const uint32_t*>(&(*targetHandle).data->ptr->targetId));
    Instance* subInst = reinterpret_cast<Instance*>(INSTANCE_Query(targetInst, 0x13e));
    if (subInst != nullptr) {
        targetInst = subInst;
    }

    cdc::Vector3 dir;
    if (prop->firingSegment >= 0) {
        dir = ToVec3(instance->matrix[prop->firingSegment].col1) * -1.0f;
    } else {
        const cdc::Vector3 localFwd = cdc::Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
        dir = cdc::RotZ(RotateX(localFwd, data->fXOffset), data->fZOffset);
    }

    cdc::Vector3 segPos;
    INSTANCE_GetPosFromSegment(instance, static_cast<int>(prop->firingSegment), &segPos);
    const cdc::Vector3 targetCenter =
        targetInst->position + cdc::Mul3x3(*targetInst->matrix, targetInst->centerOfMass);
    const cdc::Vector3 desiredPoint = segPos + dir * prop->fMagAttractTargetDist;
    cdc::Vector3 pushDir = targetCenter - desiredPoint;
    if (!pushDir.IsZero3()) {
        pushDir.Normalize3();
    }

    const float dx = targetCenter.x - instance->position.x;
    const float dy = targetCenter.y - instance->position.y;
    const float xyDist = std::sqrt(dx * dx + dy * dy);

    bool useHighStrength = false;
    float impulseStrength = prop->fMagRepelStrength;
    if (xyDist <= kRepelHighRadius) {
        impulseStrength = prop->fMagRepelHightStrength;
        useHighStrength = true;
    }

    const cdc::Vector3 impulse = pushDir * impulseStrength;
    MULTIBODY_ApplyExternalForces(9, targetInst, instance, &targetCenter, nullptr, &impulse, nullptr);

    SenseTarget* incomingPtr = targetHandle->data != nullptr ? targetHandle->data->ptr : nullptr;
    if (incomingPtr == nullptr) {
        return;
    }

    SRepelTarget* freeSlot = nullptr;
    for (int i = 0; i < 4; ++i) {
        SRepelTarget& slot = data->RepelList[i];
        SenseTarget* slotPtr = (slot.m_hTarget.data != nullptr) ? slot.m_hTarget.data->ptr : nullptr;
        if (slotPtr == incomingPtr) {
            slot.fTimer = prop->fMagRepelAntigravTime;
            return;
        }
        if (freeSlot == nullptr && slotPtr == nullptr) {
            freeSlot = &slot;
        } else if (slotPtr != nullptr && (freeSlot == nullptr || slot.fTimer < freeSlot->fTimer)) {
            freeSlot = &slot;
        }
    }

    if (freeSlot != nullptr) {
        ReleaseSenseHandle(&freeSlot->m_hTarget, &g_senseHandleFreeList);
        freeSlot->m_hTarget.data = targetHandle->data;
        if (targetHandle->data != nullptr) {
            ++targetHandle->data->refCount;
        }
        freeSlot->fTimer = useHighStrength ? prop->fMagRepelHighAntigravTime : prop->fMagRepelAntigravTime;
    }
}

// 0x00545b70 (PDB: 0x00547b70 / TURRET_MagGunRepel)
// Retail wraps this entry with a SecuROM VM stub; locates the best repel target and applies repel physics.
void TURRET_MagGunRepel(Instance* instance)
{
    if (instance == nullptr || instance->extraData == nullptr || gSenseManager == nullptr) {
        return;
    }
    SenseTarget* target = gSenseManager->GetBestTarget(5);
    if (target != nullptr) {
        Instance* targetInst = ResolveSenseTargetInstance(target);
        if (targetInst != nullptr) {
            cdc::HandleData<SenseTarget> tempData { target, 1 };
            cdc::Handle<SenseTarget> tempHandle { &tempData };
            TURRET_MagGunRepelPhysics(instance, &tempHandle, targetInst);
        }
    }
}

// 0x00545c50 (PDB: 0x00547c50 / TURRET_Fire)
void TURRET_Fire(Instance* instance)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    if (prop->uFireAnim != 0xffu) {
        OBJ_PlayAnimOnce(instance, prop->uFireAnim);
    }

    if (prop->turretType == 2) {
        TURRET_MagGunRepel(instance);
        return;
    }

    cdc::Vector3 firingOrigin;
    cdc::Vector3 firingDir;
    GetFiringOriginAndDir(instance, prop, data, &firingOrigin, &firingDir);

    if (prop->projectileObject != 0) {
        CHUCKABLE_FireProjectile(
            data->pUserInst,
            instance,
            &firingOrigin,
            static_cast<int>(prop->firingSegment),
            static_cast<int>(prop->projectileObject),
            static_cast<float>(prop->projectileSpeed),
            prop->projectileGravity,
            2,
            static_cast<int>(prop->projectileSplashRad),
            static_cast<int>(prop->throwEnergy),
            static_cast<int>(prop->throwAngle),
            static_cast<float>(prop->projectileDamage),
            0,
            false,
            0.0f,
            nullptr,
            prop->projectileTrackingAccl,
            -1,
            -1,
            -1,
            false);
    } else {
        const float probeDist = -static_cast<float>(prop->firingRangeBack);
        const cdc::Vector3 rayEnd = firingOrigin + firingDir * probeDist;

        PCollideInfo cinfo;
        std::memset(&cinfo, 0, sizeof(cinfo));
        cinfo.startPoint = firingOrigin;
        cinfo.endPoint = rayEnd;
        cinfo.collideType = 0x17;
        cinfo.instance = instance;

        MULTIBODY_LegacyLineProbe(0x472c19a3u, &cinfo, instance);

        if (cinfo.inst != nullptr) {
            BaseInstance* targetBase = cinfo.inst;
            Instance* ownerInst = ((targetBase->iflags & 0x400000u) != 0)
                ? targetBase->owner
                : static_cast<Instance*>(targetBase);
            Instance* attachedInst = ((targetBase->iflags & 0x400000u) != 0)
                ? static_cast<Instance*>(targetBase)
                : nullptr;

            if (cinfo.type == 1 || cinfo.type == 5 || cinfo.type == 10) {
                uint8_t hitMat = 0xffu;
                if (cinfo.prim != nullptr) {
                    const uint8_t* primPtr = static_cast<const uint8_t*>(cinfo.prim);
                    if (cinfo.type == 1) {
                        hitMat = primPtr[3];
                    } else if (cinfo.type == 5) {
                        hitMat = primPtr[0x33];
                    }
                }

                if (prop->turretType == 1) {
                    const int hitMsg = SetMonsterHitData(
                        instance,
                        nullptr,
                        nullptr,
                        0.0f,
                        0,
                        0,
                        0,
                        -1,
                        5,
                        0,
                        -1,
                        0,
                        &cinfo.endPoint,
                        attachedInst,
                        static_cast<signed char>(hitMat),
                        0,
                        DamageCategory_Unknown,
                        nullptr,
                        false);
                    INSTANCE_Post(ownerInst, 0x1000000, hitMsg);
                } else if (prop->projectileDamage > 0) {
                    const int hitMsg = SetMonsterHitData(
                        instance,
                        nullptr,
                        nullptr,
                        static_cast<float>(prop->projectileDamage),
                        0,
                        0,
                        0,
                        -1,
                        0,
                        0,
                        -1,
                        0,
                        &cinfo.endPoint,
                        attachedInst,
                        static_cast<signed char>(hitMat),
                        0,
                        DamageCategory_Unknown,
                        nullptr,
                        false);
                    INSTANCE_Post(ownerInst, 0x1000000, hitMsg);
                }
            }

            if (prop->throwEnergy != 0) {
                cdc::Vector3 impulseDir = cinfo.endPoint - firingOrigin;
                if (!impulseDir.IsZero3()) {
                    impulseDir.Normalize3();
                }
                impulseDir *= static_cast<float>(prop->throwEnergy);
                MULTIBODY_ApplyExternalForces(
                    7,
                    instance,
                    data->pUserInst,
                    &cinfo.endPoint,
                    &impulseDir,
                    nullptr,
                    nullptr);
            }
        }

        if (prop->turretType == 0) {
            if (g_turretFlashObject != nullptr) {
                Instance* flashInst = INSTANCE_BirthObject(instance, g_turretFlashObject, 0, 1);
                if (flashInst != nullptr) {
                    flashInst->position = firingOrigin;
                    G2EmulationInstanceSetAnimation(flashInst, 0, 2, 0, 0);
                }
            }
            COLLIDE_SetDynamicWorldPosMarker(instance, data->hmarkerID, firingOrigin);
        }
    }

    data->fFireTimer = static_cast<float>(prop->iFiringPauseTime);

    if (data->pUserInst != nullptr && data->pUserInst == s_playerInstance) {
        cdc::Vector3 alertPos = s_playerInstance->position;
        cdc::Vector3 sensePos = s_playerInstance->position;
        sensePos.z += 300.0f;
        const int alarmMsg = SetMonsterAlarmData(
            nullptr,
            instance,
            s_playerInstance,
            &sensePos,
            &alertPos,
            2,
            nullptr);
        ENEMY_BroadcastAlarm(nullptr, 0x1000011, alarmMsg);
    }
}

// 0x005460c0 (PDB: 0x005480c0 / TURRET_SetState)
void TURRET_SetState(Instance* instance, uint8_t newState)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    const uint8_t prevState = data->uTurretState;
    data->uTurretState = newState;

    switch (newState) {
    case 0:
        OBJ_PlayAnimLoop(instance, 0);
        if (prevState == 5) {
            if (gSenseManager != nullptr) {
                gSenseManager->DeactivateRuleSet(5);
            }
            TURRET_MagGunKillMotors(instance);
            if (data->pAttractTarget != nullptr) {
                Instance* attractInst = ResolveSenseTargetInstance(data->pAttractTarget);
                if (attractInst != nullptr && INSTANCE_Query(attractInst, 0x126) != 0) {
                    INSTANCE_Post(attractInst, 0x800116, 0);
                }
            }
            data->pAttractTarget = nullptr;
        }
        break;

    case 1:
        break;

    case 2:
        if (prevState == 5) {
            if (gSenseManager != nullptr) {
                gSenseManager->DeactivateRuleSet(5);
            }
            TURRET_MagGunKillMotors(instance);
            data->pAttractTarget = nullptr;
        }
        if (prop->uPowerUpAnim != 0xffu) {
            OBJ_PlayAnimOnce(instance, prop->uPowerUpAnim);
        }
        if (prop->iPowerUpTime > 0) {
            data->fStateTimer = static_cast<float>(prop->iPowerUpTime);
        } else {
            data->uTurretState = 3;
            data->fFireTimer = 0.0f;
        }
        break;

    case 3:
        data->fFireTimer = 0.0f;
        break;

    case 4:
        if (prop->uPowerDownAnim != 0xffu) {
            OBJ_PlayAnimOnce(instance, prop->uPowerDownAnim);
        }
        if (prop->iPowerDownTime > 0) {
            data->fStateTimer = static_cast<float>(prop->iPowerDownTime);
        } else {
            TURRET_SetState(instance, 0);
        }
        break;

    case 5: {
        if (gSenseManager != nullptr) {
            gSenseManager->ActivateRuleSet(5);
            data->pAttractTarget = gSenseManager->GetBestTarget(5);
        } else {
            data->pAttractTarget = nullptr;
        }
        data->fReleaseTimer = 0.0f;
        OBJ_PlayAnimLoop(instance, prop->uAttractAnim);
        if (data->pAttractTarget != nullptr) {
            Instance* attractInst = ResolveSenseTargetInstance(data->pAttractTarget);
            if (attractInst == nullptr) {
                if (gSenseManager != nullptr) {
                    gSenseManager->DeactivateRuleSet(5);
                }
                data->pAttractTarget = nullptr;
            } else if (INSTANCE_Query(attractInst, 0x126) != 0) {
                struct AttractStartData {
                    Instance* turret;
                };
                AttractStartData startData { instance };
                INSTANCE_Post(attractInst, 0x800114, reinterpret_cast<int>(&startData));
            } else {
                TURRET_MagGunCreateMotors(instance);
            }
        }
        break;
    }

    default:
        break;
    }
}

// 0x00546300 (PDB: 0x00548300 / TURRET_AIFiringStateProcess)
void TURRET_AIFiringStateProcess(Instance* instance)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);

    if (!data->bUnmannedTurretFires) {
        if (data->uTurretState == 2 || data->uTurretState == 3) {
            TURRET_SetState(instance, 4);
        }
        return;
    }

    if (data->pTargetInst == nullptr) {
        if (data->uTurretState == 2 || data->uTurretState == 3) {
            TURRET_SetState(instance, 4);
        }
        return;
    }

    if (!TURRET_TargetInRange(instance, false, nullptr, nullptr, nullptr) ||
        static_cast<float>(data->base.base.currentHitPoints) <= 0.0f) {
        if (data->uTurretState == 2 || data->uTurretState == 3) {
            TURRET_SetState(instance, 4);
        }
        return;
    }

    cdc::Matrix invMat;
    cdc::OrthonormalInverse3x3(&invMat, data->mInitialMat);
    const cdc::Vector3 localOffset = cdc::Mul3x3(invMat, data->vTargetInstPos - instance->position);

    if (localOffset.z < static_cast<float>(prop->firingHeightBottom) ||
        localOffset.z > static_cast<float>(prop->firingHeightTop)) {
        if (data->uTurretState == 2 || data->uTurretState == 3) {
            TURRET_SetState(instance, 4);
        }
        return;
    }

    const float distSq = cdc::Dot3(localOffset, localOffset);
    const float fireFront = static_cast<float>(prop->firingRangeFront);
    const float fireBack = static_cast<float>(prop->firingRangeBack);
    if (distSq < fireFront * fireFront || distSq > fireBack * fireBack) {
        if (data->uTurretState == 2 || data->uTurretState == 3) {
            TURRET_SetState(instance, 4);
        }
        return;
    }

    const float absAngle = cdc::Limit180(MATH3D_FastAtan2(&localOffset) - data->fZOffset);
    if (absAngle < static_cast<float>(prop->firingArcStart) * kDegToRadF ||
        absAngle > static_cast<float>(prop->firingArcEnd) * kDegToRadF) {
        if (data->uTurretState == 2 || data->uTurretState == 3) {
            TURRET_SetState(instance, 4);
        }
        return;
    }

    if (TURRET_ReadyToFire(instance)) {
        TURRET_SetState(instance, 2);
    }
}

// 0x00546530 (PDB: 0x00548530 / TURRET_MagGunAttractUpdate)
void TURRET_MagGunAttractUpdate(Instance* instance)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);

    if (data->uPowerReserve != 0) {
        if (data->pAttractJoint != nullptr) {
            TURRET_MagGunAttractUpdatePhysics(instance, data->pAttractJoint);
            Instance* targetInst = ResolveSenseTargetInstance(data->pAttractTarget);
            if (targetInst != nullptr) {
                INSTANCE_Post(targetInst, 0x800115, 0);
            }
        } else if (data->pAttractTarget != nullptr) {
            Instance* targetInst = ResolveSenseTargetInstance(data->pAttractTarget);
            struct AttractUpdateData {
                Instance* turret;
                float zAngle;
            };
            AttractUpdateData updateData { instance, data->fZOffset + data->fInitialZRot };
            INSTANCE_Post(targetInst, 0x800115, reinterpret_cast<int>(&updateData));
        }

        if (data->uPowerReserve < prop->uPowerMagAttractDrain) {
            data->uPowerReserve = 0;
        } else {
            data->uPowerReserve = static_cast<uint16_t>(data->uPowerReserve - prop->uPowerMagAttractDrain);
        }
        if (data->uPowerReserve == 0) {
            TURRET_AttractEnd(instance);
            TURRET_MagGunKillMotors(instance);
        }
    }

    if (data->fReleaseTimer > 0.0f) {
        data->fReleaseTimer -= s_timeScale;
        if (data->fReleaseTimer <= 0.0f) {
            TURRET_SetState(instance, 0);
        }
    }
}

// 0x00546670 (PDB: 0x00548670 / TURRET_FireStart)
void TURRET_FireStart(Instance* instance)
{
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    if (!data->bEnabled || data->uPowerReserve == 0) {
        return;
    }
    if ((data->uTurretState == 5 && data->fReleaseTimer <= 0.0f) || data->uTurretState == 0) {
        TURRET_SetState(instance, 2);
    }
}

// 0x005466c0 (PDB: 0x005486c0 / TURRET_FireEnd)
// Retail wraps this entry with a SecuROM VM stub; ends active firing states.
void TURRET_FireEnd(Instance* instance)
{
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    if (data->uTurretState == 2 || data->uTurretState == 3) {
        TURRET_SetState(instance, 4);
    }
}

// 0x005466f0 (PDB: 0x005486f0 / TURRET_AttractStart)
// Retail wraps this entry with a SecuROM VM stub; starts magnetic attract mode if enabled and powered.
void TURRET_AttractStart(Instance* instance)
{
    const TurretData* data = static_cast<const TurretData*>(instance->extraData);
    if (!data->bEnabled || data->uPowerReserve == 0) {
        return;
    }
    if (data->uTurretState == 0) {
        TURRET_SetState(instance, 5);
    }
}

// 0x00546720 (PDB: 0x00548720 / TURRET_Enable)
// Retail wraps this entry with a SecuROM VM stub; enables the turret and unfreezes RAD if needed.
void TURRET_Enable(Instance* instance)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    if (!data->bEnabled) {
        data->bEnabled = true;
    }
}

// 0x00546750 (PDB: 0x00548750 / TURRET_ProcessStates)
void TURRET_ProcessStates(Instance* instance)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    if (data->base.base.breakableState != BREAKABLESTATIC_IdleState || data->uTurretState == 1) {
        return;
    }

    if (data->fStateTimer > 0.0f) {
        data->fStateTimer -= s_timeScale;
    }

    if ((data->pUserInst != nullptr && data->pUserInst != s_playerInstance) || (prop->flags & 4u) != 0) {
        TURRET_Aim(instance, nullptr);
    }

    switch (data->uTurretState) {
    case 0:
        if ((prop->flags & 4u) != 0) {
            TURRET_AIFiringStateProcess(instance);
        }
        break;

    case 1:
        break;

    case 2:
        if (data->fStateTimer <= 0.0f) {
            if (prop->turretType == 2) {
                TURRET_Fire(instance);
                TURRET_SetState(instance, 4);
            } else {
                TURRET_SetState(instance, 3);
            }
        }
        break;

    case 3:
        data->fFireTimer -= s_timeScale;
        if (data->fFireTimer <= 0.0f) {
            TURRET_Fire(instance);
        }
        if ((prop->flags & 4u) != 0) {
            TURRET_AIFiringStateProcess(instance);
        } else if (data->pUserInst == nullptr && prop->turretType != 1) {
            TURRET_SetState(instance, 4);
        }
        break;

    case 4:
        if (data->fStateTimer <= 0.0f) {
            TURRET_SetState(instance, 0);
        }
        break;

    case 5:
        TURRET_MagGunAttractUpdate(instance);
        break;

    default:
        break;
    }
}

// 0x005468e0 (PDB: 0x005488e0 / ?TURRET_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void TURRET_Process(Instance* instance, GameTracker* gameTracker)
{
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);

    if (prop->alarmEventVariable != 0 && g_eventVariables != nullptr) {
        if (g_eventVariables[prop->alarmEventVariable] != 0) {
            if (!data->bEnabled) {
                TURRET_Enable(instance);
            }
        } else if (data->bEnabled && data->pTargetInst == nullptr) {
            data->bEnabled = false;
        }
    }

    BREAKABLESTATIC_Process(instance, gameTracker);

    if (!data->bEnabled) {
        TURRET_UpdateUser(instance);
        OBJ_ProcessRAD(instance);
        return;
    }

    if (data->pUserInst != nullptr && data->pUserInst != s_playerInstance) {
        TURRET_UpdateTurnAnimTimer(instance, gameTracker);
        data->pTargetInst = reinterpret_cast<Instance*>(INSTANCE_Query(data->pUserInst, 0x53));
        if (data->pTargetInst != nullptr) {
            const void* vTarget = reinterpret_cast<const void*>(INSTANCE_Query(data->pUserInst, 0x140));
            if (vTarget != nullptr) {
                const float* f = static_cast<const float*>(vTarget);
                data->vTargetInstPos = cdc::Vector3::Make(f[0], f[1], f[2], 0.0f);
            } else {
                data->vTargetInstPos = data->pTargetInst->position;
            }
        }
    } else if ((prop->flags & 4u) != 0) {
        TURRET_UpdateTurnAnimTimer(instance, gameTracker);
        data->pTargetInst = TURRET_GetBestTarget(instance);
        if (data->pTargetInst != nullptr) {
            void* matPtr = reinterpret_cast<void*>(INSTANCE_Query(data->pTargetInst, 0x0b));
            if (matPtr != nullptr) {
                const cdc::Matrix* targetMat = static_cast<const cdc::Matrix*>(matPtr);
                data->vTargetInstPos = ToVec3(targetMat->col3);
                data->vTargetInstPos.z -= 50.0f;
            } else {
                data->vTargetInstPos = data->pTargetInst->position;
            }
            const void* targetVec = reinterpret_cast<const void*>(INSTANCE_QueryEx(data->pTargetInst, 0xcf, 0));
            if (targetVec != nullptr) {
                data->vTargetInstPos = *static_cast<const cdc::Vector3*>(targetVec);
            }
        }
    } else if ((data->pTargetInst == nullptr || data->uPowerReserve == 0) &&
               prop->turretType != 1 &&
               std::fabs(data->fXOffset) > kEpsilonF) {
        TURRET_Turn(instance, data->fZOffset, 0.0f, false);
    }

    if (data->pUserInst != nullptr && data->pUserInst == s_playerInstance && prop->turretType == 2) {
        cdc::Vector3 firingOrigin;
        cdc::Vector3 firingDir;
        GetFiringOriginAndDir(instance, prop, data, &firingOrigin, &firingDir);
        gSenseManager->SetOrigin(5, firingOrigin, firingDir);

        for (int i = 0; i < 4; ++i) {
            SRepelTarget& slot = data->RepelList[i];
            if (slot.m_hTarget.data == nullptr || slot.m_hTarget.data->ptr == nullptr) {
                slot.fTimer = 0.0f;
                continue;
            }

            slot.fTimer -= s_timeScale;
            SenseTarget* curSense = slot.m_hTarget.data->ptr;
            if (slot.fTimer > 0.0f && curSense != data->pAttractTarget) {
                Instance* targetInst = ResolveSenseTargetInstance(curSense);
                if (targetInst == nullptr) {
                    slot.fTimer = 0.0f;
                    ReleaseSenseHandle(&slot.m_hTarget, &g_senseHandleFreeList);
                } else {
                    INSTANCE_QueryArg = static_cast<unsigned int>(curSense->targetId);
                    Instance* subInst = reinterpret_cast<Instance*>(INSTANCE_Query(targetInst, 0x13e));
                    if (subInst != nullptr && subInst->body != nullptr) {
                        targetInst = subInst;
                    }
                    const cdc::Vector3 comWorld =
                        targetInst->position + cdc::Mul3x3(*targetInst->matrix, targetInst->centerOfMass);
                    const float upForce = targetInst->body->GetMass() * prop->fMagRepelAntigravStrength * kAntigravScale;
                    const cdc::Vector3 force = cdc::Vector3::Make(0.0f, 0.0f, upForce, 0.0f);
                    MULTIBODY_ApplyExternalForces(9, targetInst, instance, &comWorld, nullptr, &force, nullptr);
                }
            } else {
                slot.fTimer = 0.0f;
                ReleaseSenseHandle(&slot.m_hTarget, &g_senseHandleFreeList);
            }
        }
    }

    TURRET_ProcessStates(instance);

    if (instance->matrix != nullptr) {
        data->mInitialMat = *instance->matrix;
    } else {
        data->mInitialMat.Build_XYZOrder(instance->rotation);
        data->mInitialMat.SetTrans(instance->position);
    }

    const cdc::Vector3 fwdNegY = ToVec3(data->mInitialMat.col1) * -1.0f;
    if (!fwdNegY.IsZero3()) {
        data->fInitialZRot = MATH3D_FastAtan2(&fwdNegY);
    } else {
        data->fInitialZRot = instance->rotation.z;
    }

    cdc::Vector3 userPos;
    TURRET_GetPosForUser(instance, &userPos, nullptr);
    ENEMY_MoveStationaryGunInTracker(instance, &userPos);

    TURRET_UpdateUser(instance);
    OBJ_ProcessRAD(instance);
}

// 0x00546de0 (PDB: 0x00548de0 / ?TURRET_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* TURRET_MessageHandler(Instance* instance, Message* message)
{
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    TurretData* data = static_cast<TurretData*>(instance->extraData);

    switch (message->ID) {
    case 0x40084:
        OBJ_SetRADDisplayMode(instance, message->Data != 0);
        return nullptr;

    case 0x100007: {
        const BreakableStaticSaveData* saveData =
            *reinterpret_cast<const BreakableStaticSaveData* const*>(message->Data + 4);
        if (saveData->breakableState == BREAKABLESTATIC_BrokenSaveDataState) {
            TURRET_SetState(instance, 1);
        }
        return BREAKABLESTATIC_MessageHandler(instance, message);
    }

    case 0x200007:
        return nullptr;

    case 0x800053: {
        if ((data->base.base.state.mode & 0x2000u) == 0 && BREAKABLESTATIC_IsActivated(&data->base.base)) {
            uint8_t hitCopy[0x60];
            std::memcpy(hitCopy, reinterpret_cast<const void*>(message->Data), sizeof(hitCopy));
            *reinterpret_cast<float*>(hitCopy + 0x40) = static_cast<float>(prop->bodyThrowEnergy);
            *reinterpret_cast<int*>(hitCopy + 0x4c) = 0x29a;
            INSTANCE_Post(instance, 0x1000000, reinterpret_cast<int>(hitCopy));
        }
        return nullptr;
    }

    case 0x800110:
        if (message->Data != 0) {
            TURRET_Enable(instance);
        } else {
            data->bEnabled = false;
        }
        return nullptr;

    case 0x800111: {
        const uint8_t wantBit = static_cast<uint8_t>(message->Data & 1);
        if ((data->uTargetTypes & 1u) != wantBit) {
            data->uTargetTypes ^= 1u;
        }
        return nullptr;
    }

    case 0x800112: {
        const uint8_t wantBit = static_cast<uint8_t>(message->Data & 2);
        if ((data->uTargetTypes & 2u) != wantBit) {
            data->uTargetTypes ^= 2u;
        }
        return nullptr;
    }

    case 0x800117:
        INSTANCE_SetHandle(&data->unmannedTurretTarget, reinterpret_cast<BaseInstance*>(message->Data));
        return nullptr;

    case 0x800118:
        data->bUnmannedTurretFires = (message->Data == 1);
        return nullptr;

    case 0x800150:
        if (message->Data > -1 && message->Data < 7) {
            instance->iflags3 |= (1u << message->Data);
        }
        return nullptr;

    case 0x800151:
        if (message->Data > -1 && message->Data < 7) {
            instance->iflags3 &= ~(1u << message->Data);
        }
        return nullptr;

    case 0x800152:
        instance->iflags3 &= ~0x01fc0000u;
        return nullptr;

    case 0x1000000:
        return nullptr;

    default:
        return BREAKABLESTATIC_MessageHandler(instance, message);
    }
}

// 0x00547050 (PDB: 0x00549050 / ?TURRET_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void TURRET_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    if ((instance->iflags & 0x20000u) != 0) {
        const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
        TurretData* data = static_cast<TurretData*>(instance->extraData);

        Instance* projChild = INSTANCE_GetChildObjectInstance(
            instance,
            static_cast<int>(prop->firingSegment),
            static_cast<int>(prop->projectileObject));
        if (projChild != nullptr) {
            projChild->iflags |= 0x20u;
        }

        if (instance->animComponent != nullptr && instance->animComponent->mAnimProcessor != nullptr) {
            if (prop->iHorizPivotSegment > 0) {
                instance->animComponent->mAnimProcessor->DetachControllerFromSeg(
                    static_cast<int>(prop->iHorizPivotSegment), 10);
            }
            if (prop->iVertPivotSegment > 0 && prop->iVertPivotSegment != prop->iHorizPivotSegment) {
                instance->animComponent->mAnimProcessor->DetachControllerFromSeg(
                    static_cast<int>(prop->iVertPivotSegment), 10);
            }
        }

        if (data->pAttractJoint != nullptr) {
            gMultibodySystem->DestroyJoint(data->pAttractJoint);
            data->pAttractJoint = nullptr;
        }

        ENEMY_RemoveStationaryGunFromTracker(instance);
        ENEMY_RemoveFromInstanceTracker(instance);
        return;
    }

    cdc::Alloc::Init();
    void* rawMem = cdc::Alloc::Default()->Alloc(sizeof(TurretData), cdc::kMemTagDefault);
    std::memset(rawMem, 0, sizeof(TurretData));
    TurretData* data = static_cast<TurretData*>(rawMem);
    instance->extraData = data;

    BREAKABLESTATIC_CommonInit(instance, &data->base);
    OBJ_SwitchState(instance, &TURRET_MessageHandler, 0);

    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    if (instance->animComponent != nullptr && instance->animComponent->mAnimProcessor != nullptr) {
        if (prop->iHorizPivotSegment > 0) {
            instance->animComponent->mAnimProcessor->AttachControllerToSeg(
                static_cast<int>(prop->iHorizPivotSegment), 10);
            instance->animComponent->mAnimProcessor->EnableController(
                static_cast<int>(prop->iHorizPivotSegment), 10);
        }
        if (prop->iVertPivotSegment > 0 && prop->iVertPivotSegment != prop->iHorizPivotSegment) {
            instance->animComponent->mAnimProcessor->AttachControllerToSeg(
                static_cast<int>(prop->iVertPivotSegment), 10);
            instance->animComponent->mAnimProcessor->EnableController(
                static_cast<int>(prop->iVertPivotSegment), 10);
        }
    }

    data->uPowerReserve = prop->uPowerReserve;
    data->pTargetInst = nullptr;
    data->fZOffset = 0.0f;
    data->fXOffset = 0.0f;
    data->pUserInst = nullptr;

    if (instance->introData == nullptr) {
        if (prop->turretType == 1) {
            TURRET_SetState(instance, 2);
        }
        data->bEnabled = true;
    }

    if ((prop->flags & 1u) != 0) {
        data->uTargetTypes |= 1u;
    }
    if ((prop->flags & 2u) != 0) {
        data->uTargetTypes |= 2u;
    }

    if (prop->projectileObject == 0) {
        data->hmarkerID = COLLIDE_InsertDynamicWorldPosMarker(instance, instance->position);
    } else {
        data->hmarkerID = 0;
    }

    cdc::Vector3 userPos;
    TURRET_GetPosForUser(instance, &userPos, nullptr);
    ENEMY_AddStationaryGunToTracker(instance, &userPos);
    OBJ_InitRADData(instance);
    INSTANCE_SetHandle(&data->unmannedTurretTarget, nullptr);
    data->bUnmannedTurretFires = true;
}

// 0x005472a0 (PDB: 0x005492a0 / ?TURRET_ProcessIntroData@@YAXPAUInstance@@PAUGenericIntroData@@@Z)
void TURRET_ProcessIntroData(Instance* instance, GenericIntroData* introData)
{
    GENERIC_ProcessIntroData(instance, introData);
    if (instance->introData->type != 0x12) {
        return;
    }

    const uint32_t* introWords = reinterpret_cast<const uint32_t*>(introData);
    const float zDelta = *reinterpret_cast<const float*>(&introWords[0x18 / sizeof(uint32_t)]);
    const float xDelta = *reinterpret_cast<const float*>(&introWords[0x1c / sizeof(uint32_t)]);
    TURRET_TurnByAmount(instance, zDelta, xDelta);

    const int startEnabled = static_cast<int>(introWords[0x20 / sizeof(uint32_t)]);
    TurretData* data = static_cast<TurretData*>(instance->extraData);
    const TurretProp* prop = static_cast<const TurretProp*>(instance->data);
    if (startEnabled < 0) {
        data->bEnabled = false;
        return;
    }

    if (prop->turretType == 1) {
        TURRET_SetState(instance, 2);
    }
    data->bEnabled = true;
}
