#include "game/Objects/breakableincidental.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Objects/breakable.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/state.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

// External globals
extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0)

// External helpers
// 0x00456cc0 (PDB: 0x00458340 / ?INSTANCE_DefaultAnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int INSTANCE_DefaultAnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x004f90d0 (PDB: 0x004fac00 / ?MON_GetTime@@YAIPAUInstance@@@Z)
extern unsigned int MON_GetTime(Instance* instance);
// 0x005311c0 (PDB: 0x00532ea0 / ?OBJ_CheckLatentEffects@@YAXPAUInstance@@M@Z)
extern void OBJ_CheckLatentEffects(Instance* instance, float timeMult);
// 0x005313b0 (PDB: 0x00533090 / ?OBJ_TriggerHitReactionEffects@@YAXPAUBaseInstance@@HEHPAVVector3@cdc@@@Z)
extern void OBJ_TriggerHitReactionEffects(BaseInstance* instance, int hitEffect, uint8_t hitAtom, int hitHPrim, cdc::Vector3* vForce);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x005be470 (PDB: 0x005c0be0 / ?SAVE_MarkDeadDead@@YAXPAUInstance@@@Z)
extern void SAVE_MarkDeadDead(Instance* instance);

// 0x00522020 (PDB: 0x00523c10 / ?BREAKABLEINCIDENTAL_Break@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_Break(Instance* thisInstance)
{
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(thisInstance->extraData);
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(thisInstance->data);

    OBJ_TriggerHitReactionEffects(thisInstance, 2, 0xffu, 0, nullptr);

    if (data->base.breakableState == BREAKABLEINCIDENTAL_IdleState) {
        data->base.flags |= 1u;
        data->base.breakableState = BREAKABLEINCIDENTAL_BreakingState;
        BREAKABLE_ApplySplashDamage(
            thisInstance,
            static_cast<float>(prop->base.splashDamage),
            prop->base.splashKnockBackDist,
            prop->base.splashKnockBackFrames,
            prop->base.splashRadius,
            false,
            0,
            -1,
            0,
            0,
            nullptr,
            3,
            nullptr,
            kDamageType_Light,
            0.0f,
            -1.0f);
        OBJ_PlayAnimOnce(thisInstance, prop->idleBreakAnim);
        BREAKABLE_SetupCollisionForBreakingState(thisInstance);
    } else if (data->base.breakableState == BREAKABLEINCIDENTAL_ThrownState) {
        data->base.flags |= 1u;
        data->base.breakableState = BREAKABLEINCIDENTAL_BreakingState;
        BREAKABLE_ApplySplashDamage(
            thisInstance,
            static_cast<float>(prop->base.splashDamage),
            prop->base.splashKnockBackDist,
            prop->base.splashKnockBackFrames,
            prop->base.splashRadius,
            false,
            0,
            -1,
            0,
            0,
            nullptr,
            3,
            nullptr,
            kDamageType_Light,
            0.0f,
            -1.0f);
        OBJ_PlayAnimOnce(thisInstance, prop->throwBreakAnim);
        BREAKABLE_SetupCollisionForBreakingState(thisInstance);
    }
}

