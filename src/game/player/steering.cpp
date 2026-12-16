#include "game/player/steering.h"
#include "game/player/player.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/input/inputsystem.h"
#include "game/math3d.h"
#include "game/playercntrl.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

extern uint32_t debugRazielFlags1; // 0x01075ac8 (PDB: 0x01077e04)
extern void DEBUG_DrawLine(int r, int g, int b, const cdc::Vector3& start, const cdc::Vector3& end); // 0x004dee60 (PDB: 0x004702f0)

namespace {

constexpr float kPi               = 3.1415927410125732f;
constexpr float kPiOver2          = 1.5707963705062866f;
constexpr float kPiOver4          = 0.7853981852531433f;
constexpr float kThreePiOver4     = 2.356194496154785f;
constexpr float kDegToRad         = 0.01745329238474369f;
constexpr float kFixedAngleToRad  = 0.0015339808305725455f; // TWOPI / 4096.0f
constexpr float kVPoleMinAngle    = 0.3490658402442932f;    // 20 deg
constexpr float kVPoleMaxAngle    = 2.792526960372925f;     // 160 deg
constexpr float kDebugAspectScale = 1.1666666269302368f;    // 7.0f / 6.0f

inline cdc::Vector3 MulComp(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return cdc::Vector3::Make(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

} // namespace

// Steering globals (steering.obj)
#ifndef TRL_USE_RETAIL_GLOBALS
AnimFrameRange** adjustmentTable = nullptr; // 0x011187d0 (PDB: 0x0111ba30)
float adjustmentMaxSpeed = 0.0f;            // 0x011187d4 (PDB: 0x0111ba34)
cdc::Euler targetRot = {};                  // 0x011187e0 (PDB: 0x0111ba40)
cdc::Euler currentRot = {};                 // 0x011187f0 (PDB: 0x0111ba50)
#endif

// 0x005b7e60 (PDB: 0x005ba7d0 / ?DecodeDirection@@YAHMM@Z)
int DecodeDirection(float Source, float Destination)
{
    const float Difference = MATH3D_AngleDifff(Destination, Source);
    if (Difference > -kPiOver4 && Difference < kPiOver4) {
        return 0x10000001;
    }
    if (Difference < kThreePiOver4 && Difference >= kPiOver4) {
        return 0x10000004;
    }
    if (Difference <= -kPiOver4 && Difference > -kThreePiOver4) {
        return 0x10000002;
    }
    if (Difference >= kThreePiOver4 || Difference <= -kThreePiOver4) {
        return 0x10000003;
    }
    return 0;
}

// 0x005b7f30 (PDB: 0x005ba8a0 / SteerFaceAngle)
static void SteerFaceAngle(Instance* instance, float angle)
{
    if (gPlayer->steeringVelocity == 0.0f) {
        gPlayer->steeringVelocity = 256.0f;
    }
    if (angle != instance->rotation.z) {
        MATH3D_AngleMoveTowardf(
            &instance->rotation.z,
            angle,
            s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad
        );
    }
}

// 0x005b7f90 (PDB: 0x005ba900 / SteerMove)
static void SteerMove(Instance* instance)
{
    if (gPlayerSM->fInp.m_stick.mag != 0.0f || gPlayerSM->fInp.m_stick.zDelta != 0.0f) {
        if (gPlayer->steeringVelocity == 0.0f) {
            gPlayer->steeringVelocity = static_cast<float>(playerData->oldData.MovingTurnRate);
        }
        MATH3D_AngleMoveTowardf(
            &instance->rotation.z,
            gPlayer->LastBearing,
            s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad
        );
        currentRot = instance->rotation;
    }
}

// 0x005b8040 (PDB: 0x005ba9b0 / SteerMoveBackwards)
static void SteerMoveBackwards(Instance* instance)
{
    if (gPlayerSM->fInp.m_stick.mag != 0.0f || gPlayerSM->fInp.m_stick.zDelta != 0.0f) {
        const float targetAngle = cdc::Limit180(gPlayer->LastBearing + kPi);
        if (gPlayer->steeringVelocity == 0.0f) {
            gPlayer->steeringVelocity = static_cast<float>(playerData->oldData.MovingTurnRate);
        }
        MATH3D_AngleMoveTowardf(
            &instance->rotation.z,
            targetAngle,
            s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad
        );
        currentRot = instance->rotation;
    }
}

// 0x005b8150 (PDB: 0x005baac0 / SteerSwimSurf)
static void SteerSwimSurf(Instance* instance)
{
    if (gPlayerSM->fInp.m_stick.mag == 0.0f && gPlayerSM->fInp.m_stick.zDelta == 0.0f) {
        gPlayer->steeringVelocity = 0.0f;
        return;
    }

    const PlayerProp* prop = static_cast<const PlayerProp*>(s_playerInstance->data);
    if (gPlayer->swimStatus & 0x10u) {
        gPlayer->steeringVelocity = static_cast<float>(prop->oldData.SwimSurfTurnRateIdle);
    } else if (gPlayer->swimStatus & 0x40u) {
        gPlayer->steeringVelocity = static_cast<float>(prop->oldData.SwimSurfTurnRateBoost);
    } else {
        gPlayer->steeringVelocity = static_cast<float>(prop->oldData.SwimSurfTurnRate);
    }

    MATH3D_AngleMoveTowardf(
        &instance->rotation.z,
        gPlayer->LastBearing,
        s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad
    );
}

// 0x005b8220 (PDB: 0x005bab90 / ?SteerSwitchMode@@YAXPAUInstance@@H@Z)
void SteerSwitchMode(Instance* instance, int mode)
{
    if (gPlayer->steeringMode == mode) {
        return;
    }

    switch (gPlayer->steeringMode) {
        case 0:
        case 1:
        case 7:
        case 11:
        case 13:
            if (instance->animComponent->mAnimProcessor->IsControllerActive(
                    playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT)) {
                instance->animComponent->mAnimProcessor->DisableController(
                    playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT);
                instance->rotation.z = gPlayer->steeringLockRotation;
                gPlayer->LastBearing = gPlayer->steeringLockRotation;
            }
            break;

        case 2:
        case 6:
            if (mode != 2 && mode != 6) {
                if (instance->animComponent->mAnimProcessor->IsControllerActive(
                        playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT)) {
                    instance->animComponent->mAnimProcessor->InterpDisableController(
                        playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT, 600.0f);
                }
            }
            break;

        case 3:
            gPlayer->attackedBy = nullptr;
            break;

        case 8:
            if (mode != 2 && mode != 6) {
                if (instance->animComponent->mAnimProcessor->IsControllerActive(
                        playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT)) {
                    instance->animComponent->mAnimProcessor->InterpDisableController(
                        playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT, 600.0f);
                }
                gPlayer->extraRot.x = 0.0f;
            }
            break;

        default:
            break;
    }

    gPlayer->RotationSegment = 0;

    switch (mode) {
        case 0:
            gPlayer->extraRot.z = 0.0f;
            gPlayer->extraRot.x = 0.0f;
            gPlayer->RotationSegment = 0;
            break;

        case 1:
        case 13:
            gPlayer->steeringVelocity = 0.0f;
            gPlayer->LastBearing = instance->rotation.z;
            gPlayer->RotationSegment = 0;
            break;

        case 2:
        case 6:
        case 8:
        case 14:
            gPlayer->RotationSegment = 1;
            break;

        case 3:
        case 7:
        case 9:
        case 10:
        case 11:
        case 12:
            gPlayer->RotationSegment = 0;
            break;

        default:
            break;
    }

    gPlayer->steeringMode = mode;
}

// 0x005b8460 (PDB: 0x005badd0 / ?SetAnimRotationAdjustmentMaxSpeed@@YAXM@Z)
void SetAnimRotationAdjustmentMaxSpeed(float radsPerFrame)
{
    adjustmentMaxSpeed = radsPerFrame;
}

// 0x005b8470 (PDB: 0x005bade0 / ?SetAnimRotationZDestination@@YAXM@Z)
void SetAnimRotationZDestination(float zDestination)
{
    gPlayer->steeringDestRotation = cdc::Limit360(zDestination);
}

// 0x005b84b0 (PDB: 0x005bae20 / SteerTurnTowards)
static void SteerTurnTowards(Instance* instance)
{
    const float diff = MATH3D_AngleDifff(instance->rotation.z, gPlayer->steeringDestRotation);
    if (std::fabs(diff) <= 0.001f) {
        gPlayer->steeringVelocity = 0.0f;
        return;
    }

    MATH3D_AngleMoveTowardf(
        &instance->rotation.z,
        gPlayer->steeringDestRotation,
        s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad
    );
    gPlayer->Bearing = MATH3D_AngleDifff(instance->rotation.z, gPlayer->LastBearing);
}

// 0x005b8540 (PDB: 0x005baeb0 / SteerTurnTowardsDiff)
static void SteerTurnTowardsDiff(Instance* instance)
{
    if (std::fabs(gPlayer->steeringDestRotation) <= 0.001f) {
        gPlayer->steeringVelocity = 0.0f;
        return;
    }

    const float diff = s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad;
    MATH3D_AngleMoveTowardf(
        &instance->rotation.z,
        gPlayer->steeringDestRotation + instance->rotation.z,
        diff
    );

    if (diff >= std::fabs(gPlayer->steeringDestRotation)) {
        gPlayer->steeringDestRotation = 0.0f;
    } else if (gPlayer->steeringDestRotation > 0.0f) {
        gPlayer->steeringDestRotation -= diff;
    } else {
        gPlayer->steeringDestRotation += diff;
    }
}

// 0x005b8620 (PDB: 0x005baf90 / SteerVPole)
static void SteerVPole(Instance* instance)
{
    const float absDelta = std::fabs(gPlayerSM->fInp.m_stick.zDelta);
    if (gPlayerSM->fInp.m_stick.mag <= 0.0f ||
        absDelta <= kVPoleMinAngle ||
        absDelta >= kVPoleMaxAngle) {
        return;
    }

    const float bearing180 = cdc::Limit180(gPlayer->LastBearing + kPi);
    const PlayerProp* prop = static_cast<const PlayerProp*>(s_playerInstance->data);
    const float climbTurnRate = static_cast<float>(prop->oldData.VertPole.ClimbTurnRate);
    if (climbTurnRate > gPlayer->steeringVelocity) {
        gPlayer->steeringVelocity = climbTurnRate;
    }

    MATH3D_AngleMoveTowardf(
        &instance->rotation.z,
        bearing180,
        s_timeScale * gPlayer->steeringVelocity * kFixedAngleToRad
    );
    currentRot = instance->rotation;
}

// 0x005b8720 (PDB: 0x005bb090 / SteerSwim)
static void SteerSwim(Instance* instance)
{
    const float stick_mag = gPlayerSM->fInp.m_stick.mag;
    const PlayerProp* prop = static_cast<const PlayerProp*>(s_playerInstance->data);

    float pitch_down_limit = static_cast<float>(prop->oldData.SwimMinimumPitchAngle) * kDegToRad;
    float pitch_up_limit   = static_cast<float>(prop->oldData.SwimMaximumPitchAngle) * kDegToRad;
    const float pitch_cur  = -gPlayer->extraRot.x;

    bool going_up = false;
    bool going_down = false;

    if (gPlayerControl_Enabled) {
        const InputActionMapper::ActionResult* results = INPUT_instances[0]->m_pActionMapper->m_pActionResults;
        if ((results[INPUTACTION_SwimmingDivetoSubmerged].state & 0x4u) == 0x4u) {
            going_down = true;
        } else if ((results[INPUTACTION_SwimmingResurface].state & 0x4u) == 0x4u) {
            going_up = true;
        }
    }

    float turn_rate;
    float pitch_accel;
    float pitch_rate;
    if ((gPlayer->swimStatus & 0x10u) || stick_mag == 0.0f) {
        turn_rate   = static_cast<float>(prop->oldData.SwimTurnRateIdle);
        pitch_accel = static_cast<float>(prop->oldData.SwimPitchAccelIdle);
        pitch_rate  = static_cast<float>(prop->oldData.SwimPitchRateIdle);
    } else if (gPlayer->swimStatus & 0x40u) {
        turn_rate   = static_cast<float>(prop->oldData.SwimTurnRateBoost);
        pitch_accel = static_cast<float>(prop->oldData.SwimPitchAccelBoost);
        pitch_rate  = static_cast<float>(prop->oldData.SwimPitchRateBoost);
    } else {
        turn_rate   = static_cast<float>(prop->oldData.SwimTurnRate);
        pitch_accel = static_cast<float>(prop->oldData.SwimPitchAccel);
        pitch_rate  = static_cast<float>(prop->oldData.SwimPitchRate);
    }

    const float inv_stick_mag = 1.0f - stick_mag;
    float pitch_desired;
    if (going_up) {
        pitch_desired = (static_cast<float>(prop->oldData.SwimNoStickPitchUpAngle) * inv_stick_mag +
                         static_cast<float>(prop->oldData.SwimFullStickPitchUpAngle) * stick_mag) * kDegToRad;
    } else if (going_down) {
        pitch_desired = (static_cast<float>(prop->oldData.SwimNoStickPitchDownAngle) * inv_stick_mag +
                         static_cast<float>(prop->oldData.SwimFullStickPitchDownAngle) * stick_mag) * kDegToRad;
    } else {
        pitch_desired = pitch_cur;
    }

    if (pitch_cur < pitch_desired) {
        gPlayer->swimPitchRate += s_timeScale * pitch_accel;
        if (gPlayer->swimPitchRate > pitch_rate) {
            gPlayer->swimPitchRate = pitch_rate;
        }
        pitch_up_limit = std::min(pitch_up_limit, pitch_desired);
    } else if (pitch_cur > pitch_desired) {
        gPlayer->swimPitchRate -= s_timeScale * pitch_accel;
        if (gPlayer->swimPitchRate < -pitch_rate) {
            gPlayer->swimPitchRate = -pitch_rate;
        }
        pitch_down_limit = std::max(pitch_down_limit, pitch_desired);
    } else {
        gPlayer->swimPitchRate = 0.0f;
    }

    const float savedPitchRate = gPlayer->swimPitchRate;
    MATH3D_AngleMoveTowardf(
        &instance->rotation.z,
        gPlayer->LastBearing,
        turn_rate * kFixedAngleToRad * s_timeScale
    );

    float new_pitch = savedPitchRate * kFixedAngleToRad * s_timeScale + pitch_cur;
    if (new_pitch > pitch_up_limit) {
        new_pitch = pitch_up_limit;
    }
    if (new_pitch < pitch_down_limit) {
        new_pitch = pitch_down_limit;
    }

    gPlayer->extraRot.x = -new_pitch;
    gPlayer->extraRot.z = 0.0f;
    gPlayer->extraRot.y = 0.0f;

    if (!instance->animComponent->mAnimProcessor->IsControllerActive(
            playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT)) {
        instance->animComponent->mAnimProcessor->EnableController(
            playerData->oldData.RootSegment, G2ANIM_CTRLRTYPE_ADD_LOCALROT);
    }

    G2EmulationSetInterpController_Vector(
        instance,
        playerData->oldData.RootSegment,
        G2ANIM_CTRLRTYPE_ADD_LOCALROT,
        &gPlayer->extraRot,
        4,
        3
    );
}

// 0x005b8b00 (PDB: 0x005bb470 / GetAnimRotationAdjustmentVeclocity)
static float GetAnimRotationAdjustmentVeclocity(Instance* inst, float deltaStickToDest, float maxSteeringVel)
{
    float retVel = 0.0f;
    if (gPlayer->steeringMode != 12 || adjustmentTable == nullptr) {
        return 0.0f;
    }

    AnimProcessor* animProc = inst->animComponent->mAnimProcessor;
    const int blendId = animProc->CurrentBlendId();
    const int curFrame = animProc->GetKeyframeNumber();
    AnimFrameRange* range = PLAYER_AnimFrameRangeFind(
        adjustmentTable,
        static_cast<unsigned int>(blendId),
        static_cast<unsigned int>(curFrame)
    );
    if (range == nullptr) {
        return 0.0f;
    }

    AnimProcessor* ap = inst->animComponent->mAnimProcessor;
    const int frame = ap->GetKeyframeNumber();
    AnimFragment* kl = ap->GetKeylist();
    const int timePerKey = static_cast<int>(kl->mTimePerKey);
    const int keyCount = static_cast<int>(static_cast<int16_t>(kl->mKeyCount));
    const unsigned int maxFrame = static_cast<uint16_t>((keyCount * (timePerKey + 1) - 1) / timePerKey);

    unsigned int endFrame = static_cast<unsigned int>(range->endFrame);
    if (endFrame >= maxFrame) {
        endFrame = maxFrame;
    } else {
        ++endFrame;
    }

    const unsigned int framesLeft = endFrame - static_cast<unsigned int>(frame);
    const float timeRemaining = static_cast<float>(framesLeft) / ap->mSection[0].mSpeedAdjustment;
    if (timeRemaining <= 0.0f) {
        return retVel;
    }

    const float desiredVel = std::fabs(deltaStickToDest / timeRemaining);
    return (maxSteeringVel < desiredVel) ? maxSteeringVel : desiredVel;
}

// 0x005b8c20 (PDB: 0x005bb590 / SteerAdjustAnimationRotation)
static void SteerAdjustAnimationRotation(Instance* instance)
{
    const float maxSteeringVel = adjustmentMaxSpeed;
    const float deltaStickToDest = MATH3D_AngleDifff(
        gPlayerSM->fInp.GetZDir(),
        gPlayer->steeringDestRotation
    );
    const float LimitedVel = GetAnimRotationAdjustmentVeclocity(
        instance,
        deltaStickToDest,
        maxSteeringVel
    ) * s_timeScale;

    if (LimitedVel != 0.0f) {
        const float oldDest = gPlayer->steeringDestRotation;
        MATH3D_AngleMoveTowardf(
            &gPlayer->steeringDestRotation,
            gPlayerSM->fInp.GetZDir(),
            LimitedVel
        );
        const float diff = MATH3D_AngleDifff(gPlayer->steeringDestRotation, oldDest);
        MATH3D_AngleMoveTowardf(
            &instance->rotation.z,
            instance->rotation.z - diff,
            LimitedVel
        );
        gPlayerSM->fInp.SetFacing(instance->rotation.z, true);
    }
}

// 0x005b8d10 (PDB: 0x005bb680 / ?ProcessMovement@@YAHPAUInstance@@@Z)
int ProcessMovement(Instance* instance)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    int& cycleColorIdx = *reinterpret_cast<int*>(0x01118800);
#else
    static int cycleColorIdx = 0; // 0x01118800 (PDB: 0x0111ba60)
#endif

    const float analogX = gPlayerControl_Enabled
        ? INPUT_instances[0]->GetAxisValue(INPUTAXIS_LANALOGUEX)
        : 0.0f;
    const float analogY = gPlayerControl_Enabled
        ? INPUT_instances[0]->GetAxisValue(INPUTAXIS_LANALOGUEY)
        : 0.0f;

    gPlayerSM->fInp.SetFacing(instance->rotation.z, false);
    gPlayerSM->fInp.Update(analogX, analogY);

    int ret = (gPlayerSM->fInp.m_stick.mag != 0.0f) ? 0x10000000 : 0;

    gPlayer->Magnitude   = gPlayerSM->fInp.m_stick.mag * 4096.0f;
    gPlayer->Bearing     = gPlayerSM->fInp.m_stick.zDelta;
    gPlayer->LastBearing = gPlayerSM->fInp.GetZDir();
    gPlayer->ZDirection  = gPlayerSM->fInp.m_stick.stickZDir;

    switch (gPlayer->steeringMode) {
        case 0:
            if (gPlayerSM->fInp.m_stick.mag != 0.0f) {
                ret = DecodeDirection(gPlayerSM->fInp.m_stick.zDelta, 0.0f);
            }
            break;

        case 1:
            SteerMove(instance);
            break;

        case 2:
        case 6:
            SteerSwim(instance);
            break;

        case 3:
            SteerFaceAngle(
                instance,
                MATH3D_AngleFromPosToPosf(&instance->position, &gPlayer->attackedBy->position)
            );
            break;

        case 4:
            SteerFaceAngle(
                instance,
                MATH3D_AngleFromPosToPosf(&instance->position, &gPlayer->puppetRotToPoint)
            );
            break;

        case 5:
            SteerFaceAngle(instance, gPlayer->puppetRotToPoint.z);
            break;

        case 7:
            gPlayer->steeringVelocity = 0.0f;
            break;

        case 8:
            SteerSwimSurf(instance);
            break;

        case 9:
            SteerTurnTowards(instance);
            break;

        case 10:
            SteerTurnTowardsDiff(instance);
            break;

        case 11:
        case 14:
            break;

        case 12:
            SteerAdjustAnimationRotation(instance);
            break;

        case 13:
            SteerMoveBackwards(instance);
            break;

        case 15:
            SteerVPole(instance);
            break;

        default:
            break;
    }

    if (debugRazielFlags1 & 0x04000000u) {
        if (gPlayerSM->fInp.IsStandardGround()) {
            const cdc::Vector3 center = cdc::Vector3::Make(0.0f, 0.0f, 600.0f, 0.0f);
            if (gPlayerSM->fInp.m_stick.mag != 0.0f &&
                gPlayerSM->m_pState->state->m_topState->m_stateID != ID_HangState) {
                {
                    const cdc::Vector3 offset = cdc::Vector3::Make(10.0f, 0.0f, 0.0f, 0.0f);
                    const cdc::Vector3 start = center + offset;
                    const cdc::Vector3 end = start + cdc::Vector3::Make(analogX * 200.0f, analogY * 200.0f, 0.0f, 0.0f);
                    DEBUG_DrawLine(0xc0, 0xc0, 0xc0, start, end);
                }
                {
                    const float stickZDir = gPlayerSM->fInp.m_stick.stickZDir;
                    const float stickMag = gPlayerSM->fInp.m_stick.mag;
                    const cdc::Vector3 offset = cdc::Vector3::Make(-10.0f, 0.0f, 0.0f, 0.0f);
                    const cdc::Vector3 start = center + offset;
                    const cdc::Vector3 end = start + cdc::Vector3::Make(
                        std::sin(stickZDir) * stickMag * 200.0f,
                        std::cos(stickZDir) * stickMag * 200.0f,
                        0.0f,
                        0.0f
                    );
                    DEBUG_DrawLine(0xc0, 0xc0, 0x40, start, end);
                }
                {
                    const float zDir = gPlayerSM->fInp.GetZDir();
                    const float stickMag = gPlayerSM->fInp.m_stick.mag;
                    const cdc::Vector3 offset = cdc::Vector3::Make(-10.0f, 0.0f, 0.0f, 0.0f);
                    const cdc::Vector3 start = center + offset;
                    const cdc::Vector3 end = start + cdc::Vector3::Make(
                        std::sin(zDir) * stickMag * 200.0f,
                        std::cos(zDir) * stickMag * 200.0f,
                        0.0f,
                        0.0f
                    );
                    DEBUG_DrawLine(0x40, 0x40, 0x40, start, end);
                }
                {
                    const float zDelta = gPlayerSM->fInp.m_stick.zDelta;
                    const float stickMag = gPlayerSM->fInp.m_stick.mag;
                    const cdc::Vector3 offset = cdc::Vector3::Make(-10.0f, 0.0f, 0.0f, 0.0f);
                    const cdc::Vector3 start = center + offset;
                    const cdc::Vector3 end = start + cdc::Vector3::Make(
                        std::sin(zDelta) * stickMag * 200.0f,
                        std::cos(zDelta) * stickMag * 200.0f,
                        0.0f,
                        0.0f
                    );
                    DEBUG_DrawLine(0x40, 0xc0, 0xc0, start, end);
                }
            }

            cdc::Vector3 pos = instance->position;
            pos.z += 25.0f;

            if (gPlayerSM->fInp.m_stick.mag != 0.0f) {
                const cdc::Vector3 stick = pos + MATH3D_ConvertAngleToVector(gPlayerSM->fInp.GetZDir()) * (gPlayerSM->fInp.m_stick.mag * 200.0f);
                DEBUG_DrawLine(0xff, 0, 0, pos, stick);
            } else {
                const cdc::Vector3 stick = pos + MATH3D_ConvertAngleToVector(gPlayerSM->fInp.GetZDir()) * 200.0f;
                const int r = (cycleColorIdx < 2) ? 0xff : 0;
                const int g = (cycleColorIdx >= 2 && cycleColorIdx < 4) ? 0xff : 0;
                const int b = (cycleColorIdx >= 4) ? 0xff : 0;
                DEBUG_DrawLine(r, g, b, pos, stick);
                if (++cycleColorIdx >= 6) {
                    cycleColorIdx = 0;
                }
            }

            const cdc::Vector3 facing = pos + MATH3D_ConvertAngleToVector(instance->rotation.z) * 200.0f;
            DEBUG_DrawLine(0xff, 0xff, 0xff, pos, facing);
        } else {
            const cdc::Vector3 center      = cdc::Vector3::Make(0.0f, 0.0f, 600.0f, 0.0f);
            const cdc::Vector3 screenUp    = gPlayerSM->fInp.m_screenUp;
            const cdc::Vector3 screenRight = gPlayerSM->fInp.m_screenRight;
            const cdc::Vector3 scale       = cdc::Vector3::Make(1.0f, kDebugAspectScale, 1.0f, 0.0f);

            DEBUG_DrawLine(0xff, 0, 0, center, center + MulComp(scale, screenUp) * 100.0f);
            DEBUG_DrawLine(0, 0xff, 0, center, center + MulComp(scale, screenRight) * 100.0f);

            cdc::Vector3 vRightUp = (screenRight + screenUp) * 0.5f;
            cdc::Vector3 vRightDn = cdc::RotZ(vRightUp, kPiOver2);
            vRightUp.Normalize3();
            vRightDn.Normalize3();

            const cdc::Vector3 halfUp = MulComp(scale, vRightUp) * 200.0f;
            DEBUG_DrawLine(0, 0, 0x80, center - halfUp, center + halfUp);

            const cdc::Vector3 halfDn = MulComp(scale, vRightDn) * 200.0f;
            DEBUG_DrawLine(0, 0, 0x80, center - halfDn, center + halfDn);

            const cdc::Vector3 stick = cdc::Vector3::Make(
                gPlayerSM->fInp.m_stick.x,
                gPlayerSM->fInp.m_stick.y * kDebugAspectScale,
                0.0f,
                0.0f
            );
            DEBUG_DrawLine(0xff, 0xff, 0xff, center, center + stick * 200.0f);
        }
    }

    return ret;
}
