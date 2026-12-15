#include "hooks_tier16_math_g2_spline_vm.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/g2/poolmmg2.h"
#include "game/g2/quatg2.h"
#include "game/g2/timerg2.h"
#include "game/math3d.h"
#include "game/player/playerforcemanager.h"
#include "game/spline.h"
#include "game/vm.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// game/math3d.cpp
const uint8_t kPrologue_QuatLogToMatrix[7] = {
    0x83, 0xEC, 0x14, 0x8B, 0x4C, 0x24, 0x1C
};
const uint8_t kPrologue_AngleFromVector[7] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x40, 0x04
};
const uint8_t kPrologue_AngleFromPosToPosf[8] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x4C, 0x24, 0x08
};
const uint8_t kPrologue_RotationFromPosToPosf[6] = {
    0x53, 0x56, 0x8B, 0x74, 0x24, 0x10
};
const uint8_t kPrologue_CheckAngleInRange[7] = {
    0xD9, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x08
};
const uint8_t kPrologue_ClampAngleInRange[7] = {
    0x83, 0xEC, 0x08, 0xD9, 0x44, 0x24, 0x14
};
const uint8_t kPrologue_AngleMoveTowardf[5] = {
    0x51, 0xD9, 0x44, 0x24, 0x0C
};
// game/g2/poolmmg2.cpp & timerg2.cpp
const uint8_t kPrologue_PoolReset[6] = {
    0x8B, 0x4C, 0x24, 0x04, 0x33, 0xC0
};
const uint8_t kPrologue_PoolAlloc[8] = {
    0x8B, 0x4C, 0x24, 0x04, 0x66, 0x8B, 0x41, 0x02
};
const uint8_t kPrologue_PoolFree[7] = {
    0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x51, 0x0C
};
const uint8_t kPrologue_TimerGetFrameTime[6] = {
    0xD9, 0x05, 0xD8, 0x53, 0x0E, 0x01
};
// game/spline.cpp
const uint8_t kPrologue_RSplineGetQuatKey[5] = {
    0x0F, 0xB7, 0x44, 0x24, 0x08
};
const uint8_t kPrologue_SplineStateArg[6] = {
    0x8B, 0x44, 0x24, 0x08, 0x8B, 0x10
};
const uint8_t kPrologue_MultiSplinePosCheck[5] = {
    0x8B, 0x41, 0x40, 0x85, 0xC0
};
const uint8_t kPrologue_MultiSplineScaleCheck[5] = {
    0x8B, 0x51, 0x48, 0x32, 0xC0
};
const uint8_t kPrologue_SplineSetFrameTmpl[8] = {
    0x51, 0x53, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x18
};
const uint8_t kPrologue_SplineStepTmpl[5] = {
    0x8B, 0x54, 0x24, 0x08, 0x57
};
const uint8_t kPrologue_SplineMethodThunk[5] = {
    0x8B, 0x44, 0x24, 0x08, 0x50
};
const uint8_t kPrologue_SplineFindKey[6] = {
    0x83, 0xEC, 0x0C, 0x8B, 0x41, 0x04
};
const uint8_t kPrologue_MultiSplineStepSet[6] = {
    0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x40
};
// game/vm.cpp
const uint8_t kPrologue_VMSetTable[8] = {
    0x8B, 0x44, 0x24, 0x08, 0x8A, 0x4C, 0x24, 0x0C
};
// game/player/playerforcemanager.cpp
const uint8_t kPrologue_ForceAddForce[7] = {
    0x33, 0xC0, 0x8B, 0xD1, 0x80, 0x3A, 0x00
};

struct Tier16Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

