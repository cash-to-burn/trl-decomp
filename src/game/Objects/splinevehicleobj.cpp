#include "game/Objects/splinevehicleobj.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/LineProbe.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Physics/CharacterProxy.h"
#include "game/Physics/MultibodyClient.h"
#include "game/camera/camera.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/spline.h"
#include "game/state.h"

#include <cfloat>
#include <cmath>
#include <cstring>
#include <new>

namespace cdc {

struct Random {
    uint32_t m_index;
    uint32_t m_count;
    uint32_t m_state[624];

    // 0x005dbab0 (PDB: 0x005de500 / ?Next@Random@cdc@@QAEIXZ)
    uint32_t Next();

    static Random s_instance; // 0x00f18348
};

} // namespace cdc

// PDB: VehicleSound (TI: 0x7404, size: 0x90)
class alignas(16) VehicleSound {
public:
    uint8_t m_storage[0x90];

    // 0x005cad50 (PDB: 0x005cd830)
    VehicleSound(LayeredSound* sound, const char* name);

    // 0x005caff0 (PDB: 0x005cd830 / ?Stop@VehicleSound@@QAEXXZ, ??1VehicleSound@@QAE@XZ)
    ~VehicleSound();
    void Stop();

    // 0x005cb010 (PDB: 0x005cd850 / ?SetInputs@VehicleSound@@QAEXABUVehicleSoundReport@@@Z)
    void SetInputs(const VehicleSoundReport& report);

    // 0x005cae30 (PDB: 0x005cd670 / ?ApplyInputs@VehicleSound@@QAEXXZ)
    void ApplyInputs();
};
static_assert(sizeof(VehicleSound) == 0x90, "VehicleSound size mismatch");

// External globals
extern GameTracker gameTrackerX;   // 0x010e52b0
extern Player* globalRaziel;       // 0x0111707c
extern Camera theCamera;           // 0x010fc5a0
extern uint32_t gSplineRandSeed;   // 0x010e591c (gameTrackerX random seed)

// External object / instance / enemy / stream helpers
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);
// 0x004b4e30 (PDB: 0x004b6980 / ?ENEMY_PostMessage@@YAXPAUInstance@@PAUMessage@@@Z)
extern void ENEMY_PostMessage(Instance* instance, Message* message);
// 0x004c57b0 (PDB: 0x004c7300 / ?ENEMY_Die@@YAXPAUInstance@@ABVVector3@cdc@@_N@Z)
extern void ENEMY_Die(Instance* instance, const cdc::Vector3& dir, bool instant);
// 0x004b1ed0 (PDB: 0x004b3a40 / ?ENEMY_SetParent@@YAXPAUInstance@@PAVBaseInstance@@0@Z)
extern void ENEMY_SetParent(Instance* host, BaseInstance* parent, Instance* child);
// 0x005317d0 (PDB: 0x005334b0 / ?OBJ_CheckFamily@@YAHPAUInstance@@G@Z)
extern int OBJ_CheckFamily(Instance* instance, uint16_t family);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(
    AnimProcessor* anim,
    int sectionID,
    G2AnimCallbackMsg message,
    int messageDataA,
    int messageDataB,
    void* data);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, ObjStateHandler handler, unsigned int initMode);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x00531f80 (PDB: 0x00533c50 / ?SetWasHitData@@YAXPBUMessage@@AAU_WasHitData@@@Z)
extern void SetWasHitData(const Message* message, _WasHitData& hitData);
// 0x00531fb0 (PDB: 0x00533c80 / ?QueryWasHit@@YA_NABU_WasHitData@@@Z)
extern bool QueryWasHit(const _WasHitData& hitData);
// 0x00531fd0 (PDB: 0x00533ca0 / ?QueryLastDamageType@@YAHABU_WasHitData@@@Z)
extern int QueryLastDamageType(const _WasHitData& hitData);
// 0x00531fe0 (PDB: 0x00533cb0 / ?QueryLastHitAtom@@YAFABU_WasHitData@@@Z)
extern short QueryLastHitAtom(const _WasHitData& hitData);
// 0x00531ff0 (PDB: 0x00533cc0 / ?QueryLastHitHPrim@@YAFABU_WasHitData@@@Z)
extern short QueryLastHitHPrim(const _WasHitData& hitData);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

// PDB: evAnimationData (passed via message 0x8000008)
struct SplineVehicleAnimMsgData {
    int anim;
    int frame;
    int frames;
    int mode;
};

// PDB: evPhysicsContactData (passed via message 0x800300)
struct SplineVehicleContactMsgData {
    const Contact* contacts;
    int numContacts;
};

// PDB: evObjectMotorForceData (passed via message 0x8000a4)
struct SplineVehicleMotorForceData {
    int pad00;
    int pad04;
    int maxForce;
};

namespace {

constexpr float kPi = 3.1415927f;                  // 0x00f050e8
constexpr float kTwoPi = 6.283185307179586f;       // 0x00f017a0 (double)
constexpr float kDegToRad = 0.0174532924f;         // 0x00f050f0
constexpr float kNegDegToRad = -0.0174532924f;     // 0x00f01630
constexpr float kRadToDeg = 57.2957802f;           // 0x00f171d0
constexpr float kFramesPerSec = 30.0f;             // 0x00f05100 / 0x00f171d4
constexpr float kRadSecToDegPerFrame = 1718.87329f;// 0x00f171d8
constexpr float kInvFramesPerSec = 0.0333333351f;  // 0x00f05118
constexpr float kVelStepScale = 0.0333f;           // 0x00f05160
constexpr float kSuspensionFreqScale = 0.20943952f;// 2*PI/30 (0x00f05124)
constexpr float kConvertToMPH = 0.239679f;         // 0x00f171e0
constexpr float kRpmFactor = 286.4789f;            // 0x00f171e8 (30 * 60 / (2*PI))
constexpr float kRandUnitScale = 2.3841858e-7f;    // 2.0f / (1 << 23) (0x00f0511c)
constexpr float kMaxFloat = 3.402823466e+38f;      // 0x7f7fffff
constexpr float kNegMaxFloat = -3.402823466e+38f;  // 0xff7fffff
constexpr float kEps = 1.1920929e-7f;              // 0x00f04658
constexpr uint8_t kInvalidBone = 0xff;
constexpr uint8_t kInvalidAnim = 0xff;

static inline cdc::Vector3 MakeVec3(float x, float y, float z)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
}

static inline cdc::Quat MakeIdentityQuat()
{
    cdc::Quat q;
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = 0.0f;
    q.w = 1.0f;
    return q;
}

static inline cdc::Vector3 FromVec(const cdc::Vector& v)
{
    cdc::Vector3 out;
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
    out.w = v.w;
    return out;
}

static inline cdc::Vector3 Cross3(const cdc::Vector& a, const cdc::Vector& b)
{
    return MakeVec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x);
}

static inline float ClampFloat(float value, float minVal, float maxVal)
{
    if (value < minVal) {
        return minVal;
    }
    if (value > maxVal) {
        return maxVal;
    }
    return value;
}

// 0x0053e390 (PDB: 0x00540390 / ?SPLINEVEHICLEOBJ_WheelJointDestroyed@@YAXPAXPAVJoint@@@Z)
static void SPLINEVEHICLEOBJ_WheelJointDestroyed(void* clientData, Joint* /*joint*/)
{
    SplineWheel* wheel = static_cast<SplineWheel*>(clientData);
    wheel->joint = nullptr;
    wheel->floor = nullptr;
    wheel->contact = false;
}

// 0x0053e500 (PDB: 0x00540500 / ?SPLINEVEHICLEOBJ_SetSplineJointPlayback@@YAXPAUInstance@@E@Z)
// Note: Retail body at 0x0053e500 jumps to SecuROM stub (ds:0x1bf5e7c).
// Matches RIGIDBODYCOMPOUND_SetSplineJointPlayback (0x00537260).
static void SPLINEVEHICLEOBJ_SetSplineJointPlayback(Instance* instance, uint8_t playback)
{
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    data->splineJointData.playback = playback;
}

// 0x0053e6f0 (PDB: 0x005406f0 / ?SPLINEVEHICLEOBJ_DestroyJoint@@YAXPAUInstance@@PAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@H@Z)
static void SPLINEVEHICLEOBJ_DestroyJoint(
    Instance* instance,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop,
    int crashLevel)
{
    Body* body = data->joint ? data->joint->GetBody2() : nullptr;

    if (data->turretInstance != nullptr && crashLevel != 0) {
        INSTANCE_Post(data->turretInstance, 0x800110, 0);
    }

    Instance* enemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
    if (enemy != nullptr && (enemy->iflags & 0x20u) == 0u && crashLevel != 0) {
        if (INSTANCE_Query(enemy, 1) == 0x200u && prop->vehicleType != 1) {
            if (enemy->characterProxy != nullptr) {
                enemy->characterProxy->EnableCollision();
            }
            INSTANCE_UnlinkFromParent(enemy);
        }
        if (data->joint != nullptr) {
            SPLINEVEHICLEOBJ_KillEnemy(enemy, data, prop);
        }
    }

    Instance* gunner = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->gunnerInstance));
    if (gunner != nullptr && (gunner->iflags & 0x20u) == 0u && crashLevel != 0) {
        if (INSTANCE_Query(gunner, 1) == 0x200u && prop->vehicleType != 1) {
            if (gunner->characterProxy != nullptr) {
                gunner->characterProxy->EnableCollision();
            }
            INSTANCE_UnlinkFromParent(gunner);
        }
        if (data->joint != nullptr) {
            SPLINEVEHICLEOBJ_KillEnemy(gunner, data, prop);
        }
    }

    if (data->joint == nullptr) {
        return;
    }

    gMultibodySystem->DestroyJoint(data->joint);
    data->joint = nullptr;
    data->splineVehicleState = 2;

    if (crashLevel != 0) {
        cdc::Vector3 impulse = MakeVec3(0.0f, 0.0f, prop->additionalCrashImpulseForceVehicle);
        float rx = static_cast<float>(cdc::Random::s_instance.Next() & 0x7fffffu) * kRandUnitScale - 1.0f;
        float ry = static_cast<float>(cdc::Random::s_instance.Next() & 0x7fffffu) * kRandUnitScale - 1.0f;
        cdc::Vector3 offset = MakeVec3(rx, ry, 0.0f);
        if (!offset.IsZero3()) {
            offset.Normalize3();
        }
        cdc::Vector3 bodyPos = instance->body->GetPosition();
        cdc::Vector3 applyPos = MakeVec3(
            bodyPos.x + offset.x * 140.0f,
            bodyPos.y + offset.y * 140.0f,
            bodyPos.z + offset.z * 140.0f);
        instance->body->AddImpulseForce(impulse, applyPos);

        uint8_t crashAnim = kInvalidAnim;
        if (crashLevel == 2) {
            crashAnim = prop->mediumCrashAnim;
        } else if (crashLevel == 3) {
            crashAnim = prop->hugeCrashAnim;
        }
        if (crashAnim != kInvalidAnim) {
            OBJ_PlayAnimOnce(instance, crashAnim);
        }
    }

    if (data->conicalJoint == nullptr && prop->maxTumbleAngle > 0.0f) {
        Joint* conical = gMultibodySystem->CreateJoint();
        data->conicalJoint = conical;
        if (conical != nullptr) {
            cdc::Vector3 upAxis = MakeVec3(0.0f, 0.0f, 1.0f);
            conical->SetConicalLimit(nullptr, body, upAxis, upAxis, prop->maxTumbleAngle * kDegToRad);
            data->conicalJoint->SetCollideConnected(true);
        }
    }
}

