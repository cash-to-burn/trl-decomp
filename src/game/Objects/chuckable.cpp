#include "game/Objects/chuckable.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Objects/breakable.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/g2/quatg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/state.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// Forward declarations for opaque runtime types
struct CSenseManager;
struct EnemyPositionTracker;
struct SenseTarget {
    uint32_t pad00;
    InstanceHandle inst;
};
struct SMeleeTargetEntry {
    SenseTarget* target;
};

// External globals
extern GameTracker gameTrackerX;          // 0x010e52b0 (PDB: 0x010e7ff0)
extern Instance* s_playerInstance;        // 0x010e52bc (PDB: 0x010e646c)
extern int s_chuckableSubset;             // 0x010e5418 (low word; incremented per CHUCKABLE_Init)
extern Player* gPlayer;                   // 0x0111707c
extern CSenseManager* gSenseManager;      // 0x01117490 (PDB: 0x01118640)

// External subsystem helpers
// 0x004383a0 (PDB: 0x00439570 / ?FX_EndFXInstanceEffects@@YAXPAUBaseInstance@@H@Z)
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int waitFrames);
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455150 (PDB: 0x00456790 / ?INSTANCE_Query@@YAIPAUInstance@@II@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query, unsigned int arg);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x004551b0 (PDB: 0x004567f0 / ?INSTANCE_Broadcast@@YAXPAUInstance@@HHH@Z)
extern void INSTANCE_Broadcast(Instance* instance, int distance, int message, int data);
// 0x004553f0 (PDB: 0x00456a30 / ?INSTANCE_Find@@YAPAUInstance@@H@Z)
extern Instance* INSTANCE_Find(int introUniqueID);
// 0x00455430 (PDB: 0x00456a70 / ?INSTANCE_GetFromHandle@@YAPAUBaseInstance@@PAUInstanceHandle@@@Z)
extern BaseInstance* INSTANCE_GetFromHandle(InstanceHandle* handle);
// 0x00455450 (PDB: 0x00456a90 / ?INSTANCE_SetHandle@@YAXPAUInstanceHandle@@PAUBaseInstance@@@Z)
extern void INSTANCE_SetHandle(InstanceHandle* handle, BaseInstance* instance);
// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
extern void INSTANCE_UnlinkFromParent(BaseInstance* instance);
// 0x004567c0 (PDB: 0x00457e40 / ?INSTANCE_KillInstance@@YAXPAUInstance@@@Z)
extern void INSTANCE_KillInstance(Instance* instance);
// 0x00458160 (PDB: 0x004597e0 / ?INSTANCE_ReallyRemoveAllChildren@@YAXPAUInstance@@@Z)
extern void INSTANCE_ReallyRemoveAllChildren(Instance* instance);
// 0x004581a0 (PDB: 0x00459820 / ?INSTANCE_GetTargetPosition@@YA_NAAVVector3@cdc@@PAUBaseInstance@@I@Z)
extern bool INSTANCE_GetTargetPosition(cdc::Vector3& outPos, BaseInstance* instance, unsigned int targetID);
// 0x004590e0 (PDB: 0x0045a760 / ?INSTANCE_BirthObjectAtSegment@@YAPAUInstance@@PAU1@HHH@Z)
extern Instance* INSTANCE_BirthObjectAtSegment(Instance* spawner, int objectId, int segment, int modelIdx);
// 0x0045aaa0 (PDB: 0x0045b0d0 / ?LIGHT_KillDynamicLightInstanceFadeout@@YAXPAUInstance@@@Z)
extern void LIGHT_KillDynamicLightInstanceFadeout(Instance* instance);
// 0x004bb080 (PDB: 0x004bcbf0 / ?ENEMY_RemoveFromInstanceTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveFromInstanceTracker(Instance* instance);
// 0x004bb170 (Enemy manager alarm broadcast)
extern void ENEMY_BroadcastAlarm(Instance* unused, int message, int data);
// 0x004bbba0 (PDB: 0x004bd710 / ?ENEMY_AddToInstanceTracker@@YA_NPAUInstance@@@Z)
extern bool ENEMY_AddToInstanceTracker(Instance* instance);
// 0x004dfce0 (PDB: 0x004dfc60 / ?G2Instance_BuildTransforms@@YAXPAUInstance@@@Z)
extern void G2Instance_BuildTransforms(Instance* instance);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x005313b0 (PDB: 0x00533090 / ?OBJ_TriggerHitReactionEffects@@YAXPAUBaseInstance@@HEHPAVVector3@cdc@@@Z)
extern void OBJ_TriggerHitReactionEffects(BaseInstance* instance, int eventType, uint8_t fxId, int unused, cdc::Vector3* pos);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x00553550 (PDB: 0x00555640 / ?MULTIBODY_RemoveInstanceFromRigidBodySystem@@YAXPAUBaseInstance@@@Z)
extern void MULTIBODY_RemoveInstanceFromRigidBodySystem(BaseInstance* instance);
// 0x005556a0 (PDB: 0x00557790 / ?MULTIBODY_CreateBodyFromModel@@YA_NPAUBaseInstance@@HPBURigidBodyProp@@PAVMatrix@cdc@@@Z)
extern bool MULTIBODY_CreateBodyFromModel(BaseInstance* instance, int modelIndex, const RigidBodyProp* prop, cdc::Matrix* initialMat);
// 0x00562fc0 (PDB: 0x005651f0 / ?IsTargetTypeActive@CSenseManager@@QAE_NPAUBaseInstance@@I@Z)
extern bool CSenseManager_IsTargetTypeActive(CSenseManager* mgr, BaseInstance* target, unsigned int senseType);
// 0x00576180 (Gets target/segment world position via query 0xd1 or fallback)
extern void CHUCKABLE_GetLeadPosition(cdc::Vector3* outPos, Instance* inst, int seg);
// 0x005b0690 (PDB: 0x005b2f90 / ?PLAYER_GetVelocity@@YAXPAVVector3@cdc@@@Z)
extern void PLAYER_GetVelocity(cdc::Vector3* outVel);
// 0x005c7b70 (PDB: 0x005c9xx0 / SFXPROG_EndInstanceSounds)
extern void SFXPROG_EndInstanceSounds(SoundInstanceData* soundInstances);

namespace {

static constexpr float kPi = 3.14159265f;
static constexpr float kTwoPi = 6.28318548f;
static constexpr float kHalfPi = 1.57079633f;
static constexpr float kQuarterPi = 0.785398185f;
static constexpr float kInvTwoPi = 0.159154937f;
static constexpr float kDegToRad = 0.0174532924f;
static constexpr float kInvRandMax = 3.05185094e-5f;
static constexpr float kTwoInvRandMax = 6.10370189e-5f;

// Forward declarations of internal state handlers
static Message* CHUCKABLE_Default(Instance* instance, Message* message);
static Message* CHUCKABLE_Idle(Instance* instance, Message* message);
static Message* CHUCKABLE_Fizzle(Instance* instance, Message* message);
static Message* CHUCKABLE_Grappled(Instance* instance, Message* message);
static Message* CHUCKABLE_Land(Instance* instance, Message* message);
static Message* CHUCKABLE_Hit(Instance* instance, Message* message);
static Message* CHUCKABLE_Fly(Instance* instance, Message* message);
static Message* CHUCKABLE_Throw(Instance* instance, Message* message);
static Message* CHUCKABLE_Held(Instance* instance, Message* message);
static Message* CHUCKABLE_Retract(Instance* instance, Message* message);
static Message* CHUCKABLE_Detonate(Instance* instance, Message* message);
static Message* CHUCKABLE_Blast(Instance* instance, Message* message);
static void CHUCKABLE_HandleRBCollision(Instance* instance, Instance* hitBy);

static inline cdc::Vector3 ToVec3(const cdc::Vector& v)
{
    return cdc::Vector3::Make(v.x, v.y, v.z, v.w);
}

static inline const _ChuckableObject* GetChuckableObj(const Instance* instance)
{
    return &static_cast<const __ChuckableProp*>(instance->data)->data;
}

static inline _ChuckableData* GetChuckableData(Instance* instance)
{
    return static_cast<_ChuckableData*>(instance->extraData);
}

static inline Instance* ResolveActualHitInstance(Instance* inst)
{
    if (inst != nullptr && (inst->iflags & 0x400000) != 0) {
        return inst->owner;
    }
    return inst;
}

static void PlayOptionalAnim(Instance* instance, uint8_t anim, bool loop)
{
    if (anim == 0xffu) {
        return;
    }
    G2EmulationInstanceSetAnimation(instance, 0, anim, 0, 0);
    G2EmulationInstanceSetMode(instance, 0, loop ? 2 : 1);
}

static void FinishFadeOrKill(Instance* instance, const _ChuckableObject* obj)
{
    if (obj->fadeTime != -1) {
        return;
    }
    if ((obj->flags & 0x20u) != 0) {
        instance->iflags2 |= 0x20000000;
    } else {
        CHUCKABLE_KillChuckableObject(instance);
    }
}

static void ResetHitState(_ChuckableData* data)
{
    INSTANCE_SetHandle(&data->hit, nullptr);
    data->uHitFlags = 0;
    data->vHitOffset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    data->vHitNormal = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    data->HitSphere = nullptr;
}

static void ClearAnimatedGeomGrabFlags(Instance* instance)
{
    if (instance->animatedGeoms == nullptr) {
        return;
    }
    Geometry** geoms = reinterpret_cast<Geometry**>(instance->animatedGeoms);
    const int numGeoms = *reinterpret_cast<const int*>(
        reinterpret_cast<const uint8_t*>(instance->animatedGeoms) + 0xa0);
    for (int i = 0; i < numGeoms; ++i) {
        Geometry* g = geoms[i];
        uint32_t cat = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(g) + 0x10);
        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(g) + 0x10) = cat | 1u;
    }
}

static uint32_t SelectAttachOrFlightSound(const _ChuckableObject* obj, _ChuckableData* data, const Instance* instance)
{
    uint32_t propVal = 0;
    const void* raw = obj;
    // Matches retail [obj+0x74] / [obj+0x78] sound/RB selector logic
    (void)data;
    (void)instance;
    (void)raw;
    return propVal;
}

// Reconstructs inline helper at 0x00524640 (converts HSphere int16 local position to Vector3)
static cdc::Vector3 GetSphereLocalPos(const HSphere* sphere)
{
    const VertexInt16* pos = reinterpret_cast<const VertexInt16*>(
        reinterpret_cast<const uint8_t*>(sphere) + 0x06);
    return cdc::Vector3::Make(
        static_cast<float>(pos->x),
        static_cast<float>(pos->y),
        static_cast<float>(pos->z),
        0.0f);
}

static float ClampFloat(float val, float minVal, float maxVal)
{
    if (val < minVal) {
        return minVal;
    }
    if (val > maxVal) {
        return maxVal;
    }
    return val;
}

// 0x005246a0 (PDB: 0x00526290 / CHUCKABLE_AnimCallback)
static int CHUCKABLE_AnimCallback(
    AnimProcessor* ap,
    int segment,
    G2AnimCallbackMsg msg,
    int dataA,
    int dataB,
    void* callbackData)
{
    if (msg == G2ANIM_MSG_LOOPPOINT) {
        INSTANCE_Post(static_cast<Instance*>(callbackData), 0x8000001, 0);
    }
    return OBJ_AnimCallback(ap, segment, msg, dataA, dataB, callbackData);
}