static inline void LogMilestone(const char* name, LONG hit)
{
    if (hit == 1000 || hit == 100000 || hit == 1000000) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

enum Tier16Index {
    // game/math3d.cpp (21; MATH3D_AngleDifff already in Tier 1)
    T16_M3D_QUAT_LOG_TO_MATRIX = 0,
    T16_M3D_ANGLE_FROM_VECTOR,
    T16_M3D_ANGLE_FROM_POS_TO_POS,
    T16_M3D_ELEVATION_FROM_POS_TO_POS,
    T16_M3D_ELEVATION_FROM_VECTOR,
    T16_M3D_ROTATION_FROM_POS_TO_POS,
    T16_M3D_ZYX_TO_XYZ,
    T16_M3D_CHECK_ANGLE_IN_RANGE,
    T16_M3D_NEAREST_POINT_ON_PLANE,
    T16_M3D_INTERSECT_LINE_AND_PLANE,
    T16_M3D_NEAREST_POINT_ON_LINE,
    T16_M3D_DIST_POINT_TO_SEG,
    T16_M3D_ANGLE_BETWEEN_VECTORS,
    T16_M3D_CONVERT_ANGLE_TO_VECTOR,
    T16_M3D_EULER_FROM_POS_TO_POS,
    T16_M3D_CLAMP_ANGLE_IN_RANGE,
    T16_M3D_ANGLE_MOVE_TOWARD,
    T16_M3D_RELATIVE_POSITION,
    T16_M3D_CONE_DETECT,
    T16_M3D_SOLVE_2BONE_IK,
    T16_M3D_CHECK_MATRIX_AXIS_ALIGN,
    // game/g2/quatg2.cpp (5; G2Quat_ToMatrixf already in Tier 1)
    T16_G2_EULER_FROM_MATRIX,
    T16_G2_QUAT_TO_EULER,
    T16_G2_QUAT_FROM_EULER,
    T16_G2_QUAT_FROM_MATRIX,
    T16_G2_QUAT_SLERP,
    // game/g2/poolmmg2.cpp & timerg2.cpp (4)
    T16_G2_POOL_RESET,
    T16_G2_POOL_ALLOC,
    T16_G2_POOL_FREE,
    T16_G2_TIMER_GET_FRAME_TIME,
    // game/spline.cpp (24)
    T16_SPLINE_GET_POINT_KEY,
    T16_SPLINE_GET_POINT_STATE,
    T16_SPLINE_FIND_TARGET_GLOBAL,
    T16_RSPLINE_GET_QUAT_KEY,
    T16_RSPLINE_GET_QUAT_STATE,
    T16_MSPLINE_GET_NUM_FRAMES,
    T16_MSPLINE_GET_FRAME_NUMBER,
    T16_MSPLINE_AT_BEGIN,
    T16_MSPLINE_AT_END,
    T16_SPLINE_GET_VEL_KEY,
    T16_SPLINE_GET_ACCEL_KEY,
    T16_SPLINE_GET_VEL_STATE,
    T16_SPLINE_SET_FRAME_TMPL,
    T16_SPLINE_STEP_TMPL,
    T16_RSPLINE_SET_FRAME_TMPL,
    T16_RSPLINE_STEP_TMPL,
    T16_SPLINE_SET_FRAME,
    T16_SPLINE_STEP,
    T16_SPLINE_FIND_KEY,
    T16_SPLINE_FIND_TARGET_LOCAL,
    T16_MSPLINE_STEP,
    T16_MSPLINE_SET_FRAME,
    T16_MSPLINE_FIND_TARGET_GLOBAL,
    T16_MSPLINE_FIND_TARGET_LOCAL,
    // game/vm.cpp (2)
    T16_VM_SET_TABLE,
    T16_VM_PROCESS_LIST,
    // game/player/playerforcemanager.cpp (2)
    T16_FM_ADD_FORCE,
    T16_FM_APPLY_FORCES,
    T16_COUNT
};

extern Tier16Entry g_tier16Hooks[T16_COUNT];

// ===========================================================================
// game/math3d.cpp wrappers (21)
// ===========================================================================

static void __cdecl Detour_MATH3D_QuatLogToMatrix(cdc::Matrix* mat, const cdc::Quat* q)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_QUAT_LOG_TO_MATRIX].hits);
    MATH3D_QuatLogToMatrix(mat, q);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_QuatLogToMatrix]");
    } else {
        LogMilestone("MATH3D_QuatLogToMatrix", hit);
    }
}

static float __cdecl Detour_MATH3D_AngleFromVector(const cdc::Vector3* vec)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ANGLE_FROM_VECTOR].hits);
    float res = MATH3D_AngleFromVector(vec);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_AngleFromVector] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_AngleFromVector", hit);
    }
    return res;
}

static float __cdecl Detour_MATH3D_AngleFromPosToPosf(const cdc::Vector3* from, const cdc::Vector3* to)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ANGLE_FROM_POS_TO_POS].hits);
    float res = MATH3D_AngleFromPosToPosf(from, to);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_AngleFromPosToPosf] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_AngleFromPosToPosf", hit);
    }
    return res;
}

static float __cdecl Detour_MATH3D_ElevationFromPosToPosf(const cdc::Vector3* from, const cdc::Vector3* to)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ELEVATION_FROM_POS_TO_POS].hits);
    float res = MATH3D_ElevationFromPosToPosf(from, to);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_ElevationFromPosToPosf] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_ElevationFromPosToPosf", hit);
    }
    return res;
}

static float __cdecl Detour_MATH3D_ElevationFromVector(const cdc::Vector3* vec)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ELEVATION_FROM_VECTOR].hits);
    float res = MATH3D_ElevationFromVector(vec);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_ElevationFromVector] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_ElevationFromVector", hit);
    }
    return res;
}

static void __cdecl Detour_MATH3D_RotationFromPosToPosf(const cdc::Vector3* from, const cdc::Vector3* to, cdc::Euler* rot)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ROTATION_FROM_POS_TO_POS].hits);
    MATH3D_RotationFromPosToPosf(from, to, rot);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_RotationFromPosToPosf]");
    } else {
        LogMilestone("MATH3D_RotationFromPosToPosf", hit);
    }
}

static void __cdecl Detour_MATH3D_ZYXtoXYZf(cdc::Euler* euler)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ZYX_TO_XYZ].hits);
    MATH3D_ZYXtoXYZf(euler);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_ZYXtoXYZf]");
    } else {
        LogMilestone("MATH3D_ZYXtoXYZf", hit);
    }
}

static int __cdecl Detour_MATH3D_CheckAngleInRange(float zmin, float zmax, float ztest)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_CHECK_ANGLE_IN_RANGE].hits);
    int res = MATH3D_CheckAngleInRange(zmin, zmax, ztest);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_CheckAngleInRange] -> %d", res);
    } else {
        LogMilestone("MATH3D_CheckAngleInRange", hit);
    }
    return res;
}

static void __cdecl Detour_MATH3D_NearestPointOnPlane(
    cdc::Vector3* planept, const cdc::Vector3* planenorm, float d, const cdc::Vector3* position)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_NEAREST_POINT_ON_PLANE].hits);
    MATH3D_NearestPointOnPlane(planept, planenorm, d, position);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_NearestPointOnPlane]");
    } else {
        LogMilestone("MATH3D_NearestPointOnPlane", hit);
    }
}

static int __cdecl Detour_MATH3D_IntersectLineAndPlane(
    cdc::Vector3* intersection, const cdc::Vector3* pos0, const cdc::Vector3* pos1,
    const cdc::Vector3* planeNormal, float planeD)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_INTERSECT_LINE_AND_PLANE].hits);
    int res = MATH3D_IntersectLineAndPlane(intersection, pos0, pos1, planeNormal, planeD);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_IntersectLineAndPlane] -> %d", res);
    } else {
        LogMilestone("MATH3D_IntersectLineAndPlane", hit);
    }
    return res;
}