// 0x0053f020 (PDB: 0x00541020 / ?SPLINEVEHICLEOBJ_MakeAvoidanceDecision@@YAXPAUInstance@@0@Z)
static void SPLINEVEHICLEOBJ_MakeAvoidanceDecision(Instance* self, Instance* other)
{
    SplineVehicleObjData* selfData = static_cast<SplineVehicleObjData*>(self->extraData);
    const SplineVehicleObjProp* selfProp = static_cast<const SplineVehicleObjProp*>(self->data);
    SplineVehicleObjData* otherData = static_cast<SplineVehicleObjData*>(other->extraData);

    cdc::Vector3 selfDir = selfData->currentVelocityPerSec;
    if (!selfDir.IsZero3()) {
        selfDir.Normalize3();
    }

    cdc::Vector3 otherDir = otherData->currentVelocityPerSec;
    if (!otherDir.IsZero3()) {
        otherDir.Normalize3();
    }

    cdc::Vector3 selfPos = FromVec(self->position);
    cdc::Vector3 otherPos = FromVec(other->position);
    cdc::Vector3 delta = MakeVec3(
        selfPos.x - otherPos.x,
        selfPos.y - otherPos.y,
        selfPos.z - otherPos.z);
    float distSq = cdc::Dot3(delta, delta);

    if (distSq > 1000000.0f) {
        float fwd = selfProp->avoidanceForwardDistance;
        cdc::Vector3 selfEnd = MakeVec3(
            selfPos.x + selfDir.x * fwd,
            selfPos.y + selfDir.y * fwd,
            selfPos.z + selfDir.z * fwd);
        cdc::Vector3 otherEnd = MakeVec3(
            otherPos.x + otherDir.x * fwd,
            otherPos.y + otherDir.y * fwd,
            otherPos.z + otherDir.z * fwd);
        if (!SPLINEVEHICLEOBJ_DoLineSegmentsIntersectOnXYPlane(selfPos, selfEnd, otherPos, otherEnd)) {
            return;
        }
    }

    cdc::Vector3 avgDir = MakeVec3(
        selfDir.x + otherDir.x,
        selfDir.y + otherDir.y,
        selfDir.z + otherDir.z);
    if (!avgDir.IsZero3()) {
        avgDir.Normalize3();
    }

    float angle = -MATH3D_AngleFromVector(&avgDir);
    cdc::Quat rotZ;
    rotZ.Build(MakeVec3(0.0f, 0.0f, 1.0f), angle);

    cdc::Vector3 rotSelf = rotZ.Rotate(selfPos);
    cdc::Vector3 rotOther = rotZ.Rotate(otherPos);
    if (rotSelf.y < rotOther.y) {
        selfData->flags |= 0x01u;
    } else {
        selfData->flags |= 0x02u;
    }
}

// 0x0053f230 (PDB: 0x00541230 / ?SPLINEVEHICLEOBJ_DoAvoidance@@YAXPAUInstance@@PAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
static void SPLINEVEHICLEOBJ_DoAvoidance(
    Instance* instance,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop)
{
    if (data->joint == nullptr) {
        return;
    }

    float maxDist = (prop->minDistanceToKeepFromOtherSplineVehicles > prop->avoidanceForwardDistance)
        ? prop->minDistanceToKeepFromOtherSplineVehicles
        : prop->avoidanceForwardDistance;
    cdc::Vector3 ext = MakeVec3(maxDist, maxDist, maxDist);
    cdc::Vector3 pos = FromVec(instance->position);
    cdc::Vector3 boxMin = MakeVec3(pos.x - ext.x, pos.y - ext.y, pos.z - ext.z);
    cdc::Vector3 boxMax = MakeVec3(pos.x + ext.x, pos.y + ext.y, pos.z + ext.z);

    Geometry* geoms[20];
    int count = gMultibodySystem->QueryBox(boxMin, boxMax, geoms, 20);
    for (int i = 0; i < count; ++i) {
        Body* otherBody = geoms[i]->GetBody();
        if (otherBody == nullptr) {
            continue;
        }
        Instance* other = static_cast<Instance*>(otherBody->GetClientData());
        if (other == nullptr || (other->iflags & 0x400000u) != 0u) {
            continue;
        }
        if (!OBJ_CheckFamily(other, 0x28) || other == instance) {
            continue;
        }

        SplineVehicleObjData* otherData = static_cast<SplineVehicleObjData*>(other->extraData);
        const SplineVehicleObjProp* otherProp = static_cast<const SplineVehicleObjProp*>(other->data);
        if (otherData->joint == nullptr) {
            continue;
        }

        if (otherProp->vehicleType == 2) {
            if (prop->vehicleType != 2) {
                continue;
            }
        } else {
            if (prop->vehicleType == 2) {
                continue;
            }
        }

        if ((data->flags & 0x03u) == 0u) {
            SPLINEVEHICLEOBJ_MakeAvoidanceDecision(instance, other);
        }
        if ((otherData->flags & 0x03u) == 0u) {
            SPLINEVEHICLEOBJ_MakeAvoidanceDecision(other, instance);
        }
    }
}

// 0x00540bd0 (PDB: 0x00542bd0 / ?SPLINEVEHICLEOBJ_AnimateSegments@@YA_NPAUInstance@@HPAVMatrix@cdc@@@Z)
static bool SPLINEVEHICLEOBJ_AnimateSegments(Instance* instance, int numSegments, cdc::Matrix* matrices)
{
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    Model* model = instance->object->modelList[instance->currentRenderModel];

    for (int i = 0; i < numSegments; ++i) {
        cdc::Vector3 pivot = FromVec(model->segmentList[i].pivot);
        matrices[i].BuildTranslation(pivot);
    }

    Model* physModel = instance->object->modelList[instance->currentBaseModel];
    for (int i = 0; i < SplineVehicleObjProp::MAX_WHEELS; ++i) {
        const SplineWheelProp* wp = prop->wheelProps[i];
        if (wp == nullptr) {
            continue;
        }

        const SplineWheel& wheel = data->wheel[i];

        if (wp->rotationBoneId != kInvalidBone) {
            cdc::Matrix& rotMat = matrices[wp->rotationBoneId];
            cdc::Vector3 trans = FromVec(rotMat.col3);
            cdc::Quat spinQ;
            spinQ.Build(MakeVec3(1.0f, 0.0f, 0.0f), wheel.spinAngle);
            rotMat.Build(spinQ, trans);
        }

        if (wp->suspensionBoneId == kInvalidBone) {
            continue;
        }

        if (wp->suspensionType == 0) {
            cdc::Matrix& boneMat = matrices[wp->rotationBoneId];
            cdc::Vector3 offset = FromVec(boneMat.col3);
            float absZ = std::fabs(offset.z);
            if (absZ > kEps) {
                float scale = (wheel.length - wheel.initialLength) / absZ;
                boneMat.col3.x = offset.x + offset.x * scale;
                boneMat.col3.y = offset.y + offset.y * scale;
                boneMat.col3.z = offset.z + offset.z * scale;
            }
        } else {
            uint8_t suspBone = wp->suspensionBoneId;
            cdc::Matrix& suspMat = matrices[suspBone];
            cdc::Vector3 trans = FromVec(suspMat.col3);
            cdc::Vector3 pivot = FromVec(physModel->segmentList[suspBone].pivot);
            float pivotLen = std::sqrt(cdc::Dot3(pivot, pivot));
            if (pivotLen <= kEps) {
                continue;
            }

            float baseAngle = std::atan2(pivot.z, pivot.y);
            float sinVal = ClampFloat(
                (wheel.length - wheel.initialLength + pivot.z) / pivotLen,
                -1.0f,
                1.0f);
            float angle = -(std::asin(sinVal) - baseAngle);
            cdc::Quat suspQ;
            suspQ.Build(MakeVec3(1.0f, 0.0f, 0.0f), angle);
            suspMat.Build(suspQ, trans);
        }
    }

    return false;
}

// 0x00541040 (PDB: 0x00543040 / ?SPLINEVEHICLEOBJ_UpdatePose@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x00541040 jumps to SecuROM stub (ds:0x1bf5ab4).
// Reconstructed from callers and sibling VEHICLEOBJ_UpdatePose / MULTIBODY_UpdateInstanceFromBody.
static void SPLINEVEHICLEOBJ_UpdatePose(Instance* instance)
{
    if (instance->body == nullptr) {
        return;
    }

    MULTIBODY_UpdateInstanceFromBody(instance, instance->body);
    if (instance->matrix != nullptr && instance->object != nullptr && instance->object->modelList != nullptr) {
        Model* model = instance->object->modelList[instance->currentRenderModel];
        if (model != nullptr && model->numSegments > 1) {
            cdc::Matrix localMats[64];
            int count = model->numSegments;
            if (count > 64) {
                count = 64;
            }
            SPLINEVEHICLEOBJ_AnimateSegments(instance, count, localMats);
        }
    }
}

