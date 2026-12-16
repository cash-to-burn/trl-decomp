#include "game/camera/camerasupport.h"
#include "game/camera/camera.h"
#include "game/main.h"
#include "game/player/player.h"
#include <algorithm>
#include <cmath>

static const float CS_PI = 3.14159265358979323846f;
static const float CS_TWOPI = 6.28318530717958647692f;
static const float CS_HALF_PI = 1.57079632679489661923f;

// 0x0048ca00 (PDB: 0x0048e510)
float CAMERA_CircleAnglef(float angle)
{
    if (angle >= 0.0f && angle < CS_TWOPI) {
        return angle;
    }
    float rem = std::fmod(angle, CS_TWOPI);
    if (rem < 0.0f) {
        rem += CS_TWOPI;
    }
    return rem;
}

// 0x0048ca60 (PDB: 0x0048e570)
void CAMERA_SetZRotation(Camera* camera, float rotZ)
{
    float wrapped = CAMERA_CircleAnglef(rotZ);
    camera->core.Rotation.z = wrapped;
    camera->FocusRotation.z = wrapped;
}

// 0x0048ca90 (PDB: 0x0048e5a0)
float CAMERA_SignedAngleDifference(float a, float b)
{
    float diff = a - b;
    if (diff < -CS_TWOPI || diff >= CS_TWOPI) {
        diff = std::fmod(diff, CS_TWOPI);
    }
    if (diff > CS_PI) {
        diff -= CS_TWOPI;
    } else if (diff < -CS_PI) {
        diff += CS_TWOPI;
    }
    return diff;
}

// 0x0048d380 (PDB: 0x0048ee90)
float CAMERA_AngleDifference(float a, float b)
{
    float ca = CAMERA_CircleAnglef(a);
    float cb = CAMERA_CircleAnglef(b);
    if (cb - ca > CS_PI) {
        ca += CS_TWOPI;
    } else if (ca - cb > CS_PI) {
        cb += CS_TWOPI;
    }
    return (ca > cb) ? (ca - cb) : (cb - ca);
}

// 0x0048c8d0 (PDB: 0x0048e3e0)
void CAMERA_CalcRotation(cdc::Euler* outRot, const cdc::Vector3* target, const cdc::Vector3* source)
{
    float dx = source->x - target->x;
    float dy = source->y - target->y;
    float dz = source->z - target->z;
    float horizDist = std::sqrt(dx * dx + dy * dy);

    outRot->x = -std::atan2(dz, horizDist);
    outRot->y = 0.0f;
    outRot->z = std::atan2(dy, dx) + CS_HALF_PI;
}

// 0x0048c980 (PDB: 0x0048e490)
void CAMERA_SetTarget(Camera* camera, const cdc::Vector3* targetPosition)
{
    CAMERA_CalcRotation(&camera->TargetFocusRotation, targetPosition, &camera->core.position);

    float dx = targetPosition->x - camera->core.position.x;
    float dy = targetPosition->y - camera->core.position.y;
    float dz = targetPosition->z - camera->core.position.z;
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

    camera->focusDistance = dist;
    camera->targetFocusDistance = dist;
}

// 0x0048d340 (PDB: 0x0048ee50)
float CAMERA_CalcZRotation(const cdc::Vector3* target, const cdc::Vector3* source)
{
    float dx = source->x - target->x;
    float dy = source->y - target->y;
    return CAMERA_CircleAnglef(std::atan2(dy, dx) + CS_HALF_PI);
}

// 0x0048caf0 (PDB: 0x0048e600)
bool CAMERA_FocusInstanceMoved(Camera* camera)
{
    if (camera->oldFocusInstancePos.x != camera->newFocusInstancePos.x ||
        camera->oldFocusInstancePos.y != camera->newFocusInstancePos.y ||
        camera->oldFocusInstancePos.z != camera->newFocusInstancePos.z ||
        camera->OldFocusInstanceRot.x != camera->NewFocusInstanceRot.x ||
        camera->OldFocusInstanceRot.y != camera->NewFocusInstanceRot.y ||
        camera->OldFocusInstanceRot.z != camera->NewFocusInstanceRot.z) {
        return true;
    }
    return false;
}

// 0x0048cb80 (PDB: 0x0048e690)
void CAMERA_AngleMoveTowardf(float* current, float target, float step)
{
    float diff = CAMERA_SignedAngleDifference(target, *current);
    if (diff == 0.0f) {
        *current = target;
        return;
    }
    float absDiff = (diff < 0.0f) ? -diff : diff;
    if (absDiff <= step) {
        *current = target;
        return;
    }
    float val = *current + ((diff > 0.0f) ? step : -step);
    if (val < 0.0f) {
        val += CS_TWOPI;
    } else if (val >= CS_TWOPI) {
        val -= CS_TWOPI;
    }
    *current = val;
}