// 0x00522120 (PDB: 0x00523d10 / ?BREAKABLEINCIDENTAL_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLEINCIDENTAL_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(instance->extraData);
    if (data->base.state.mode & 0x2000u) {
        return;
    }

    OBJ_CheckLatentEffects(instance, gameTrackerX.timeMult);
    BREAKABLE_Heal(instance);

    if (data->base.breakableState == BREAKABLEINCIDENTAL_BrokenState) {
        if (!(instance->iflags2 & 0x20000u)) {
            SAVE_MarkDeadDead(instance);
        }
        instance->iflags |= 0x20u;
    }

    data->base.flags = (data->base.flags & 0xff000000u) << 1;
    G2EmulationInstancePlayAnimation(instance);

    if (data->base.state.mode & 0x100000u) {
        INSTANCE_Post(instance, 0x8000000, 0);
        data->base.state.mode &= ~0x100000u;
    }

    const uint16_t state = data->base.breakableState;
    if (state == BREAKABLEINCIDENTAL_ThrownState ||
        state == BREAKABLEINCIDENTAL_AcquiredLockState ||
        state == BREAKABLEINCIDENTAL_AcquiredLoopState ||
        state == BREAKABLEINCIDENTAL_AcquiredUnlockState) {
        INSTANCE_Post(instance, 0x100019, 0);
    }
}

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
    float& outFlightTime)
{
    const cdc::Vector3 delta = *targetPos - *initialPos;
    const float dist = delta.Len3();

    float forwardSpeed = maxSpeed;
    if (preferredTime > 0.0f) {
        forwardSpeed = dist / preferredTime;
        if (forwardSpeed < minSpeed) {
            forwardSpeed = minSpeed;
        } else if (forwardSpeed > maxSpeed) {
            forwardSpeed = maxSpeed;
        }
    }

    outForwardSpeed = forwardSpeed;
    const float flightTime = dist / forwardSpeed;
    outFlightTime = flightTime;

    float gravity = ((2.0f * delta.z + 4.0f * preferredGravity) - 2.0f * flightTime * preferredZVel) /
                    (flightTime * flightTime + 4.0f);
    if (gravity > maxGravity) {
        gravity = maxGravity;
    }
    outGravity = gravity;

    outInitialZSpeed = (2.0f * delta.z - gravity * flightTime * flightTime) / (2.0f * flightTime);
}

// 0x005222d0 (PDB: 0x00523ec0 / ?BREAKABLEINCIDENTAL_Throw@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_Throw(Instance* thisInstance)
{
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(thisInstance->extraData);

    data->throwTargetPos = data->generalPos;
    data->throwInitialPos = thisInstance->position;
    data->throwTimer = MON_GetTime(thisInstance);

    BREAKABLEINCIDENTAL_SetSpeedAndGravityFromTarget(
        &data->throwInitialPos,
        &data->throwTargetPos,
        1.0f,
        450.0f,
        0.0f,
        data->calledThrowForwardSpeed,
        data->calledThrowInitialZSpeed,
        -2.86221504f,
        data->throwForwardSpeed,
        data->throwInitialZSpeed,
        data->throwGravity,
        data->throwFlightTime);

    cdc::Vector3 dir = data->throwTargetPos - data->throwInitialPos;
    dir.z = 0.0f;
    dir.Normalize3();
    thisInstance->vel.x = dir.x * data->throwForwardSpeed;
    thisInstance->vel.y = dir.y * data->throwForwardSpeed;

    data->throwTargetType = data->calledThrowTargetType;
    data->lastThrowAttackID = data->calledThrowAttackID;
    data->base.state.mode |= 4u;
    data->base.breakableState = BREAKABLEINCIDENTAL_ThrownState;
    BREAKABLE_SetupCollisionForThrownState(thisInstance);
}

// 0x005223f0 (PDB: 0x00523fe0 / ?BREAKABLEINCIDENTAL_AttemptToInflictDamage@@YAXPAUInstance@@PBUevMonsterHitData@@H_N@Z)
void BREAKABLEINCIDENTAL_AttemptToInflictDamage(
    Instance* thisInstance,
    const evMonsterHitData* hitData,
    int messageId,
    bool forceDamage)
{
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(thisInstance->data);
    switch (BREAKABLE_HitMeOneTime(thisInstance, hitData, messageId, forceDamage, false)) {
    case BREAKABLE_BreakHitResult:
    case BREAKABLE_TkBreakHitResult:
        BREAKABLEINCIDENTAL_Break(thisInstance);
        break;
    case BREAKABLE_VulnerableResult:
        OBJ_TriggerHitReactionEffects(thisInstance, 1, 0xffu, 0, nullptr);
        OBJ_PlayAnimOnce(thisInstance, prop->vulnerableHitAnim);
        break;
    case BREAKABLE_InvulnerableResult:
        OBJ_PlayAnimOnce(thisInstance, prop->invulnerableHitAnim);
        break;
    default:
        break;
    }
}