// 0x00541100 (PDB: 0x00543100 / ?SPLINEVEHICLEOBJ_HookupJoint@@YAXPAUInstance@@PAVBody@@PAVJoint@@@Z)
static void SPLINEVEHICLEOBJ_HookupJoint(Instance* instance, Body* body, Joint* joint)
{
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    SplineVehicleSplineJointProp jointProp = prop->splineJointProp;

    SPLINEVEHICLEOBJ_SetSplineJointPlayback(instance, jointProp.splinePlayback);

    if (data->splineJointData.velocityOverride <= 0.0f) {
        data->splineJointData.velocityOverride = jointProp.splineVelocityMin;
    }

    data->splineJointData.state = jointProp.splineState;
    data->splineJointData.maxMotorForce = (jointProp.splineMaxMotorForce >= 0.0f)
        ? jointProp.splineMaxMotorForce
        : kMaxFloat;

    MultiSpline* spline = data->spline;
    cdc::Euler savedRot = instance->rotation;
    cdc::Vector3 savedPos = FromVec(instance->position);
    cdc::Vector3 anchor;

    if (spline->positional != nullptr) {
        anchor = spline->GetPoint();
        if (prop->vehicleType == 0 || prop->vehicleType == 1) {
            SPLINEVEHICLEOBJ_SnapToTerrain(anchor, nullptr, &data->surfaceMaterialType);
        }
        STREAM_SetInstancePosition(instance, anchor);
        cdc::Euler flatRot;
        flatRot.x = 0.0f;
        flatRot.y = 0.0f;
        flatRot.z = instance->rotation.z;
        flatRot.w = 0.0f;
        INSTANCE_SetRotation(instance, flatRot);
        MULTIBODY_UpdateBodyFromInstance(instance->body, instance);
    } else {
        anchor = body->GetPosition();
    }

    if (spline->AtBegin()) {
        data->splineJointData.status = 1;
    } else {
        data->splineJointData.status = spline->AtEnd() ? 2 : 0;
    }

    joint->SetSpline(body, anchor, SPLINEVEHICLEOBJ_SplineJointCallback);
    data->splineVehicleState = 1;

    STREAM_SetInstancePosition(instance, savedPos);
    INSTANCE_SetRotation(instance, savedRot);
    MULTIBODY_UpdateBodyFromInstance(instance->body, instance);

    if (data->conicalJoint != nullptr) {
        gMultibodySystem->DestroyJoint(data->conicalJoint);
        data->conicalJoint = nullptr;
    }
}

// 0x00541350 (PDB: 0x00543350 / ?SPLINEVEHICLEOBJ_HookupJoint@@YAXPAUInstance@@PBUSplineVehicleObjProp@@PAUSplineVehicleObjData@@@Z)
static void SPLINEVEHICLEOBJ_HookupJoint(
    Instance* instance,
    const SplineVehicleObjProp* prop,
    SplineVehicleObjData* data)
{
    SplineVehicleSplineJointProp jointProp = prop->splineJointProp;
    MultiSpline* spline = data->spline;

    if (spline == nullptr) {
        data->joint = nullptr;
        return;
    }

    Joint* joint = gMultibodySystem->CreateJoint();
    if (joint == nullptr) {
        return;
    }

    float softness[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    if (spline->positional == nullptr && spline->rotational == nullptr) {
        SPLINEVEHICLEOBJ_DestroyJoint(instance, data, prop, 0);
        return;
    }

    SPLINEVEHICLEOBJ_HookupJoint(instance, instance->body, joint);

    joint->SetSoftness(softness);
    joint->SetStepIterations(jointProp.iterations);
    joint->SetRelaxation(jointProp.relaxation);
    joint->SetCollideConnected(false);
    joint->SetSmoothLimits(true);

    float maxForce = (jointProp.splineMaxMotorForce > 0.0f)
        ? jointProp.splineMaxMotorForce
        : kMaxFloat;
    joint->SetMotor(0, kMaxFloat);
    joint->SetMotorMaxForce(0, maxForce);
    joint->EnableMotor(0, true);

    data->joint = joint;

    if (prop->defaultAnim != kInvalidAnim) {
        OBJ_PlayAnimLoop(instance, prop->defaultAnim);
    } else {
        G2EmulationInstanceSetMode(instance, 0, 0);
    }
}

// 0x00541500 (PDB: 0x00543500 / ?SPLINEVEHICLEOBJ_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
static Message* SPLINEVEHICLEOBJ_MessageHandler(Instance* instance, Message* message)
{
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);

    switch (message->ID) {
    case 0x40003:
        GenericPlayHostAnimationData(reinterpret_cast<evActionPlayHostAnimationData*>(message->Data));
        return nullptr;

    case 0x4000a:
        STREAM_SetInstancePosition(instance, *reinterpret_cast<const cdc::Vector3*>(message->Data));
        return nullptr;

    case 0x4000b:
        INSTANCE_SetRotation(instance, *reinterpret_cast<const cdc::Euler*>(message->Data));
        return nullptr;

    case 0x40013:
    case 0x400a0: {
        const int* hideData = reinterpret_cast<const int*>(message->Data);
        if (hideData != nullptr) {
            if (hideData[1] != 0) {
                instance->iflags |= 0x40800u;
                instance->iflags2 |= 0x20000000u;
            } else {
                instance->iflags &= ~0x40800u;
                instance->iflags2 &= ~0x20000000u;
            }
        }
        return nullptr;
    }

    case 0x100013: {
        Instance* removed = reinterpret_cast<Instance*>(message->Data);
        if (removed == static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance))) {
            INSTANCE_SetHandle(&data->enemyInstance, nullptr);
            if (data->pDeathCounter != nullptr) {
                ++(*data->pDeathCounter);
                data->pDeathCounter = nullptr;
            }
        }
        if (removed == data->turretInstance) {
            data->turretInstance = nullptr;
        }
        return nullptr;
    }

    case 0x10002d: {
        if (prop->vehicleType == 0) {
            Instance* enemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
            if (enemy != nullptr) {
                SPLINEVEHICLEOBJ_KillEnemy(enemy, data, prop);
                INSTANCE_SetHandle(&data->enemyInstance, nullptr);
            }
        } else if (prop->vehicleType == 1) {
            Instance* enemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
            if (enemy != nullptr) {
                INSTANCE_KillInstance(enemy);
                INSTANCE_SetHandle(&data->enemyInstance, nullptr);
            }
            Instance* gunner = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->gunnerInstance));
            if (gunner != nullptr) {
                INSTANCE_KillInstance(gunner);
                INSTANCE_SetHandle(&data->gunnerInstance, nullptr);
            }
        }
        if (data->pDeathCounter != nullptr) {
            ++(*data->pDeathCounter);
            data->pDeathCounter = nullptr;
        }
        return nullptr;
    }

    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x02u;
        return nullptr;

    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x02u;
        return nullptr;

    case 0x800083: {
        Body* body = instance->body;
        if (body == nullptr) {
            return nullptr;
        }
        const evExternalForceData* forceData = reinterpret_cast<const evExternalForceData*>(message->Data);
        cdc::Vector3 applyPos = forceData->vImpactPos.IsZero3()
            ? body->GetPosition()
            : FromVec(forceData->vImpactPos);
        body->WakeUp();
        if (!forceData->vImpulse.IsZero3()) {
            body->AddImpulseForce(FromVec(forceData->vImpulse), applyPos);
        }
        if (!forceData->vForce.IsZero3()) {
            body->AddForce(FromVec(forceData->vForce), applyPos);
        }
        if (!forceData->vTorque.IsZero3()) {
            body->AddTorque(FromVec(forceData->vTorque));
        }
        if (forceData->forceType == 6 && data->joint != nullptr) {
            SPLINEVEHICLEOBJ_DestroyJoint(instance, data, prop, 3);
        }
        return nullptr;
    }

    case 0x8000a4: {
        if (data->joint != nullptr) {
            const SplineVehicleMotorForceData* mf =
                reinterpret_cast<const SplineVehicleMotorForceData*>(message->Data);
            data->joint->SetMotorMaxForce(0, static_cast<float>(mf->maxForce));
        }
        return nullptr;
    }

    case 0x8000b4:
        SPLINEVEHICLEOBJ_SetSplineJointPlayback(instance, static_cast<uint8_t>(message->Data));
        return nullptr;

    case 0x8000b5:
        data->splineJointData.state = static_cast<uint8_t>(message->Data);
        return nullptr;

    case 0x8000b8: {
        int val = message->Data;
        data->splineJointData.maxMotorForce = (val < 0) ? kMaxFloat : static_cast<float>(val);
        return nullptr;
    }

    case 0x8000b9: {
        SPLINEVEHICLEOBJ_DestroyJoint(instance, data, prop, 0);
        const SplineVehicleSplineData* splineData =
            reinterpret_cast<const SplineVehicleSplineData*>(message->Data);
        if (data->spline != nullptr) {
            cdc::Alloc::Default()->Free(data->spline);
            data->spline = nullptr;
        }
        if (splineData != nullptr) {
            MultiSpline* newSpline = static_cast<MultiSpline*>(
                cdc::Alloc::Default()->Alloc(sizeof(MultiSpline), cdc::kMemTagDefault));
            data->spline = newSpline;
            if (newSpline != nullptr) {
                std::memcpy(newSpline, splineData->pSpline, sizeof(MultiSpline));
                data->spline->SetFrameNumber(0.0f);
                data->splineIntroNum = splineData->introNum;
                SPLINEVEHICLEOBJ_HookupJoint(instance, prop, data);
            }
        }
        return nullptr;
    }

    case 0x8000ba: {
        Instance* prevEnemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
        if (prevEnemy != nullptr) {
            INSTANCE_UnlinkFromParent(prevEnemy);
        }
        Instance* newEnemy = reinterpret_cast<Instance*>(message->Data);
        INSTANCE_SetHandle(&data->enemyInstance, newEnemy);
        if (newEnemy != nullptr) {
            INSTANCE_LinkToParentMarker(newEnemy, instance, prop->enemyAttachID);
            if (newEnemy->characterProxy != nullptr) {
                newEnemy->characterProxy->DisableCollision();
            }
        }
        return nullptr;
    }

    case 0x8000bb:
        data->pDeathCounter = reinterpret_cast<int*>(message->Data);
        return nullptr;

    case 0x8000bc:
        data->pMinDistance = reinterpret_cast<int*>(message->Data);
        return nullptr;

    case 0x8000bd:
        data->pMaxDistance = reinterpret_cast<int*>(message->Data);
        return nullptr;

    case 0x8000be:
        data->pVelocityOverride = reinterpret_cast<int*>(message->Data);
        return nullptr;

    case 0x8000bf: {
        Instance* turret = reinterpret_cast<Instance*>(message->Data);
        data->turretInstance = turret;
        INSTANCE_LinkToParentMarker(turret, instance, prop->turretAttachID);
        INSTANCE_Post(data->turretInstance, 0x800110, 1);
        INSTANCE_Post(data->turretInstance, 0x800111, 1);
        INSTANCE_Post(data->turretInstance, 0x800112, 0);
        return nullptr;
    }

    case 0x800300: {
        const SplineVehicleContactMsgData* contactMsg =
            reinterpret_cast<const SplineVehicleContactMsgData*>(message->Data);
        if (contactMsg->numContacts != 0) {
            SPLINEVEHICLEOBJ_CheckForCrash(
                instance,
                contactMsg->contacts,
                contactMsg->numContacts,
                data,
                prop);
        }
        return nullptr;
    }

    case 0x1000000: {
        const evMonsterHitData* hitData = reinterpret_cast<const evMonsterHitData*>(message->Data);
        if (hitData->damageCategory == 3) {
            if (data->joint != nullptr) {
                SPLINEVEHICLEOBJ_DestroyJoint(instance, data, prop, 3);
            }
            SetWasHitData(message, data->wasHitData);
            return nullptr;
        }
        if (prop->vehicleType == 2) {
            Instance* enemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
            if (enemy != nullptr) {
                INSTANCE_Post(enemy, 0x1000000, message->Data);
            }
        }
        return nullptr;
    }

    case 0x2010009: {
        Instance* gunner = reinterpret_cast<Instance*>(message->Data);
        INSTANCE_SetHandle(&data->gunnerInstance, gunner);
        if (gunner != nullptr) {
            cdc::Matrix markerMat;
            COLLIDE_GetHMarkerTransformFromID(instance, prop->gunnerAttachId, &markerMat, false);
            STREAM_SetInstancePosition(gunner, FromVec(markerMat.col3));
            ENEMY_SetParent(instance, instance, gunner);
            if (gunner->characterProxy != nullptr) {
                gunner->characterProxy->DisableCollision();
            }
        }
        return nullptr;
    }

    case 0x8000008: {
        const SplineVehicleAnimMsgData* animData =
            reinterpret_cast<const SplineVehicleAnimMsgData*>(message->Data);
        G2EmulationInstanceSwitchAnimation(
            instance,
            animData->anim,
            animData->frame,
            animData->frames,
            animData->mode);
        return nullptr;
    }

    case 0x8000010:
        G2EmulationInstanceSetMode(instance, 0, message->Data);
        return nullptr;

    default:
        return message;
    }
}

} // namespace