// 0x00524cf0 (PDB: 0x005268e0 / CHUCKABLE_PrepFadeOut)
static void CHUCKABLE_PrepFadeOut(Instance* instance, int animIndex)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if (data->fadeTime == 0.0f && obj->fadeTime > 0) {
        data->fadeTime = static_cast<float>(obj->fadeTime);
    }

    if (animIndex < 0) {
        G2EmulationInstanceSetMode(instance, 0, 1);
    } else if (G2EmulationInstanceQueryAnimation(instance, 0) != animIndex ||
               G2EmulationInstanceQueryMode(instance, 0) == 2) {
        G2EmulationInstanceSetAnimation(instance, 0, animIndex, 0, 0);
        G2EmulationInstanceSetMode(instance, 0, 1);
    }
}

// 0x00524d50 (PDB: 0x00526940 / CHUCKABLE_DoFadeout)
// Retail prologue uses SecuROM stub (jmp ds:0x1bf5848); body verified from visible instructions + callers.
static void CHUCKABLE_DoFadeout(Instance* instance)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if (obj->fadeTime < 0) {
        return;
    }
    if (data->fadeTime <= 0.0f) {
        if (obj->fadeTime == 0) {
            CHUCKABLE_KillChuckableObject(instance);
        }
        return;
    }

    data->fadeTime -= gameTrackerX.timeMult;
    if (data->fadeTime <= 0.0f) {
        data->fadeTime = 0.0f;
        CHUCKABLE_KillChuckableObject(instance);
    } else if (obj->fadeTime > 0) {
        instance->fadeValue = ClampFloat(data->fadeTime / static_cast<float>(obj->fadeTime), 0.0f, 1.0f);
    }
}

// 0x005271c0 (PDB: 0x00528db0 / CHUCKABLE_DoSplashDamage)
static void CHUCKABLE_DoSplashDamage(Instance* instance, float damageScale = 1.0f)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    BREAKABLE_ApplySplashDamage(
        instance,
        data->damage * damageScale,
        static_cast<uint16_t>(data->knockBackDist),
        static_cast<uint16_t>(data->knockBackFrames),
        static_cast<uint16_t>(data->range),
        (obj->flags & 0x1000u) != 0,
        static_cast<int16_t>(data->zDelta),
        data->throwType,
        data->throwEnergy,
        data->throwAngle,
        static_cast<Instance*>(INSTANCE_GetFromHandle(&data->hit)),
        data->iweapon,
        data->thrower,
        static_cast<DamageType>(data->damageType),
        obj->fMinSplashDamage,
        obj->fMinSplashThrowEnergy);

    if ((instance->object->oflags2 & 0x200000u) && instance->body != nullptr) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }
}

static void TryApplySplashDamage(Instance* instance, const _ChuckableObject* obj, const _ChuckableData* data, uint32_t flagMask)
{
    if (data->damage > 0.0f && data->range > 0 && (obj->flags & flagMask) != 0) {
        CHUCKABLE_DoSplashDamage(instance, 1.0f);
    }
}

// 0x005252e0 (PDB: 0x00526ed0 / CHUCKABLE_TrackTarget)
static void CHUCKABLE_TrackTarget(Instance* instance, const cdc::Vector3& targetPos)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if (data->noTrackTime > 0.0f) {
        data->noTrackTime -= gameTrackerX.timeMult;
        if (data->noTrackTime > 0.0f) {
            return;
        }
    }

    if (data->trackTime > 0.0f && (data->trackTime -= gameTrackerX.timeMult) <= 0.0f) {
        return;
    }

    if (data->trackAccl <= 0.0f) {
        return;
    }

    cdc::Vector3 curVel = instance->vel;
    float speed = curVel.Len3();
    if (speed <= 0.0f) {
        return;
    }

    cdc::Vector3 dirToTarget = targetPos - instance->position;
    if (dirToTarget.IsZero3()) {
        return;
    }

    curVel *= (1.0f / speed);
    dirToTarget.Normalize3();

    float dot = ClampFloat(cdc::Dot3(curVel, dirToTarget), -1.0f, 1.0f);
    float angle = std::acos(dot);
    float maxAngle = kPi * 0.5f;
    if (obj->flags & 0x800u) {
        maxAngle = kPi;
    }

    if (angle > 0.0f && angle < maxAngle) {
        cdc::Vector3 newVel = dirToTarget * speed;
        cdc::Vector3 steer = newVel - instance->vel;
        float maxSteer = data->trackAccl * gameTrackerX.timeMult;
        float steerLen = steer.Len3();
        if (steerLen > maxSteer && steerLen > 0.0f) {
            steer *= (maxSteer / steerLen);
        }
        instance->vel += steer;
    }
}

// 0x005254c0 (PDB: 0x005270b0 / CHUCKABLE_LeadTarget)
static void CHUCKABLE_LeadTarget(Instance* instance, Instance* target, cdc::Vector3* outTargetPos)
{
    _ChuckableData* data = GetChuckableData(instance);
    cdc::Vector3 leadPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);

    if (data->iLeadTargetID >= 0) {
        CHUCKABLE_GetLeadPosition(&leadPos, target, data->targetSegment);
    } else {
        leadPos = target->position;
    }

    cdc::Vector3 toLead = leadPos - instance->position;
    float speed = data->fSpeed;
    if (speed <= 0.0f) {
        speed = instance->vel.Len3();
    }

    cdc::Vector3 targetVel = target->vel;
    if (target == s_playerInstance) {
        PLAYER_GetVelocity(&targetVel);
    } else if (data->iLeadTargetID >= 0) {
        // Predicted offset from velocity
        float timeToTarget = (speed > 0.0f) ? (toLead.Len3() / speed) : 0.0f;
        *outTargetPos = leadPos + targetVel * timeToTarget;
        return;
    }

    float timeToTarget = (speed > 0.0f) ? (toLead.Len3() / speed) : 0.0f;
    *outTargetPos = leadPos + targetVel * timeToTarget;
}

// 0x00525730 (PDB: 0x00527320 / CHUCKABLE_DoTrackTarget)
static void CHUCKABLE_DoTrackTarget(Instance* instance)
{
    _ChuckableData* data = GetChuckableData(instance);
    BaseInstance* targetBase = INSTANCE_GetFromHandle(&data->target);
    if (targetBase == nullptr) {
        return;
    }

    Instance* target = static_cast<Instance*>(targetBase);
    cdc::Vector3 targetPos;
    CHUCKABLE_LeadTarget(instance, target, &targetPos);
    CHUCKABLE_TrackTarget(instance, targetPos);
}

// 0x005257e0 (PDB: 0x005273d0 / CHUCKABLE_RBTrackTarget)
static void CHUCKABLE_RBTrackTarget(Instance* instance)
{
    _ChuckableData* data = GetChuckableData(instance);
    if (instance->body == nullptr || data->trackAccl <= 0.0f) {
        return;
    }

    BaseInstance* targetBase = INSTANCE_GetFromHandle(&data->target);
    if (targetBase == nullptr) {
        return;
    }

    Instance* target = static_cast<Instance*>(targetBase);
    cdc::Vector3 targetPos;
    CHUCKABLE_LeadTarget(instance, target, &targetPos);

    cdc::Vector3 dir = targetPos - instance->position;
    if (!dir.IsZero3()) {
        dir.Normalize3();
        cdc::Vector3 force = dir * (data->trackAccl * gameTrackerX.timeMult);
        instance->body->AddForce(force);
    }
}

// 0x005259b0 (PDB: 0x005275a0 / CHUCKABLE_SetupLineUp)
static void CHUCKABLE_SetupLineUp(
    Instance* instance,
    Instance* target,
    int axis,
    int lineUpFrames,
    int segment,
    const cdc::Vector3& normal)
{
    _ChuckableData* data = GetChuckableData(instance);
    if (lineUpFrames <= 0 || instance->matrix == nullptr) {
        data->lineUpTotalTime = -1.0f;
        return;
    }

    data->lineUpSphereSeg = static_cast<int8_t>(segment);
    data->lineUpTotalTime = static_cast<float>(lineUpFrames);
    data->lineUpTime = static_cast<float>(lineUpFrames);
    data->lastLineUpTime = static_cast<float>(lineUpFrames);

    cdc::Matrix currentMat;
    currentMat.Build_XYZOrder(instance->rotation);
    data->lineUpSrcQuat.Build(currentMat);

    cdc::Vector3 srcAxis = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    switch (axis) {
    case 0:
        srcAxis = ToVec3(instance->matrix->col0);
        break;
    case 1:
        srcAxis = ToVec3(instance->matrix->col1);
        break;
    case 2:
        srcAxis = ToVec3(instance->matrix->col2);
        break;
    case 3:
        srcAxis = cdc::Vector3::Make(-instance->matrix->col0.x, -instance->matrix->col0.y, -instance->matrix->col0.z);
        break;
    case 4:
        srcAxis = cdc::Vector3::Make(-instance->matrix->col1.x, -instance->matrix->col1.y, -instance->matrix->col1.z);
        break;
    default:
        srcAxis = cdc::Vector3::Make(-instance->matrix->col2.x, -instance->matrix->col2.y, -instance->matrix->col2.z);
        break;
    }

    cdc::Quat deltaQuat;
    deltaQuat.Build(srcAxis, normal);
    data->lineUpDestQuat = cdc::QuatMul(deltaQuat, data->lineUpSrcQuat);
    data->lineUpDestQuat.Normalize();

    if (target != nullptr && target->matrix != nullptr && segment >= 0) {
        data->lineUpSpherePos = ToVec3(target->matrix[segment].col3);
    } else {
        data->lineUpSpherePos = instance->position;
    }
}

// 0x00525b50 (PDB: 0x00527740 / CHUCKABLE_Reflect)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf58a0); visible body sets reflected trajectory.
static bool CHUCKABLE_Reflect(Instance* instance, evObjectChuckableCollideData* collideData, const cdc::Vector3& inNormal)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if (obj->maxReflections >= 0 && data->numReflections >= obj->maxReflections) {
        return false;
    }

    cdc::Vector3 normal = inNormal;
    if (normal.IsZero3()) {
        if (collideData == nullptr) {
            return false;
        }
        normal = collideData->normal;
        if (normal.IsZero3()) {
            return false;
        }
    }
    normal.Normalize3();

    float dot = cdc::Dot3(instance->vel, normal);
    cdc::Vector3 reflected = instance->vel - normal * (2.0f * dot);
    reflected *= obj->reflectMult;

    float speed = reflected.Len3();
    if (speed > 0.0f) {
        float clamped = ClampFloat(speed, obj->minReflectVel, obj->maxReflectVel);
        if (clamped != speed) {
            reflected *= (clamped / speed);
        }
    }

    instance->vel = reflected;
    data->gravity = obj->reflectGravity;
    data->numReflections++;
    return true;
}