// 0x00522470 (PDB: 0x00524060 / ?BREAKABLEINCIDENTAL_Query@@YAIPAUInstance@@I@Z)
unsigned int BREAKABLEINCIDENTAL_Query(Instance* instance, unsigned int query)
{
    const BreakableIncidentalData* data = static_cast<const BreakableIncidentalData*>(instance->extraData);
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(instance->data);

    switch (query) {
    case 0x2bu: {
        const uint16_t state = data->base.breakableState;
        return (state == BREAKABLEINCIDENTAL_ThrownState ||
                state == BREAKABLEINCIDENTAL_AcquiredLockState ||
                state == BREAKABLEINCIDENTAL_AcquiredLoopState ||
                state == BREAKABLEINCIDENTAL_AcquiredUnlockState ||
                state == BREAKABLEINCIDENTAL_BreakingState)
                   ? 1u
                   : 0u;
    }
    case 0x2du: {
        const uint16_t state = data->base.breakableState;
        return (state == BREAKABLEINCIDENTAL_AcquiredLockState ||
                state == BREAKABLEINCIDENTAL_AcquiredLoopState ||
                state == BREAKABLEINCIDENTAL_AcquiredUnlockState)
                   ? 1u
                   : 0u;
    }
    case 0x67u:
        return static_cast<unsigned int>(prop->tkWeight);
    case 0x6au:
        if (!(data->base.state.mode & 0x2000u) &&
            data->base.breakableState == BREAKABLEINCIDENTAL_IdleState) {
            return (prop->base.vFlags1 >> 31) & 1u;
        }
        return 0u;
    case 0xb1u:
        return (data->base.breakableState != BREAKABLEINCIDENTAL_BreakingState &&
                data->base.breakableState != BREAKABLEINCIDENTAL_BrokenState)
                   ? 1u
                   : 0u;
    case 0xbfu:
        return (data->base.breakableState == BREAKABLEINCIDENTAL_BreakingState ||
                data->base.breakableState == BREAKABLEINCIDENTAL_BrokenState)
                   ? 1u
                   : 0u;
    case 0x139u:
        return INSTANCE_Query(instance, 0x1du);
    case 0x13au:
    case 0x13du:
        return 0x280u;
    case 0x13bu:
        return 0xa0u;
    case 0x13cu:
        return 0x320u;
    default:
        return BREAKABLE_Query(instance, query);
    }
}

// 0x00522650 (PDB: 0x00524240 / ?BREAKABLEINCIDENTAL_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLEINCIDENTAL_Collide(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const BreakableIncidentalData* data = static_cast<const BreakableIncidentalData*>(instance->extraData);
    CollideInfo* collideInfo = instance->collideInfo;
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(instance->data);

    if (data->base.breakableState != BREAKABLEINCIDENTAL_ThrownState) {
        return;
    }

    if (collideInfo->type1 == 3) {
        BREAKABLEINCIDENTAL_Break(instance);
    }

    if (collideInfo->type1 == 5 || collideInfo->type1 == 1) {
        BREAKABLEINCIDENTAL_Break(instance);
        Instance* hitInst = static_cast<Instance*>(collideInfo->inst1);
        if (!(hitInst->iflags & 0x400000u)) {
            const int hitDataOffset = SetMonsterHitData(
                instance,
                instance,
                nullptr,
                static_cast<float>(prop->enemyImpactDamage),
                static_cast<int>(prop->enemyImpactKnockBackDist),
                static_cast<int>(prop->enemyImpactKnockBackFrames),
                nullptr,
                -1,
                0,
                0,
                -1,
                0,
                nullptr,
                nullptr,
                -1,
                -1,
                static_cast<DamageCategory>(0),
                nullptr,
                false);
            INSTANCE_Post(hitInst, 0x1000000, hitDataOffset);
        }
    }
}

