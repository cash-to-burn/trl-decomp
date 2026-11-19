#ifndef GAME_MULTIBODY_VEHICLE_VEHICLE_H
#define GAME_MULTIBODY_VEHICLE_VEHICLE_H

#include <cstddef>
#include "cdc/runtime/cdcMath/Math.h"

class Body;
class Geometry;
class Joint;
struct IndexedFace;
class Mesh;
struct MultibodySystem;

// PDB: WheelParams (size: 0x1c, TI: 0x6ba6)
struct WheelParams {
    enum {
        STEER = 1,
        FRONT = 2,
    };

    float springLength;      // 0x00
    float muForward;         // 0x04
    float muLateral;         // 0x08
    float muBrake;           // 0x0c
    float torqueFraction;    // 0x10
    float suspensionFactor;  // 0x14
    unsigned int flags;      // 0x18
};
static_assert(sizeof(WheelParams) == 0x1c, "WheelParams size mismatch");

// PDB: Wheel (size: 0x80, TI: 0x6bf8)
struct alignas(16) Wheel {
    cdc::Vector3 anchor;    // 0x00
    cdc::Quat q;            // 0x10
    cdc::Vector3 point;     // 0x20
    cdc::Vector3 normal;    // 0x30
    Joint* joint;           // 0x40
    Body* floor;            // 0x44
    IndexedFace* face;      // 0x48
    Mesh* mesh;             // 0x4c
    float initialLength;    // 0x50
    float radius;           // 0x54
    float spinAngle;        // 0x58
    float spinSpeed;        // 0x5c
    float length;           // 0x60
    float suspensionForce;  // 0x64
    float suspensionSpeed;  // 0x68
    float forwardSpeed;     // 0x6c
    float slideSpeed;       // 0x70
    float brakeRamp;        // 0x74
    bool contact;           // 0x78

    Wheel() {}
};
static_assert(sizeof(Wheel) == 0x80, "Wheel size mismatch");

// PDB: VehicleParams (size: 0x98, TI: 0x6b8b)
struct VehicleParams {
    enum {
        MAX_GEARS = 6,
    };

    float gears[MAX_GEARS];       // 0x00
    int numGears;                 // 0x18
    float maxMPH;                 // 0x1c
    float maxReverseMPH;          // 0x20
    float idleMPH;                // 0x24
    float idleDelay;              // 0x28
    float rpmLow;                 // 0x2c
    float rpmMid;                 // 0x30
    float rpmHigh;                // 0x34
    float torqueLow;              // 0x38
    float torqueMid;              // 0x3c
    float torqueHigh;             // 0x40
    float downShiftRPM;           // 0x44
    float upShiftRPM;             // 0x48
    float maxSteeringAngle;       // 0x4c
    float reducedSteeringAngle;   // 0x50
    float steeringRate;           // 0x54
    float steeringFraction;       // 0x58
    float suspensionFrequency;    // 0x5c
    float suspensionDampingRatio; // 0x60
    float dragCoefficient;        // 0x64
    float liftCoefficient;        // 0x68
    float frictionOffset;         // 0x6c
    float pingPongFactor;         // 0x70
    float brakeRampUpTime;        // 0x74
    float slopeSlide;             // 0x78
    float maxTiltAngle;           // 0x7c
    float airSteerTorque;         // 0x80
    float airSteerForce;          // 0x84
    float bikeLeanAngle;          // 0x88
    float bikeLeanTorque;         // 0x8c
    float bikeLeanFraction;       // 0x90
    float bikeReverseTorque;      // 0x94
};
static_assert(sizeof(VehicleParams) == 0x98, "VehicleParams size mismatch");

// PDB: Vehicle (size: 0x2b0, TI: 0x6be2)
class alignas(16) Vehicle {
public:
    enum {
        MAX_WHEELS = 4,
    };

    enum State {
        Unmounted = 0,
        Dead = 1,
        Reversing = 2,
        Idle = 3,
        Coasting = 4,
        Braking = 5,
        Accelerating = 6,
    };

    // 0x0051dc00..0x0051dd94 (PDB: 0x0051f6d0 / ??0Vehicle@@QAE@PAVMultibodySystem@@PBUVehicleParams@@PAVBody@@ABVVector3@cdc@@3@Z)
    Vehicle(
        MultibodySystem* multibody,
        const VehicleParams* params,
        Body* chassis,
        const cdc::Vector3& localUp,
        const cdc::Vector3& localForward);

    // [vft+0x0] 0x0051ddb0 (PDB: 0x0051f8e0 / ??1Vehicle@@UAE@XZ)
    virtual ~Vehicle();

    // [vft+0x4] 0x0051e8f0 (PDB: 0x00520420 / ?Process@Vehicle@@UAEXMM_N0@Z)
    virtual void Process(float timeStep, float steer, bool throttle, bool reverse);

    // [vft+0x8] 0x0051de80 (PDB: 0x0051f9b0 / ?Die@Vehicle@@UAEXXZ)
    virtual void Die();

    // [vft+0xc] 0x0051dda0 (PDB: 0x0051f8d0 / ?OverrideReverseTorque@Vehicle@@MAEMM@Z)
    virtual float OverrideReverseTorque(float torque);

    // 0x0051e130 (PDB: 0x0051fc60 / ?AddWheel@Vehicle@@QAEXPBUWheelParams@@ABVVector3@cdc@@MM@Z)
    void AddWheel(const WheelParams* params, const cdc::Vector3& anchor, float initialLength, float radius);

