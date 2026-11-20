#ifndef GAME_VEHICLESECTION_VEHICLEMOVEMENT_H
#define GAME_VEHICLESECTION_VEHICLEMOVEMENT_H

#include "game/Objects/zipline.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;

namespace VehicleMovementImpl {

// Size: 0x08 bytes (TI: 0x6b7e)
struct ObjectData {
    /* 0x00 */ uint16_t version;
    /* 0x02 */ uint16_t family;
    /* 0x04 */ uint16_t id;
    /* 0x06 */ uint16_t type;
};
static_assert(sizeof(ObjectData) == 0x08, "ObjectData size mismatch");

// Size: 0x0c bytes (TI: 0x6b87)
struct DirectionDefinition {
    /* 0x00 */ const char* name;
    /* 0x04 */ uint32_t* items;
    /* 0x08 */ uint32_t count;
};
static_assert(sizeof(DirectionDefinition) == 0x0c, "DirectionDefinition size mismatch");

// Size: 0x10 bytes (TI: 0x6b6d)
struct SpeedDefinition {
    /* 0x00 */ const char* name;
    /* 0x04 */ uint32_t speed;
    /* 0x08 */ uint32_t* items;
    /* 0x0c */ uint32_t count;
};
static_assert(sizeof(SpeedDefinition) == 0x10, "SpeedDefinition size mismatch");

// Size: 0x18 bytes (TI: 0x6b74)
struct DTPHeader {
    /* 0x00 */ ObjectData data;
    /* 0x08 */ DirectionDefinition* dirDefList;
    /* 0x0c */ uint32_t dirDefCount;
    /* 0x10 */ SpeedDefinition* speedDefList;
    /* 0x14 */ uint32_t speedDefCount;
};
static_assert(sizeof(DTPHeader) == 0x18, "DTPHeader size mismatch");

// Size: 0x14 bytes (TI: 0x6b85)
struct DirectionControlData {
    /* 0x00 */ DirectionDefinition* activeDirControl;
    /* 0x04 */ float dirControlCount;
    /* 0x08 */ int dirWarningIndex;
    /* 0x0c */ int angle;
    /* 0x10 */ bool handled;
    /* 0x11 */ uint8_t pad11[3];
};
static_assert(sizeof(DirectionControlData) == 0x14, "DirectionControlData size mismatch");

// Size: 0x10 bytes (TI: 0x6b76)
struct SpeedControlData {
    /* 0x00 */ SpeedDefinition* activeSpeedControl;
    /* 0x04 */ float speedControlCount;
    /* 0x08 */ int speedWarningIndex;
    /* 0x0c */ bool handled;
    /* 0x0d */ uint8_t pad0d[3];
};
static_assert(sizeof(SpeedControlData) == 0x10, "SpeedControlData size mismatch");

// Size: 0x40 bytes (TI: 0x6b58)
struct VehicleMovementData {
    /* 0x00 */ DirectionControlData directionControl;
    /* 0x14 */ SpeedControlData speedControl;
    /* 0x24 */ float direction;
    /* 0x28 */ float angle;
    /* 0x2c */ float progressInterpDelta;
    /* 0x30 */ float progressCurrent;
    /* 0x34 */ float progressTarget;
    /* 0x38 */ float progressCount;
    /* 0x3c */ float progressFurthestY;
};
static_assert(sizeof(VehicleMovementData) == 0x40, "VehicleMovementData size mismatch");

// Size: 0x54 bytes (TI: 0x6be5)
struct VehicleMovementState {
    /* 0x00 */ ObjState state;
};
static_assert(sizeof(VehicleMovementState) == 0x54, "VehicleMovementState size mismatch");

// Size: 0x3c bytes (TI: 0x6bfa)
struct VehicleMovementSaveData {
    /* 0x00 */ int dirControlIndex;
    /* 0x04 */ float dirControlCount;
    /* 0x08 */ int dirWarningIndex;
    /* 0x0c */ int dirAngle;
    /* 0x10 */ bool dirHandled;
    /* 0x11 */ uint8_t pad11[3];
    /* 0x14 */ int speedControlIndex;
    /* 0x18 */ float speedControlCount;
    /* 0x1c */ int speedWarningIndex;
    /* 0x20 */ bool speedHandled;
    /* 0x21 */ uint8_t pad21[3];
    /* 0x24 */ float direction;
    /* 0x28 */ float angle;
    /* 0x2c */ float progressInterpDelta;
    /* 0x30 */ float progressCurrent;
    /* 0x34 */ float progressTarget;
    /* 0x38 */ float progressCount;
};
static_assert(sizeof(VehicleMovementSaveData) == 0x3c, "VehicleMovementSaveData size mismatch");

} // namespace VehicleMovementImpl