// 0x005226f0 (PDB: 0x005242e0 / ?BREAKABLEINCIDENTAL_LookForTarget@@YA_NPAUInstance@@MMMMM@Z)
bool BREAKABLEINCIDENTAL_LookForTarget(
    Instance* thisInstance,
    float fSearchAngle,
    float fSearchAngleDelta,
    float fThrowEnergy,
    float fThrowAngle,
    float fSearchElevationDelta)
{
    (void)fSearchElevationDelta;
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(thisInstance->data);
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(thisInstance->extraData);

    Instance* bestTarget = nullptr;
    float bestScore = 2.0f;
    int bestType = -1;

    for (Instance* inst = static_cast<Instance*>(gInstanceList.first); inst != nullptr; inst = static_cast<Instance*>(inst->next)) {
        if (inst == thisInstance) {
            continue;
        }
        if (!(INSTANCE_Query(inst, 1u) & 0x100u)) {
            continue;
        }

        const float dist = (thisInstance->position - inst->position).Len3();
        if (dist > 640.0f) {
            continue;
        }

        float angleDiff = MATH3D_AngleFromPosToPosf(&thisInstance->position, &inst->position) - fSearchAngle;
        if (angleDiff < 0.0f) {
            angleDiff = -angleDiff;
        }
        if (angleDiff <= fSearchAngleDelta) {
            const float score = angleDiff + dist * 0.00156250002f;
            if (score <= bestScore) {
                bestScore = score;
                bestTarget = inst;
                bestType = 4;
            }
        }
    }

    if (bestType == -1) {
        return false;
    }

    if (bestType == 2 || bestType == 4) {
        data->generalPos = bestTarget->position;
    } else if (bestType == 5) {
        const cdc::Vector& col3 = bestTarget->matrix[7].col3;
        data->generalPos = cdc::Vector3::Make(col3.x, col3.y, col3.z, col3.w);
    }

    const float speed = std::sqrt((fThrowEnergy * 1831.81763f) / static_cast<float>(prop->tkWeight));
    const float speedProj = std::cos(fThrowAngle) * speed;
    data->calledThrowTargetType = static_cast<int8_t>(bestType);
    data->calledThrowForwardSpeed = speedProj;
    data->calledThrowInitialZSpeed = speedProj;
    return true;
}

// 0x005228f0 (PDB: 0x005244e0 / ?BREAKABLEINCIDENTAL_SetVelAndPosForThrow@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_SetVelAndPosForThrow(Instance* thisInstance)
{
    const BreakableIncidentalData* data = static_cast<const BreakableIncidentalData*>(thisInstance->extraData);
    const unsigned int elapsedMs = MON_GetTime(thisInstance) - data->throwTimer;
    const float t = static_cast<float>(elapsedMs) * 0.0303030312f;

    const float tNorm = t / data->throwFlightTime;
    const cdc::Vector3 xyStep = (data->throwTargetPos - data->throwInitialPos) * tNorm;
    const float zStep = data->throwInitialZSpeed * t + 0.5f * data->throwGravity * t * t;

    cdc::Vector3 desiredPos = data->throwInitialPos;
    desiredPos.x += xyStep.x;
    desiredPos.y += xyStep.y;
    desiredPos.z += zStep;

    const cdc::Vector3 curPos = thisInstance->position;
    thisInstance->position += (desiredPos - curPos);
    thisInstance->vel.z = data->throwInitialZSpeed + data->throwGravity * t;
}