static float __cdecl Detour_MATH3D_NearestPointOnLine(
    cdc::Vector3* outPoint, const cdc::Vector3* pos0, const cdc::Vector3* pos1, const cdc::Vector3* point)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_NEAREST_POINT_ON_LINE].hits);
    float res = MATH3D_NearestPointOnLine(outPoint, pos0, pos1, point);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_NearestPointOnLine] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_NearestPointOnLine", hit);
    }
    return res;
}

static float __cdecl Detour_MATH3D_DistanceFromPointToLineSegment(
    const cdc::Vector3* pos0, const cdc::Vector3* pos1, const cdc::Vector3* point)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_DIST_POINT_TO_SEG].hits);
    float res = MATH3D_DistanceFromPointToLineSegment(pos0, pos1, point);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_DistanceFromPointToLineSegment] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_DistanceFromPointToLineSegment", hit);
    }
    return res;
}

static float __cdecl Detour_MATH3D_AngleBetweenVectorsf(const cdc::Vector3* v0, const cdc::Vector3* v1)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ANGLE_BETWEEN_VECTORS].hits);
    float res = MATH3D_AngleBetweenVectorsf(v0, v1);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_AngleBetweenVectorsf] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_AngleBetweenVectorsf", hit);
    }
    return res;
}

// Explicit MSVC __cdecl sret (caller pops hidden out pointer, returns out in eax)
static cdc::Vector3* __cdecl Detour_MATH3D_ConvertAngleToVector(cdc::Vector3* out, float angle)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_CONVERT_ANGLE_TO_VECTOR].hits);
    *out = MATH3D_ConvertAngleToVector(angle);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_ConvertAngleToVector] angle=%.4f", static_cast<double>(angle));
    } else {
        LogMilestone("MATH3D_ConvertAngleToVector", hit);
    }
    return out;
}

// Explicit MSVC __cdecl sret (caller pops hidden out pointer, returns out in eax)
static cdc::Euler* __cdecl Detour_MATH3D_EulerFromPosToPos(
    cdc::Euler* out, const cdc::Vector3* from, const cdc::Vector3* to)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_EULER_FROM_POS_TO_POS].hits);
    *out = MATH3D_EulerFromPosToPos(from, to);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_EulerFromPosToPos]");
    } else {
        LogMilestone("MATH3D_EulerFromPosToPos", hit);
    }
    return out;
}

static float __cdecl Detour_MATH3D_ClampAngleInRange(float minAngle, float maxAngle, float inputAngle)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_CLAMP_ANGLE_IN_RANGE].hits);
    float res = MATH3D_ClampAngleInRange(minAngle, maxAngle, inputAngle);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_ClampAngleInRange] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_ClampAngleInRange", hit);
    }
    return res;
}

static void __cdecl Detour_MATH3D_AngleMoveTowardf(float* current_ptr, float destination, float step)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_ANGLE_MOVE_TOWARD].hits);
    MATH3D_AngleMoveTowardf(current_ptr, destination, step);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_AngleMoveTowardf]");
    } else {
        LogMilestone("MATH3D_AngleMoveTowardf", hit);
    }
}

static void __cdecl Detour_MATH3D_RelativePositionf(
    const cdc::Matrix* mat, const cdc::Vector3* origin, const cdc::Vector3* target, cdc::Vector3* out)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_RELATIVE_POSITION].hits);
    MATH3D_RelativePositionf(mat, origin, target, out);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_RelativePositionf]");
    } else {
        LogMilestone("MATH3D_RelativePositionf", hit);
    }
}

static int __cdecl Detour_MATH3D_ConeDetectf(const cdc::Vector3* vec, float xcone, float ycone)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_CONE_DETECT].hits);
    int res = MATH3D_ConeDetectf(vec, xcone, ycone);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_ConeDetectf] -> %d", res);
    } else {
        LogMilestone("MATH3D_ConeDetectf", hit);
    }
    return res;
}

static void __cdecl Detour_MATH3D_Solve2BoneIK(
    const cdc::Vector3* rootPos, const cdc::Vector3* midPos, const cdc::Vector3* endPos,
    const cdc::Vector3* targetPos, const cdc::Vector3* bendAxisFallback,
    cdc::Quat* outUpperRot, cdc::Quat* outLowerRot)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_SOLVE_2BONE_IK].hits);
    MATH3D_Solve2BoneIK(rootPos, midPos, endPos, targetPos, bendAxisFallback, outUpperRot, outLowerRot);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_Solve2BoneIK]");
    } else {
        LogMilestone("MATH3D_Solve2BoneIK", hit);
    }
}

static float __cdecl Detour_MATH3D_CheckMatrixAxisAlignment(
    const cdc::Matrix* mat0, const cdc::Matrix* mat1, const cdc::Vector3* axis)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_M3D_CHECK_MATRIX_AXIS_ALIGN].hits);
    float res = MATH3D_CheckMatrixAxisAlignment(mat0, mat1, axis);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_CheckMatrixAxisAlignment] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_CheckMatrixAxisAlignment", hit);
    }
    return res;
}

// ===========================================================================
// game/g2/quatg2.cpp, poolmmg2.cpp, timerg2.cpp wrappers (9)
// ===========================================================================

static void __cdecl Detour_G2EulerAngles_FromMatrixf(_G2EulerAngles_Type* euler, cdc::Matrix* matrix, int order)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_EULER_FROM_MATRIX].hits);
    G2EulerAngles_FromMatrixf(euler, matrix, order);
    if (hit == 1) {
        HookLog("FIRST HIT [G2EulerAngles_FromMatrixf] order=0x%X", order);
    } else {
        LogMilestone("G2EulerAngles_FromMatrixf", hit);
    }
}