// 0x0053e3a0 (PDB: 0x005403a0 / ?SPLINEVEHICLEOBJ_KillEnemy@@YAXPAUInstance@@PBUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_KillEnemy(
    Instance* enemy,
    const SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop)
{
    if (prop->vehicleType != 1) {
        cdc::Vector3 dir = data->currentVelocityPerSec;
        if (!dir.IsZero3()) {
            dir.Normalize3();
        }
        cdc::Vector3 force = MakeVec3(0.0f, 0.0f, prop->additionalCrashImpulseForceEnemy);
        cdc::Vector3 pos = MakeVec3(
            enemy->position.x + dir.x * -200.0f,
            enemy->position.y + dir.y * -200.0f,
            enemy->position.z + 150.0f + dir.z * -200.0f);

        int forceMsgData = SetExternalForceData(6, nullptr, &pos, &force, nullptr, nullptr, nullptr);
        Message msg;
        msg.ID = 0x800083;
        msg.Data = forceMsgData;
        ENEMY_PostMessage(enemy, &msg);
    }

    if (INSTANCE_Query(enemy, 1) == 0x200u) {
        cdc::Vector3 zeroDir = MakeVec3(0.0f, 0.0f, 0.0f);
        ENEMY_Die(enemy, zeroDir, false);
    }
}

// 0x0053e560 (PDB: 0x00540560 / ?SPLINEVEHICLEOBJ_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_Collide(Instance* instance, GameTracker* /*gameTracker*/)
{
    CollideInfo* ci = static_cast<CollideInfo*>(instance->collideInfo);
    Instance* other = static_cast<Instance*>(ci->inst1);
    if (other == nullptr || (other->object->oflags2 & 0x100000u) == 0u) {
        return;
    }

    cdc::Vector3 diff = MakeVec3(
        instance->position.x - other->position.x,
        instance->position.y - other->position.y,
        0.0f);
    float angle = MATH3D_AngleFromVector(&diff) + kPi;
    int forceData = SetCollideForceData(
        instance,
        300.0f,
        angle,
        0.083333336f,
        -1,
        0,
        0,
        0,
        0,
        0.125f,
        400.0f,
        400.0f,
        0.25f,
        32000.0f,
        -32000.0f,
        32000.0f,
        0,
        0);
    INSTANCE_Post(other, 0x200007, forceData);
}

// 0x0053e620 (PDB: 0x00540620 / ?SPLINEVEHICLEOBJ_SnapToTerrain@@YAXAAVVector3@cdc@@PAV12@PAE@Z)
void SPLINEVEHICLEOBJ_SnapToTerrain(cdc::Vector3& pos, cdc::Vector3* outNormal, uint8_t* outMaterial)
{
    cdc::Vector3 start = pos;
    start.z += 2048.0f;
    cdc::Vector3 end = pos;
    end.z -= 2048.0f;

    LineProbeResult result;
    if (MULTIBODY_LineProbe(3u, &start, &end, &result, nullptr)) {
        pos.z = result.point.z;
        if (outNormal != nullptr) {
            *outNormal = result.normal;
        }
        if (outMaterial != nullptr) {
            *outMaterial = static_cast<uint8_t>(result.lineTerrainResult.face->materialType);
        }
    } else if (outMaterial != nullptr) {
        *outMaterial = 0;
    }
}

// 0x0053ea50 (PDB: 0x00540a50 / ?SPLINEVEHICLEOBJ_CheckForCrash@@YAXPAUInstance@@PBUContact@@HPAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_CheckForCrash(
    Instance* instance,
    const Contact* contacts,
    int numContacts,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop)
{
    Instance* other1 = (contacts->body1 != nullptr && contacts->body1->GetClientData() != nullptr)
        ? static_cast<Instance*>(contacts->body1->GetClientData())
        : nullptr;
    Instance* other2 = (contacts->body2 != nullptr && contacts->body2->GetClientData() != nullptr)
        ? static_cast<Instance*>(contacts->body2->GetClientData())
        : nullptr;

    Instance* target = other1;
    if (other2->object != instance->object) {
        target = other2;
    }

    if (target == nullptr) {
        return;
    }

    if ((target->iflags & 0x400000u) != 0u) {
        target = reinterpret_cast<Instance*>(target->owner);
    }

    float impulseMag = std::sqrt(cdc::Dot3(contacts->velocity, contacts->velocity));
    int hitData = SetMonsterHitData(
        instance,
        instance,
        0,
        static_cast<float>(static_cast<int>(impulseMag)),
        0,
        0,
        0,
        -1,
        3,
        0,
        -1,
        0,
        0,
        0,
        -1,
        -1,
        static_cast<DamageCategory>(0),
        nullptr,
        false);
    INSTANCE_Post(target, 0x1000000, hitData);

    for (int i = 0; i < numContacts; ++i) {
        float mag = std::sqrt(cdc::Dot3(contacts[i].velocity, contacts[i].velocity));
        if (mag < 5.0f || data->joint == nullptr) {
            continue;
        }
        float imp = std::fabs(MULTIBODY_ComputeImpulse(&contacts[i]));
        if (prop->mediumCrashImpulseThreshold > 0.0f && imp > prop->mediumCrashImpulseThreshold) {
            int crashLevel = (imp > prop->hugeCrashImpulseThreshold) ? 3 : 2;
            SPLINEVEHICLEOBJ_DestroyJoint(instance, data, prop, crashLevel);
            return;
        }
    }
}

// 0x0053ec60 (PDB: 0x00540c60 / ?SPLINEVEHICLEOBJ_AddWheel@@YAXPAUInstance@@MABVVector3@cdc@@MM@Z)
void SPLINEVEHICLEOBJ_AddWheel(
    Instance* instance,
    float springLength,
    const cdc::Vector3& anchor,
    float initialLength,
    float radius)
{
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    SplineWheel& wheel = data->wheel[data->numWheels];

    wheel.anchor = anchor;
    wheel.initialLength = initialLength;
    wheel.radius = radius;
    wheel.joint = nullptr;
    wheel.floor = nullptr;
    wheel.q = instance->body->GetQuaternion();
    wheel.length = springLength;
    wheel.previousSteerAngle = 0.0f;
    wheel.spinAngle = 0.0f;
    wheel.spinSpeed = 0.0f;
    wheel.suspensionForce = 0.0f;
    wheel.contact = false;

    cdc::Vector3 worldAnchor = instance->body->LocalToGlobalPoint(anchor);
    cdc::Vector3 upVec = wheel.q.Rotate(MakeVec3(0.0f, 0.0f, 1.0f));
    float totalLen = wheel.radius + wheel.length;
    wheel.point = MakeVec3(
        worldAnchor.x - upVec.x * totalLen,
        worldAnchor.y - upVec.y * totalLen,
        worldAnchor.z - upVec.z * totalLen);

    ++data->numWheels;
}