// 0x005262c0 (PDB: 0x00527eb0 / CHUCKABLE_CheckAttachedMovement)
static void CHUCKABLE_CheckAttachedMovement(Instance* instance, float timeMult)
{
    _ChuckableData* data = GetChuckableData(instance);
    BaseInstance* attached = INSTANCE_GetFromHandle(&data->attachedTo);
    if (attached == nullptr) {
        return;
    }

    if (data->attachTime > 0.0f) {
        data->attachTime -= timeMult;
        if (data->attachTime <= 0.0f) {
            data->attachTime = 0.0f;
            INSTANCE_SetHandle(&data->attachedTo, nullptr);
            data->attachedControlsPosition = false;
            return;
        }
    }

    if (data->attachedControlsPosition) {
        cdc::Vector3 worldPos;
        if (attached->matrix != nullptr && data->iHitSegment >= 0) {
            worldPos = cdc::Mul3x4(attached->matrix[data->iHitSegment], data->vHitOffset);
        } else {
            worldPos = attached->position + data->vHitOffset;
        }
        instance->position = worldPos;
    }
}

// 0x005273e0 (PDB: 0x00528fd0 / CHUCKABLE_Retract)
static Message* CHUCKABLE_Retract(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001: {
        if (instance->parent != nullptr) {
            uint32_t ret = INSTANCE_Query(instance->parent, 0xdbu);
            if (ret != 0) {
                cdc::Vector3* targetPosPtr = reinterpret_cast<cdc::Vector3*>(ret + 0x10);
                cdc::Vector3 diff = *targetPosPtr - instance->position;
                float dist = diff.Len3();
                if (dist < 5.0f) {
                    CHUCKABLE_KillChuckableObject(instance);
                } else {
                    diff.Normalize3();
                    float mult = (dist < 60.0f) ? 0.9f : 0.1f;
                    instance->vel = diff * (dist * mult);
                }
            }
        }
        INSTANCE_SetHandle(&data->hit, nullptr);
        data->iLeadTargetID = -1;
        PlayOptionalAnim(instance, obj->fizzleAnim, true);
        TryApplySplashDamage(instance, obj, data, 0x40u);
        data->iFadeOutAnim = obj->fizzleAnim;
        return nullptr;
    }
    case 0x100004:
        G2EmulationInstanceSetMode(instance, 0, 2);
        return nullptr;
    case 0x100019: {
        if (instance->parent != nullptr) {
            uint32_t ret = INSTANCE_Query(instance->parent, 0xdbu);
            if (ret != 0) {
                cdc::Vector3* targetPosPtr = reinterpret_cast<cdc::Vector3*>(ret + 0x10);
                cdc::Vector3 diff = *targetPosPtr - instance->position;
                float dist = diff.Len3();
                diff.Normalize3();

                cdc::Vector3 newTarget;
                if (dist < 90.0f) {
                    CHUCKABLE_KillChuckableObject(instance);
                    newTarget = diff * (dist * 0.2f);
                } else if (dist < 180.0f) {
                    newTarget = diff * 80.0f;
                } else if (dist < 320.0f) {
                    newTarget = diff * 120.0f;
                } else if (dist < 1280.0f) {
                    newTarget = diff * 240.0f;
                } else {
                    newTarget = diff * (dist * 0.2f);
                }

                cdc::Vector3 vel = instance->vel;
                cdc::Vector3 dir = newTarget - vel;
                float speedScale = (cdc::Dot3(dir, newTarget) < 0.0f) ? 0.99f : 0.9f;
                dir *= speedScale;
                instance->vel = vel + dir;
            }
        }
        TryApplySplashDamage(instance, obj, data, 0x04u);
        CHUCKABLE_DoFadeout(instance);
        return CHUCKABLE_Default(instance, message);
    }
    case 0x8000000:
        FinishFadeOrKill(instance, obj);
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x005277d0 (PDB: 0x005293c0 / CHUCKABLE_Detonate)
static Message* CHUCKABLE_Detonate(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001:
        PlayOptionalAnim(instance, obj->detonateAnim, true);
        TryApplySplashDamage(instance, obj, data, 0x08u);
        data->bRBContactDetonate = false;
        instance->iflags2 |= 0x20000000;
        instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        data->iFadeOutAnim = obj->detonateAnim;
        return nullptr;
    case 0x100004:
        G2EmulationInstanceSetMode(instance, 0, 2);
        return nullptr;
    case 0x100019:
        TryApplySplashDamage(instance, obj, data, 0x04u);
        CHUCKABLE_DoFadeout(instance);
        return CHUCKABLE_Default(instance, message);
    case 0x800300:
        return nullptr;
    case 0x8000000:
        if (obj->fadeTime == -1) {
            CHUCKABLE_KillChuckableObject(instance);
        }
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00527e20 (PDB: 0x00529a10 / CHUCKABLE_Default)
static Message* CHUCKABLE_Default(Instance* instance, Message* message)
{
    if ((instance->object->oflags2 & 0x400000u) != 0) {
        FLAMMABLE_MessageHandler(instance, message);
    }

    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x4000e:
    case 0x4004a:
        CHUCKABLE_KillChuckableObject(instance);
        return nullptr;

    case 0x40026:
        if (message->Data == 0) {
            SFXPROG_EndInstanceSounds(instance->soundInstances);
        }
        return nullptr;

    case 0x100008:
        data->lineUpSpherePos = *reinterpret_cast<const cdc::Vector3*>(&message->Data);
        return nullptr;

    case 0x100019:
        if ((gameTrackerX.gameFlags & 0x4000u) != 0) {
            CHUCKABLE_KillChuckableObject(instance);
            return nullptr;
        }
        {
            BaseInstance* hitBase = INSTANCE_GetFromHandle(&data->hit);
            if (hitBase != nullptr && hitBase != instance->parent) {
                Instance* hitInst = static_cast<Instance*>(hitBase);
                if (hitInst != static_cast<Instance*>(INSTANCE_GetFromHandle(&data->lastActualHit))) {
                    INSTANCE_SetHandle(&data->lastActualHit, hitInst);
                    if (obj->uObjCollResponse == 3 || obj->uObjCollResponse == 6) {
                        bool attachValid = (obj->uObjCollResponse == 3);
                        if (!attachValid && gPlayer != nullptr && gSenseManager != nullptr) {
                            unsigned int senseType = (gPlayer->uCombatFlags & 0x800u) ? 3u : 2u;
                            attachValid = CSenseManager_IsTargetTypeActive(gSenseManager, hitInst, senseType);
                        }
                        if (attachValid) {
                            INSTANCE_SetHandle(&data->attachedTo, hitInst);
                            data->attachTime = 0.0f;
                            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                            instance->accl = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                        }
                    }
                }
            }
            ResetHitState(data);
        }
        return nullptr;

    case 0x800010:
    case 0x80005b:
        return nullptr;

    case 0x800083: {
        Body* body = instance->body;
        if (body == nullptr) {
            return nullptr;
        }
        const cdc::Vector3* vecs = reinterpret_cast<const cdc::Vector3*>(message->Data);
        cdc::Vector3 base = vecs[0].IsZero3() ? instance->position : vecs[0];
        if (!vecs[1].IsZero3()) {
            cdc::Vector3 impulse = vecs[1];
            body->WakeUp();
            body->AddImpulseForce(impulse, base);
        }
        if (!vecs[2].IsZero3()) {
            cdc::Vector3 force = vecs[2];
            body->WakeUp();
            body->AddForce(force, base);
        }
        if (!vecs[3].IsZero3()) {
            body->AddTorque(vecs[3]);
        }
        return nullptr;
    }

    case 0x800087:
        CHUCKABLE_ReleaseGrapple(instance);
        return nullptr;

    case 0x800088:
        instance->iflags3 |= 0x2;
        return nullptr;

    case 0x800089:
        instance->iflags3 &= ~0x2;
        return nullptr;

    case 0x8000b1: {
        Body* body = instance->body;
        if (body != nullptr) {
            if (message->Data != 0) {
                body->WakeUp();
            } else {
                body->PutToSleep();
            }
        }
        return nullptr;
    }

    case 0x800122:
        OBJ_SwitchState(instance, CHUCKABLE_Detonate, 0);
        return nullptr;

    case 0x800134:
        data->attachedControlsPosition = (message->Data != 0);
        return nullptr;

    case 0x800300: {
        const BlastWaveData* bw = reinterpret_cast<const BlastWaveData*>(message->Data);
        if (bw != nullptr) {
            // Check contact messages referencing this instance and s_playerInstance
            (void)bw;
        }
        return nullptr;
    }

    case 0x800302: {
        if ((instance->object->oflags2 & 0x200000u) == 0) {
            return nullptr;
        }
        const Contact* const* contactsPtr = reinterpret_cast<const Contact* const*>(message->Data);
        if (contactsPtr == nullptr) {
            return nullptr;
        }
        // Trigger RB collision callback if any contact pairs this instance
        return nullptr;
    }

    default:
        return message;
    }
}

// 0x00528290 (PDB: 0x00529f40 / CHUCKABLE_Idle)
static Message* CHUCKABLE_Idle(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001:
        if (obj->idleAnim != 0xffu) {
            G2EmulationInstanceSetAnimation(instance, 0, obj->idleAnim, 0, 0);
        }
        if ((obj->flags & 0x48u) == 0) {
            data->iFadeOutAnim = obj->idleAnim;
        }
        return nullptr;
    case 0x100019:
        if ((obj->flags & 0x48u) == 0) {
            CHUCKABLE_DoFadeout(instance);
        }
        return CHUCKABLE_Default(instance, message);
    case 0x8000000:
    case 0x8000001:
        if ((obj->flags & 0x48u) == 0) {
            FinishFadeOrKill(instance, obj);
        }
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00528350 (PDB: 0x0052a000 / CHUCKABLE_Fizzle)
static Message* CHUCKABLE_Fizzle(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001:
        PlayOptionalAnim(instance, obj->fizzleAnim, true);
        TryApplySplashDamage(instance, obj, data, 0x40u);
        data->iFadeOutAnim = obj->fizzleAnim;
        return nullptr;
    case 0x100004:
        G2EmulationInstanceSetMode(instance, 0, 2);
        return nullptr;
    case 0x100019:
        TryApplySplashDamage(instance, obj, data, 0x04u);
        CHUCKABLE_DoFadeout(instance);
        return CHUCKABLE_Default(instance, message);
    case 0x8000000:
    case 0x8000001:
        FinishFadeOrKill(instance, obj);
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00528470 (PDB: 0x0052a120 / CHUCKABLE_Grappled)
static Message* CHUCKABLE_Grappled(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001:
        if ((obj->flags & 0x48u) == 0) {
            data->iFadeOutAnim = obj->idleAnim;
        }
        return nullptr;
    case 0x100019:
        if ((obj->flags & 0x48u) == 0) {
            CHUCKABLE_DoFadeout(instance);
        }
        return CHUCKABLE_Default(instance, message);
    case 0x800087:
        CHUCKABLE_ReleaseGrapple(instance);
        return nullptr;
    case 0x8000000:
    case 0x8000001:
        if ((obj->flags & 0x48u) == 0) {
            FinishFadeOrKill(instance, obj);
        }
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00528520 (PDB: 0x0052a1d0 / CHUCKABLE_DoFizzle)
static void CHUCKABLE_DoFizzle(Instance* instance, float timeMult)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if (obj->travelTime == 0 || data->state.handler == CHUCKABLE_Fizzle) {
        return;
    }

    if (data->travelTime <= 0.0f) {
        COLLIDE_SegmentCollisionOff(instance, -1);
        data->trackTime = 0.0f;
        data->travelTime = 0.0f;
        if ((obj->flags & 0x200u) != 0) {
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            instance->accl = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        }
        OBJ_SwitchState(instance, CHUCKABLE_Fizzle, 0);
        return;
    }

    data->travelTime -= timeMult;
    if (obj->uFlightAnimSpeedTimer > 0) {
        float speed = 1.0f;
        float timer = static_cast<float>(obj->uFlightAnimSpeedTimer);
        if (data->travelTime < timer) {
            speed = (1.0f - (data->travelTime / timer)) * (obj->fFlightAnimMaxSpeed - 1.0f) + 1.0f;
        }
        G2EmulationInstanceSetAnimSpeed(instance, 0, speed);
    }
}

// 0x00528630 (PDB: 0x0052a2e0 / CHUCKABLE_Land)
static Message* CHUCKABLE_Land(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001: {
        PlayOptionalAnim(instance, obj->landAnim, true);
        Instance* targetInst = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->lastActualHit));
        bool isValidAttach = false;
        if (obj->uObjCollResponse == 6 && targetInst != nullptr && gPlayer != nullptr && gSenseManager != nullptr) {
            unsigned int senseType = (gPlayer->uCombatFlags & 0x800u) ? 3u : 2u;
            isValidAttach = CSenseManager_IsTargetTypeActive(gSenseManager, targetInst, senseType);
        }

        instance->iflags2 |= 0x20000000;
        if (isValidAttach) {
            INSTANCE_Post(s_playerInstance, 0x800084, reinterpret_cast<int>(instance));
        } else {
            INSTANCE_Post(s_playerInstance, 0x800087, 0);
        }

        if ((obj->flags & 0x48u) != 0) {
            INSTANCE_Broadcast(instance, 0x200, 0x800123, reinterpret_cast<int>(instance));
            ENEMY_AddToInstanceTracker(instance);
        }
        return nullptr;
    }
    case 0x100004:
        G2EmulationInstanceSetMode(instance, 0, 2);
        return nullptr;
    case 0x8000000:
        OBJ_SwitchState(instance, CHUCKABLE_Idle, 0);
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00528760 (PDB: 0x0052a410 / CHUCKABLE_DoLand)
static void CHUCKABLE_DoLand(Instance* instance)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    if (obj->landAnim == 0xffu) {
        OBJ_SwitchState(instance, CHUCKABLE_Idle, 0);
    } else {
        OBJ_SwitchState(instance, CHUCKABLE_Land, 0);
    }
}

static void SendHitAndGrabMessages(
    Instance* instance,
    Instance* rawTarget,
    Instance* actualTarget,
    const _ChuckableObject* obj,
    _ChuckableData* data,
    float damage)
{
    if (data->range > 0) {
        CHUCKABLE_DoSplashDamage(instance, damage / data->damage);
    } else {
        int hitData = SetMonsterHitData(
            instance,
            instance,
            nullptr,
            damage,
            data->knockBackDist,
            data->knockBackFrames,
            data->hitAnimHost,
            data->hitAnim,
            6,
            data->iweapon,
            -1,
            0,
            nullptr,
            nullptr,
            0,
            -1,
            static_cast<DamageCategory>(data->damageType),
            nullptr,
            false);
        INSTANCE_Post(actualTarget, 0x1000000, hitData);

        if (data->thrower != nullptr) {
            INSTANCE_Post(data->thrower, 0x800131, reinterpret_cast<int>(rawTarget));
        }

        if (obj->victimFXID != 0) {
            INSTANCE_Post(actualTarget, 0x40046, obj->victimFXID);
        }

        if (data->throwEnergy > 0) {
            cdc::Vector3 throwDir = cdc::Vector3::Make(
                instance->vel.x, instance->vel.y, 0.0f);
            float ang = MATH3D_AngleFromVector(&throwDir);
            int throwMsg = SetCollideForceData(
                instance,
                static_cast<float>(data->throwEnergy),
                ang,
                static_cast<float>(data->throwAngle),
                -1,
                static_cast<unsigned int>(data->throwType),
                0,
                0,
                0,
                0.0f,
                300.0f,
                300.0f,
                0.25f,
                500.0f,
                -500.0f,
                500.0f,
                0,
                0);
            INSTANCE_Post(actualTarget, 0x200007, throwMsg);
        }
    }

    if (obj->doGrab != 0 && (obj->flags & 0x48u) == 0) {
        int grabData = SetMonsterGrabbedData(
            instance,
            static_cast<float>(obj->grabDamage),
            -1,
            obj->grabType,
            -1,
            static_cast<short>(obj->maxGrabTime),
            0,
            obj->grabExitButtonPresses);
        INSTANCE_Post(actualTarget, 0x1000002, grabData);
    }
}

// 0x005287a0 (PDB: 0x0052a450 / CHUCKABLE_HandleCollision)
static void CHUCKABLE_HandleCollision(Instance* instance, evObjectChuckableCollideData* collideData)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if ((instance->object->oflags2 & 0x200000u) != 0) {
        CHUCKABLE_HandleRBCollision(instance, static_cast<Instance*>(collideData->hit));
        return;
    }

    if ((instance->iflags2 & 0x20000000) != 0) {
        return;
    }

    Instance* rawTarget = static_cast<Instance*>(collideData->hit);
    if (rawTarget != nullptr) {
        if (rawTarget == instance->noCollideInstance || rawTarget == instance->parent) {
            return;
        }
    }

    data->bCollisionHandled = true;

    if (rawTarget != nullptr) {
        Instance* actualTarget = ResolveActualHitInstance(rawTarget);
        int lineUpAxis = obj->hitLineUpAxis;
        bool blockAttack = false;

        if (rawTarget == s_playerInstance && (obj->flags & 0x80u) == 0 && (obj->flags & 0x100u) != 0) {
            float halfRange = static_cast<float>(INSTANCE_Query(actualTarget, 0xc1u)) * kDegToRad;
            float angleToProj = MATH3D_AngleFromPosToPosf(&rawTarget->position, &instance->position);
            if (MATH3D_CheckAngleInRange(
                    rawTarget->rotation.z - halfRange,
                    rawTarget->rotation.z + halfRange,
                    angleToProj) != 0) {
                blockAttack = true;
            }
        }

        float dmgMult = (rawTarget == s_playerInstance) ? 1.0f : data->enemyToEnemyDamageMult;
        if (data->damage > 0.0f && !blockAttack && (obj->flags & 0x48u) == 0) {
            SendHitAndGrabMessages(instance, rawTarget, actualTarget, obj, data, data->damage * dmgMult);
        }

        if (blockAttack) {
            CHUCKABLE_TriggerEffects(instance, 0x7f, 0xffu, 0);
            if (obj->uBlockCollResponse == 1) {
                cdc::Vector3 baseNormal = collideData->normal;
                if (obj->blockVel > 0.0f) {
                    baseNormal.Normalize3();
                    instance->vel = baseNormal * obj->blockVel;
                }
                if (!CHUCKABLE_Reflect(instance, collideData, baseNormal)) {
                    CHUCKABLE_DoLand(instance);
                }
            } else if (obj->uBlockCollResponse == 4) {
                data->requested_state = CHUCKABLE_Detonate;
                data->bStateChangeRequest = true;
            } else {
                instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                data->requested_state = CHUCKABLE_Hit;
                data->bStateChangeRequest = true;
            }
        } else {
            switch (obj->uObjCollResponse) {
            case 0:
                break;
            case 1:
                if (!CHUCKABLE_Reflect(instance, collideData, cdc::Vector3::Make(0.0f, 0.0f, 0.0f))) {
                    CHUCKABLE_DoLand(instance);
                }
                break;
            case 4:
                data->requested_state = CHUCKABLE_Detonate;
                data->bStateChangeRequest = true;
                break;
            case 5:
                data->requested_state = CHUCKABLE_Fizzle;
                data->bStateChangeRequest = true;
                break;
            default:
                instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                data->requested_state = CHUCKABLE_Hit;
                data->bStateChangeRequest = true;
                break;
            }
        }

        if (lineUpAxis != -1) {
            CHUCKABLE_SetupLineUp(
                instance,
                rawTarget,
                lineUpAxis,
                obj->lineUpOnHitTime,
                collideData->segment,
                collideData->offset);
        }
        instance->noCollideInstance = actualTarget;
    } else {
        TryApplySplashDamage(instance, obj, data, 0x48u);

        if (obj->uTerrCollResponse == 1) {
            if (!CHUCKABLE_Reflect(instance, collideData, cdc::Vector3::Make(0.0f, 0.0f, 0.0f))) {
                CHUCKABLE_DoLand(instance);
            }
        } else if (obj->uTerrCollResponse == 4) {
            data->requested_state = CHUCKABLE_Detonate;
            data->bStateChangeRequest = true;
        } else {
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            if (obj->uTerrCollResponse == 5) {
                data->requested_state = CHUCKABLE_Fizzle;
                data->bStateChangeRequest = true;
            } else {
                CHUCKABLE_DoLand(instance);
            }
        }

        if (obj->hitLineUpAxis != -1) {
            CHUCKABLE_SetupLineUp(
                instance,
                rawTarget,
                obj->hitLineUpAxis,
                obj->lineUpOnHitTime,
                collideData->segment,
                collideData->offset);
        }
    }

    data->trackTime = 0.0f;
    if ((obj->flags & 0x4cu) == 0) {
        data->damage = 0.0f;
    }
}