static void __cdecl Detour_G2Quat_ToEuler(cdc::Quat* quat, _G2EulerAngles_Type* euler, int order)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_QUAT_TO_EULER].hits);
    G2Quat_ToEuler(quat, euler, order);
    if (hit == 1) {
        HookLog("FIRST HIT [G2Quat_ToEuler] order=0x%X", order);
    } else {
        LogMilestone("G2Quat_ToEuler", hit);
    }
}

static void __cdecl Detour_G2Quat_FromEulerf(cdc::Quat* quat, _G2EulerAngles_Type* euler)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_QUAT_FROM_EULER].hits);
    G2Quat_FromEulerf(quat, euler);
    if (hit == 1) {
        HookLog("FIRST HIT [G2Quat_FromEulerf]");
    } else {
        LogMilestone("G2Quat_FromEulerf", hit);
    }
}

static void __cdecl Detour_G2Quat_FromMatrixf(cdc::Quat* quat, cdc::Matrix* matrix)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_QUAT_FROM_MATRIX].hits);
    G2Quat_FromMatrixf(quat, matrix);
    if (hit == 1) {
        HookLog("FIRST HIT [G2Quat_FromMatrixf]");
    } else {
        LogMilestone("G2Quat_FromMatrixf", hit);
    }
}

static void __cdecl Detour_G2Quat_Slerp(float ratio, cdc::Quat* quatA, cdc::Quat* quatB, cdc::Quat* quatOut, int spin)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_QUAT_SLERP].hits);
    G2Quat_Slerp(ratio, quatA, quatB, quatOut, spin);
    if (hit == 1) {
        HookLog("FIRST HIT [G2Quat_Slerp] ratio=%.3f", static_cast<double>(ratio));
    } else {
        LogMilestone("G2Quat_Slerp", hit);
    }
}

static void __cdecl Detour_G2PoolMem_ResetPool(void* voidpool)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_POOL_RESET].hits);
    G2PoolMem_ResetPool(voidpool);
    if (hit == 1) {
        HookLog("FIRST HIT [G2PoolMem_ResetPool] pool=%p", voidpool);
    } else {
        LogMilestone("G2PoolMem_ResetPool", hit);
    }
}

static void* __cdecl Detour_G2PoolMem_Allocate(void* voidpool)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_POOL_ALLOC].hits);
    void* res = G2PoolMem_Allocate(voidpool);
    if (hit == 1) {
        HookLog("FIRST HIT [G2PoolMem_Allocate] pool=%p -> %p", voidpool, res);
    } else {
        LogMilestone("G2PoolMem_Allocate", hit);
    }
    return res;
}

static void __cdecl Detour_G2PoolMem_Free(void* voidpool, void* block)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_POOL_FREE].hits);
    G2PoolMem_Free(voidpool, block);
    if (hit == 1) {
        HookLog("FIRST HIT [G2PoolMem_Free] pool=%p block=%p", voidpool, block);
    } else {
        LogMilestone("G2PoolMem_Free", hit);
    }
}

static float __cdecl Detour_G2Timer_GetFrameTime()
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_G2_TIMER_GET_FRAME_TIME].hits);
    float res = G2Timer_GetFrameTime();
    if (hit == 1) {
        HookLog("FIRST HIT [G2Timer_GetFrameTime] -> %.4f", static_cast<double>(res));
    } else {
        LogMilestone("G2Timer_GetFrameTime", hit);
    }
    return res;
}

// ===========================================================================
// game/spline.cpp wrappers (24; explicit MSVC __thiscall + sret where needed)
// ===========================================================================

static cdc::Vector3* __thiscall Detour_Spline_GetPointKey(const Spline* self, cdc::Vector3* out, uint16_t key, float t)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_GET_POINT_KEY].hits);
    *out = self->GetPoint(key, t);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::GetPoint(key,t)] key=%u t=%.3f", static_cast<unsigned>(key), static_cast<double>(t));
    } else {
        LogMilestone("Spline::GetPoint(key,t)", hit);
    }
    return out;
}

static cdc::Vector3* __thiscall Detour_Spline_GetPointState(const Spline* self, cdc::Vector3* out, const SplineState* state)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_GET_POINT_STATE].hits);
    *out = self->GetPoint(*state);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::GetPoint(state)]");
    } else {
        LogMilestone("Spline::GetPoint(state)", hit);
    }
    return out;
}

static cdc::Vector3* __thiscall Detour_Spline_FindTargetGlobal(
    const Spline* self, cdc::Vector3* out, SplineState* state, const cdc::Vector3* target)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_FIND_TARGET_GLOBAL].hits);
    *out = self->FindTargetGlobal(state, *target);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::FindTargetGlobal]");
    } else {
        LogMilestone("Spline::FindTargetGlobal", hit);
    }
    return out;
}

static cdc::Quat* __thiscall Detour_RSpline_GetQuatKey(const RSpline* self, cdc::Quat* out, uint16_t key, float t)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_RSPLINE_GET_QUAT_KEY].hits);
    *out = self->GetQuaternion(key, t);
    if (hit == 1) {
        HookLog("FIRST HIT [RSpline::GetQuaternion(key,t)] key=%u", static_cast<unsigned>(key));
    } else {
        LogMilestone("RSpline::GetQuaternion(key,t)", hit);
    }
    return out;
}

static cdc::Quat* __thiscall Detour_RSpline_GetQuatState(const RSpline* self, cdc::Quat* out, const SplineState* state)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_RSPLINE_GET_QUAT_STATE].hits);
    *out = self->GetQuaternion(*state);
    if (hit == 1) {
        HookLog("FIRST HIT [RSpline::GetQuaternion(state)]");
    } else {
        LogMilestone("RSpline::GetQuaternion(state)", hit);
    }
    return out;
}