// 0x005229d0 (PDB: 0x005245c0 / ?BREAKABLEINCIDENTAL_MakeThrowTargetPos@@YAXPAUInstance@@MMM@Z)
void BREAKABLEINCIDENTAL_MakeThrowTargetPos(
    Instance* thisInstance,
    float zAngle,
    float fThrowEnergy,
    float fThrowAngle)
{
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(thisInstance->data);
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(thisInstance->extraData);

    const float speed = std::sqrt((fThrowEnergy * 1831.81763f) / static_cast<float>(prop->tkWeight));
    const float forwardSpeed = std::cos(fThrowAngle) * speed;
    const float initialZSpeed = std::sin(fThrowAngle) * speed;

    cdc::Matrix rotMat;
    rotMat.Identity();
    rotMat.RotZ(std::sin(zAngle), std::cos(zAngle));

    const float range = (initialZSpeed + initialZSpeed) * 0.349379748f * forwardSpeed;
    const cdc::Vector3 localOffset = cdc::Vector3::Make(-range, 0.0f, 0.0f, 0.0f);
    const cdc::Vector3 worldOffset = cdc::Mul3x3(rotMat, localOffset);

    data->generalPos = thisInstance->position + worldOffset;
    data->calledThrowForwardSpeed = forwardSpeed;
    data->calledThrowInitialZSpeed = initialZSpeed;
    data->calledThrowTargetType = 0;
}

// 0x00522b00 (PDB: 0x005246f0 / ?BREAKABLEINCIDENTAL_PrepLaunchBObjChooseTarget@@YAXPAUInstance@@MMMMMH@Z)
// Note: Retail body at 0x00522b00 is wrapped in a SecuROM jump stub (ds:0x1bf5ae4);
// reconstructed from its caller in MessageHandler and the uncalled LookForTarget / MakeThrowTargetPos helpers.
void BREAKABLEINCIDENTAL_PrepLaunchBObjChooseTarget(
    Instance* thisInstance,
    float searchAngleDelta,
    float searchThrowEnergy,
    float throwEnergy,
    float throwDir,
    float throwAngle,
    int attackID)
{
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(thisInstance->extraData);
    data->calledThrowAttackID = attackID;
    if (!BREAKABLEINCIDENTAL_LookForTarget(
            thisInstance,
            throwDir,
            searchAngleDelta,
            searchThrowEnergy,
            throwAngle,
            0.0f)) {
        BREAKABLEINCIDENTAL_MakeThrowTargetPos(thisInstance, throwDir, throwEnergy, throwAngle);
    }
}

// 0x00522b40 (PDB: 0x00524730 / ?BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot@@YAXPAUInstance@@PBVVector3@cdc@@PBVEuler@3@@Z)
void BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot(
    Instance* thisInstance,
    const cdc::Vector3* newPos,
    const cdc::Euler* newRot)
{
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(thisInstance->data);
    cdc::Vector3 pivotPos;

    if (prop->rotationPivot >= 0) {
        const cdc::Vector& col3 = thisInstance->matrix[prop->rotationPivot].col3;
        pivotPos = cdc::Vector3::Make(col3.x, col3.y, col3.z, col3.w);
    } else {
        cdc::Matrix markerMat;
        COLLIDE_GetHMarkerTransformFromID(thisInstance, -1 - static_cast<int>(prop->rotationPivot), &markerMat, false);
        pivotPos = cdc::Vector3::Make(markerMat.col3.x, markerMat.col3.y, markerMat.col3.z, markerMat.col3.w);
    }

    const cdc::Vector& rootCol3 = thisInstance->matrix[0].col3;
    const cdc::Vector3 rootPos = cdc::Vector3::Make(rootCol3.x, rootCol3.y, rootCol3.z, rootCol3.w);
    const cdc::Vector3 localOffset = rootPos - pivotPos;

    cdc::Matrix xform;
    xform.Build_XYZOrder(*newRot);
    xform.SetTrans(*newPos);

    thisInstance->position = cdc::Mul3x4(xform, localOffset);
    thisInstance->position.w = newPos->w;
    thisInstance->rotation = *newRot;
}