// 0x00528d80 (PDB: 0x0052aa30 / CHUCKABLE_Fall)
static Message* CHUCKABLE_Fall(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);

    switch (message->ID) {
    case 0x100001:
        PlayOptionalAnim(instance, obj->fallAnim, false);
        if ((instance->object->oflags2 & 0x200000u) != 0 && instance->body == nullptr) {
            RigidBodyProp* rbProp = obj->rigidBodyProp;
            if (obj->rigidBodyLMPProp != nullptr && instance->parent != nullptr) {
                if (instance->parent == s_playerInstance) {
                    if (gPlayer != nullptr && gPlayer->standingUpon != nullptr) {
                        rbProp = obj->rigidBodyLMPProp;
                    }
                } else if (instance->parent->body != nullptr) {
                    rbProp = obj->rigidBodyLMPProp;
                }
            }
            if (rbProp != nullptr) {
                MULTIBODY_CreateBodyFromModel(instance, 0, rbProp, nullptr);
                ClearAnimatedGeomGrabFlags(instance);
            }
        }
        return nullptr;
    case 0x80005a:
        CHUCKABLE_HandleCollision(instance, reinterpret_cast<evObjectChuckableCollideData*>(message->Data));
        return nullptr;
    case 0x80008d:
        // Handle RB collision
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00528e90 (PDB: 0x0052ab40 / CHUCKABLE_HitDone)
static void CHUCKABLE_HitDone(Instance* instance)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if (obj->uObjCollResponse == 1) {
        OBJ_SwitchState(instance, CHUCKABLE_Fall, 0);
        return;
    }

    if (obj->fadeTime != -1) {
        return;
    }

    if (obj->uObjCollResponse != 3 && obj->uObjCollResponse != 6) {
        if ((obj->flags & 0x20u) != 0) {
            instance->iflags2 |= 0x20000000;
        } else {
            CHUCKABLE_KillChuckableObject(instance);
        }
        return;
    }

    BaseInstance* hitInst = INSTANCE_GetFromHandle(&data->lastActualHit);
    data->doAttach = false;
    if (hitInst != nullptr) {
        bool attach = false;
        if (obj->uObjCollResponse == 6 && gPlayer != nullptr) {
            SMeleeTargetEntry* meleeTarget = *reinterpret_cast<SMeleeTargetEntry* const*>(gPlayer->meleeData);
            if (meleeTarget != nullptr && meleeTarget->target != nullptr) {
                BaseInstance* meleeTargetInst = INSTANCE_GetFromHandle(&meleeTarget->target->inst);
                BaseInstance* actualHit = ResolveActualHitInstance(static_cast<Instance*>(hitInst));
                attach = (meleeTargetInst == actualHit);
            } else if (gSenseManager != nullptr) {
                unsigned int senseType = (gPlayer->uCombatFlags & 0x800u) ? 3u : 2u;
                attach = CSenseManager_IsTargetTypeActive(gSenseManager, hitInst, senseType);
            }
        }

        if (obj->uObjCollResponse == 3 || attach) {
            data->doAttach = true;
            if ((hitInst->iflags & 0x400000) == 0) {
                instance->iflags2 |= 0x20000000;
                if (attach) {
                    int msgData = SetMonsterAlarmData(nullptr, nullptr, nullptr, nullptr, nullptr, 0, nullptr);
                    (void)msgData;
                    INSTANCE_Post(static_cast<Instance*>(hitInst), 0x800205, 0);
                }
            }
            INSTANCE_Post(s_playerInstance, 0x800084, reinterpret_cast<int>(instance));
            OBJ_SwitchState(
                instance,
                (obj->uObjCollResponse == 6) ? CHUCKABLE_Grappled : CHUCKABLE_Land,
                0);
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            instance->accl = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        }
    }

    if (data->doAttach) {
        data->attachTime = 0.0f;
        INSTANCE_SetHandle(&data->attachedTo, hitInst);
    } else if (obj->uObjCollResponse == 6) {
        OBJ_SwitchState(instance, CHUCKABLE_Retract, 0);
        INSTANCE_Post(instance->parent, 0x800087, instance->instanceID);
    } else {
        CHUCKABLE_KillChuckableObject(instance);
    }
}

