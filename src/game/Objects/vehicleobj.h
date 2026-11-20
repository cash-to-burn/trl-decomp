#ifndef GAME_OBJECTS_VEHICLEOBJ_H
#define GAME_OBJECTS_VEHICLEOBJ_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/vehicle/Vehicle.h"
#include "game/Objects/zipline.h"
#include "game/Physics/MultibodyClient.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

class Body;
struct GameTracker;
class Geometry;
class Joint;
struct LayeredSound;
class Mesh;
struct Message;
struct RigidBodyProp;
class VehicleSound;

// PDB: VehicleType (TI: 0x87aa)
enum VehicleType {
    DefaultVehicleType  = 0,
    BikeVehicleType     = 1,
    ForkliftVehicleType = 2,
};

// PDB: VehicleObjState (TI: 0x94f7)
enum VehicleObjState {
    VehicleObjState_Dead         = 0,
    VehicleObjState_Mount        = 1,
    VehicleObjState_Dismount     = 2,
    VehicleObjState_Unmounted    = 3,
    VehicleObjState_Idle         = 4,
    VehicleObjState_Coasting     = 5,
    VehicleObjState_Accelerating = 6,
    VehicleObjState_Driving      = 7,
    VehicleObjState_Reversing    = 8,
    VehicleObjState_Braking      = 9,
    VehicleObjState_PuppetMode   = 10,
};

// PDB: WheelProp (TI: 0x6ba9, size: 0x20)
struct WheelProp {
    /* 0x00 */ WheelParams params;
    /* 0x1c */ uint8_t boneId;
    /* 0x1d */ uint8_t sphereRank;
    /* 0x1e */ uint8_t hardPointMarkerId;
    /* 0x1f */ uint8_t pad1f;
};
static_assert(sizeof(WheelProp) == 0x20, "WheelProp size mismatch");

// PDB: EngagementProp (TI: 0x6c3a, size: 0x1c)
struct EngagementProp {
    /* 0x00 */ float xyDistance;
    /* 0x04 */ float zMinDelta;
    /* 0x08 */ float zMaxDelta;
    /* 0x0c */ float yCone;
    /* 0x10 */ uint8_t coneAlignment;
    /* 0x11 */ uint8_t autoAlignment;
    /* 0x12 */ int16_t alignmentDistance;
    /* 0x14 */ float extraZ;
    /* 0x18 */ uint8_t interpFrames;
    /* 0x19 */ uint8_t pad19[3];
};
static_assert(sizeof(EngagementProp) == 0x1c, "EngagementProp size mismatch");

// PDB: VehicleObjProp (TI: 0x6c06, size: 0x8c)
struct VehicleObjProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ unsigned int vehicleType;
    /* 0x0c */ RigidBodyProp* rigidBodyProp;
    /* 0x10 */ VehicleParams* vehicleParams;
    /* 0x14 */ WheelProp* wheelProps[4];
    /* 0x24 */ float damageFactor;
    /* 0x28 */ float damageMinMPH;
    /* 0x2c */ float crashMPH;
    /* 0x30 */ float crashRestitution;
    /* 0x34 */ float crashVerticalImpulse;
    /* 0x38 */ float landingTrigger;
    /* 0x3c */ float steeringTrigger;
    /* 0x40 */ uint8_t bikeSteeringBone;
    /* 0x41 */ uint8_t bikeFrontSuspensionBone;
    /* 0x42 */ uint8_t bikeRearSuspensionBone;
    /* 0x43 */ uint8_t forkliftBone;
    /* 0x44 */ uint8_t forkliftLeftLeverBone;
    /* 0x45 */ uint8_t forkliftRightLeverBone;
    /* 0x46 */ uint8_t forkliftRoofLightBone;
    /* 0x47 */ uint8_t pad47;
    /* 0x48 */ float forkliftUpperLimit;
    /* 0x4c */ float forkliftMotorForce;
    /* 0x50 */ uint8_t leftHandMarker;
    /* 0x51 */ uint8_t rightHandMarker;
    /* 0x52 */ uint16_t playerIdleAnimBlend;
    /* 0x54 */ uint16_t playerDriveAnimBlend;
    /* 0x56 */ uint16_t playerDriveToIdleAnimBlend;
    /* 0x58 */ uint16_t playerIdleToDriveAnimBlend;
    /* 0x5a */ uint16_t playerReverseAnimBlend;
    /* 0x5c */ uint16_t playerCollideAnimBlend;
    /* 0x5e */ uint16_t playerMountAnimBlend;
    /* 0x60 */ uint16_t playerDismountAnimBlend;
    /* 0x62 */ uint8_t vehicleMountAnim;
    /* 0x63 */ uint8_t vehicleDismountAnim;
    /* 0x64 */ uint8_t vehicleUnmountedAnim;
    /* 0x65 */ uint8_t vehicleReverseAnim;
    /* 0x66 */ uint8_t vehicleIdleAnim;
    /* 0x67 */ uint8_t vehicleCoastAnim;
    /* 0x68 */ uint8_t vehicleBrakeAnim;
    /* 0x69 */ uint8_t vehicleAccelerateAnim;
    /* 0x6a */ uint8_t vehicleDriveAnim;
    /* 0x6b */ uint8_t pad6b;
    /* 0x6c */ LayeredSound* soundDrive;
    /* 0x70 */ EngagementProp engage;
};
static_assert(sizeof(VehicleObjProp) == 0x8c, "VehicleObjProp size mismatch");
static_assert(offsetof(VehicleObjProp, soundDrive) == 0x6c, "VehicleObjProp::soundDrive offset mismatch");
static_assert(offsetof(VehicleObjProp, engage) == 0x70, "VehicleObjProp::engage offset mismatch");