// 0x00522c60 (PDB: 0x00524850 / ?BREAKABLEINCIDENTAL_ProceduralTKAcquireAnimation@@YAXPAUInstance@@@Z)
void BREAKABLEINCIDENTAL_ProceduralTKAcquireAnimation(Instance* thisInstance)
{
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(thisInstance->data);
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(thisInstance->extraData);

    const unsigned int elapsedMs = MON_GetTime(thisInstance) - data->acquireTime;
    const float elapsedSec = static_cast<float>(elapsedMs) * 0.00100000005f;

    cdc::Vector3 targetPos = data->acquirePosition;
    const float bob = static_cast<float>(prop->tkAcquireBob);
    const float bobOffset = std::sin(static_cast<float>(prop->tkAcquireBobRate) * 0.00100000005f * elapsedSec) * bob;
    const float acquireHeight = static_cast<float>(prop->tkAcquireHeight);

    if (thisInstance->position.z <= thisInstance->initialPos.z + acquireHeight + bob) {
        targetPos.z = targetPos.z + acquireHeight + bobOffset;
    } else {
        targetPos.z = targetPos.z + bobOffset;
    }

    const float spinAngle = static_cast<float>(prop->tkAcquireSpinRate) * elapsedSec * 0.00277799997f;
    const float wobble = static_cast<float>(prop->tkAcquireWobble) * 0.00277799997f;

    cdc::Euler targetRot;
    targetRot.x = data->acquireRotation.x + std::sin(spinAngle) * wobble;
    targetRot.y = data->acquireRotation.y + std::cos(spinAngle) * wobble;
    targetRot.z = data->acquireRotation.z + spinAngle;
    targetRot.w = data->acquireRotation.w;

    const uint16_t state = data->base.breakableState;
    if (state == BREAKABLEINCIDENTAL_AcquiredLockState) {
        float t = (elapsedSec * 1000.0f) / static_cast<float>(prop->tkAcquireRaiseTime);
        if (t > 1.0f) {
            data->base.breakableState = BREAKABLEINCIDENTAL_AcquiredLoopState;
            t = 1.0f;
        }
        cdc::Vector3 interpPos;
        interpPos.x = (targetPos.x - data->acquirePosition.x) * t + data->acquirePosition.x;
        interpPos.y = (targetPos.y - data->acquirePosition.y) * t + data->acquirePosition.y;
        interpPos.z = (targetPos.z - data->acquirePosition.z) * t + data->acquirePosition.z;
        interpPos.w = 0.0f;

        cdc::Euler interpRot;
        interpRot.x = (targetRot.x - data->acquireRotation.x) * t + data->acquireRotation.x;
        interpRot.y = (targetRot.y - data->acquireRotation.y) * t + data->acquireRotation.y;
        interpRot.z = (targetRot.z - data->acquireRotation.z) * t + data->acquireRotation.z;
        interpRot.w = data->acquireRotation.w;

        BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot(thisInstance, &interpPos, &interpRot);
    } else if (state == BREAKABLEINCIDENTAL_AcquiredLoopState) {
        BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot(thisInstance, &targetPos, &targetRot);
    } else if (state == BREAKABLEINCIDENTAL_AcquiredUnlockState) {
        float t = (elapsedSec * 1000.0f) / static_cast<float>(prop->tkAcquireLowerTime);
        if (t >= 1.0f) {
            data->base.breakableState = BREAKABLEINCIDENTAL_IdleState;
            t = 1.0f;
            OBJ_PlayAnimLoop(thisInstance, prop->idleAnim);
        }
        cdc::Vector3 interpPos;
        interpPos.x = (data->acquirePosition.x - targetPos.x) * t + targetPos.x;
        interpPos.y = (data->acquirePosition.y - targetPos.y) * t + targetPos.y;
        interpPos.z = (data->acquirePosition.z - targetPos.z) * t + targetPos.z;
        interpPos.w = 0.0f;

        cdc::Euler interpRot;
        interpRot.x = (data->acquireRotation.x - targetRot.x) * t + targetRot.x;
        interpRot.y = (data->acquireRotation.y - targetRot.y) * t + targetRot.y;
        interpRot.z = (data->acquireRotation.z - targetRot.z) * t + targetRot.z;
        interpRot.w = data->acquireRotation.w;

        BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot(thisInstance, &interpPos, &interpRot);
    }
}