// 0x0053eda0 (PDB: 0x00540da0 / ?SPLINEVEHICLEOBJ_DoLineSegmentsIntersectOnXYPlane@@YA_NABVVector3@cdc@@000@Z)
bool SPLINEVEHICLEOBJ_DoLineSegmentsIntersectOnXYPlane(
    const cdc::Vector3& p1,
    const cdc::Vector3& p2,
    const cdc::Vector3& p3,
    const cdc::Vector3& p4)
{
    float dx1 = p2.x - p1.x;
    float dy1 = p2.y - p1.y;
    float dx2 = p4.x - p3.x;
    float dy2 = p4.y - p3.y;

    float rx = p3.x - p1.x;
    float ry = p3.y - p1.y;

    float denom = dy2 * dx1 - dx2 * dy1;
    float numA = rx * dy2 - ry * dx2;
    float numB = rx * dy1 - ry * dx1;

    if (denom != 0.0f) {
        float invDenom = 1.0f / denom;
        float t = numA * invDenom;
        float u = numB * invDenom;
        if (t <= 1.0f && t >= 0.0f && u <= 1.0f && u >= 0.0f) {
            return true;
        }
        return false;
    }

    // Parallel / collinear branch: retail computes interval overlap checks and always returns false.
    if (numA != 0.0f && numB != 0.0f) {
        return false;
    }

    float min1, max1, min2, max2;
    if (p1.x != p2.x) {
        min1 = (p1.x < p2.x) ? p1.x : p2.x;
        max1 = (p1.x > p2.x) ? p1.x : p2.x;
        min2 = (p3.x < p4.x) ? p3.x : p4.x;
        max2 = (p3.x > p4.x) ? p3.x : p4.x;
    } else {
        min1 = (p1.y < p2.y) ? p1.y : p2.y;
        max1 = (p1.y > p2.y) ? p1.y : p2.y;
        min2 = (p3.y < p4.y) ? p3.y : p4.y;
        max2 = (p3.y > p4.y) ? p3.y : p4.y;
    }
    (void)min1;
    (void)max1;
    (void)min2;
    (void)max2;
    return false;
}

// 0x0053f3b0 (PDB: 0x005413b0 / ?SPLINEVEHICLEOBJ_UpdateWheelsAndSuspension@@YAXPAUInstance@@PAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
void SPLINEVEHICLEOBJ_UpdateWheelsAndSuspension(
    Instance* instance,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* prop)
{
    if (data->numWheels != 0) {
        float mass = instance->body->GetMass();
        float omega = prop->suspensionFrequency * kSuspensionFreqScale;
        float invNumWheels = 1.0f / static_cast<float>(data->numWheels);
        float stiffness = invNumWheels * omega * omega * mass;
        float damping = 2.0f * (invNumWheels * prop->suspensionDampingRatio * omega * mass);

        cdc::Quat bodyQ = instance->body->GetQuaternion();
        cdc::Vector3 localForward = MakeVec3(0.0f, -1.0f, 0.0f);
        cdc::Vector3 localUp = MakeVec3(0.0f, 0.0f, 1.0f);
        cdc::Vector3 localRight = MakeVec3(1.0f, 0.0f, 0.0f);
        cdc::Vector3 bodyUp = bodyQ.Rotate(localUp);

        for (int i = 0; i < data->numWheels; ++i) {
            const SplineWheelProp* wp = prop->wheelProps[i];
            SplineWheel& wheel = data->wheel[i];

            wheel.q = bodyQ;
            cdc::Vector3 wheelForward = wheel.q.Rotate(localForward);
            cdc::Vector3 wheelRight = wheel.q.Rotate(localRight);

            cdc::Vector3 worldAnchor = instance->body->LocalToGlobalPoint(wheel.anchor);
            float probeLen = wp->springLength + wheel.radius;
            cdc::Vector3 probeEnd = MakeVec3(
                worldAnchor.x - bodyUp.x * probeLen,
                worldAnchor.y - bodyUp.y * probeLen,
                worldAnchor.z - bodyUp.z * probeLen);

            Body* floorBody = nullptr;
            cdc::Vector3 hitPoint;
            LineProbeReport hit = {};

            bool hitGeom = gMultibodySystem->LineProbeGeometries(
                &hit,
                worldAnchor,
                probeEnd,
                static_cast<SweepAndPrune::TestAxes>(3),
                VEHICLEOBJ_LineProbeGeometryCulling,
                instance->body);
            if (hitGeom) {
                hitPoint = hit.point;
                wheel.normal = hit.normal;
                floorBody = hit.geometry->GetBody();
            }

            bool hitMesh = gMultibodySystem->LineProbeMeshes(
                &hit,
                worldAnchor,
                probeEnd,
                VEHICLEOBJ_LineProbeMeshCulling,
                nullptr,
                0xffu);
            if (hitMesh) {
                hitPoint = hit.point;
                wheel.normal = hit.normal;
            }

            wheel.point = hitPoint;
            wheel.contact = (hitGeom || hitMesh);

            float forwardSpeed = 0.0f;
            if (wheel.contact) {
                cdc::Vector3 anchorToHit = MakeVec3(
                    worldAnchor.x - hitPoint.x,
                    worldAnchor.y - hitPoint.y,
                    worldAnchor.z - hitPoint.z);
                float dist = cdc::Dot3(anchorToHit, bodyUp);
                wheel.length = dist - wheel.radius;
                float compression = wheel.length - wp->springLength;

                cdc::Vector3 jointAnchor = MakeVec3(
                    hitPoint.x + bodyUp.x * dist,
                    hitPoint.y + bodyUp.y * dist,
                    hitPoint.z + bodyUp.z * dist);

                cdc::Vector3 relVel = instance->body->GlobalPointVelocity(worldAnchor);
                if (floorBody != nullptr) {
                    cdc::Vector3 floorVel = floorBody->GlobalPointVelocity(hitPoint);
                    relVel.x -= floorVel.x;
                    relVel.y -= floorVel.y;
                    relVel.z -= floorVel.z;
                }

                forwardSpeed = cdc::Dot3(relVel, wheelForward);
                float muForward = wp->muForward;
                float muLateral = wp->muLateral;

                if (wheel.joint != nullptr) {
                    cdc::Vector3 reaction = wheel.joint->GetReactionForce();
                    wheel.suspensionForce = cdc::Dot3(reaction, bodyUp);
                    wheel.joint->UpdateWheel2(
                        jointAnchor,
                        wheelForward,
                        wheelRight,
                        muForward,
                        muLateral,
                        bodyUp,
                        compression,
                        stiffness,
                        damping);
                } else {
                    wheel.suspensionForce = 0.0f;
                    wheel.joint = gMultibodySystem->CreateJoint();
                    if (wheel.joint != nullptr) {
                        wheel.joint->SetWheel2(
                            floorBody,
                            instance->body,
                            jointAnchor,
                            wheelForward,
                            wheelRight,
                            muForward,
                            muLateral,
                            bodyUp,
                            compression,
                            stiffness,
                            damping);
                        wheel.joint->SetDestructionCallback(SPLINEVEHICLEOBJ_WheelJointDestroyed);
                        wheel.joint->SetClientData(&wheel);
                    }
                }
            } else {
                if (wheel.joint != nullptr) {
                    gMultibodySystem->DestroyJoint(wheel.joint);
                    wheel.joint = nullptr;
                }
                wheel.suspensionForce = 0.0f;
                wheel.length = wp->springLength;
                forwardSpeed = 0.0f;
            }

            wheel.floor = floorBody;
            float dtScale = (gameTrackerX.timeMult < 2.0f) ? gameTrackerX.timeMult : 2.0f;
            wheel.spinAngle = static_cast<float>(
                std::fmod(wheel.spinAngle + (forwardSpeed / wheel.radius) * dtScale, kTwoPi));
        }
    }

    cdc::Vector3 surfaceNormal = MakeVec3(0.0f, 0.0f, 0.0f);
    if (prop->vehicleType == 0 || prop->vehicleType == 1) {
        data->surfaceContactPosition = MakeVec3(
            instance->position.x + data->currentVelocityPerSec.x / kFramesPerSec,
            instance->position.y + data->currentVelocityPerSec.y / kFramesPerSec,
            instance->position.z + data->currentVelocityPerSec.z / kFramesPerSec);
        SPLINEVEHICLEOBJ_SnapToTerrain(
            data->surfaceContactPosition,
            &surfaceNormal,
            &data->surfaceMaterialType);
        if (!surfaceNormal.IsZero3()) {
            surfaceNormal.Normalize3();
        }
    }

    if (surfaceNormal.z > 0.785398f) {
        data->surfaceContactNormal = surfaceNormal;
    } else if (data->surfaceContactNormal.IsZero3()) {
        data->surfaceContactNormal = MakeVec3(0.0f, 0.0f, 1.0f);
    }
}

// 0x0053fb80 (PDB: 0x00541b80 / ?SPLINEVEHICLEOBJ_UpdateSpline@@YAXPAUInstance@@PAUSplineVehicleObjData@@PBUSplineVehicleObjProp@@@Z)
// Note: Retail body at 0x0053fb80 jumps to SecuROM stub (ds:0x1bf5aec).
void SPLINEVEHICLEOBJ_UpdateSpline(
    Instance* /*instance*/,
    SplineVehicleObjData* data,
    const SplineVehicleObjProp* /*prop*/)
{
    MultiSpline* spline = data->spline;
    if (spline == nullptr) {
        return;
    }
    if (data->splineJointData.state == 4) {
        return;
    }
    if (data->splineJointData.state == 1) {
        spline->Step(gameTrackerX.timeMult);
    } else if (data->splineJointData.state == 0) {
        spline->Step(-gameTrackerX.timeMult);
    }
}