// Size: 0x01 bytes (TI: 0x6bb5)
class VehicleMovement {
public:
    // 0x005d7340 (PDB: 0x005d9e60 / ?Init@VehicleMovement@@SAXPAUInstance@@PAUGameTracker@@@Z)
    static void Init(Instance* instance, GameTracker* gameTracker);

    // 0x005d7470 (PDB: 0x005d9f90 / ?Process@VehicleMovement@@SAXPAUInstance@@PAUGameTracker@@@Z)
    static void Process(Instance* instance, GameTracker* gameTracker);

    // 0x005d6b60 (PDB: 0x005d9680 / ?Query@VehicleMovement@@SAIPAUInstance@@I@Z)
    static unsigned int Query(Instance* instance, unsigned int query);
};

// 0x005d7150 (PDB: 0x005d9c70 / ?VEHMOVEMENT_SetLevelProgress@@YAXHH@Z)
void VEHMOVEMENT_SetLevelProgress(int target, int duration);

// 0x005d7180 (PDB: 0x005d9ca0 / ?VEHMOVEMENT_AddLevelProgress@@YAXHH@Z)
void VEHMOVEMENT_AddLevelProgress(int delta, int duration);

// 0x005d71b0 (PDB: 0x005d9cd0 / ?VEHMOVEMENT_SetActiveDirectionControl@@YAXPBD@Z)
void VEHMOVEMENT_SetActiveDirectionControl(const char* name);

// 0x005d71c0 (PDB: 0x005d9ce0 / ?VEHMOVEMENT_SetReverseAngle@@YAXH@Z)
void VEHMOVEMENT_SetReverseAngle(int angle);

// 0x005d71d0 (PDB: 0x005d9cf0 / ?VEHMOVEMENT_SetDirectionHandled@@YAXXZ)
void VEHMOVEMENT_SetDirectionHandled();

// 0x005d71e0 (PDB: 0x005d9d00 / ?VEHMOVEMENT_IsDirectionForward@@YA_NXZ)
bool VEHMOVEMENT_IsDirectionForward();

// 0x005d7230 (PDB: 0x005d9d50 / ?VEHMOVEMENT_GetDirectionLevel@@YAHXZ)
int VEHMOVEMENT_GetDirectionLevel();

// 0x005d7250 (PDB: 0x005d9d70 / ?VEHMOVEMENT_SetActiveSpeedControl@@YAXPBD@Z)
void VEHMOVEMENT_SetActiveSpeedControl(const char* name);

// 0x005d7260 (PDB: 0x005d9d80 / ?VEHMOVEMENT_SetSpeedHandled@@YAXXZ)
void VEHMOVEMENT_SetSpeedHandled();

// 0x005d7270 (PDB: 0x005d9d90 / ?VEHMOVEMENT_GetSpeedLevel@@YAHXZ)
int VEHMOVEMENT_GetSpeedLevel();

// 0x005d7290 (PDB: 0x005d9db0 / ?VEHMOVEMENT_EnterVehicleMode@@YAXXZ)
void VEHMOVEMENT_EnterVehicleMode();

// 0x005d72b0 (PDB: 0x005d9dd0 / ?VEHMOVEMENT_ExitVehicleMode@@YAXXZ)
void VEHMOVEMENT_ExitVehicleMode();

// 0x005d72d0 (PDB: 0x005d9df0 / ?VEHMOVEMENT_IsVehicleModeEnabled@@YA_NXZ)
bool VEHMOVEMENT_IsVehicleModeEnabled();

// 0x005d72e0 (PDB: 0x005d9e00 / ?VEHMOVEMENT_GetRelativeSpeed@@YAHXZ)
int VEHMOVEMENT_GetRelativeSpeed();

// 0x005d7310 (PDB: 0x005d9e30 / ?VEHMOVEMENT_SetRelativeSpeed@@YAXH@Z)
void VEHMOVEMENT_SetRelativeSpeed(int speed);

#endif // GAME_VEHICLESECTION_VEHICLEMOVEMENT_H
