#ifndef GAME_MULTIBODY_RAGDOLL_RAGDOLL_H
#define GAME_MULTIBODY_RAGDOLL_RAGDOLL_H

#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Body.h"

class MultibodySystem;
struct Joint;
class Ragdoll;

// PDB: RagdollParams (size: 0x2c)
struct RagdollParams {
    SleepProperties m_sleepProps;     // 0x00
    MultibodySystem* m_multibody;     // 0x0c
    float m_inertiaScale;             // 0x10
    float m_restitution;              // 0x14
    float m_linearDamping;            // 0x18
    float m_angularDamping;           // 0x1c
    int m_iterations;                 // 0x20
    unsigned int m_geometryCategory;  // 0x24
    void* m_clientData;               // 0x28

    RagdollParams()
        : m_multibody(nullptr)
        , m_inertiaScale(1.0f)
        , m_restitution(0.0f)
        , m_linearDamping(0.0f)
        , m_angularDamping(0.0f)
        , m_iterations(10)
        , m_geometryCategory(0)
        , m_clientData(nullptr)
    {}
};
static_assert(sizeof(RagdollParams) == 0x2c, "RagdollParams size mismatch");

// PDB: RagdollBone (size: 0xc0)
struct alignas(16) RagdollBone {
    enum JointType : uint32_t {
        NoJointType = 0,
        RevoluteJointType = 1,
        UniversalJointType = 2,
        ShoulderJointType = 3
    };

    cdc::Vector3 m_endPoint1;       // 0x00
    cdc::Vector3 m_endPoint2;       // 0x10
    cdc::Vector3 m_jointPosition;   // 0x20
    cdc::Vector3 m_jointAxis1;      // 0x30
    cdc::Vector3 m_jointAxis2;      // 0x40
    cdc::Vector3 m_linearVelocity;  // 0x50
    cdc::Vector3 m_angularVelocity; // 0x60
    float m_radius;                 // 0x70
    float m_buoyancyFactor;         // 0x74
    float m_mu;                     // 0x78
    int m_parent;                   // 0x7c
    float m_mass;                   // 0x80
    JointType m_jointType;          // 0x84
    float m_coneAngle;              // 0x88
    float m_low1;                   // 0x8c
    float m_high1;                  // 0x90
    float m_low2;                   // 0x94
    float m_high2;                  // 0x98
    float m_jointFriction;          // 0x9c
    void* m_bodyClientData;         // 0xa0
    void* m_geometryClientData;     // 0xa4
    Ragdoll* m_ragdoll;             // 0xa8
    Body* m_body;                   // 0xac
    Joint* m_joint;                 // 0xb0
    uint32_t padB4[3];              // 0xb4..0xbf

    RagdollBone()
        : m_endPoint1(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_endPoint2(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_jointPosition(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_jointAxis1(cdc::Vector3::Make(0.0f, 0.0f, 1.0f))
        , m_jointAxis2(cdc::Vector3::Make(0.0f, 1.0f, 0.0f))
        , m_linearVelocity(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_angularVelocity(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_radius(0.0f)
        , m_buoyancyFactor(0.0f)
        , m_mu(0.5f)
        , m_parent(-1)
        , m_mass(1.0f)
        , m_jointType(NoJointType)
        , m_coneAngle(0.0f)
        , m_low1(0.0f)
        , m_high1(0.0f)
        , m_low2(0.0f)
        , m_high2(0.0f)
        , m_jointFriction(0.0f)
        , m_bodyClientData(nullptr)
        , m_geometryClientData(nullptr)
        , m_ragdoll(nullptr)
        , m_body(nullptr)
        , m_joint(nullptr)
        , padB4{}
    {}
};
static_assert(sizeof(RagdollBone) == 0xc0, "RagdollBone size mismatch");

// PDB: Ragdoll (size: 0xb70)
class alignas(16) Ragdoll {
public:
    static const int MAX_BONES = 15;

    // PDB: 0x0051ee80 (Retail: 0x0051d350)
    Ragdoll();
    // PDB: 0x0051ec50 (Retail: 0x0051d120)
    ~Ragdoll();

    // PDB: 0x0051eca0 (Retail: 0x0051d170)
    void Init(const RagdollParams& params);
    void MultibodyDestroyed();

    // PDB: 0x0051f0e0 (Retail: 0x0051d5b0)
    int AddBone(const RagdollBone& bone);
    int GetNumBones() const { return m_numBones; }

    // PDB: 0x0051ed10 (Retail: 0x0051d1e0)
    RagdollBone* GetBone(int i) { return &m_bones[i]; }
    const RagdollBone* GetBone(int i) const { return &m_bones[i]; }

    // PDB: 0x0051ed20 (Retail: 0x0051d1f0)
    void SetPose(cdc::Vector3* positions, cdc::Quat* rotations);
    void* GetClientData() const { return m_params.m_clientData; }

    // PDB: 0x0051ef00 (Retail: 0x0051d3d0)
    void Explosion(const cdc::Vector3& pos, float radius, float force);
    // PDB: 0x0051ed80 (Retail: 0x0051d250)
    void Impulse(const cdc::Vector3& pos, const cdc::Vector3& impulse, const cdc::Vector3& force, const cdc::Vector3& torque);

    void SetLinearVelocity(const cdc::Vector3& vel);
    void ResetPose();

    RagdollBone m_bones[MAX_BONES]; // 0x000
    RagdollParams m_params;         // 0xb40
    int m_numBones;                 // 0xb6c
};
static_assert(sizeof(Ragdoll) == 0xb70, "Ragdoll size mismatch");

#endif // GAME_MULTIBODY_RAGDOLL_RAGDOLL_H