// 0x0048cc50 (PDB: 0x0048e760)
void AngleMoveToward(float* current, float target, float step)
{
    CAMERA_AngleMoveTowardf(current, CAMERA_CircleAnglef(target), step);
}

// 0x0048cc70 (PDB: 0x0048e780)
void Decouple_AngleMoveToward(float* current, float target, float step)
{
    if (g_gameTracker.timeMult != 1.0f) {
        step *= g_gameTracker.timeMult;
    }
    CAMERA_AngleMoveTowardf(current, CAMERA_CircleAnglef(target), step);
}

// 0x0048c6d0 (PDB: 0x0048e1e0)
void CriticalDampValue(int smoothType, float* current, float target, float* vel, float* acc, float maxVel)
{
    if (maxVel == 0.0f) {
        *current = target;
        return;
    }

    if (maxVel < 0.0f) {
        maxVel = -4096.0f / maxVel;
    }

    switch (smoothType) {
    case 0: {
        float a = (target - *current) * 0.25f - *vel;
        *acc = a;
        float v = *vel + a;
        *vel = v;
        *current += (v * g_gameTracker.timeMult) * 2.0f;
        break;
    }
    case 3:
    case 7:
    case 8:
    case 9: {
        float factor = 0.25f;
        if (smoothType == 7) {
            factor = 0.5f;
        } else if (smoothType == 8) {
            factor = 1.0f / 6.0f;
        } else if (smoothType == 9) {
            factor = 0.125f;
        }

        float a = (target - *current) * factor - *vel;
        *acc = a;
        float v = *vel + a;
        *vel = v;

        if (v > maxVel) {
            *vel = maxVel;
            *current += (maxVel * g_gameTracker.timeMult) * 2.0f;
        } else if (v < -maxVel) {
            *vel = -maxVel;
            *current += (maxVel * g_gameTracker.timeMult) * -2.0f;
        } else {
            *current += v;
        }
        break;
    }
    default:
        break;
    }

    if (*vel == 0.0f) {
        *current = target;
    }
}

// 0x0048c840 (PDB: 0x0048e350)
void CriticalDampValueControl(float* current, float target, float* vel, float* acc, float maxVel, float dampDivisor)
{
    float diff = (target - *current) / dampDivisor;
    float a = diff - *vel;
    *acc = a;
    float v = *vel + a;
    *vel = v;

    if (v > maxVel) {
        *vel = maxVel;
        *current += (maxVel * g_gameTracker.timeMult) * 2.0f;
    } else if (v < -maxVel) {
        *vel = -maxVel;
        *current += (maxVel * g_gameTracker.timeMult) * -2.0f;
    } else {
        *current += v;
    }
}

// 0x0048ccc0 (PDB: 0x0048e7d0)
void CriticalDampPosition(int smoothType, cdc::Vector3* current, const cdc::Vector3* target, cdc::Vector3* vel, cdc::Vector3* acc, float maxVel)
{
    if (maxVel == 0.0f) {
        *current = *target;
        return;
    }

    if (maxVel < 0.0f) {
        maxVel = -4096.0f / maxVel;
    }

    switch (smoothType) {
    case 0: {
        cdc::Vector3 diff = (*target - *current) / 4.0f;
        *acc = diff - *vel;
        *vel += *acc;
        *current += *vel;
        break;
    }
    case 3:
    case 7:
    case 8:
    case 9: {
        float divisor = 4.0f;
        if (smoothType == 7) {
            divisor = 2.0f;
        } else if (smoothType == 8) {
            divisor = 6.0f;
        } else if (smoothType == 9) {
            divisor = 8.0f;
        }

        cdc::Vector3 diff = (*target - *current) / divisor;
        *acc = diff - *vel;
        *vel += *acc;

        float len = vel->Len3();
        if (len > maxVel) {
            *vel = (*vel) * (maxVel / len);
            *current += (*vel) * g_gameTracker.timeMult;
        } else {
            *current += *vel;
        }
        break;
    }
    case 5: {
        cdc::Vector3 diff = *target - *current;
        float len = diff.Len3();
        if (len < maxVel) {
            *current = *target;
        } else {
            *current += diff * (maxVel / len);
        }
        break;
    }
    case 6: {
        cdc::Vector3 diff = *target - *current;
        *acc = (diff / 4.0f) - *vel;

        if (diff.x > 0.0f) {
            acc->x = std::min(0.0f, acc->x);
        } else {
            acc->x = std::max(0.0f, acc->x);
        }
        if (diff.y > 0.0f) {
            acc->y = std::min(0.0f, acc->y);
        } else {
            acc->y = std::max(0.0f, acc->y);
        }
        if (diff.z > 0.0f) {
            acc->z = std::min(0.0f, acc->z);
        } else {
            acc->z = std::max(0.0f, acc->z);
        }

        *vel += *acc;
        float velLen = vel->Len3();
        float diffLen = diff.Len3();
        if (diffLen < velLen) {
            *current = *target;
        } else if (velLen < maxVel) {
            *current += *vel;
        } else {
            *vel = (*vel) * (maxVel / velLen);
            *current += (*vel) * g_gameTracker.timeMult;
        }
        break;
    }
    default:
        break;
    }
}