// 0x00522f50 (PDB: 0x00524b40 / ?BREAKABLEINCIDENTAL_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* BREAKABLEINCIDENTAL_MessageHandler(Instance* instance, Message* message)
{
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(instance->extraData);
    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(instance->data);
    const int msgId = message->ID;

    if (msgId <= 0x800053) {
        if (msgId == 0x800053) {
            if (!(data->base.state.mode & 0x2000u) &&
                data->base.breakableState == BREAKABLEINCIDENTAL_IdleState) {
                if (prop->base.flags & 1u) {
                    INSTANCE_Post(instance, 0x80004f, 0);
                } else {
                    evMonsterHitData impactHit = *reinterpret_cast<const evMonsterHitData*>(message->Data);
                    impactHit.power = static_cast<float>(prop->base.breakableImpactDamage);
                    impactHit.elementType = 666;
                    INSTANCE_Post(instance, 0x1000000, reinterpret_cast<int>(&impactHit));
                }
            }
            return nullptr;
        }

        if (msgId == 0x80004f) {
            BREAKABLEINCIDENTAL_Break(instance);
            return nullptr;
        }

        if (msgId == 0x800052) {
            if (message->Data != 0) {
                data->base.currentHitPoints = static_cast<float>(message->Data);
                if (data->base.currentHitPoints <= 0.0f) {
                    BREAKABLEINCIDENTAL_Break(instance);
                }
            }
            return nullptr;
        }

        if (msgId == 0x100019) {
            const uint16_t state = data->base.breakableState;
            if (state == BREAKABLEINCIDENTAL_ThrownState) {
                BREAKABLEINCIDENTAL_SetVelAndPosForThrow(instance);
            } else if (state == BREAKABLEINCIDENTAL_AcquiredLockState ||
                       state == BREAKABLEINCIDENTAL_AcquiredLoopState ||
                       state == BREAKABLEINCIDENTAL_AcquiredUnlockState) {
                BREAKABLEINCIDENTAL_ProceduralTKAcquireAnimation(instance);
            }
            return nullptr;
        }

        if (msgId == 0x200007) {
            if (!(data->base.state.mode & 0x2000u)) {
                const evCollideForceData* forceData = reinterpret_cast<const evCollideForceData*>(message->Data);
                if (forceData != nullptr && forceData->throwType == 1) {
                    const uint16_t state = data->base.breakableState;
                    if (state == BREAKABLEINCIDENTAL_AcquiredLockState ||
                        state == BREAKABLEINCIDENTAL_AcquiredLoopState ||
                        state == BREAKABLEINCIDENTAL_AcquiredUnlockState) {
                        if (forceData->bSearch != 0) {
                            BREAKABLEINCIDENTAL_PrepLaunchBObjChooseTarget(
                                instance,
                                forceData->searchAngleDelta,
                                forceData->searchThrowEnergy,
                                forceData->throwEnergy,
                                forceData->throwDir,
                                forceData->throwAngle,
                                forceData->attackID);
                        } else {
                            BREAKABLEINCIDENTAL_MakeThrowTargetPos(
                                instance,
                                forceData->throwDir,
                                forceData->throwEnergy,
                                forceData->throwAngle);
                        }
                        BREAKABLEINCIDENTAL_Throw(instance);
                    }
                }
            }
            return nullptr;
        }

        return BREAKABLE_MessageHandler(instance, message);
    }

    if (msgId == 0x800088) {
        instance->iflags2 |= 2u;
        return nullptr;
    }

    if (msgId == 0x800089) {
        instance->iflags2 &= ~2u;
        return nullptr;
    }

    if (msgId == 0x1000000) {
        if (!(data->base.state.mode & 0x2000u) &&
            message->Data != 0 &&
            data->base.breakableState == BREAKABLEINCIDENTAL_IdleState) {
            if (instance->body != nullptr) {
                instance->body->WakeUp();
            }
            const evMonsterHitData* hitData = reinterpret_cast<const evMonsterHitData*>(message->Data);
            if (hitData->elementType == 666) {
                if (!(data->base.flags & 0xc0000000u)) {
                    BREAKABLEINCIDENTAL_AttemptToInflictDamage(instance, hitData, msgId, true);
                    const int hitOffset = SetMonsterHitData(
                        instance,
                        nullptr,
                        nullptr,
                        static_cast<float>(prop->base.thrownEnemyDamage),
                        static_cast<int>(prop->base.thrownEnemyKnockBackDist),
                        static_cast<int>(prop->base.thrownEnemyKnockBackFrames),
                        nullptr,
                        -1,
                        3,
                        0,
                        0,
                        0,
                        nullptr,
                        nullptr,
                        -1,
                        -1,
                        static_cast<DamageCategory>(0),
                        nullptr,
                        false);
                    INSTANCE_Post(hitData->sender, 0x1000000, hitOffset);
                }
                data->base.flags |= 0x40000000u;
            } else {
                BREAKABLEINCIDENTAL_AttemptToInflictDamage(instance, hitData, msgId, false);
            }
        }
        return nullptr;
    }

    if (msgId == 0x8000000) {
        const uint16_t state = data->base.breakableState;
        if (state == BREAKABLEINCIDENTAL_IdleState) {
            OBJ_PlayAnimLoop(instance, prop->idleAnim);
        } else if (state == BREAKABLEINCIDENTAL_BreakingState) {
            data->base.flags |= 2u;
            data->base.breakableState = BREAKABLEINCIDENTAL_BrokenState;
        }
        return nullptr;
    }

    return BREAKABLE_MessageHandler(instance, message);
}