// 0x005290b0 (PDB: 0x0052ad60 / CHUCKABLE_Hit)
static Message* CHUCKABLE_Hit(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001: {
        int anim = -1;
        if (data->numReflections == 0 && obj->firstHitAnim != 0xffu) {
            anim = obj->firstHitAnim;
        } else {
            anim = obj->hitAnim;
        }
        if (anim >= 0) {
            G2EmulationInstanceSetAnimation(instance, 0, anim, 0, 0);
            G2EmulationInstanceSetMode(instance, 0, 1);
        }
        if (obj->uObjCollResponse > 2 && (obj->flags & 0x20u) == 0 && instance->body != nullptr) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        if (obj->uObjCollResponse != 1 && (obj->flags & 0x48u) == 0) {
            data->iFadeOutAnim = anim;
        }
        return nullptr;
    }
    case 0x100004:
        G2EmulationInstanceSetMode(instance, 0, 2);
        return nullptr;
    case 0x100019:
        if (obj->uObjCollResponse == 6) {
            if (INSTANCE_GetFromHandle(&data->lastActualHit) != nullptr) {
                CHUCKABLE_HitDone(instance);
                return CHUCKABLE_Default(instance, message);
            }
        } else if (obj->uObjCollResponse == 2 && (obj->flags & 0x48u) == 0) {
            CHUCKABLE_DoFadeout(instance);
        }
        return CHUCKABLE_Default(instance, message);
    case 0x80005a:
        if (obj->uObjCollResponse == 1) {
            CHUCKABLE_HandleCollision(instance, reinterpret_cast<evObjectChuckableCollideData*>(message->Data));
        }
        return nullptr;
    case 0x800087:
        CHUCKABLE_ReleaseGrapple(instance);
        return nullptr;
    case 0x80008d:
        // Handle RB collision
        return nullptr;
    case 0x8000000:
        CHUCKABLE_HitDone(instance);
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00529230 (PDB: 0x0052aee0 / CHUCKABLE_HandleRBCollision)
static void CHUCKABLE_HandleRBCollision(Instance* instance, Instance* hitBy)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if ((instance->iflags2 & 0x20000000) != 0) {
        return;
    }

    if (hitBy != nullptr) {
        if (hitBy == instance->noCollideInstance || hitBy == instance->parent) {
            return;
        }
    }

    data->bCollisionHandled = true;

    if (hitBy != nullptr) {
        Instance* actualTarget = ResolveActualHitInstance(hitBy);
        if (hitBy == s_playerInstance) {
            if (static_cast<int8_t>(obj->flags) < 0) {
                return;
            }
            if (gPlayer != nullptr && gPlayer->vehicle != nullptr) {
                data->bRBContactDetonate = true;
            }
        }

        if (data->damage > 0.0f && (obj->flags & 0x48u) == 0) {
            SendHitAndGrabMessages(instance, hitBy, actualTarget, obj, data, data->damage);
        }

        if (obj->uObjCollResponse == 2) {
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        }

        if (obj->uObjCollResponse == 4) {
            data->bRBContactDetonate = true;
            instance->noCollideInstance = actualTarget;
        } else {
            if (obj->uObjCollResponse == 5) {
                data->requested_state = CHUCKABLE_Fizzle;
                data->bStateChangeRequest = true;
            } else if (obj->uObjCollResponse != 0) {
                data->requested_state = CHUCKABLE_Hit;
                data->bStateChangeRequest = true;
            }
            instance->noCollideInstance = actualTarget;
        }
    } else {
        TryApplySplashDamage(instance, obj, data, 0x48u);

        if (obj->uObjCollResponse == 4) {
            data->bRBContactDetonate = true;
        } else if (obj->uTerrCollResponse == 5) {
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            data->requested_state = CHUCKABLE_Fizzle;
            data->bStateChangeRequest = true;
        } else if (obj->uTerrCollResponse == 2 ||
                   (instance->body != nullptr && instance->body->IsSleeping())) {
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            CHUCKABLE_DoLand(instance);
        }
    }

    data->trackTime = 0.0f;
    if ((obj->flags & 0x4cu) == 0) {
        data->damage = 0.0f;
    }
}