// PDB: VehicleObjData (TI: 0x6c3f, size: 0x84)
struct VehicleObjData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ Vehicle* vehicle;
    /* 0x58 */ Body* auxBody;
    /* 0x5c */ Joint* auxJoint;
    /* 0x60 */ VehicleSound* sound;
    /* 0x64 */ float jointPos;
    /* 0x68 */ float lightAngle;
    /* 0x6c */ float steeringAngle;
    /* 0x70 */ bool mounted;
    /* 0x71 */ bool locked;
    /* 0x72 */ uint8_t engagementDir;
    /* 0x73 */ uint8_t vehicleState;
    /* 0x74 */ uint8_t wheelContactBits;
    /* 0x75 */ uint8_t pad75[3];
    /* 0x78 */ _WasHitData wasHitData;
};
static_assert(sizeof(VehicleObjData) == 0x84, "VehicleObjData size mismatch");
static_assert(offsetof(VehicleObjData, vehicle) == 0x54, "VehicleObjData::vehicle offset mismatch");
static_assert(offsetof(VehicleObjData, vehicleState) == 0x73, "VehicleObjData::vehicleState offset mismatch");
static_assert(offsetof(VehicleObjData, wasHitData) == 0x78, "VehicleObjData::wasHitData offset mismatch");

// PDB: VehicleSoundReport (TI: 0x73d2, size: 0x30)
struct alignas(16) VehicleSoundReport {
    /* 0x00 */ float airSpeed;
    /* 0x04 */ float groundSpeed;
    /* 0x08 */ float engineRPM;
    /* 0x0c */ float brake;
    /* 0x10 */ float suspension;
    /* 0x14 */ int material;
    /* 0x18 */ uint32_t pad18[2];
    /* 0x20 */ cdc::Vector position;
};
static_assert(sizeof(VehicleSoundReport) == 0x30, "VehicleSoundReport size mismatch");
static_assert(offsetof(VehicleSoundReport, position) == 0x20, "VehicleSoundReport::position offset mismatch");

// 0x00547320 (PDB: 0x00549320 / ?VEHICLEOBJ_NearBodyCallback@@YA_NPAVMesh@@PAVGeometry@@1@Z)
bool VEHICLEOBJ_NearBodyCallback(Mesh* mesh, Geometry* g1, Geometry* g2);

// 0x005473c0 (PDB: 0x005493c0 / ?VEHICLEOBJ_NearPlayerCallback@@YA_NPAVMesh@@PAVGeometry@@1@Z)
bool VEHICLEOBJ_NearPlayerCallback(Mesh* mesh, Geometry* g1, Geometry* g2);

// 0x00547460 (PDB: 0x00549460 / ?VEHICLEOBJ_NearEnemyCallback@@YA_NPAVMesh@@PAVGeometry@@1@Z)
bool VEHICLEOBJ_NearEnemyCallback(Mesh* mesh, Geometry* g1, Geometry* g2);

// 0x005474e0 (PDB: 0x005494e0 / ?VEHICLEOBJ_LineProbeGeometryCulling@@YA_NPAVGeometry@@PAX@Z)
bool VEHICLEOBJ_LineProbeGeometryCulling(Geometry* geometry, void* data);

// 0x00547560 (PDB: 0x00549560 / ?VEHICLEOBJ_LineProbeMeshCulling@@YA_NPAVMesh@@PAX@Z)
bool VEHICLEOBJ_LineProbeMeshCulling(Mesh* mesh, void* data);

// 0x005478e0 (PDB: 0x005498e0 / ?VEHICLEOBJ_Query@@YAIPAUInstance@@I@Z)
unsigned int VEHICLEOBJ_Query(Instance* instance, unsigned int query);

// 0x00548760 (PDB: 0x0054a760 / ?VEHICLEOBJ_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void VEHICLEOBJ_Process(Instance* instance, GameTracker* gameTracker);

// 0x00549a70 (PDB: 0x0054ba70 / ?VEHICLEOBJ_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void VEHICLEOBJ_Init(Instance* instance, GameTracker* gameTracker);

// 0x00549c30 (PDB: 0x0054bc30 / ?VEHICLEOBJ_AdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void VEHICLEOBJ_AdditionalCollide(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_VEHICLEOBJ_H