// 0x005232d0 (PDB: 0x00524ec0 / ?BREAKABLEINCIDENTAL_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLEINCIDENTAL_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (instance->iflags & 0x20000u) {
        return;
    }

    const BreakableIncidentalProp* prop = static_cast<const BreakableIncidentalProp*>(instance->data);
    BreakableIncidentalData* data = static_cast<BreakableIncidentalData*>(
        cdc::Alloc::Default()->Alloc(sizeof(BreakableIncidentalData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(BreakableIncidentalData));
    instance->extraData = data;

    data->base.state.mode = 0x1001u;
    OBJ_SwitchState(instance, BREAKABLEINCIDENTAL_MessageHandler, 0u);

    data->base.breakableState = BREAKABLEINCIDENTAL_IdleState;
    data->base.currentHitPoints = static_cast<float>(prop->base.hitPoints);
    data->base.healingTimer = MON_GetTime(instance);
    data->base.wasHitData.lastHitTime = 0u;
    data->base.wasHitData.lastHitType = 0;
    data->base.wasHitData.iLastHitAtom = -1;
    data->base.wasHitData.iLastHitHPrim = -1;

    if (instance->animComponent != nullptr && instance->animComponent->mAnimProcessor != nullptr) {
        instance->animComponent->mAnimProcessor->SetCallback(INSTANCE_DefaultAnimCallback, instance);
    }

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
    OBJ_PlayAnimLoop(instance, prop->idleAnim);
    BREAKABLE_SetupCollisionForIdleState(instance);
    instance->iflags |= 0x1000u;
}