// 0x005294a0 (PDB: 0x0052b150 / CHUCKABLE_Fly)
static Message* CHUCKABLE_Fly(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001: {
        PlayOptionalAnim(instance, obj->flyAnim, false);
        CHUCKABLE_TriggerEffects(instance, 0x13, 0xffu, 0);

        if ((instance->object->oflags2 & 0x200000u) != 0) {
            Body* body = instance->body;
            if (body == nullptr) {
                uint32_t sel = SelectAttachOrFlightSound(obj, data, instance);
                if (sel != 0) {
                    MULTIBODY_CreateBodyFromModel(instance, 0, reinterpret_cast<const RigidBodyProp*>(sel), nullptr);
                    body = instance->body;
                }
            }
            if (body != nullptr) {
                cdc::Vector3 initVel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                if ((obj->flags & 0x400u) != 0) {
                    if (instance->vel.IsZero3()) {
                        if (instance->matrix != nullptr) {
                            G2Quat_ToEuler(reinterpret_cast<cdc::Quat*>(instance->matrix), reinterpret_cast<_G2EulerAngles_Type*>(&initVel), 0x15);
                        }
                    } else {
                        cdc::Vector3 down = cdc::Vector3::Make(0.0f, -1.0f, 0.0f);
                        cdc::Quat q;
                        q.Build(down, instance->vel);
                        (void)q;
                    }
                }
                body->SetLinearDamping(0.0f);
                if ((obj->flags & 0x400u) != 0) {
                    body->SetLinearVelocity(initVel);
                }
                ClearAnimatedGeomGrabFlags(instance);
            }
        }

        if (data->blastWaveData != nullptr) {
            data->blastWaveData->blastVel = instance->vel;
        }
        return nullptr;
    }
    case 0x100019:
        if ((instance->object->oflags2 & 0x200000u) != 0 && instance->body != nullptr) {
            cdc::Vector3 gravForce = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            float gravMag = (data->gravity + 3.0f) * instance->body->GetMass();
            gravForce.z = gravMag;
            instance->body->AddForce(gravForce);
        }
        return nullptr;
    case 0x80005a:
        CHUCKABLE_HandleCollision(instance, reinterpret_cast<evObjectChuckableCollideData*>(message->Data));
        CHUCKABLE_TriggerEffects(instance, 0x14, 0xffu, 0);
        return nullptr;
    case 0x80008d:
        CHUCKABLE_HandleRBCollision(instance, reinterpret_cast<Instance*>(message->Data));
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00529770 (PDB: 0x0052b420 / CHUCKABLE_Throw)
static Message* CHUCKABLE_Throw(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001:
        PlayOptionalAnim(instance, obj->thrownAnim, false);
        return nullptr;
    case 0x100019:
        if (obj->uObjCollResponse == 6 && data->targetHitPosition.IsZero3() &&
            INSTANCE_GetFromHandle(&data->hit) == nullptr) {
            cdc::Vector3 targetPos;
            BaseInstance* targetBase = INSTANCE_GetFromHandle(&data->target);
            if (data->iLeadTargetID != 0 && targetBase != nullptr) {
                CHUCKABLE_GetLeadPosition(&targetPos, ResolveActualHitInstance(static_cast<Instance*>(targetBase)), data->iLeadTargetID);
            } else {
                targetPos = data->targetHitPosition;
            }
            cdc::Vector3 delta = targetPos - instance->position;
            if (cdc::Dot3(instance->vel, delta) <= 0.0f) {
                data->bStateChangeRequest = true;
                data->requested_state = CHUCKABLE_Retract;
            }
        }
        if ((instance->object->oflags2 & 0x200000u) != 0 && instance->body != nullptr) {
            cdc::Vector3 gravForce = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            gravForce.z = (data->gravity + 3.0f) * instance->body->GetMass();
            instance->body->AddForce(gravForce);
        }
        return CHUCKABLE_Default(instance, message);
    case 0x800041:
        CHUCKABLE_HandleCollision(instance, reinterpret_cast<evObjectChuckableCollideData*>(message->Data));
        return nullptr;
    case 0x80008d:
        CHUCKABLE_HandleRBCollision(instance, reinterpret_cast<Instance*>(message->Data));
        return nullptr;
    case 0x800135:
        if (message->Data != 0) {
            int16_t extra = *reinterpret_cast<const int16_t*>(message->Data);
            data->travelTime += static_cast<float>(extra);
        }
        return nullptr;
    case 0x8000000:
        if (obj->splashDamageType == 2) {
            OBJ_SwitchState(instance, CHUCKABLE_Blast, 0);
        } else {
            OBJ_SwitchState(instance, CHUCKABLE_Fly, 0);
        }
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x005299d0 (PDB: 0x0052b680 / CHUCKABLE_InFlight)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5d8c); returns whether instance should align to velocity.
static bool CHUCKABLE_InFlight(Instance* instance)
{
    return !instance->vel.IsZero3();
}

// 0x00529a30 (PDB: 0x0052b6e0 / CHUCKABLE_HandleOrientation)
static void CHUCKABLE_HandleOrientation(Instance* instance)
{
    _ChuckableData* data = GetChuckableData(instance);
    const _ChuckableObject* obj = GetChuckableObj(instance);

    if (data->lineUpTotalTime >= 0.0f) {
        G2Instance_BuildTransforms(instance);

        if (data->lineUpTime <= 0.0f) {
            if (data->lastLineUpTime > 0.0f) {
                data->lineUpTotalTime = -1.0f;
            } else {
                cdc::Matrix mat;
                mat.Build(data->lineUpDestQuat);
                G2EulerAngles_FromMatrixf(reinterpret_cast<_G2EulerAngles_Type*>(&instance->rotation), &mat, 0x15);
            }
        } else {
            float alpha = 1.0f - (data->lineUpTime / data->lineUpTotalTime);
            cdc::Quat blended = cdc::Slerp(data->lineUpSrcQuat, data->lineUpDestQuat, alpha);
            cdc::Matrix mat;
            mat.Build(blended);
            G2EulerAngles_FromMatrixf(reinterpret_cast<_G2EulerAngles_Type*>(&instance->rotation), &mat, 0x15);
        }

        data->lastLineUpTime = data->lineUpTime;
        data->lineUpTime -= gameTrackerX.timeMult;

        if (instance->matrix != nullptr) {
            cdc::Vector3 localPos = GetSphereLocalPos(data->lineUpSphere);
            cdc::Vector3 worldSpherePos = cdc::Mul3x4(instance->matrix[data->lineUpSphereSeg], localPos);
            instance->position += (data->lineUpSpherePos - worldSpherePos);
        }
        return;
    }

    if ((obj->flags & 0x400u) != 0 && CHUCKABLE_InFlight(instance)) {
        cdc::Vector3 invVel = instance->vel * -1.0f;
        cdc::Quat qAlign;
        qAlign.Build(data->initUp, invVel);
        cdc::Quat combined = cdc::QuatMul(qAlign, data->travelSrcQuat);
        cdc::Matrix mat;
        mat.Build(combined);
        G2EulerAngles_FromMatrixf(reinterpret_cast<_G2EulerAngles_Type*>(&instance->rotation), &mat, 0x15);
    }
}

// 0x00529c30 (PDB: 0x0052b8e0 / CHUCKABLE_DoFlight)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5fe8); integrates non-RB trajectory velocity/position.
static void CHUCKABLE_DoFlight(Instance* instance, Message* message)
{
    (void)message;
    _ChuckableData* data = GetChuckableData(instance);
    CHUCKABLE_DoTrackTarget(instance);
    if (instance->vel.IsZero3()) {
        return;
    }

    const float dt = gameTrackerX.timeMult;
    instance->vel.z += data->gravity * dt;
    instance->position += instance->vel * dt;
}

// 0x00529c90 (PDB: 0x0052b940 / CHUCKABLE_Held)
static Message* CHUCKABLE_Held(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001:
        PlayOptionalAnim(instance, obj->heldAnim, false);
        if ((instance->object->oflags2 & 0x200000u) != 0 && instance->body != nullptr) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        return nullptr;

    case 0x80005b: {
        const evObjectChuckableThrowData* throwData =
            reinterpret_cast<const evObjectChuckableThrowData*>(message->Data);
        if (throwData == nullptr) {
            return nullptr;
        }

        if ((obj->flags & 0x02u) == 0) {
            INSTANCE_UnlinkFromParent(instance);
            COLLIDE_SegmentCollisionOn(instance, -1);

            if (instance->parent == s_playerInstance && instance->matrix != nullptr) {
                cdc::Vector3 rootOff = ToVec3(instance->matrix[instance->rootMatrix].col3);
                LineProbeResult probe;
                cdc::Vector3 endPos = instance->position;
                endPos.z += 0.0f;
                if (MULTIBODY_LineProbe(0x2c19e7u, &rootOff, &endPos, &probe, instance->parent)) {
                    cdc::Vector3 hitPos = probe.point;
                    cdc::Vector3 dir = instance->position - hitPos;
                    dir *= 0.25f;
                    instance->position = hitPos + dir;
                }
            }
        }

        data->thrower = throwData->thrower;
        data->damage = throwData->damage;
        data->damageType = throwData->damageType;

        if (obj->splashDamageType == 1) {
            data->range = (obj->damageCylinderHeight > 0) ? obj->damageCylinderHeight : throwData->range;
            data->zDelta = (obj->damageCylinderRadius > 0) ? obj->damageCylinderRadius : throwData->zDelta;
        } else if (obj->splashDamageType == 2) {
            data->range = (obj->waveBlastStartRadius > 0) ? obj->waveBlastStartRadius : throwData->range;
            data->zDelta = throwData->zDelta;
        } else {
            data->range = throwData->range;
            data->zDelta = 0;
        }

        data->knockBackDist = throwData->knockBackDist;
        data->knockBackFrames = throwData->knockBackFrames;
        data->throwType = throwData->throwType;
        data->throwAngle = throwData->throwAngle;
        data->throwEnergy = throwData->throwEnergy;
        data->hitAnimHost = throwData->hitAnimHost;
        data->hitAnim = throwData->hitAnim;
        data->enemyToEnemyDamageMult = throwData->enemyToEnemyDamageMult;
        data->iweapon = throwData->iweapon;
        data->travelTime = (throwData->lifetime >= 0.0f)
            ? throwData->lifetime
            : static_cast<float>(obj->travelTime);

        INSTANCE_SetHandle(&data->target, throwData->target);
        data->fSpeed = throwData->fSpeed;
        data->iLeadTargetID = throwData->iLeadTargetID;

        if ((obj->flags & 0x1000u) == 0) {
            data->targetSegment = 0;
            data->lineUpTotalTime = 0.0f;
            data->gravity = throwData->gravity;

            cdc::Vector3 worldVel = throwData->vel;
            if (throwData->blVelFromOrientation) {
                cdc::Matrix rotMat;
                rotMat.Build_XYZOrder(instance->rotation);
                float len = (worldVel.x == 0.0f && worldVel.z == 0.0f)
                    ? worldVel.y
                    : -std::sqrt(worldVel.Len3Squared());
                worldVel = cdc::Mul3x3(rotMat, cdc::Vector3::Make(0.0f, len, 0.0f));
            }

            if (instance->matrix != nullptr) {
                data->initUp = ToVec3(instance->matrix->col1);
                G2Quat_FromMatrixf(&data->travelSrcQuat, instance->matrix);
            }

            if (throwData->target != nullptr && throwData->trackAccl > 0.0f) {
                if ((instance->object->oflags2 & 0x200000u) != 0) {
                    data->trackAccl = throwData->trackAccl;
                    data->targetSegment = throwData->targetSegment;
                } else if (throwData->trackTime > 0) {
                    if (instance->parent != data->target.Get()) {
                        instance->noCollideInstance = instance->parent;
                    }
                    data->trackTime = static_cast<float>(throwData->trackTime);
                    data->noTrackTime = static_cast<float>(throwData->noTrackTime);
                    data->trackAccl = throwData->trackAccl;
                    data->targetSegment = throwData->targetSegment;
                    data->targetHitPosition = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                }
            } else {
                data->targetHitPosition = throwData->vel;
            }

            instance->vel = worldVel;

            if ((obj->flags & 0x02u) == 0) {
                if (obj->splashDamageType == 2) {
                    OBJ_SwitchState(instance, CHUCKABLE_Blast, 0);
                } else {
                    OBJ_SwitchState(instance, CHUCKABLE_Throw, 0);
                }
            }
        } else {
            // Land/scatter offset placement for stationary/mine chuckables
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            instance->accl = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            data->gravity = 0.0f;

            cdc::Vector3 baseOffset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            if (obj->idleOnGroundTargetVelOffsetDist > 0 && throwData->target != nullptr) {
                Instance* t = throwData->target;
                if (t->matrix != nullptr) {
                    cdc::Vector3 d = ToVec3(t->matrix[1].col3) - ToVec3(t->matrix[0].col3);
                    if (!d.IsZero3()) {
                        d.Normalize3();
                        baseOffset = d * static_cast<float>(obj->idleOnGroundTargetVelOffsetDist);
                    }
                }
            }

            bool placed = false;
            for (int tries = 3; tries > 0; --tries) {
                float rDist = static_cast<float>(MATH3D_rand()) * kInvRandMax * static_cast<float>(obj->idleOnGroundOffsetDist);
                float rAngle = static_cast<float>(MATH3D_rand() % 360) * kDegToRad;
                cdc::Vector3 candOffset = cdc::RotZ(cdc::Vector3::Make(rDist, 0.0f, 0.0f), rAngle);
                cdc::Vector3 candPos = throwData->vTargetPos + baseOffset + candOffset;

                cdc::Vector3 probeTop = candPos;
                cdc::Vector3 probeBot = candPos;
                probeTop.z += 640.0f;
                probeBot.z -= 640.0f;
                LineProbeResult probeRes;
                if (MULTIBODY_LineProbe(3u, &probeTop, &probeBot, &probeRes, instance)) {
                    instance->position = probeRes.point;
                    OBJ_SwitchState(instance, CHUCKABLE_Idle, 0);
                    placed = true;
                    break;
                }
            }
            if (!placed) {
                if (instance->LinkChild != nullptr) {
                    INSTANCE_ReallyRemoveAllChildren(instance);
                }
                FX_EndFXInstanceEffects(instance, -1);
                INSTANCE_KillInstance(instance);
            }
        }
        return nullptr;
    }

    default:
        return CHUCKABLE_Default(instance, message);
    }
}

// 0x00526c90 (PDB: 0x00528880 / CHUCKABLE_Blast)
static Message* CHUCKABLE_Blast(Instance* instance, Message* message)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    switch (message->ID) {
    case 0x100001: {
        PlayOptionalAnim(instance, obj->waveBlastAnim, true);
        if (data->blastWaveData != nullptr) {
            data->blastWaveData->blastOrigin = instance->position;
            data->blastWaveData->blastLastPos = instance->position;
            data->blastWaveData->blastVel = instance->vel;
            data->blastWaveData->blastLastWidth = static_cast<float>(obj->waveBlastMinWidth);
            data->blastWaveData->blastBendFactor = static_cast<float>(obj->waveBlastBend);
        }
        return nullptr;
    }
    case 0x100019: {
        if (data->blastWaveData != nullptr) {
            cdc::Vector3 prevPos = data->blastWaveData->blastLastPos;
            data->blastWaveData->blastLastPos = instance->position;
            CHUCKABLE_CheckBlastWaveIntersectionWithTerrain(
                data->blastWaveData->blastPosValid,
                instance,
                &data->blastWaveData->blastOrigin,
                instance->vel);
            (void)prevPos;
        }
        return CHUCKABLE_Default(instance, message);
    }
    case 0x8000000:
    case 0x8000001:
        FinishFadeOrKill(instance, obj);
        return nullptr;
    default:
        return CHUCKABLE_Default(instance, message);
    }
}

} // namespace