    // 0x0051de10 (PDB: 0x0051f940 / ?SetNearGeometryCallback@Vehicle@@QAEXP6A_NPAVGeometry@@PAX@Z1@Z)
    void SetNearGeometryCallback(bool (*cb)(Geometry*, void*), void* data);

    // 0x0051de30 (PDB: 0x0051f960 / ?SetNearMeshCallback@Vehicle@@QAEXP6A_NPAVMesh@@PAX@Z1F@Z)
    void SetNearMeshCallback(bool (*cb)(Mesh*, void*), void* data, short faceFlags);

    int GetNumWheels() const { return m_numWheels; }
    Wheel* GetWheel(int index) { return &m_wheels[index]; }
    const WheelParams* GetWheelParams(int index) const { return m_wheelParams[index]; }

    // 0x0051de60 (PDB: 0x0051f990 / ?Mount@Vehicle@@QAEXXZ)
    void Mount();

    // 0x0051de70 (PDB: 0x0051f9a0 / ?Dismount@Vehicle@@QAEXXZ)
    void Dismount();

    float GetMPH() const { return m_mph; }
    float GetRelativeMPH() const { return m_relativeMPH; }
    float GetRPM() const { return m_engineRPM; }

    // 0x0051f390 (PDB: 0x00520ec0 / ?GetBrakeStrength@Vehicle@@QBEMXZ)
    float GetBrakeStrength() const;

    int GetGear() const { return m_gear; }
    State GetState() const { return m_state; }
    float GetSteeringAngle() const { return m_steer; }
    float GetMaxSteeringAngle() const { return m_maxSteer; }

protected:
    // 0x0051e240 (PDB: 0x0051fd70 / ?ComputeMPH@Vehicle@@IAEXXZ)
    void ComputeMPH();

    // 0x0051e390 (PDB: 0x0051fec0 / ?UpdateState@Vehicle@@IAEX_N0@Z)
    void UpdateState(bool throttle, bool reverse);

    // 0x0051dfa0 (PDB: 0x0051fad0 / ?ComputeTransmissionRatio@Vehicle@@IBEMXZ)
    float ComputeTransmissionRatio() const;

    // 0x0051def0 (PDB: 0x0051fa20 / ?ComputeDragForce@Vehicle@@IBE?AVVector3@cdc@@XZ)
    cdc::Vector3 ComputeDragForce() const;

    // 0x0051e620 (PDB: 0x00520150 / ?ComputeDriveTorque@Vehicle@@IAEMABVVector3@cdc@@@Z)
    float ComputeDriveTorque(const cdc::Vector3& forward);

    cdc::Vector3 m_localUp;                 // 0x010
    cdc::Vector3 m_localForward;            // 0x020
    cdc::Vector3 m_localRight;              // 0x030
    MultibodySystem* m_multibody;           // 0x040
    Body* m_chassis;                        // 0x044
    const VehicleParams* m_params;          // 0x048
    float m_frontalArea;                    // 0x04c
    Joint* m_conicalJoint;                  // 0x050
    const WheelParams* m_wheelParams[MAX_WHEELS]; // 0x054
    Wheel m_wheels[MAX_WHEELS];             // 0x070
    int m_numWheels;                        // 0x270
    float m_steer;                          // 0x274
    float m_maxSteer;                       // 0x278
    int m_gear;                             // 0x27c
    float m_engineRPM;                      // 0x280
    float m_relativeMPH;                    // 0x284
    float m_mph;                            // 0x288
    State m_state;                          // 0x28c
    bool (*m_nearGeomCB)(Geometry*, void*); // 0x290
    void* m_nearGeomData;                   // 0x294
    bool (*m_nearMeshCB)(Mesh*, void*);     // 0x298
    void* m_nearMeshData;                   // 0x29c
    short m_faceFlags;                      // 0x2a0
    unsigned char m_pad2a2[14];             // 0x2a2..0x2af (MSVC alignas(16) tail padding)
};
static_assert(sizeof(Vehicle) == 0x2b0, "Vehicle size mismatch");

// PDB: Bike (size: 0x2c0, TI: 0x950d)
class alignas(16) Bike : public Vehicle {
public:
    // 0x0051e080 (PDB: 0x0051fbb0 / ??0Bike@@QAE@PAVMultibodySystem@@PBUVehicleParams@@PAVBody@@ABVVector3@cdc@@3@Z)
    Bike(
        MultibodySystem* multibody,
        const VehicleParams* params,
        Body* chassis,
        const cdc::Vector3& localUp,
        const cdc::Vector3& localForward);

    // 0x0051e5e0 (PDB: 0x00520110)
    virtual ~Bike();

    // 0x0051f480 (PDB: 0x00520fb0 / ?Process@Bike@@UAEXMM_N0@Z)
    virtual void Process(float timeStep, float steer, bool throttle, bool reverse) override;

    // 0x0051e0e0 (PDB: 0x0051fc10 / ?Die@Bike@@UAEXXZ)
    virtual void Die() override;

protected:
    // 0x0051e0c0 (PDB: 0x0051fbf0 / ?OverrideReverseTorque@Bike@@MAEMM@Z)
    virtual float OverrideReverseTorque(float torque) override;

    Joint* m_leanJoint; // 0x2b0
};
static_assert(sizeof(Bike) == 0x2c0, "Bike size mismatch");

#endif // GAME_MULTIBODY_VEHICLE_VEHICLE_H