static float __thiscall Detour_MultiSpline_GetNumFrames(const MultiSpline* self)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_GET_NUM_FRAMES].hits);
    float res = self->GetNumFrames();
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::GetNumFrames] -> %.2f", static_cast<double>(res));
    } else {
        LogMilestone("MultiSpline::GetNumFrames", hit);
    }
    return res;
}

static float __thiscall Detour_MultiSpline_GetFrameNumber(const MultiSpline* self)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_GET_FRAME_NUMBER].hits);
    float res = self->GetFrameNumber();
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::GetFrameNumber] -> %.2f", static_cast<double>(res));
    } else {
        LogMilestone("MultiSpline::GetFrameNumber", hit);
    }
    return res;
}

static bool __thiscall Detour_MultiSpline_AtBegin(const MultiSpline* self)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_AT_BEGIN].hits);
    bool res = self->AtBegin();
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::AtBegin] -> %d", res ? 1 : 0);
    } else {
        LogMilestone("MultiSpline::AtBegin", hit);
    }
    return res;
}

static bool __thiscall Detour_MultiSpline_AtEnd(const MultiSpline* self)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_AT_END].hits);
    bool res = self->AtEnd();
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::AtEnd] -> %d", res ? 1 : 0);
    } else {
        LogMilestone("MultiSpline::AtEnd", hit);
    }
    return res;
}

static cdc::Vector3* __thiscall Detour_Spline_GetVelKey(const Spline* self, cdc::Vector3* out, uint16_t key, float t)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_GET_VEL_KEY].hits);
    *out = self->GetVelocity(key, t);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::GetVelocity(key,t)]");
    } else {
        LogMilestone("Spline::GetVelocity(key,t)", hit);
    }
    return out;
}

static cdc::Vector3* __thiscall Detour_Spline_GetAccelKey(const Spline* self, cdc::Vector3* out, uint16_t key, float t)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_GET_ACCEL_KEY].hits);
    *out = self->GetAcceleration(key, t);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::GetAcceleration]");
    } else {
        LogMilestone("Spline::GetAcceleration", hit);
    }
    return out;
}

static cdc::Vector3* __thiscall Detour_Spline_GetVelState(const Spline* self, cdc::Vector3* out, const SplineState* state)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_GET_VEL_STATE].hits);
    *out = self->GetVelocity(*state);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::GetVelocity(state)]");
    } else {
        LogMilestone("Spline::GetVelocity(state)", hit);
    }
    return out;
}

static void __cdecl Detour_SplineSetFrameNumber_Spline(SplineState* state, Spline* spline, float frame)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_SET_FRAME_TMPL].hits);
    SplineSetFrameNumber<Spline>(state, spline, frame);
    if (hit == 1) {
        HookLog("FIRST HIT [SplineSetFrameNumber<Spline>] frame=%.2f", static_cast<double>(frame));
    } else {
        LogMilestone("SplineSetFrameNumber<Spline>", hit);
    }
}

static void __cdecl Detour_SplineStep_Spline(SplineState* state, Spline* spline, float delta)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_STEP_TMPL].hits);
    SplineStep<Spline>(state, spline, delta);
    if (hit == 1) {
        HookLog("FIRST HIT [SplineStep<Spline>] delta=%.4f", static_cast<double>(delta));
    } else {
        LogMilestone("SplineStep<Spline>", hit);
    }
}

static void __cdecl Detour_SplineSetFrameNumber_RSpline(SplineState* state, RSpline* spline, float frame)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_RSPLINE_SET_FRAME_TMPL].hits);
    SplineSetFrameNumber<RSpline>(state, spline, frame);
    if (hit == 1) {
        HookLog("FIRST HIT [SplineSetFrameNumber<RSpline>] frame=%.2f", static_cast<double>(frame));
    } else {
        LogMilestone("SplineSetFrameNumber<RSpline>", hit);
    }
}

static void __cdecl Detour_SplineStep_RSpline(SplineState* state, RSpline* spline, float delta)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_RSPLINE_STEP_TMPL].hits);
    SplineStep<RSpline>(state, spline, delta);
    if (hit == 1) {
        HookLog("FIRST HIT [SplineStep<RSpline>] delta=%.4f", static_cast<double>(delta));
    } else {
        LogMilestone("SplineStep<RSpline>", hit);
    }
}

static void __thiscall Detour_Spline_SetFrameNumber(const Spline* self, SplineState* state, float frame)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_SET_FRAME].hits);
    self->SetFrameNumber(state, frame);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::SetFrameNumber] frame=%.2f", static_cast<double>(frame));
    } else {
        LogMilestone("Spline::SetFrameNumber", hit);
    }
}

static void __thiscall Detour_Spline_Step(const Spline* self, SplineState* state, float delta)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_STEP].hits);
    self->Step(state, delta);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::Step] delta=%.4f", static_cast<double>(delta));
    } else {
        LogMilestone("Spline::Step", hit);
    }
}

static int __thiscall Detour_Spline_FindKey(const Spline* self, float t)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_FIND_KEY].hits);
    int res = self->FindKey(t);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::FindKey] t=%.3f -> %d", static_cast<double>(t), res);
    } else {
        LogMilestone("Spline::FindKey", hit);
    }
    return res;
}