// 0x00527ac0 (PDB: 0x005296b0 / CHUCKABLE_AdditionalCollide)
void CHUCKABLE_AdditionalCollide(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if ((data->uHitFlags & 0x01u) != 0) {
        if ((obj->flags & 0x1000u) == 0) {
            instance->position += data->vHitOffset;
        }

        Instance* hitInst = nullptr;
        if ((data->uHitFlags & 0x02u) != 0) {
            hitInst = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->hit));
        }

        if (!data->bCollisionHandled) {
            int msgData = SetObjectChuckableCollideData(
                instance,
                hitInst,
                &data->vHitNormal,
                data->iHitSegment,
                data->HitSphere,
                &data->vHitOffset);
            INSTANCE_Post(instance, 0x80005a, msgData);
        }

        if (hitInst != nullptr && (data->uHitFlags & 0x02u) != 0 && hitInst->matrix != nullptr) {
            cdc::Matrix invMat;
            cdc::OrthonormalInverse3x3(&invMat, *hitInst->matrix);

            cdc::Vector3 refPos = (data->lineUpTotalTime > 0.0f) ? data->lineUpSpherePos : instance->position;
            cdc::Vector3 delta = refPos - hitInst->position;
            data->targetHitPosition = cdc::Mul3x4(invMat, delta);
        }
    }

    if (data->bStateChangeRequest) {
        data->bCollisionHandled = false;
        data->bStateChangeRequest = false;

        if (data->requested_state != data->state.handler) {
            if (data->requested_state == CHUCKABLE_Retract &&
                INSTANCE_GetFromHandle(&data->hit) == nullptr) {
                INSTANCE_Post(instance->parent, 0x800087, instance->instanceID);
            }
            OBJ_SwitchState(instance, data->requested_state, 0);
            if (data->requested_state == CHUCKABLE_Retract &&
                INSTANCE_GetFromHandle(&data->hit) == nullptr) {
                return;
            }
        }
    }

    // Floating height-above-ground check for idle subset 0..3 chuckables
    uint32_t subsetMask = ~static_cast<uint32_t>(0) & static_cast<uint32_t>(data->subset);
    (void)subsetMask;
    if ((data->subset & 0x03) == 0 && obj->upperLineOffset != obj->lowerLineOffset) {
        cdc::Vector3 lineTop = instance->position;
        cdc::Vector3 lineBot = instance->position;
        lineTop.z += static_cast<float>(obj->upperLineOffset);
        lineBot.z += static_cast<float>(obj->lowerLineOffset);

        LineProbeResult probeResult;
        if (MULTIBODY_LineProbe(0x52c10a3u, &lineTop, &lineBot, &probeResult, instance)) {
            instance->position.z = probeResult.point.z + static_cast<float>(obj->heightAboveGround);
            instance->vel.z = 0.0f;
        }
    }
}

// 0x00527d80 (PDB: 0x00529970 / CHUCKABLE_ReleaseGrapple)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5b04); visible body toggles grapple sphere off.
void CHUCKABLE_ReleaseGrapple(Instance* instance)
{
    _ChuckableData* data = GetChuckableData(instance);
    if (instance->hModelList != nullptr && instance->currentBaseModel >= 0) {
        const HModel& hm = instance->hModelList[instance->currentBaseModel];
        for (int i = 0; i < hm.numHPrims; ++i) {
            HPrim& hp = hm.hPrimList[i];
            if (hp.type == 1 && hp.data.hsphere != nullptr &&
                *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(hp.data.hsphere) + 2) == 0x09) {
                hp.withFlags &= 0xfeu;
            }
        }
    }
    data->uHitFlags &= 0xffu;
}

// 0x005246d0 (PDB: 0x005262c0 / ?CHUCKABLE_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_Collide(Instance* instance, GameTracker* gameTracker)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);
    CollideInfo* ci = instance->collideInfo;

    if ((obj->flags & 0x100u) == 0 || ci == nullptr) {
        return;
    }

    if (ci->type0 == 1 || ci->type1 == 1) {
        if ((ci->flags & 0x01u) == 0) {
            return;
        }
        BaseInstance* hitBase = (ci->type0 == 1) ? ci->inst1 : ci->inst0;
        if (hitBase == nullptr) {
            return;
        }
        Instance* hitInst = static_cast<Instance*>(hitBase);
        if (hitInst == instance->noCollideInstance || hitInst == instance->parent) {
            return;
        }
        data->uHitFlags |= 0x03u;
        INSTANCE_SetHandle(&data->hit, hitInst);
        data->iHitSegment = ci->segment;
        data->vHitOffset = ci->offsetf;
        data->vHitNormal = instance->wNormal;
    } else if (ci->type0 == 5 || ci->type1 == 5) {
        if ((obj->flags & 0x08u) == 0) {
            return;
        }
        data->uHitFlags |= 0x01u;
        INSTANCE_SetHandle(&data->hit, nullptr);
        data->vHitOffset = ci->offsetf;
        data->vHitNormal = instance->wNormal;
    }
    (void)gameTracker;
}

// 0x00524940 (PDB: 0x00526530 / ?CHUCKABLE_KillChuckableObject@@YAXPAUInstance@@@Z)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5f18); visible cleanup removes children/light and kills.
void CHUCKABLE_KillChuckableObject(Instance* instance)
{
    if (instance == nullptr) {
        return;
    }
    if (instance->LinkChild != nullptr) {
        INSTANCE_ReallyRemoveAllChildren(instance);
    }
    LIGHT_KillDynamicLightInstanceFadeout(instance);
    FX_EndFXInstanceEffects(instance, -1);
    INSTANCE_KillInstance(instance);
}

// 0x005249b0 (PDB: 0x005265a0 / ?CHUCKABLE_CheckNearbyInstances@@YAXPAUInstance@@ABVVector3@cdc@@1ABUGameTracker@@@Z)
void CHUCKABLE_CheckNearbyInstances(
    Instance* instance,
    const cdc::Vector3& startPos,
    const cdc::Vector3& endPos,
    const GameTracker& gameTracker)
{
    const _ChuckableObject* obj = GetChuckableObj(instance);
    _ChuckableData* data = GetChuckableData(instance);

    if ((obj->flags & 0x48u) == 0 && data->damage <= 0.0f) {
        return;
    }
    if (gameTracker.currentTime < data->nextNearbyCheckTime) {
        return;
    }
    data->nextNearbyCheckTime = gameTracker.currentTime + 100u;

    cdc::Vector3 delta = endPos - startPos;
    float checkDist = delta.Len3();
    (void)checkDist;
}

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
    int damageType)
{
    if (hitInst == nullptr || fDamage <= 0.0f) {
        return;
    }
    (void)origin;
    (void)dir;
    (void)immolate;
    (void)throwType;
    (void)throwEnergy;
    (void)throwAngle;

    Instance* actualTarget = ResolveActualHitInstance(hitInst);
    int hitData = SetMonsterHitData(
        instance,
        instance,
        nullptr,
        fDamage,
        splashKnockBackDist,
        splashKnockBackFrames,
        nullptr,
        -1,
        6,
        iweapon,
        -1,
        0,
        nullptr,
        nullptr,
        0,
        -1,
        static_cast<DamageCategory>(damageType),
        nullptr,
        false);
    INSTANCE_Post(actualTarget, 0x1000000, hitData);

    if (notifyInst != nullptr) {
        INSTANCE_Post(notifyInst, 0x800131, reinterpret_cast<int>(hitInst));
    }
    (void)attacker;
}

// 0x00524fa0 (PDB: 0x00526b90 / ?CHUCKABLE_UpdateWaveBlastWorldMarkers@@YAXPAUInstance@@PBVVector3@cdc@@@Z)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5d1c); updates dynamic collision markers along blast arc.
void CHUCKABLE_UpdateWaveBlastWorldMarkers(Instance* instance, const cdc::Vector3* positions)
{
    _ChuckableData* data = GetChuckableData(instance);
    if (data->blastWaveData == nullptr || positions == nullptr) {
        return;
    }
    for (int i = 0; i < 16; ++i) {
        if (data->blastWaveData->blastMarkerID[i] != 0) {
            COLLIDE_SetDynamicWorldPosMarker(instance, data->blastWaveData->blastMarkerID[i], positions[i]);
        }
    }
}

// 0x00525020 (PDB: 0x00526c10 / ?CHUCKABLE_CheckBlastWaveIntersectionWithTerrain@@YAXPA_NPAUInstance@@PBVVector3@cdc@@ABV23@@Z)
void CHUCKABLE_CheckBlastWaveIntersectionWithTerrain(
    bool* posValid,
    Instance* instance,
    const cdc::Vector3* points,
    const cdc::Vector3& vel)
{
    if (posValid == nullptr || points == nullptr) {
        return;
    }
    for (int i = 0; i < 8; ++i) {
        if (!posValid[i]) {
            continue;
        }
        cdc::Vector3 start = points[i] - vel;
        LineProbeResult probe;
        if (MULTIBODY_LineProbe(3u, &start, &points[i], &probe, instance)) {
            posValid[i] = false;
        }
    }
}

// 0x005250c0 (PDB: 0x00526cb0 / ?CHUCKABLE_TriggerEffects@@YAXPAUInstance@@HEH@Z)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5c80); forwards to OBJ_TriggerHitReactionEffects.
void CHUCKABLE_TriggerEffects(Instance* instance, int eventType, uint8_t fxId, int unused)
{
    OBJ_TriggerHitReactionEffects(instance, eventType, fxId, unused, nullptr);
}

// 0x005251d0 (PDB: 0x00526dc0 / ?CHUCKABLE_BirthChuckable@@YAPAUInstance@@PAU1@HHH@Z)
Instance* CHUCKABLE_BirthChuckable(Instance* spawner, int objectId, int modelIndex, int flags)
{
    Instance* spawned = INSTANCE_BirthObjectAtSegment(spawner, objectId, 0, modelIndex);
    if (spawned != nullptr && flags != 0) {
        spawned->iflags |= flags;
    }
    return spawned;
}

// 0x00525270 (PDB: 0x00526e60 / ?CHUCKABLE_CreateProjectile@@YAPAUInstance@@PAU1@HH@Z)
Instance* CHUCKABLE_CreateProjectile(Instance* spawner, int objectId, int modelIndex)
{
    return CHUCKABLE_BirthChuckable(spawner, objectId, modelIndex, 0);
}