// 0x0053fc60 (PDB: 0x00541c60 / ?SPLINEVEHICLEOBJ_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_Process(Instance* instance, GameTracker* /*gameTracker*/)
{
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);

    G2EmulationInstancePlayAnimation(instance);
    SPLINEVEHICLEOBJ_UpdateSpline(instance, data, prop);
    SPLINEVEHICLEOBJ_UpdateWheelsAndSuspension(instance, data, prop);
    SPLINEVEHICLEOBJ_DoAvoidance(instance, data, prop);

    Instance* enemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
    Instance* gunner = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->gunnerInstance));

    if (enemy != nullptr && data->joint != nullptr) {
        bool shouldCrash = false;
        if ((enemy->iflags & 0x20u) != 0u) {
            shouldCrash = true;
        } else if (enemy->matrix != nullptr && enemy->matrix[0].col2.z <= -0.5f) {
            shouldCrash = true;
        } else if (INSTANCE_Query(enemy, 1) == 0x200u &&
                   static_cast<float>(INSTANCE_Query(enemy, 0x1d)) <= 0.0f) {
            shouldCrash = true;
        } else if (gunner != nullptr &&
                   INSTANCE_Query(gunner, 1) == 0x200u &&
                   static_cast<float>(INSTANCE_Query(gunner, 0x1d)) <= 0.0f) {
            shouldCrash = true;
        }

        if (shouldCrash) {
            SPLINEVEHICLEOBJ_DestroyJoint(instance, data, prop, 1);
        }
    }

    if (gunner != nullptr && (gunner->iflags & 0x20u) != 0u) {
        INSTANCE_SetHandle(&data->gunnerInstance, nullptr);
    }

    if (data->splineVehicleState == 2 && instance->body != nullptr) {
        cdc::Matrix camMat;
        camMat.Build(theCamera.core.Rotation);
        cdc::Vector3 camForward = FromVec(camMat.col1);

        cdc::Vector3 toVehicle = MakeVec3(
            instance->position.x - theCamera.core.position.x,
            instance->position.y - theCamera.core.position.y,
            instance->position.z - theCamera.core.position.z);
        toVehicle.Normalize3();

        if (cdc::Dot3(camForward, toVehicle) <= 0.0f) {
            if (enemy != nullptr) {
                INSTANCE_KillInstance(enemy);
                INSTANCE_SetHandle(&data->enemyInstance, nullptr);
                if (data->pDeathCounter != nullptr) {
                    ++(*data->pDeathCounter);
                    data->pDeathCounter = nullptr;
                }
            }
            if (data->turretInstance != nullptr) {
                INSTANCE_KillInstance(data->turretInstance);
            }
            data->turretInstance = nullptr;
            INSTANCE_KillInstance(instance);
        }
    }
}

// 0x0053feb0 (PDB: 0x00541eb0 / ?SPLINEVEHICLEOBJ_CalcLean@@YAXPAUInstance@@MMM@Z)
void SPLINEVEHICLEOBJ_CalcLean(Instance* instance, float leanAmount, float minLean, float maxLean)
{
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    float ratio = ((maxLean - minLean) / (2.0f * leanAmount)) * 0.5f + 0.5f;
    data->leanRatio = ClampFloat(ratio, 0.0f, 0.99f);

    Instance* enemy = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->enemyInstance));
    if (enemy != nullptr) {
        INSTANCE_Post(enemy, 0x2010008, reinterpret_cast<int>(&data->leanRatio));
    }
}

// 0x0053ff50 (PDB: 0x00541f50 / ?SPLINEVEHICLEOBJ_SplineJointCallback@@YAXPAUSplineJointParams@@PBVJoint@@M@Z)
void SPLINEVEHICLEOBJ_SplineJointCallback(SplineJointParams* params, const Joint* joint, float dt)
{
    Body* body = joint->GetBody2();
    Instance* instance = static_cast<Instance*>(body->GetClientData());
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    SplineVehicleSplineJointProp jointProp = prop->splineJointProp;
    MultiSpline* spline = data->spline;

    bool atBegin = spline->AtBegin();
    bool atEnd = spline->AtEnd();

    params->minMotorForce = -data->splineJointData.maxMotorForce;
    params->maxMotorForce = data->splineJointData.maxMotorForce;
    params->maxLateralForce = (jointProp.splineMaxLateralForce >= 0.0f)
        ? jointProp.splineMaxLateralForce
        : kMaxFloat;
    params->maxTorque = (jointProp.splineMaxTorque >= 0.0f)
        ? jointProp.splineMaxTorque
        : kMaxFloat;

    if (spline->positional != nullptr) {
        if (data->splineJointData.state == 4) {
            cdc::Vector3 anchor2 = joint->GetAnchor2();
            params->position = spline->FindTargetLocal(anchor2);

            cdc::Vector3 splineDir = spline->GetVelocity();
            if (!splineDir.IsZero3()) {
                splineDir.Normalize3();
            }

            cdc::Vector3 linVel = body->GetLinearVelocity();
            cdc::Vector3 velPerSec = MakeVec3(
                linVel.x * kFramesPerSec,
                linVel.y * kFramesPerSec,
                linVel.z * kFramesPerSec);
            data->currentVelocityPerSec = velPerSec;
            params->direction = splineDir;

            float maxLeanRad = prop->maxLeanAngle * kDegToRad;
            float facingAngle = MATH3D_AngleFromVector(&splineDir);
            if (prop->vehicleType == 0) {
                float prevLean = data->leanAmount;
                data->leanAmount = 0.0f;
                float speedRatio = data->splineJointData.velocityOverride / prop->splineJointProp.splineVelocityMax;
                float targetLean = ClampFloat(
                    (data->previousFacingAngle - facingAngle) * speedRatio * prop->leanSensitivity,
                    -maxLeanRad,
                    maxLeanRad);
                data->previousFacingAngle = facingAngle;
                float newLean = targetLean * 0.25f + prevLean * 0.75f;
                data->leanAmount = newLean;
                SPLINEVEHICLEOBJ_CalcLean(instance, newLean, prevLean, maxLeanRad);
            }

            if (data->timeSinceLastPlayerUpdate >= 1.0f) {
                float minDist = prop->minDistanceToKeepFromPlayer;
                if (data->pMinDistance != nullptr && *data->pMinDistance != 0) {
                    minDist = static_cast<float>(*data->pMinDistance);
                }
                float maxDist = prop->maxDistanceToKeepFromPlayer;
                if (data->pMaxDistance != nullptr && *data->pMaxDistance != 0) {
                    maxDist = static_cast<float>(*data->pMaxDistance);
                }

                Instance* playerInst = static_cast<Instance*>(gameTrackerX.playerInstance);
                cdc::Vector3 predictedSelf = MakeVec3(
                    instance->position.x + velPerSec.x * prop->movementPredictionTime,
                    instance->position.y + velPerSec.y * prop->movementPredictionTime,
                    instance->position.z + velPerSec.z * prop->movementPredictionTime);

                float invFrameDt = kFramesPerSec / gameTrackerX.timeMult;
                cdc::Vector3 playerVel = MakeVec3(
                    (playerInst->position.x - playerInst->oldPos.x) * invFrameDt,
                    (playerInst->position.y - playerInst->oldPos.y) * invFrameDt,
                    (playerInst->position.z - playerInst->oldPos.z) * invFrameDt);

                if (globalRaziel->vehicle != nullptr && globalRaziel->vehicle->body != nullptr) {
                    cdc::Vector3 vehVel = globalRaziel->vehicle->body->GetLinearVelocity();
                    playerVel = MakeVec3(
                        vehVel.x * kFramesPerSec,
                        vehVel.y * kFramesPerSec,
                        vehVel.z * kFramesPerSec);
                }

                cdc::Vector3 predictedPlayer = MakeVec3(
                    playerInst->position.x + playerVel.x * prop->movementPredictionTime,
                    playerInst->position.y + playerVel.y * prop->movementPredictionTime,
                    playerInst->position.z + playerVel.z * prop->movementPredictionTime);

                cdc::Vector3 delta = MakeVec3(
                    predictedSelf.x - predictedPlayer.x,
                    predictedSelf.y - predictedPlayer.y,
                    predictedSelf.z - predictedPlayer.z);
                float signedDist = cdc::Dot3(delta, splineDir);

                if (signedDist > maxDist) {
                    data->drivingDecision = 2;
                    data->timeSinceLastPlayerUpdate = 0.0f;
                } else if (signedDist < minDist) {
                    data->drivingDecision = 0;
                    data->timeSinceLastPlayerUpdate = 0.0f;
                } else {
                    float playerForwardSpeed = cdc::Dot3(playerVel, splineDir);
                    if (playerForwardSpeed > data->splineJointData.velocityOverride + 500.0f) {
                        data->drivingDecision = 0;
                        data->timeSinceLastPlayerUpdate = 0.0f;
                    } else if (playerForwardSpeed < data->splineJointData.velocityOverride - 500.0f) {
                        data->drivingDecision = 2;
                        data->timeSinceLastPlayerUpdate = 0.0f;
                    } else {
                        data->drivingDecision = 1;
                        data->timeSinceLastPlayerUpdate = 0.0f;
                    }
                }
            } else {
                data->timeSinceLastPlayerUpdate += dt;
            }

            if ((data->flags & 0x01u) != 0u) {
                data->flags &= ~0x01u;
                data->drivingDecision = 0;
            } else if ((data->flags & 0x02u) != 0u) {
                data->flags &= ~0x02u;
                data->drivingDecision = 2;
            }

            if (data->pVelocityOverride != nullptr && *data->pVelocityOverride > 0) {
                data->splineJointData.velocityOverride =
                    static_cast<float>(*data->pVelocityOverride) * 0.01f +
                    data->splineJointData.velocityOverride * 0.99f;
            } else if (data->drivingDecision == 0 &&
                       data->splineJointData.velocityOverride < prop->splineJointProp.splineVelocityMax) {
                data->splineJointData.velocityOverride +=
                    dt * kVelStepScale * prop->splineJointProp.splineVelocityChangePerSecond;
                if (prop->vehicleType == 2) {
                    data->leanAmount = ClampFloat(
                        data->leanAmount + prop->leanSensitivity,
                        prop->maxLeanAngle * kNegDegToRad,
                        prop->maxLeanAngle * kDegToRad);
                }
            } else if (data->drivingDecision == 2 &&
                       data->splineJointData.velocityOverride > prop->splineJointProp.splineVelocityMin) {
                data->splineJointData.velocityOverride -=
                    dt * kVelStepScale * prop->splineJointProp.splineVelocityChangePerSecond;
                if (prop->vehicleType == 2) {
                    data->leanAmount = ClampFloat(
                        data->leanAmount - prop->leanSensitivity,
                        prop->maxLeanAngle * kNegDegToRad,
                        prop->maxLeanAngle * kDegToRad);
                }
            } else if (prop->vehicleType == 2) {
                if (data->leanAmount > 0.01f) {
                    data->leanAmount = ClampFloat(
                        data->leanAmount - prop->leanSensitivity,
                        prop->maxLeanAngle * kNegDegToRad,
                        prop->maxLeanAngle * kDegToRad);
                } else if (data->leanAmount < 0.01f) {
                    data->leanAmount = ClampFloat(
                        data->leanAmount + prop->leanSensitivity,
                        prop->maxLeanAngle * kNegDegToRad,
                        prop->maxLeanAngle * kDegToRad);
                }
            }

            params->speed = data->splineJointData.velocityOverride * kInvFramesPerSec;

            if (spline->AtBegin()) {
                params->maxMotorForce = kMaxFloat;
                if (params->speed < 0.0f) {
                    params->speed = 0.0f;
                }
            }
            if (spline->AtEnd()) {
                params->minMotorForce = kNegMaxFloat;
                if (params->speed > 0.0f) {
                    params->speed = 0.0f;
                }
                if (prop->endOfSplineAnim != kInvalidAnim) {
                    OBJ_PlayAnimOnce(instance, prop->endOfSplineAnim);
                }
            }
        } else {
            params->position = spline->GetPoint();
            cdc::Vector3 vel = spline->GetVelocity();
            float speed = std::sqrt(cdc::Dot3(vel, vel));
            params->speed = speed;
            if (speed != 0.0f) {
                vel.Normalize3();
            }
            params->direction = vel;
        }
    } else {
        if (instance->intro != nullptr) {
            params->position = FromVec(instance->intro->position);
        }
        params->direction = MakeVec3(0.0f, 0.0f, 0.0f);
        params->speed = 0.0f;
    }

    if (atBegin) {
        data->splineJointData.status = 1;
    } else {
        data->splineJointData.status = atEnd ? 2 : 0;
    }

    cdc::Vector3 forward = spline->GetVelocity();
    cdc::Vector3 worldUp = MakeVec3(0.0f, 0.0f, 1.0f);

    if (prop->vehicleType == 0 || prop->vehicleType == 1) {
        params->position.z = data->surfaceContactPosition.z;
    }

    if (prop->vehicleType == 2) {
        data->hoverIncrement += 2.0f;
        float h = data->hoverIncrement;
        data->hoverOffset.x = (std::cos(0.03141f * h + 0.179f) + std::sin(0.0297f * h + 0.324f)) * 100.0f;
        data->hoverOffset.y = (std::cos(0.00291f * h + 0.877f) - std::sin(0.0117f * h + 0.024f)) * 100.0f;
        data->hoverOffset.z = (std::sin(0.0271f * h + 0.169f) - std::cos(0.008641f * h + 0.521f)) * 100.0f;
        params->position.x += data->hoverOffset.x;
        params->position.y += data->hoverOffset.y;
        params->position.z += data->hoverOffset.z;
    }

    float velT = (data->splineJointData.velocityOverride - prop->splineJointProp.splineVelocityMin) /
        (prop->splineJointProp.splineVelocityMax - prop->splineJointProp.splineVelocityMin);
    cdc::Vector3 upVec;

    if (prop->vehicleType == 0) {
        float invT = 1.0f - velT;
        upVec = MakeVec3(
            worldUp.x * invT + data->surfaceContactNormal.x * velT,
            worldUp.y * invT + data->surfaceContactNormal.y * velT,
            worldUp.z * invT + data->surfaceContactNormal.z * velT);
        if (!forward.IsZero3()) {
            cdc::Quat leanQ;
            leanQ.Build(forward, data->leanAmount);
            upVec = leanQ.Rotate(upVec);
        }
        if (!upVec.IsZero3()) {
            upVec.Normalize3();
        }
    } else if (prop->vehicleType == 2) {
        if (!forward.IsZero3()) {
            forward.Normalize3();
        }
        cdc::Vector3 rightAxis = Cross3(forward, worldUp);
        cdc::Quat pitchQ;
        pitchQ.Build(rightAxis, -data->leanAmount);
        upVec = pitchQ.Rotate(worldUp);
    } else {
        upVec = data->surfaceContactNormal;
    }

    if (forward.IsZero3()) {
        params->quaternion = MakeIdentityQuat();
        return;
    }

    forward.Normalize3();
    cdc::Vector3 rightVec = Cross3(forward, upVec);
    float rightLenSq = cdc::Dot3(rightVec, rightVec);
    if (rightLenSq <= 0.0001f) {
        params->quaternion = MakeIdentityQuat();
    } else {
        rightVec.Normalize3();
    }

    cdc::Vector3 orthoForward = Cross3(upVec, rightVec);
    orthoForward.Normalize3();

    cdc::Matrix rotMat;
    rotMat.Build(rightVec, orthoForward, upVec);
    cdc::Quat q;
    q.Build(rotMat);
    params->quaternion = q;
}