static cdc::Vector3* __thiscall Detour_Spline_FindTargetLocal(
    const Spline* self, cdc::Vector3* out, SplineState* state, const cdc::Vector3* target)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_SPLINE_FIND_TARGET_LOCAL].hits);
    *out = self->FindTargetLocal(state, *target);
    if (hit == 1) {
        HookLog("FIRST HIT [Spline::FindTargetLocal]");
    } else {
        LogMilestone("Spline::FindTargetLocal", hit);
    }
    return out;
}

static void __thiscall Detour_MultiSpline_Step(MultiSpline* self, float delta)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_STEP].hits);
    self->Step(delta);
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::Step] delta=%.4f", static_cast<double>(delta));
    } else {
        LogMilestone("MultiSpline::Step", hit);
    }
}

static void __thiscall Detour_MultiSpline_SetFrameNumber(MultiSpline* self, float frame)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_SET_FRAME].hits);
    self->SetFrameNumber(frame);
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::SetFrameNumber] frame=%.2f", static_cast<double>(frame));
    } else {
        LogMilestone("MultiSpline::SetFrameNumber", hit);
    }
}

static cdc::Vector3* __thiscall Detour_MultiSpline_FindTargetGlobal(
    MultiSpline* self, cdc::Vector3* out, const cdc::Vector3* target)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_FIND_TARGET_GLOBAL].hits);
    *out = self->FindTargetGlobal(*target);
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::FindTargetGlobal]");
    } else {
        LogMilestone("MultiSpline::FindTargetGlobal", hit);
    }
    return out;
}

static cdc::Vector3* __thiscall Detour_MultiSpline_FindTargetLocal(
    MultiSpline* self, cdc::Vector3* out, const cdc::Vector3* target)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_MSPLINE_FIND_TARGET_LOCAL].hits);
    *out = self->FindTargetLocal(*target);
    if (hit == 1) {
        HookLog("FIRST HIT [MultiSpline::FindTargetLocal]");
    } else {
        LogMilestone("MultiSpline::FindTargetLocal", hit);
    }
    return out;
}

// ===========================================================================
// game/vm.cpp wrappers (2)
// ===========================================================================

static void __cdecl Detour_VM_VMObjectSetTable(Level* level, VMObject* vmo, int tableIdx)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_VM_SET_TABLE].hits);
    VM_VMObjectSetTable(level, vmo, tableIdx);
    if (hit == 1) {
        HookLog("FIRST HIT [VM_VMObjectSetTable] vmo=%p idx=%d", vmo, tableIdx);
    } else {
        LogMilestone("VM_VMObjectSetTable", hit);
    }
}

static void __cdecl Detour_VM_ProcessVMObjectList(Level* level, CameraCore* cameraCore)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_VM_PROCESS_LIST].hits);
    VM_ProcessVMObjectList(level, cameraCore);
    if (hit == 1) {
        HookLog("FIRST HIT [VM_ProcessVMObjectList] level=%p", level);
    } else {
        LogMilestone("VM_ProcessVMObjectList", hit);
    }
}

// ===========================================================================
// game/player/playerforcemanager.cpp wrappers (2)
// ===========================================================================

static void __thiscall Detour_ForceManager_AddForce(ForceManager* self, const ForceManager::Force* forceIn)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_FM_ADD_FORCE].hits);
    self->AddForce(*forceIn);
    if (hit == 1) {
        HookLog("FIRST HIT [ForceManager::AddForce] type=%u dur=%.3f",
                forceIn ? forceIn->forceType : 0u,
                forceIn ? static_cast<double>(forceIn->duration) : 0.0);
    } else {
        LogMilestone("ForceManager::AddForce", hit);
    }
}

static void __thiscall Detour_ForceManager_ApplyForces(ForceManager* self)
{
    LONG hit = InterlockedIncrement(&g_tier16Hooks[T16_FM_APPLY_FORCES].hits);
    self->ApplyForces();
    if (hit == 1) {
        HookLog("FIRST HIT [ForceManager::ApplyForces]");
    } else {
        LogMilestone("ForceManager::ApplyForces", hit);
    }
}

