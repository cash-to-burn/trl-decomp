#include "hooks_tier17_player_camera_phys.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/camera/camera.h"
#include "game/camera/camerasupport.h"
#include "game/physicslegacy.h"
#include "game/player/control.h"
#include "game/player/steering.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};

// game/physicslegacy.cpp (9 remaining; PHYSICS_FindAFromDAndT is in Tier 1)
const uint8_t kPrologue_ForceSetWater[8] = {
    0xD9, 0x44, 0x24, 0x0C, 0xD9, 0x44, 0x24, 0x0C
};
const uint8_t kPrologue_SetVelFromZRot[8] = {
    0xD9, 0x44, 0x24, 0x08, 0x8B, 0x44, 0x24, 0x04
};
const uint8_t kPrologue_FindVFromAAndD[8] = {
    0xD9, 0x44, 0x24, 0x04, 0xD8, 0x4C, 0x24, 0x08
};
const uint8_t kPrologue_StopAccel[10] = {
    0x8B, 0x4C, 0x24, 0x04, 0xD9, 0x81, 0x90, 0x01, 0x00, 0x00
};

// game/player/control.cpp (10 non-SecuROM; skip SecuROM ResetPhysics @ 0x005B3010)
const uint8_t kPrologue_SetFallMaxZSpeed[9] = {
    0x8B, 0x44, 0x24, 0x08, 0xA3, 0x10, 0x87, 0x11, 0x01
};
const uint8_t kPrologue_SetFallMaxSideSpeed[9] = {
    0x8B, 0x44, 0x24, 0x08, 0xA3, 0x14, 0x87, 0x11, 0x01
};
const uint8_t kPrologue_SetImpulsePhysics[11] = {
    0x8B, 0x54, 0x24, 0x08, 0xF7, 0x42, 0x24, 0x00, 0x00, 0x04, 0x00
};
const uint8_t kPrologue_SetExternalForce[8] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x44, 0x24, 0x08
};
const uint8_t kPrologue_SetPhysics[8] = {
    0x8B, 0x44, 0x24, 0x08, 0xD9, 0x44, 0x24, 0x0C
};
const uint8_t kPrologue_ResetExternalForces[5] = {
    0xB8, 0x01, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_SetDropPhysics[5] = {
    0xA1, 0xBC, 0x52, 0x0E, 0x01
};

// game/player/steering.cpp (5 public APIs)
const uint8_t kPrologue_DecodeDirection[5] = {
    0x51, 0x8B, 0x44, 0x24, 0x08
};
const uint8_t kPrologue_SteerSwitchMode[6] = {
    0x8B, 0x0D, 0x7C, 0x70, 0x11, 0x01
};
const uint8_t kPrologue_SetAnimRotAdjMaxSpeed[9] = {
    0x8B, 0x44, 0x24, 0x04, 0xA3, 0xD4, 0x87, 0x11, 0x01
};
const uint8_t kPrologue_SetAnimRotZDest[7] = {
    0xD9, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x08
};

// game/camera/camerasupport.cpp (18 remaining; CAMERA_CircleAnglef is in Tier 1)
const uint8_t kPrologue_CriticalDampValue[6] = {
    0xD9, 0x05, 0x8C, 0xE9, 0xF0, 0x00
};
const uint8_t kPrologue_CriticalDampValueControl[8] = {
    0xD9, 0x44, 0x24, 0x08, 0x8B, 0x54, 0x24, 0x04
};
const uint8_t kPrologue_CameraSetZRotation[8] = {
    0x8B, 0x4C, 0x24, 0x08, 0xD9, 0x44, 0x24, 0x08
};
const uint8_t kPrologue_CameraSignedAngleDiff[8] = {
    0xD9, 0x44, 0x24, 0x04, 0xD8, 0x64, 0x24, 0x08
};
const uint8_t kPrologue_CameraFocusInstMoved[10] = {
    0x8B, 0x4C, 0x24, 0x04, 0xD9, 0x81, 0x90, 0x04, 0x00, 0x00
};
const uint8_t kPrologue_CameraAngleMoveTowardf[5] = {
    0x51, 0x8B, 0x54, 0x24, 0x0C
};
const uint8_t kPrologue_AngleMoveToward[8] = {
    0x8B, 0x44, 0x24, 0x0C, 0x8B, 0x4C, 0x24, 0x08
};
const uint8_t kPrologue_DecoupleAngleMoveToward[6] = {
    0xD9, 0x05, 0x0C, 0xD4, 0xEF, 0x00
};
const uint8_t kPrologue_CriticalDampAngle[5] = {
    0x56, 0x8B, 0x74, 0x24, 0x0C
};
const uint8_t kPrologue_CriticalDampAngleControl[5] = {
    0x56, 0x8B, 0x74, 0x24, 0x08
};
const uint8_t kPrologue_CameraAngleDifference[5] = {
    0x8B, 0x44, 0x24, 0x04, 0x50
};
const uint8_t kPrologue_CameraLimitRotation[8] = {
    0x83, 0xEC, 0x08, 0x56, 0x8B, 0x74, 0x24, 0x10
};

struct Tier17Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

enum Tier17Index {
    // physicslegacy (9)
    T17_ForceSetWater = 0,
    T17_SetVelFromZRot,
    T17_FindVFromAAndD,
    T17_StopAccel,
    T17_PhysicsMove,
    T17_SetVelFromRot,
    T17_SetVAndAFromRot,
    T17_PhysicsMoveLocalZClamp,
    T17_PhysicsMoveLocalFall,
    // control (10)
    T17_SetFallMaxZSpeed,
    T17_SetFallMaxSideSpeed,
    T17_SetImpulsePhysics,
    T17_InitExternalForces,
    T17_SetExternalForce,
    T17_SetPhysics,
    T17_ResetExternalForces,
    T17_SetDropPhysics,
    T17_PhysicsApplyMomentum,
    T17_ProcessPhysics,
    // steering (5)
    T17_DecodeDirection,
    T17_SteerSwitchMode,
    T17_SetAnimRotAdjMaxSpeed,
    T17_SetAnimRotZDest,
    T17_ProcessMovement,
    // camerasupport (18)
    T17_CriticalDampValue,
    T17_CriticalDampValueControl,
    T17_CameraCalcRotation,
    T17_CameraSetTarget,
    T17_CameraSetZRotation,
    T17_CameraSignedAngleDiff,
    T17_CameraFocusInstMoved,
    T17_CameraAngleMoveTowardf,
    T17_AngleMoveToward,
    T17_DecoupleAngleMoveToward,
    T17_CriticalDampPosition,
    T17_CriticalDampPositionControl,
    T17_CriticalDampAngle,
    T17_CriticalDampAngleControl,
    T17_CameraCalcZRotation,
    T17_CameraAngleDifference,
    T17_CameraLimitRotation,
    T17_CameraCalcPosition,
    T17_COUNT
};

extern Tier17Entry g_tier17[T17_COUNT];

// ============================================================================
// game/physicslegacy.cpp detours (9)
// ============================================================================

void __cdecl Detour_PHYSICS_ForceSetWater(
    Instance* instance, float* waterTime, float waterZLevel, float swimDepth, float maxDelta)
{
    InterlockedIncrement(&g_tier17[T17_ForceSetWater].hits);
    PHYSICS_ForceSetWater(instance, waterTime, waterZLevel, swimDepth, maxDelta);
}

void __cdecl Detour_PHYSICS_SetVelFromZRot(Instance* instance, float angle, float speed)
{
    InterlockedIncrement(&g_tier17[T17_SetVelFromZRot].hits);
    PHYSICS_SetVelFromZRot(instance, angle, speed);
}

float __cdecl Detour_PHYSICS_FindVFromAAndD(float accl, float dist)
{
    InterlockedIncrement(&g_tier17[T17_FindVFromAAndD].hits);
    return PHYSICS_FindVFromAAndD(accl, dist);
}

void __cdecl Detour_PHYSICS_StopAcceleratingIfCloseToTargetVelocity(
    Instance* instance, float targetX, float targetY, float targetZ)
{
    InterlockedIncrement(&g_tier17[T17_StopAccel].hits);
    PHYSICS_StopAcceleratingIfCloseToTargetVelocity(instance, targetX, targetY, targetZ);
}

void __cdecl Detour_PhysicsMove(Instance* instance, cdc::Vector3* outOffset, float time)
{
    InterlockedIncrement(&g_tier17[T17_PhysicsMove].hits);
    PhysicsMove(instance, outOffset, time);
}

void __cdecl Detour_PHYSICS_SetVelFromRot(Instance* instance, cdc::Euler* rot, float magnitude)
{
    InterlockedIncrement(&g_tier17[T17_SetVelFromRot].hits);
    PHYSICS_SetVelFromRot(instance, rot, magnitude);
}

void __cdecl Detour_PHYSICS_SetVAndAFromRot(
    Instance* instance, cdc::Euler* rot, float vMag, float aMag)
{
    InterlockedIncrement(&g_tier17[T17_SetVAndAFromRot].hits);
    PHYSICS_SetVAndAFromRot(instance, rot, vMag, aMag);
}

void __cdecl Detour_PhysicsMoveLocalZClamp(Instance* instance, int segment, float time, int clamp)
{
    InterlockedIncrement(&g_tier17[T17_PhysicsMoveLocalZClamp].hits);
    PhysicsMoveLocalZClamp(instance, segment, time, clamp);
}

void __cdecl Detour_PhysicsMoveLocalFall(
    Instance* instance, cdc::Vector3* accl, float time, float maxXYVel, float maxZVel)
{
    InterlockedIncrement(&g_tier17[T17_PhysicsMoveLocalFall].hits);
    PhysicsMoveLocalFall(instance, accl, time, maxXYVel, maxZVel);
}

// ============================================================================
// game/player/control.cpp detours (10)
// ============================================================================

void __cdecl Detour_SetFallMaxZSpeed(Instance* instance, float maxZSpeed)
{
    InterlockedIncrement(&g_tier17[T17_SetFallMaxZSpeed].hits);
    SetFallMaxZSpeed(instance, maxZSpeed);
}

void __cdecl Detour_SetFallMaxSideSpeed(Instance* instance, float maxSideSpeed)
{
    InterlockedIncrement(&g_tier17[T17_SetFallMaxSideSpeed].hits);
    SetFallMaxSideSpeed(instance, maxSideSpeed);
}

void __cdecl Detour_SetImpulsePhysics(Instance* instance, Player* player)
{
    InterlockedIncrement(&g_tier17[T17_SetImpulsePhysics].hits);
    SetImpulsePhysics(instance, player);
}

void __cdecl Detour_InitExternalForces(Force* Forces, int MaxForces)
{
    InterlockedIncrement(&g_tier17[T17_InitExternalForces].hits);
    InitExternalForces(Forces, MaxForces);
}

void __cdecl Detour_SetExternalForce(
    Force* In, float x, float y, float z, short Space, float Friction)
{
    InterlockedIncrement(&g_tier17[T17_SetExternalForce].hits);
    SetExternalForce(In, x, y, z, Space, Friction);
}

void __cdecl Detour_SetPhysics(Instance* instance, float gravity, float x, float y, float z)
{
    InterlockedIncrement(&g_tier17[T17_SetPhysics].hits);
    SetPhysics(instance, gravity, x, y, z);
}

void __cdecl Detour_ResetExternalForces(Instance* instance)
{
    InterlockedIncrement(&g_tier17[T17_ResetExternalForces].hits);
    ResetExternalForces(instance);
}

void __cdecl Detour_SetDropPhysics(Instance* instance, Player* player)
{
    InterlockedIncrement(&g_tier17[T17_SetDropPhysics].hits);
    SetDropPhysics(instance, player);
}

void __cdecl Detour_PhysicsApplyMomentum(
    Instance* instance, const cdc::Vector3& momentum, float time)
{
    InterlockedIncrement(&g_tier17[T17_PhysicsApplyMomentum].hits);
    PhysicsApplyMomentum(instance, momentum, time);
}

void __cdecl Detour_ProcessPhysics(Player* player, CharacterState* In, int CurrentSection, int Mode)
{
    InterlockedIncrement(&g_tier17[T17_ProcessPhysics].hits);
    ProcessPhysics(player, In, CurrentSection, Mode);
}

// ============================================================================
// game/player/steering.cpp detours (5)
// ============================================================================

int __cdecl Detour_DecodeDirection(float Source, float Destination)
{
    InterlockedIncrement(&g_tier17[T17_DecodeDirection].hits);
    return DecodeDirection(Source, Destination);
}

void __cdecl Detour_SteerSwitchMode(Instance* instance, int mode)
{
    InterlockedIncrement(&g_tier17[T17_SteerSwitchMode].hits);
    SteerSwitchMode(instance, mode);
}

void __cdecl Detour_SetAnimRotationAdjustmentMaxSpeed(float radsPerFrame)
{
    InterlockedIncrement(&g_tier17[T17_SetAnimRotAdjMaxSpeed].hits);
    SetAnimRotationAdjustmentMaxSpeed(radsPerFrame);
}

void __cdecl Detour_SetAnimRotationZDestination(float zDestination)
{
    InterlockedIncrement(&g_tier17[T17_SetAnimRotZDest].hits);
    SetAnimRotationZDestination(zDestination);
}

int __cdecl Detour_ProcessMovement(Instance* instance)
{
    InterlockedIncrement(&g_tier17[T17_ProcessMovement].hits);
    return ProcessMovement(instance);
}

// ============================================================================
// game/camera/camerasupport.cpp detours (18)
// ============================================================================

void __cdecl Detour_CriticalDampValue(
    int smoothType, float* current, float target, float* vel, float* acc, float maxVel)
{
    InterlockedIncrement(&g_tier17[T17_CriticalDampValue].hits);
    CriticalDampValue(smoothType, current, target, vel, acc, maxVel);
}

void __cdecl Detour_CriticalDampValueControl(
    float* current, float target, float* vel, float* acc, float maxVel, float dampDivisor)
{
    InterlockedIncrement(&g_tier17[T17_CriticalDampValueControl].hits);
    CriticalDampValueControl(current, target, vel, acc, maxVel, dampDivisor);
}

void __cdecl Detour_CAMERA_CalcRotation(
    cdc::Euler* outRot, const cdc::Vector3* target, const cdc::Vector3* source)
{
    InterlockedIncrement(&g_tier17[T17_CameraCalcRotation].hits);
    CAMERA_CalcRotation(outRot, target, source);
}

void __cdecl Detour_CAMERA_SetTarget(Camera* camera, const cdc::Vector3* targetPosition)
{
    InterlockedIncrement(&g_tier17[T17_CameraSetTarget].hits);
    CAMERA_SetTarget(camera, targetPosition);
}

void __cdecl Detour_CAMERA_SetZRotation(Camera* camera, float rotZ)
{
    InterlockedIncrement(&g_tier17[T17_CameraSetZRotation].hits);
    CAMERA_SetZRotation(camera, rotZ);
}

float __cdecl Detour_CAMERA_SignedAngleDifference(float a, float b)
{
    InterlockedIncrement(&g_tier17[T17_CameraSignedAngleDiff].hits);
    return CAMERA_SignedAngleDifference(a, b);
}

bool __cdecl Detour_CAMERA_FocusInstanceMoved(Camera* camera)
{
    InterlockedIncrement(&g_tier17[T17_CameraFocusInstMoved].hits);
    return CAMERA_FocusInstanceMoved(camera);
}

void __cdecl Detour_CAMERA_AngleMoveTowardf(float* current, float target, float step)
{
    InterlockedIncrement(&g_tier17[T17_CameraAngleMoveTowardf].hits);
    CAMERA_AngleMoveTowardf(current, target, step);
}

void __cdecl Detour_AngleMoveToward(float* current, float target, float step)
{
    InterlockedIncrement(&g_tier17[T17_AngleMoveToward].hits);
    AngleMoveToward(current, target, step);
}

void __cdecl Detour_Decouple_AngleMoveToward(float* current, float target, float step)
{
    InterlockedIncrement(&g_tier17[T17_DecoupleAngleMoveToward].hits);
    Decouple_AngleMoveToward(current, target, step);
}

void __cdecl Detour_CriticalDampPosition(
    int smoothType, cdc::Vector3* current, const cdc::Vector3* target,
    cdc::Vector3* vel, cdc::Vector3* acc, float maxVel)
{
    InterlockedIncrement(&g_tier17[T17_CriticalDampPosition].hits);
    CriticalDampPosition(smoothType, current, target, vel, acc, maxVel);
}

void __cdecl Detour_CriticalDampPositionControl(
    cdc::Vector3* current, const cdc::Vector3* target,
    cdc::Vector3* vel, cdc::Vector3* acc,
    float maxVel, float dampDivisor, float* transition)
{
    InterlockedIncrement(&g_tier17[T17_CriticalDampPositionControl].hits);
    CriticalDampPositionControl(current, target, vel, acc, maxVel, dampDivisor, transition);
}

void __cdecl Detour_CriticalDampAngle(
    int smoothType, float* current, float target, float* vel, float* acc, float maxVel)
{
    InterlockedIncrement(&g_tier17[T17_CriticalDampAngle].hits);
    CriticalDampAngle(smoothType, current, target, vel, acc, maxVel);
}

void __cdecl Detour_CriticalDampAngleControl(
    float* current, float target, float* vel, float* acc, float maxVel, float dampDivisor)
{
    InterlockedIncrement(&g_tier17[T17_CriticalDampAngleControl].hits);
    CriticalDampAngleControl(current, target, vel, acc, maxVel, dampDivisor);
}

float __cdecl Detour_CAMERA_CalcZRotation(const cdc::Vector3* target, const cdc::Vector3* source)
{
    InterlockedIncrement(&g_tier17[T17_CameraCalcZRotation].hits);
    return CAMERA_CalcZRotation(target, source);
}

float __cdecl Detour_CAMERA_AngleDifference(float a, float b)
{
    InterlockedIncrement(&g_tier17[T17_CameraAngleDifference].hits);
    return CAMERA_AngleDifference(a, b);
}

float __cdecl Detour_CAMERA_LimitRotation(Camera* camera, float rotZ, int useSoftRange)
{
    InterlockedIncrement(&g_tier17[T17_CameraLimitRotation].hits);
    return CAMERA_LimitRotation(camera, rotZ, useSoftRange);
}

void __cdecl Detour_CAMERA_CalcPosition(
    cdc::Vector3* outPos, const cdc::Vector3* focusPos, const cdc::Euler* rot, float dist)
{
    InterlockedIncrement(&g_tier17[T17_CameraCalcPosition].hits);
    CAMERA_CalcPosition(outPos, focusPos, rot, dist);
}

// ============================================================================
// Tier 17 hook table (42 verified hooks)
// ============================================================================

Tier17Entry g_tier17[T17_COUNT] = {
    // physicslegacy (9)
    { "PHYSICS_ForceSetWater",                           0x00462270, reinterpret_cast<void*>(&Detour_PHYSICS_ForceSetWater),                           kPrologue_ForceSetWater,            sizeof(kPrologue_ForceSetWater),            {}, 0 },
    { "PHYSICS_SetVelFromZRot",                          0x00462310, reinterpret_cast<void*>(&Detour_PHYSICS_SetVelFromZRot),                          kPrologue_SetVelFromZRot,           sizeof(kPrologue_SetVelFromZRot),           {}, 0 },
    { "PHYSICS_FindVFromAAndD",                          0x00462370, reinterpret_cast<void*>(&Detour_PHYSICS_FindVFromAAndD),                          kPrologue_FindVFromAAndD,           sizeof(kPrologue_FindVFromAAndD),           {}, 0 },
    { "PHYSICS_StopAcceleratingIfCloseToTargetVelocity", 0x004623A0, reinterpret_cast<void*>(&Detour_PHYSICS_StopAcceleratingIfCloseToTargetVelocity), kPrologue_StopAccel,                sizeof(kPrologue_StopAccel),                {}, 0 },
    { "PhysicsMove",                                     0x004624B0, reinterpret_cast<void*>(&Detour_PhysicsMove),                                     kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "PHYSICS_SetVelFromRot",                           0x00462540, reinterpret_cast<void*>(&Detour_PHYSICS_SetVelFromRot),                           kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "PHYSICS_SetVAndAFromRot",                         0x004625E0, reinterpret_cast<void*>(&Detour_PHYSICS_SetVAndAFromRot),                         kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "PhysicsMoveLocalZClamp",                          0x00462750, reinterpret_cast<void*>(&Detour_PhysicsMoveLocalZClamp),                          kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "PhysicsMoveLocalFall",                            0x00462840, reinterpret_cast<void*>(&Detour_PhysicsMoveLocalFall),                            kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    // control (10)
    { "SetFallMaxZSpeed",                                0x005B2DB0, reinterpret_cast<void*>(&Detour_SetFallMaxZSpeed),                                kPrologue_SetFallMaxZSpeed,         sizeof(kPrologue_SetFallMaxZSpeed),         {}, 0 },
    { "SetFallMaxSideSpeed",                             0x005B2DC0, reinterpret_cast<void*>(&Detour_SetFallMaxSideSpeed),                             kPrologue_SetFallMaxSideSpeed,      sizeof(kPrologue_SetFallMaxSideSpeed),      {}, 0 },
    { "SetImpulsePhysics",                               0x005B2DD0, reinterpret_cast<void*>(&Detour_SetImpulsePhysics),                               kPrologue_SetImpulsePhysics,        sizeof(kPrologue_SetImpulsePhysics),        {}, 0 },
    { "InitExternalForces",                              0x005B2E80, reinterpret_cast<void*>(&Detour_InitExternalForces),                              kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "SetExternalForce",                                0x005B2EC0, reinterpret_cast<void*>(&Detour_SetExternalForce),                                kPrologue_SetExternalForce,         sizeof(kPrologue_SetExternalForce),         {}, 0 },
    { "SetPhysics",                                      0x005B2EF0, reinterpret_cast<void*>(&Detour_SetPhysics),                                      kPrologue_SetPhysics,               sizeof(kPrologue_SetPhysics),               {}, 0 },
    { "ResetExternalForces",                             0x005B2F50, reinterpret_cast<void*>(&Detour_ResetExternalForces),                             kPrologue_ResetExternalForces,      sizeof(kPrologue_ResetExternalForces),      {}, 0 },
    { "SetDropPhysics",                                  0x005B3080, reinterpret_cast<void*>(&Detour_SetDropPhysics),                                  kPrologue_SetDropPhysics,           sizeof(kPrologue_SetDropPhysics),           {}, 0 },
    { "PhysicsApplyMomentum",                            0x005B30D0, reinterpret_cast<void*>(&Detour_PhysicsApplyMomentum),                            kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "ProcessPhysics",                                  0x005B3400, reinterpret_cast<void*>(&Detour_ProcessPhysics),                                  kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    // steering (5)
    { "DecodeDirection",                                 0x005B7E60, reinterpret_cast<void*>(&Detour_DecodeDirection),                                 kPrologue_DecodeDirection,          sizeof(kPrologue_DecodeDirection),          {}, 0 },
    { "SteerSwitchMode",                                 0x005B8220, reinterpret_cast<void*>(&Detour_SteerSwitchMode),                                 kPrologue_SteerSwitchMode,          sizeof(kPrologue_SteerSwitchMode),          {}, 0 },
    { "SetAnimRotationAdjustmentMaxSpeed",               0x005B8460, reinterpret_cast<void*>(&Detour_SetAnimRotationAdjustmentMaxSpeed),               kPrologue_SetAnimRotAdjMaxSpeed,    sizeof(kPrologue_SetAnimRotAdjMaxSpeed),    {}, 0 },
    { "SetAnimRotationZDestination",                     0x005B8470, reinterpret_cast<void*>(&Detour_SetAnimRotationZDestination),                     kPrologue_SetAnimRotZDest,          sizeof(kPrologue_SetAnimRotZDest),          {}, 0 },
    { "ProcessMovement",                                 0x005B8D10, reinterpret_cast<void*>(&Detour_ProcessMovement),                                 kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    // camerasupport (18)
    { "CriticalDampValue",                               0x0048C6D0, reinterpret_cast<void*>(&Detour_CriticalDampValue),                               kPrologue_CriticalDampValue,        sizeof(kPrologue_CriticalDampValue),        {}, 0 },
    { "CriticalDampValueControl",                        0x0048C840, reinterpret_cast<void*>(&Detour_CriticalDampValueControl),                        kPrologue_CriticalDampValueControl, sizeof(kPrologue_CriticalDampValueControl), {}, 0 },
    { "CAMERA_CalcRotation",                             0x0048C8D0, reinterpret_cast<void*>(&Detour_CAMERA_CalcRotation),                             kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "CAMERA_SetTarget",                                0x0048C980, reinterpret_cast<void*>(&Detour_CAMERA_SetTarget),                                kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "CAMERA_SetZRotation",                             0x0048CA60, reinterpret_cast<void*>(&Detour_CAMERA_SetZRotation),                             kPrologue_CameraSetZRotation,       sizeof(kPrologue_CameraSetZRotation),       {}, 0 },
    { "CAMERA_SignedAngleDifference",                    0x0048CA90, reinterpret_cast<void*>(&Detour_CAMERA_SignedAngleDifference),                    kPrologue_CameraSignedAngleDiff,    sizeof(kPrologue_CameraSignedAngleDiff),    {}, 0 },
    { "CAMERA_FocusInstanceMoved",                       0x0048CAF0, reinterpret_cast<void*>(&Detour_CAMERA_FocusInstanceMoved),                       kPrologue_CameraFocusInstMoved,     sizeof(kPrologue_CameraFocusInstMoved),     {}, 0 },
    { "CAMERA_AngleMoveTowardf",                         0x0048CB80, reinterpret_cast<void*>(&Detour_CAMERA_AngleMoveTowardf),                         kPrologue_CameraAngleMoveTowardf,   sizeof(kPrologue_CameraAngleMoveTowardf),   {}, 0 },
    { "AngleMoveToward",                                 0x0048CC50, reinterpret_cast<void*>(&Detour_AngleMoveToward),                                 kPrologue_AngleMoveToward,          sizeof(kPrologue_AngleMoveToward),          {}, 0 },
    { "Decouple_AngleMoveToward",                        0x0048CC70, reinterpret_cast<void*>(&Detour_Decouple_AngleMoveToward),                        kPrologue_DecoupleAngleMoveToward,  sizeof(kPrologue_DecoupleAngleMoveToward),  {}, 0 },
    { "CriticalDampPosition",                            0x0048CCC0, reinterpret_cast<void*>(&Detour_CriticalDampPosition),                            kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "CriticalDampPositionControl",                     0x0048D100, reinterpret_cast<void*>(&Detour_CriticalDampPositionControl),                     kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "CriticalDampAngle",                               0x0048D200, reinterpret_cast<void*>(&Detour_CriticalDampAngle),                               kPrologue_CriticalDampAngle,        sizeof(kPrologue_CriticalDampAngle),        {}, 0 },
    { "CriticalDampAngleControl",                        0x0048D2A0, reinterpret_cast<void*>(&Detour_CriticalDampAngleControl),                        kPrologue_CriticalDampAngleControl, sizeof(kPrologue_CriticalDampAngleControl), {}, 0 },
    { "CAMERA_CalcZRotation",                            0x0048D340, reinterpret_cast<void*>(&Detour_CAMERA_CalcZRotation),                            kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
    { "CAMERA_AngleDifference",                          0x0048D380, reinterpret_cast<void*>(&Detour_CAMERA_AngleDifference),                          kPrologue_CameraAngleDifference,    sizeof(kPrologue_CameraAngleDifference),    {}, 0 },
    { "CAMERA_LimitRotation",                            0x0048D410, reinterpret_cast<void*>(&Detour_CAMERA_LimitRotation),                            kPrologue_CameraLimitRotation,      sizeof(kPrologue_CameraLimitRotation),      {}, 0 },
    { "CAMERA_CalcPosition",                             0x0048D580, reinterpret_cast<void*>(&Detour_CAMERA_CalcPosition),                             kPrologue_FrameAlign16,             sizeof(kPrologue_FrameAlign16),             {}, 0 },
};

} // namespace

void HooksTier17_Install()
{
    int installed = 0;
    for (int i = 0; i < T17_COUNT; ++i) {
        Tier17Entry& e = g_tier17[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("Tier 17 Player/Camera/Physics hooks installed: %d/%d active", installed, T17_COUNT);
}

void HooksTier17_Remove()
{
    for (int i = T17_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier17[i].hook);
    }
}

void HooksTier17_LogSummary()
{
    HookLog("--- Tier 17 Player/Camera/Physics Hook Summary ---");
    for (int i = 0; i < T17_COUNT; ++i) {
        HookLog("  %-48s hits=%ld", g_tier17[i].name, static_cast<long>(g_tier17[i].hits));
    }
}