// 0x00541cf0 (PDB: 0x00543cf0 / ?SPLINEVEHICLEOBJ_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_Init(Instance* instance, GameTracker* /*gameTracker*/)
{
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);

    if ((instance->iflags & 0x20000u) != 0u) {
        SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
        if (data->spline != nullptr) {
            cdc::Alloc::Default()->Free(data->spline);
            data->spline = nullptr;
        }
        if (data->sound != nullptr) {
            data->sound->Stop();
            cdc::Alloc::Default()->Free(data->sound);
            data->sound = nullptr;
        }
        return;
    }

    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(
        cdc::Alloc::Default()->Alloc(sizeof(SplineVehicleObjData), cdc::kMemTagDefault));
    instance->extraData = data;

    data->state.mode = 0x1001u;
    data->splineVehicleState = 0;
    data->currentStreamUnitID = -1;
    data->state.handler = nullptr;
    data->spline = nullptr;

    void* soundMem = cdc::Alloc::Default()->Alloc(sizeof(VehicleSound), cdc::kMemTagDefault);
    if (soundMem != nullptr) {
        data->sound = new (soundMem) VehicleSound(prop->soundDrive, instance->object->name);
    } else {
        data->sound = nullptr;
    }

    data->hoverOffset = MakeVec3(0.0f, 0.0f, 0.0f);
    data->mph = 0.0f;
    data->relativemph = 0.0f;
    data->rpm = 0.0f;
    data->brakestrength = 0.0f;
    data->gear = 0;
    data->hoverIncrement = 0.0f;
    data->currentVelocityPerSec = MakeVec3(0.0f, 0.0f, 0.0f);

    INSTANCE_SetHandle(&data->enemyInstance, nullptr);
    INSTANCE_SetHandle(&data->gunnerInstance, nullptr);
    data->turretInstance = nullptr;

    data->splineJointData.maxMotorForce = kMaxFloat;
    data->splineJointData.jointIndex = 0;
    data->splineJointData.status = 1;
    data->splineJointData.state = 4;
    data->splineJointData.playback = 2;
    data->splineJointData.currentMotorForce = 0.0f;

    gSplineRandSeed = gSplineRandSeed * 0x41c64e6du + 0x3039u;
    int randDelay = static_cast<int>((gSplineRandSeed >> 16) & 0x7fffu) % 30;

    data->drivingDecision = 0;
    data->splineJointData.currentVelocity = 0.0f;
    data->splineJointData.velocityOverride = 0.0f;
    data->joint = nullptr;
    data->conicalJoint = nullptr;
    data->numWheels = 0;
    data->surfaceMaterialType = 0;
    data->timeSinceLastPlayerUpdate = static_cast<float>(randDelay);
    data->surfaceContactNormal = MakeVec3(0.0f, 0.0f, 1.0f);
    data->surfaceContactPosition = MakeVec3(0.0f, 0.0f, 0.0f);
    data->previousFacingAngle = instance->rotation.z;
    data->flags = 0;
    data->leanRatio = 0.0f;
    data->leanAmount = 0.0f;
    data->pDeathCounter = nullptr;
    data->pMinDistance = nullptr;
    data->pMaxDistance = nullptr;
    data->pVelocityOverride = nullptr;

    data->wasHitData.lastHitTime = 0;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;

    G2EmulationInstanceSetTotalSections(instance, 1);
    Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
    OBJ_SwitchState(instance, SPLINEVEHICLEOBJ_MessageHandler, 0);

    if (instance->body != nullptr || instance->animatedGeoms != nullptr) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }
    if ((instance->object->oflags2 & 0x200000u) != 0u) {
        MULTIBODY_CreateBodyFromModel(instance, 0, prop->rigidBodyProp, nullptr);
    }

    instance->maxCheckeeDistance = 2048.0f;

    for (int i = 0; i < SplineVehicleObjProp::MAX_WHEELS; ++i) {
        const SplineWheelProp* wp = prop->wheelProps[i];
        if (wp == nullptr) {
            continue;
        }

        const HModel* hmodel = instance->hModelList;
        const HSphere* foundSphere = nullptr;
        const HMarker* foundMarker = nullptr;

        for (int p = 0; p < hmodel->numHPrims; ++p) {
            const HPrim& prim = hmodel->hPrimList[p];
            if (prim.type == 1) {
                const HSphere* sphere = prim.data.hsphere;
                if (sphere->id != 2 && static_cast<uint8_t>(sphere->rank) == wp->sphereRank) {
                    foundSphere = sphere;
                }
            } else if (prim.type == 8) {
                const HMarker* marker = prim.data.hmarker;
                if (marker->index == static_cast<int>(wp->hardPointMarkerId)) {
                    foundMarker = marker;
                }
            }
        }

        if (foundSphere != nullptr && foundMarker != nullptr) {
            cdc::Vector3 anchor = MakeVec3(
                static_cast<float>(foundSphere->pos[0]) - instance->centerOfMass.x,
                static_cast<float>(foundSphere->pos[1]) - instance->centerOfMass.y,
                foundMarker->pz - instance->centerOfMass.z);
            float initialLen = foundMarker->pz - static_cast<float>(foundSphere->pos[2]);
            float radius = static_cast<float>(foundSphere->radius);
            SPLINEVEHICLEOBJ_AddWheel(instance, wp->springLength, anchor, initialLen, radius);
        }
    }
}