Tier16Entry g_tier16Hooks[T16_COUNT] = {
    // game/math3d.cpp (21)
    { "MATH3D_QuatLogToMatrix",               0x0045F690, reinterpret_cast<void*>(&Detour_MATH3D_QuatLogToMatrix),               kPrologue_QuatLogToMatrix,       sizeof(kPrologue_QuatLogToMatrix),       {}, 0 },
    { "MATH3D_AngleFromVector",               0x0045F800, reinterpret_cast<void*>(&Detour_MATH3D_AngleFromVector),               kPrologue_AngleFromVector,       sizeof(kPrologue_AngleFromVector),       {}, 0 },
    { "MATH3D_AngleFromPosToPosf",            0x0045F840, reinterpret_cast<void*>(&Detour_MATH3D_AngleFromPosToPosf),            kPrologue_AngleFromPosToPosf,    sizeof(kPrologue_AngleFromPosToPosf),    {}, 0 },
    { "MATH3D_ElevationFromPosToPosf",        0x0045F880, reinterpret_cast<void*>(&Detour_MATH3D_ElevationFromPosToPosf),        kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_ElevationFromVector",           0x0045F900, reinterpret_cast<void*>(&Detour_MATH3D_ElevationFromVector),           kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_RotationFromPosToPosf",         0x0045F970, reinterpret_cast<void*>(&Detour_MATH3D_RotationFromPosToPosf),         kPrologue_RotationFromPosToPosf, sizeof(kPrologue_RotationFromPosToPosf), {}, 0 },
    { "MATH3D_ZYXtoXYZf",                     0x0045F9D0, reinterpret_cast<void*>(&Detour_MATH3D_ZYXtoXYZf),                     kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_CheckAngleInRange",             0x0045FA60, reinterpret_cast<void*>(&Detour_MATH3D_CheckAngleInRange),             kPrologue_CheckAngleInRange,     sizeof(kPrologue_CheckAngleInRange),     {}, 0 },
    { "MATH3D_NearestPointOnPlane",           0x0045FB40, reinterpret_cast<void*>(&Detour_MATH3D_NearestPointOnPlane),           kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_IntersectLineAndPlane",         0x0045FBA0, reinterpret_cast<void*>(&Detour_MATH3D_IntersectLineAndPlane),         kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_NearestPointOnLine",            0x0045FC90, reinterpret_cast<void*>(&Detour_MATH3D_NearestPointOnLine),            kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_DistanceFromPointToLineSegment",0x0045FDB0, reinterpret_cast<void*>(&Detour_MATH3D_DistanceFromPointToLineSegment),kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_AngleBetweenVectorsf",          0x0045FE20, reinterpret_cast<void*>(&Detour_MATH3D_AngleBetweenVectorsf),          kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_ConvertAngleToVector",          0x0045FEB0, reinterpret_cast<void*>(&Detour_MATH3D_ConvertAngleToVector),          kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_EulerFromPosToPos",             0x0045FF00, reinterpret_cast<void*>(&Detour_MATH3D_EulerFromPosToPos),             kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_ClampAngleInRange",             0x0045FFC0, reinterpret_cast<void*>(&Detour_MATH3D_ClampAngleInRange),             kPrologue_ClampAngleInRange,     sizeof(kPrologue_ClampAngleInRange),     {}, 0 },
    { "MATH3D_AngleMoveTowardf",              0x00460060, reinterpret_cast<void*>(&Detour_MATH3D_AngleMoveTowardf),              kPrologue_AngleMoveTowardf,      sizeof(kPrologue_AngleMoveTowardf),      {}, 0 },
    { "MATH3D_RelativePositionf",             0x00460120, reinterpret_cast<void*>(&Detour_MATH3D_RelativePositionf),             kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_ConeDetectf",                   0x00460190, reinterpret_cast<void*>(&Detour_MATH3D_ConeDetectf),                   kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_Solve2BoneIK",                  0x00460270, reinterpret_cast<void*>(&Detour_MATH3D_Solve2BoneIK),                  kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MATH3D_CheckMatrixAxisAlignment",      0x00460500, reinterpret_cast<void*>(&Detour_MATH3D_CheckMatrixAxisAlignment),      kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    // game/g2/quatg2.cpp (5)
    { "G2EulerAngles_FromMatrixf",            0x004E0120, reinterpret_cast<void*>(&Detour_G2EulerAngles_FromMatrixf),            kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "G2Quat_ToEuler",                       0x004E01E0, reinterpret_cast<void*>(&Detour_G2Quat_ToEuler),                       kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "G2Quat_FromEulerf",                    0x004E0220, reinterpret_cast<void*>(&Detour_G2Quat_FromEulerf),                    kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "G2Quat_FromMatrixf",                   0x004E0280, reinterpret_cast<void*>(&Detour_G2Quat_FromMatrixf),                   kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "G2Quat_Slerp",                         0x004E02B0, reinterpret_cast<void*>(&Detour_G2Quat_Slerp),                         kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    // game/g2/poolmmg2.cpp & timerg2.cpp (4)
    { "G2PoolMem_ResetPool",                  0x004DFFD0, reinterpret_cast<void*>(&Detour_G2PoolMem_ResetPool),                  kPrologue_PoolReset,             sizeof(kPrologue_PoolReset),             {}, 0 },
    { "G2PoolMem_Allocate",                   0x004E0000, reinterpret_cast<void*>(&Detour_G2PoolMem_Allocate),                   kPrologue_PoolAlloc,             sizeof(kPrologue_PoolAlloc),             {}, 0 },
    { "G2PoolMem_Free",                       0x004E0030, reinterpret_cast<void*>(&Detour_G2PoolMem_Free),                       kPrologue_PoolFree,              sizeof(kPrologue_PoolFree),              {}, 0 },
    { "G2Timer_GetFrameTime",                 0x004E02E0, reinterpret_cast<void*>(&Detour_G2Timer_GetFrameTime),                 kPrologue_TimerGetFrameTime,     sizeof(kPrologue_TimerGetFrameTime),     {}, 0 },
    // game/spline.cpp (24)
    { "Spline::GetPoint(key,t)",              0x00467D50, reinterpret_cast<void*>(&Detour_Spline_GetPointKey),                   kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "Spline::GetPoint(state)",              0x00467FD0, reinterpret_cast<void*>(&Detour_Spline_GetPointState),                 kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "Spline::FindTargetGlobal",             0x00468020, reinterpret_cast<void*>(&Detour_Spline_FindTargetGlobal),              kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "RSpline::GetQuaternion(key,t)",        0x004681F0, reinterpret_cast<void*>(&Detour_RSpline_GetQuatKey),                   kPrologue_RSplineGetQuatKey,     sizeof(kPrologue_RSplineGetQuatKey),     {}, 0 },
    { "RSpline::GetQuaternion(state)",        0x004682A0, reinterpret_cast<void*>(&Detour_RSpline_GetQuatState),                 kPrologue_SplineStateArg,        sizeof(kPrologue_SplineStateArg),        {}, 0 },
    { "MultiSpline::GetNumFrames",            0x004682C0, reinterpret_cast<void*>(&Detour_MultiSpline_GetNumFrames),             kPrologue_MultiSplinePosCheck,   sizeof(kPrologue_MultiSplinePosCheck),   {}, 0 },
    { "MultiSpline::GetFrameNumber",          0x004682F0, reinterpret_cast<void*>(&Detour_MultiSpline_GetFrameNumber),           kPrologue_MultiSplinePosCheck,   sizeof(kPrologue_MultiSplinePosCheck),   {}, 0 },
    { "MultiSpline::AtBegin",                 0x00468320, reinterpret_cast<void*>(&Detour_MultiSpline_AtBegin),                  kPrologue_MultiSplineScaleCheck, sizeof(kPrologue_MultiSplineScaleCheck), {}, 0 },
    { "MultiSpline::AtEnd",                   0x00468380, reinterpret_cast<void*>(&Detour_MultiSpline_AtEnd),                    kPrologue_MultiSplineScaleCheck, sizeof(kPrologue_MultiSplineScaleCheck), {}, 0 },
    { "Spline::GetVelocity(key,t)",           0x004683E0, reinterpret_cast<void*>(&Detour_Spline_GetVelKey),                     kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "Spline::GetAcceleration",              0x004685F0, reinterpret_cast<void*>(&Detour_Spline_GetAccelKey),                   kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "Spline::GetVelocity(state)",           0x004687E0, reinterpret_cast<void*>(&Detour_Spline_GetVelState),                   kPrologue_SplineStateArg,        sizeof(kPrologue_SplineStateArg),        {}, 0 },
    { "SplineSetFrameNumber<Spline>",         0x00468800, reinterpret_cast<void*>(&Detour_SplineSetFrameNumber_Spline),          kPrologue_SplineSetFrameTmpl,    sizeof(kPrologue_SplineSetFrameTmpl),    {}, 0 },
    { "SplineStep<Spline>",                   0x00468890, reinterpret_cast<void*>(&Detour_SplineStep_Spline),                    kPrologue_SplineStepTmpl,        sizeof(kPrologue_SplineStepTmpl),        {}, 0 },
    { "SplineSetFrameNumber<RSpline>",        0x00468A00, reinterpret_cast<void*>(&Detour_SplineSetFrameNumber_RSpline),         kPrologue_SplineSetFrameTmpl,    sizeof(kPrologue_SplineSetFrameTmpl),    {}, 0 },
    { "SplineStep<RSpline>",                  0x00468A90, reinterpret_cast<void*>(&Detour_SplineStep_RSpline),                   kPrologue_SplineStepTmpl,        sizeof(kPrologue_SplineStepTmpl),        {}, 0 },
    { "Spline::SetFrameNumber",               0x00468C00, reinterpret_cast<void*>(&Detour_Spline_SetFrameNumber),                kPrologue_SplineMethodThunk,     sizeof(kPrologue_SplineMethodThunk),     {}, 0 },
    { "Spline::Step",                         0x00468C20, reinterpret_cast<void*>(&Detour_Spline_Step),                          kPrologue_SplineMethodThunk,     sizeof(kPrologue_SplineMethodThunk),     {}, 0 },
    { "Spline::FindKey",                      0x00468C40, reinterpret_cast<void*>(&Detour_Spline_FindKey),                       kPrologue_SplineFindKey,         sizeof(kPrologue_SplineFindKey),         {}, 0 },
    { "Spline::FindTargetLocal",              0x00468CD0, reinterpret_cast<void*>(&Detour_Spline_FindTargetLocal),               kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MultiSpline::Step",                    0x00469110, reinterpret_cast<void*>(&Detour_MultiSpline_Step),                     kPrologue_MultiSplineStepSet,    sizeof(kPrologue_MultiSplineStepSet),    {}, 0 },
    { "MultiSpline::SetFrameNumber",          0x00469160, reinterpret_cast<void*>(&Detour_MultiSpline_SetFrameNumber),           kPrologue_MultiSplineStepSet,    sizeof(kPrologue_MultiSplineStepSet),    {}, 0 },
    { "MultiSpline::FindTargetGlobal",        0x004691B0, reinterpret_cast<void*>(&Detour_MultiSpline_FindTargetGlobal),         kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    { "MultiSpline::FindTargetLocal",         0x00469280, reinterpret_cast<void*>(&Detour_MultiSpline_FindTargetLocal),          kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    // game/vm.cpp (2)
    { "VM_VMObjectSetTable",                  0x0046E990, reinterpret_cast<void*>(&Detour_VM_VMObjectSetTable),                  kPrologue_VMSetTable,            sizeof(kPrologue_VMSetTable),            {}, 0 },
    { "VM_ProcessVMObjectList",               0x0046E9B0, reinterpret_cast<void*>(&Detour_VM_ProcessVMObjectList),               kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
    // game/player/playerforcemanager.cpp (2)
    { "ForceManager::AddForce",               0x005B45A0, reinterpret_cast<void*>(&Detour_ForceManager_AddForce),                kPrologue_ForceAddForce,         sizeof(kPrologue_ForceAddForce),         {}, 0 },
    { "ForceManager::ApplyForces",            0x005B4610, reinterpret_cast<void*>(&Detour_ForceManager_ApplyForces),             kPrologue_FrameAlign16,          sizeof(kPrologue_FrameAlign16),          {}, 0 },
};

} // namespace

void HooksTier16_Install()
{
    HookLog("--- Installing Tier 16 Math3D, G2, Spline, VM & ForceManager Hooks ---");
    int installed = 0;
    for (int i = 0; i < T16_COUNT; ++i) {
        Tier16Entry& e = g_tier16Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 16 Hook Install Complete: %d / %d active ---", installed, T16_COUNT);
}

void HooksTier16_Remove()
{
    for (int i = T16_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier16Hooks[i].hook);
    }
}

void HooksTier16_LogSummary()
{
    HookLog("=== Tier 16 Math3D, G2, Spline, VM & ForceManager Summary ===");
    for (int i = 0; i < T16_COUNT; ++i) {
        const Tier16Entry& e = g_tier16Hooks[i];
        HookLog("  %-40s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