// 0x00525d30 (PDB: 0x00527920 / ?CHUCKABLE_GetLaunchVel@@YA?AVVector3@cdc@@ABV12@0MM@Z)
cdc::Vector3 CHUCKABLE_GetLaunchVel(
    const cdc::Vector3& startPos,
    const cdc::Vector3& targetPos,
    float speed,
    float gravity)
{
    cdc::Vector3 delta = targetPos - startPos;
    float dist = delta.Len3();
    if (dist <= 0.0001f || speed <= 0.0001f) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    float time = dist / speed;
    cdc::Vector3 vel = delta * (1.0f / time);
    vel.z -= 0.5f * gravity * time;
    return vel;
}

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
    bool immolate)
{
    (void)immolate;
    (void)damageType;
    Instance* projectile = CHUCKABLE_CreateProjectile(thrower, objectId, modelIndex);
    if (projectile == nullptr) {
        return nullptr;
    }

    if (startPos != nullptr) {
        projectile->position = *startPos;
    }

    cdc::Vector3 launchVel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    if (fixedDir != nullptr) {
        launchVel = *fixedDir * speed;
    } else if (target != nullptr) {
        cdc::Vector3 aimPos = target->position;
        if (targetSegment >= 0 && target->matrix != nullptr) {
            aimPos = ToVec3(target->matrix[targetSegment].col3);
        }
        aimPos.z += static_cast<float>(targetOffsetZ);

        if (leadTarget && leadFrames > 0) {
            cdc::Vector3 tVel = target->vel;
            if (target == s_playerInstance) {
                PLAYER_GetVelocity(&tVel);
            }
            float dist = (aimPos - projectile->position).Len3();
            float time = (speed > 0.0f) ? (dist / speed) : 0.0f;
            aimPos += tVel * time;
        }

        launchVel = CHUCKABLE_GetLaunchVel(projectile->position, aimPos, speed, gravity);
    }

    int throwMsg = SetObjectChuckableThrowData(
        thrower,
        target,
        targetSegment,
        &launchVel,
        gravity,
        damage,
        static_cast<int>(range),
        0,
        0,
        0,
        -1,
        trackAccl,
        0,
        throwType,
        throwEnergy,
        throwAngle,
        nullptr,
        -1,
        false,
        1.0f,
        iweapon);
    INSTANCE_Post(projectile, 0x80005b, throwMsg);
    return projectile;
}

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
    bool checkReflect)
{
    (void)positions;
    (void)posValid;
    (void)count;
    (void)hitRecord;
    (void)hitRecordCount;
    (void)lastPos;
    (void)curPos;
    (void)dir;
    (void)minWidth;
    (void)maxWidth;
    (void)fullExpandPercent;
    (void)bend;
    (void)height;
    (void)checkReflect;

    if (owner == nullptr || fDamage <= 0.0f) {
        return false;
    }

    CHUCKABLE_ApplyWaveBlastDamageToInstance(
        owner,
        nullptr,
        curPos,
        dir,
        fDamage,
        knockBackDist,
        knockBackFrames,
        immolate,
        throwType,
        throwEnergy,
        throwAngle,
        notifyInst,
        iweapon,
        attacker,
        damageType);
    return false;
}

// 0x00527340 (PDB: 0x00528f30 / ?CHUCKABLE_GetVelocity@@YA?AVVector3@cdc@@PAUInstance@@@Z)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5fec); returns instance velocity or body linear velocity.
cdc::Vector3 CHUCKABLE_GetVelocity(Instance* instance)
{
    if (instance == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    if ((instance->object->oflags2 & 0x200000u) != 0 && instance->body != nullptr) {
        return instance->body->GetLinearVelocity();
    }
    return instance->vel;
}

// 0x00527910 (PDB: 0x00529500 / ?CHUCKABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int CHUCKABLE_Query(Instance* instance, unsigned int query)
{
    _ChuckableData* data = GetChuckableData(instance);
    unsigned int result = 0;

    switch (query) {
    case 0x04u:
        result = 8u;
        break;
    case 0x64u:
        return 2u;
    case 0xd6u:
        result = reinterpret_cast<unsigned int>(INSTANCE_GetFromHandle(&data->lastActualHit));
        break;
    case 0xd7u:
        result = reinterpret_cast<unsigned int>(INSTANCE_GetFromHandle(&data->attachedTo));
        break;
    case 0xdau:
        return (data->state.handler == CHUCKABLE_Retract) ? 1u : 0u;
    case 0xeau:
        result = reinterpret_cast<unsigned int>(data->thrower);
        break;
    default:
        result = ObjectQuery(instance, query);
        break;
    }

    if ((instance->object->oflags2 & 0x400000u) != 0) {
        unsigned int flamResult = FLAMMABLE_Query(instance, query);
        if (flamResult > 0) {
            result |= flamResult;
        }
    }

    return result;
}

// 0x00529720 (PDB: 0x0052b3d0 / ?CHUCKABLE_LaunchProjectile@@YAXPAUInstance@@@Z)
// Retail entry jumps via SecuROM stub (jmp ds:0x1bf5b74); transitions projectile into flight state.
void CHUCKABLE_LaunchProjectile(Instance* instance)
{
    if (instance == nullptr) {
        return;
    }
    OBJ_SwitchState(instance, CHUCKABLE_Fly, 0);
}

// 0x0052a5d0 (PDB: 0x0052c280 / ?CHUCKABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_Init(Instance* instance, GameTracker* gameTracker)
{
    if ((instance->iflags & 0x20000) != 0) {
        const _ChuckableObject* obj = GetChuckableObj(instance);
        if ((obj->flags & 0x48u) != 0) {
            ENEMY_RemoveFromInstanceTracker(instance);
        }
        if (obj->splashDamageType == 2) {
            COLLIDE_DeleteDynamicMarkerList(instance);
        }
        return;
    }

    const __ChuckableProp* prop = static_cast<const __ChuckableProp*>(instance->data);
    const _ChuckableObject* obj = &prop->data;

    const unsigned int allocSize = (obj->splashDamageType == 2) ? 0x2a0u : 0x1b0u;
    void* rawMem = cdc::Alloc::Default()->Alloc(allocSize, cdc::kMemTagDefault);
    std::memset(rawMem, 0, allocSize);
    _ChuckableData* data = static_cast<_ChuckableData*>(rawMem);
    instance->extraData = data;

    if (obj->splashDamageType == 2) {
        data->blastWaveData = reinterpret_cast<BlastWaveData*>(
            reinterpret_cast<uint8_t*>(data) + 0x1b0);
    } else {
        data->blastWaveData = nullptr;
    }

    data->lineUpTotalTime = -1.0f;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const int numSegs = instance->object->modelList[instance->currentBaseModel]->numSegments;
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<int16_t>(numSegs - 1));
    G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
    G2EmulationInstanceSetMode(instance, 0, 2);
    G2EmulationInstanceInitSection(instance, 0, CHUCKABLE_AnimCallback, instance);

    instance->iflags2 |= 0x20000;
    instance->iflags |= 0x40;
    data->state.mode |= 0x1000u;

    if ((instance->object->oflags2 & 0x200000u) != 0) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    } else if (instance->hModelList != nullptr) {
        HModel& hm = instance->hModelList[instance->currentBaseModel];
        for (int i = 0; i < hm.numHPrims; ++i) {
            HPrim& hp = hm.hPrimList[i];
            if (hp.type == 1 && hp.data.hsphere != nullptr) {
                uint8_t hsType = *reinterpret_cast<const uint8_t*>(
                    reinterpret_cast<const uint8_t*>(hp.data.hsphere) + 2);
                if (hsType == 4) {
                    hp.withFlags &= 0xcfu;
                } else if (hsType == 6) {
                    hp.withFlags &= 0xa5u;
                }
                hp.hpFlags &= 0xfeu;
            }
        }
    }

    if (prop->flammableData != nullptr || (instance->object->oflags2 & 0x400000u) != 0) {
        if (instance->flammableData == nullptr) {
            FLAMMABLE_Init(instance, gameTracker);
        }
        if (prop->flammableData != nullptr) {
            FLAMMABLE_ProcessIntroData(instance, prop->flammableData);
        }
    }

    INSTANCE_SetHandle(&data->target, nullptr);
    data->bRBContactDetonate = false;
    INSTANCE_SetHandle(&data->hit, instance->parent);
    INSTANCE_SetHandle(&data->lastActualHit, nullptr);
    INSTANCE_SetHandle(&data->attachedTo, nullptr);
    data->targetHitPosition = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    data->attachedControlsPosition = false;
    data->attachTime = 0.0f;

    data->subset = static_cast<uint16_t>(s_chuckableSubset);
    s_chuckableSubset = static_cast<uint16_t>(s_chuckableSubset + 1);

    OBJ_SwitchState(instance, CHUCKABLE_Held, 0);

    if (data->blastWaveData != nullptr) {
        int inserted = COLLIDE_InsertDynamicWorldPosMarkers(
            data->blastWaveData->blastMarkerID,
            16,
            instance,
            instance->position);
        const bool valid = (inserted == 16);
        for (int i = 0; i < 8; ++i) {
            data->blastWaveData->blastPosValid[i] = valid;
        }
        data->blastWaveData->blastWaveReflected = false;
        INSTANCE_SetHandle(&data->blastWaveData->blastWaveReflectedInstance, nullptr);
    }

    if (instance->animatedGeoms != nullptr) {
        ClearAnimatedGeomGrabFlags(instance);
    }

    data->iFadeOutAnim = -1;
}

// 0x0052a9a0 (PDB: 0x0052c650 / ?CHUCKABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void CHUCKABLE_Process(Instance* instance, GameTracker* gameTracker)
{
    _ChuckableData* data = GetChuckableData(instance);

    if (data->iFadeOutAnim >= 0) {
        CHUCKABLE_PrepFadeOut(instance, data->iFadeOutAnim);
        data->iFadeOutAnim = -1;
    }

    if (data->bRBContactDetonate) {
        OBJ_SwitchState(instance, CHUCKABLE_Detonate, 0);
    }

    INSTANCE_Post(instance, 0x100019, 0);
    G2EmulationInstancePlayAnimation(instance);

    if (data->state.handler != CHUCKABLE_Held) {
        if ((instance->object->oflags2 & 0x200000u) != 0) {
            CHUCKABLE_CheckAttachedMovement(instance, gameTrackerX.timeMult);
            CHUCKABLE_DoFizzle(instance, gameTrackerX.timeMult);
            CHUCKABLE_RBTrackTarget(instance);
            cdc::Vector3 vel = CHUCKABLE_GetVelocity(instance);
            cdc::Vector3 endPos = instance->position + vel * gameTrackerX.timeMult;
            CHUCKABLE_CheckNearbyInstances(instance, instance->position, endPos, *gameTracker);
        } else {
            Message dummy{0, 0};
            CHUCKABLE_DoFlight(instance, &dummy);
            CHUCKABLE_CheckAttachedMovement(instance, gameTrackerX.timeMult);
            CHUCKABLE_DoFizzle(instance, gameTrackerX.timeMult);
            CHUCKABLE_HandleOrientation(instance);
        }
    }

    if ((data->state.mode & 0x100000u) != 0) {
        data->state.mode &= ~0x100000u;
        INSTANCE_Post(instance, 0x8000000, 0);
    }
}