// 0x0048d100 (PDB: 0x0048ec10)
void CriticalDampPositionControl(cdc::Vector3* current, const cdc::Vector3* target, cdc::Vector3* vel, cdc::Vector3* acc, float maxVel, float dampDivisor, float* transition)
{
    cdc::Vector3 diff = (*target - *current) / dampDivisor;
    *acc = diff - *vel;
    *vel += *acc;

    float mag = vel->Len3();
    if (mag > maxVel) {
        if (transition != nullptr) {
            *transition = 0.0f;
        }
        *vel = (*vel) * (maxVel / mag);
    }

    *current += (*vel) * g_gameTracker.timeMult;
}

// 0x0048d200 (PDB: 0x0048ed10)
void CriticalDampAngle(int smoothType, float* current, float target, float* vel, float* acc, float maxVel)
{
    float cur = CAMERA_CircleAnglef(*current);
    float tgt = CAMERA_CircleAnglef(target);
    if (tgt - cur >= CS_PI) {
        cur += CS_TWOPI;
    } else if (cur - tgt > CS_PI) {
        tgt += CS_TWOPI;
    }
    CriticalDampValue(smoothType, &cur, tgt, vel, acc, maxVel);
    *current = CAMERA_CircleAnglef(cur);
}

// 0x0048d2a0 (PDB: 0x0048edb0)
void CriticalDampAngleControl(float* current, float target, float* vel, float* acc, float maxVel, float dampDivisor)
{
    float cur = CAMERA_CircleAnglef(*current);
    float tgt = CAMERA_CircleAnglef(target);
    if (tgt - cur >= CS_PI) {
        cur += CS_TWOPI;
    } else if (cur - tgt > CS_PI) {
        tgt += CS_TWOPI;
    }
    CriticalDampValueControl(&cur, tgt, vel, acc, maxVel, dampDivisor);
    *current = CAMERA_CircleAnglef(cur);
}

// 0x0048d410 (PDB: 0x0048ef20)
float CAMERA_LimitRotation(Camera* camera, float rotZ, int useSoftRange)
{
    if (camera->followRotationRangeStart == camera->followRotationRangeEnd) {
        return rotZ;
    }

    float baseAngle = 0.0f;
    float softRange = 0.0f;

    if (camera->rotationRangePlayerRelative != 0) {
        baseAngle = CAMERA_CircleAnglef(camera->focusInstance->rotation.z);
        if (gPlayer->attachedMarkup != nullptr) {
            baseAngle = CAMERA_CircleAnglef(
                std::atan2(gPlayer->attachedMarkupNormal.y, gPlayer->attachedMarkupNormal.x) - CS_HALF_PI);
        }
    }

    if (useSoftRange != 0) {
        softRange = camera->followRotationRangeSoftRange;
    }

    const float halfSpan = (camera->followRotationRangeEnd - camera->followRotationRangeStart) * 0.5f + softRange;
    const float midAngle = CAMERA_CircleAnglef(
        (camera->followRotationRangeEnd + camera->followRotationRangeStart) * 0.5f + baseAngle);
    const float diff = CAMERA_SignedAngleDifference(CAMERA_CircleAnglef(rotZ), midAngle);

    if (diff < 0.0f) {
        if (-diff > halfSpan) {
            return CAMERA_CircleAnglef(baseAngle + camera->followRotationRangeStart - softRange);
        }
    } else {
        if (std::fabs(diff) > halfSpan) {
            return CAMERA_CircleAnglef(softRange + camera->followRotationRangeEnd + baseAngle);
        }
    }

    return rotZ;
}

// 0x0048d580 (PDB: 0x0048f090)
void CAMERA_CalcPosition(cdc::Vector3* outPos, const cdc::Vector3* focusPos, const cdc::Euler* rot, float dist)
{
    cdc::Matrix mat;
    mat.Identity();
    mat.RotX(std::sin(rot->x), std::cos(rot->x));
    mat.RotY(std::sin(rot->y), std::cos(rot->y));
    mat.RotZ(std::sin(rot->z), std::cos(rot->z));

    const cdc::Vector3 localOffset = cdc::Vector3::Make(0.0f, -dist, 0.0f, 0.0f);
    const cdc::Vector3 rotated = cdc::Mul3x3(mat, localOffset);

    outPos->x = focusPos->x + rotated.x;
    outPos->y = focusPos->y + rotated.y;
    outPos->z = focusPos->z + rotated.z;
    outPos->w = focusPos->w + rotated.w;
}