// 0x00542210 (PDB: 0x00544210 / ?SPLINEVEHICLEOBJ_AdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SPLINEVEHICLEOBJ_AdditionalCollide(Instance* instance, GameTracker* /*gameTracker*/)
{
    const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);
    Joint* joint = data->joint;

    if (joint == nullptr) {
        data->splineJointData.currentMotorForce = 0.0f;
        data->splineJointData.currentVelocity = 0.0f;
        data->splineJointData.state = 2;
        if (data->sound != nullptr) {
            data->sound->Stop();
        }
        SPLINEVEHICLEOBJ_UpdatePose(instance);
        return;
    }

    data->splineJointData.currentMotorForce = joint->GetSplineMotorForce();

    if (data->spline->positional != nullptr) {
        cdc::Vector3 splineDir = data->spline->GetVelocity();
        if (!splineDir.IsZero3()) {
            splineDir.Normalize3();
        }
        cdc::Vector3 bodyVel = joint->GetBody2()->GetLinearVelocity();
        data->splineJointData.currentVelocity = cdc::Dot3(bodyVel, splineDir);
    } else {
        data->splineJointData.currentVelocity = 0.0f;
    }

    if (data->sound == nullptr) {
        SPLINEVEHICLEOBJ_UpdatePose(instance);
        return;
    }

    cdc::Quat bodyQ = instance->body->GetQuaternion();
    cdc::Vector3 forward = bodyQ.Rotate(MakeVec3(0.0f, -1.0f, 0.0f));
    cdc::Vector3 bodyVel = instance->body->GetLinearVelocity();

    data->mph = cdc::Dot3(forward, bodyVel) * kConvertToMPH;

    cdc::Vector3 avgFloorVel = MakeVec3(0.0f, 0.0f, 0.0f);
    float floorCount = 0.0f;
    for (int i = 0; i < data->numWheels; ++i) {
        if (data->wheel[i].floor != nullptr) {
            floorCount += 1.0f;
            cdc::Vector3 fv = data->wheel[i].floor->GetLinearVelocity();
            avgFloorVel.x += fv.x;
            avgFloorVel.y += fv.y;
            avgFloorVel.z += fv.z;
        }
    }
    if (floorCount != 0.0f) {
        float invCount = 1.0f / floorCount;
        avgFloorVel.x *= invCount;
        avgFloorVel.y *= invCount;
        avgFloorVel.z *= invCount;
    }

    cdc::Vector3 relVel = MakeVec3(
        bodyVel.x - avgFloorVel.x,
        bodyVel.y - avgFloorVel.y,
        bodyVel.z - avgFloorVel.z);
    float relMph = cdc::Dot3(relVel, forward) * kConvertToMPH;
    data->relativemph = relMph;

    if (data->drivingDecision == 2) {
        data->brakestrength = ClampFloat(data->brakestrength + 0.1f, 0.0f, 1.0f);
    } else {
        data->brakestrength = ClampFloat(data->brakestrength - 0.2f, 0.0f, 1.0f);
    }

    float prevRpm = data->rpm;
    float wheelRadius = (data->numWheels > 0) ? data->wheel[0].radius : 150.0f;
    float invRadius = 1.0f / wheelRadius;
    float wheelRpm = invRadius * data->splineJointData.velocityOverride * kRpmFactor;
    float maxWheelRpm = invRadius * prop->splineJointProp.splineVelocityMax * kRpmFactor;
    float topGearScale = prop->maxRPM / (maxWheelRpm * prop->gears[prop->numGears - 1]);

    int gear = data->gear;
    float rpm = wheelRpm * prop->gears[gear] * topGearScale;
    data->rpm = rpm;

    if (rpm - prevRpm > 0.0f) {
        if (rpm > prop->upShiftRPM && gear < static_cast<int>(prop->numGears) - 1) {
            ++gear;
            data->gear = gear;
            data->rpm = wheelRpm * prop->gears[gear];
        }
    } else {
        if (rpm < prop->downShiftRPM && gear > 0) {
            --gear;
            data->gear = gear;
            data->rpm = wheelRpm * prop->gears[gear];
        }
    }

    data->rpm = ClampFloat(data->rpm, prop->minRPM, prop->maxRPM);

    VehicleSoundReport report;
    report.airSpeed = data->mph;
    report.groundSpeed = relMph;
    report.engineRPM = data->rpm;
    report.brake = data->brakestrength;
    report.suspension = 0.0f;
    report.material = data->surfaceMaterialType;
    report.position = instance->position;
    for (int i = 0; i < data->numWheels; ++i) {
        report.suspension += data->wheel[i].suspensionForce;
    }

    data->sound->SetInputs(report);
    data->sound->ApplyInputs();

    SPLINEVEHICLEOBJ_UpdatePose(instance);
}

// 0x00542700 (PDB: 0x00544700 / ?SPLINEVEHICLEOBJ_Query@@YAIPAUInstance@@I@Z)
unsigned int SPLINEVEHICLEOBJ_Query(Instance* instance, unsigned int query)
{
    SplineVehicleObjData* data = static_cast<SplineVehicleObjData*>(instance->extraData);

    switch (query) {
    case 0x1:
        return 0x20u;

    case 0xc: {
        if (instance->body != nullptr) {
            // Retail builds a stack-local Matrix from body quat/pos and returns its address.
            static cdc::Matrix sBodyMatrix;
            cdc::Vector3 pos = instance->body->GetPosition();
            cdc::Quat q = instance->body->GetQuaternion();
            sBodyMatrix.Build(q, pos);
            return reinterpret_cast<unsigned int>(&sBodyMatrix);
        }
        return reinterpret_cast<unsigned int>(instance->matrix);
    }

    case 0x52:
    case 0x55:
        return 0u;

    case 0xcc: {
        const SplineVehicleObjProp* prop = static_cast<const SplineVehicleObjProp*>(instance->data);
        return reinterpret_cast<unsigned int>(prop->rigidBodyProp);
    }

    case 0xcf: {
        cdc::Vector3 offset = MakeVec3(0.0f, 0.0f, 0.0f);
        if (instance->hModelList != nullptr) {
            const HModel& hmodel = instance->hModelList[instance->currentBaseModel];
            for (int i = 0; i < hmodel.numHPrims; ++i) {
                const HPrim& prim = hmodel.hPrimList[i];
                if (prim.type == 1 && prim.data.hsphere->id == 2) {
                    const HSphere* s = prim.data.hsphere;
                    cdc::Vector3 localPos = MakeVec3(
                        static_cast<float>(s->pos[0]),
                        static_cast<float>(s->pos[1]),
                        static_cast<float>(s->pos[2]));
                    cdc::Vector worldPos = instance->matrix[0] * localPos;
                    offset = MakeVec3(
                        worldPos.x - instance->position.x,
                        worldPos.y - instance->position.y,
                        worldPos.z - instance->position.z);
                }
            }
        }
        return static_cast<unsigned int>(SetVectorData(offset));
    }

    case 0xeb:
        return static_cast<unsigned int>(QueryWasHit(data->wasHitData));

    case 0xec:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));

    case 0xed:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitAtom(data->wasHitData)));

    case 0xee:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitHPrim(data->wasHitData)));

    case 0xf0:
        return (instance->body != nullptr && instance->body->IsSleeping()) ? 1u : 0u;

    case 0xf3:
        return (data->joint == nullptr) ? 1u : 0u;

    case 0xf4:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetReactionForce().Len3()))
            : 0u;

    case 0xf5:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetReactionTorque().Len3()))
            : 0u;

    case 0xf6:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetRevoluteAngle() * kRadToDeg))
            : 0u;

    case 0xf7:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetRevoluteAngleSpeed() * kRadSecToDegPerFrame))
            : 0u;

    case 0xf8:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPrismaticTranslation()))
            : 0u;

    case 0xf9:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPrismaticTranslationSpeed() * kFramesPerSec))
            : 0u;

    case 0xfa:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPlanarTranslation1()))
            : 0u;

    case 0xfb:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPlanarTranslation2()))
            : 0u;

    case 0xfc:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPlanarAngle() * kRadToDeg))
            : 0u;

    case 0xfd:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPlanarTranslationSpeed1() * kFramesPerSec))
            : 0u;

    case 0xfe:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPlanarTranslationSpeed2() * kFramesPerSec))
            : 0u;

    case 0xff:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetPlanarAngleSpeed() * kRadSecToDegPerFrame))
            : 0u;

    case 0x106:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetUniversalAngle1() * kRadToDeg))
            : 0u;

    case 0x107:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetUniversalAngleSpeed1() * kRadSecToDegPerFrame))
            : 0u;

    case 0x108:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetUniversalAngle2() * kRadToDeg))
            : 0u;

    case 0x109:
        return (data->joint != nullptr)
            ? static_cast<unsigned int>(static_cast<int>(data->joint->GetUniversalAngleSpeed2() * kRadSecToDegPerFrame))
            : 0u;

    case 0x115:
        return static_cast<unsigned int>(static_cast<int>(static_cast<int8_t>(data->splineJointData.status)));

    case 0x116:
        return static_cast<unsigned int>(data->splineJointData.state);

    case 0x117:
        return static_cast<unsigned int>(static_cast<int>(data->splineJointData.currentVelocity));

    case 0x118:
        return static_cast<unsigned int>(static_cast<int>(data->splineJointData.currentMotorForce));

    default:
        return ObjectQuery(instance, query);
    }
}
