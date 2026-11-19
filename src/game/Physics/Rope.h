#ifndef GAME_PHYSICS_ROPE_H
#define GAME_PHYSICS_ROPE_H

#include <cstddef>
#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/particle/ParticleString.h"
#include "game/Physics/MultibodyClient.h"

class Body;
class Geometry;
struct Instance;
class Joint;
struct LayeredSound;
struct Object;

// PDB: RopeRenderParameters (size: 0x14, TI: 0x6f66)
struct RopeRenderParameters {
    float renderWidth;              // 0x00
    float renderLengthPerV;         // 0x04
    float renderUWidth;             // 0x08
    unsigned int renderColor;       // 0x0c
    signed char renderModel;        // 0x10
    signed char renderTextureMain;  // 0x11
    signed char renderTextureTop;   // 0x12
    signed char renderTextureBottom;// 0x13
};
static_assert(sizeof(RopeRenderParameters) == 0x14, "RopeRenderParameters size mismatch");

// PDB: RopeParameters (size: 0x80, TI: 0x8fa9)
struct alignas(16) RopeParameters {
    cdc::Vector3 anchor1;               // 0x00
    cdc::Vector3 anchor2;               // 0x10
    float gravity;                      // 0x20
    float damping;                      // 0x24
    float dampingRampStart;             // 0x28
    float dampingRampEnd;               // 0x2c
    float lateralDamping;               // 0x30
    float minClimbOffset;               // 0x34
    float maxClimbOffset;               // 0x38
    float linearDensity;                // 0x3c
    float windVelocity;                 // 0x40
    float softness;                     // 0x44
    Body* body1;                        // 0x48
    Body* body2;                        // 0x4c
    bool ground1;                       // 0x50
    bool ground2;                       // 0x51
    uint16_t pad052;                    // 0x52
    Object* object;                     // 0x54
    void* introRenderParams;            // 0x58
    void* objectRenderParams;           // 0x5c
    int ropeCameraDTPID;                // 0x60
    bool ropeCameraOverridesMovement;   // 0x64
    uint8_t pad065[3];                  // 0x65..0x67
    LayeredSound* sound;                // 0x68
    float soundInputMin;                // 0x6c
    float soundInputMax;                // 0x70
    uint32_t pad074[3];                 // 0x74..0x7f

    RopeParameters() = default;
};
static_assert(offsetof(RopeParameters, gravity) == 0x20, "RopeParameters::gravity offset mismatch");
static_assert(offsetof(RopeParameters, body1) == 0x48, "RopeParameters::body1 offset mismatch");
static_assert(offsetof(RopeParameters, ground1) == 0x50, "RopeParameters::ground1 offset mismatch");
static_assert(offsetof(RopeParameters, object) == 0x54, "RopeParameters::object offset mismatch");
static_assert(offsetof(RopeParameters, sound) == 0x68, "RopeParameters::sound offset mismatch");
static_assert(offsetof(RopeParameters, soundInputMax) == 0x70, "RopeParameters::soundInputMax offset mismatch");
static_assert(sizeof(RopeParameters) == 0x80, "RopeParameters size mismatch");

// PDB: Climber (size: 0x60, TI: 0x8d6f)
struct alignas(16) Climber {
    cdc::Vector3 initialVelocity;   // 0x00
    Instance* instance;             // 0x10
    uint32_t pad014[3];             // 0x14..0x1f
    cdc::Vector3 localAnchorPoint;  // 0x20
    cdc::Vector3 width;             // 0x30
    float mass;                     // 0x40
    float length;                   // 0x44
    float pumpLiftSpeed;            // 0x48
    float pumpLiftAcc;              // 0x4c
    float pumpDropSpeed;            // 0x50
    float pumpDropAcc;              // 0x54
    uint32_t pad058[2];             // 0x58..0x5f

    Climber() = default;
};
static_assert(offsetof(Climber, instance) == 0x10, "Climber::instance offset mismatch");
static_assert(offsetof(Climber, localAnchorPoint) == 0x20, "Climber::localAnchorPoint offset mismatch");
static_assert(offsetof(Climber, mass) == 0x40, "Climber::mass offset mismatch");
static_assert(offsetof(Climber, pumpDropAcc) == 0x54, "Climber::pumpDropAcc offset mismatch");
static_assert(sizeof(Climber) == 0x60, "Climber size mismatch");

// PDB: Rope (size: 0x27e0, TI: 0x8e05)
class alignas(16) Rope {
public:
    enum {
        ANCHOR_UNKNOWN = 0,
        ANCHOR_GROUND  = 1,
        ANCHOR_BODY    = 2,
        ANCHOR_AIR     = 3
    };

    // 0x00556ac0 (PDB: 0x00558bb0 / ??0Rope@@QAE@XZ)
    Rope();

    // 0x00556b50 (PDB: 0x00558c40 / ??1Rope@@QAE@XZ)
    ~Rope();

    // 0x00557470 (PDB: 0x00559560 / ?Init@Rope@@QAE_NABURopeParameters@@@Z)
    bool Init(const RopeParameters& params);

    const RopeParameters& GetRopeParameters() const { return m_params; }

    // 0x00556d90 (PDB: 0x00558e80 / ?AddCollisionPlane@Rope@@QAEXABVVector3@cdc@@M@Z)
    void AddCollisionPlane(const cdc::Vector3& normal, float offset);

    // 0x00557c90 (PDB: 0x00559d80 / ?AttachClimber@Rope@@QAE_NABUClimber@@@Z)
    bool AttachClimber(const Climber& climber);

    // 0x00556f80 (PDB: 0x00559070 / ?DetachClimber@Rope@@QAEXXZ)
    void DetachClimber();

    bool IsClimberAttached(const Instance* inst = nullptr) const
    {
        return inst ? (m_climber.instance == inst) : (m_climber.instance != nullptr);
    }

    const Body* GetClimberBody() const { return m_climberBody; }
    float GetClimberAngle() const { return m_climberAngle; }

    // ?GetClimberLinearVelocity@Rope@@QBE?AVVector3@cdc@@XZ
    cdc::Vector3 GetClimberLinearVelocity() const;

    // 0x00557c00 (PDB: 0x00559cf0 / ?GetClimberHeadingSpeed@Rope@@QBEMXZ)
    float GetClimberHeadingSpeed() const;

    // 0x00557030 (PDB: 0x00559120 / ?BeginPump@Rope@@QAEXXZ)
    void BeginPump();

    // 0x00557050 (PDB: 0x00559140 / ?EndPump@Rope@@QAEXXZ)
    void EndPump();

    // 0x00557060 (PDB: 0x00559150 / ?Climb@Rope@@QAEXM@Z)
    void Climb(float speed);

    // 0x00557070 (PDB: 0x00559160 / ?Rotate@Rope@@QAEXM@Z)
    void Rotate(float speed);

    // 0x00558700 (PDB: 0x0055a7f0 / ?Process@Rope@@QAE_NXZ)
    bool Process();

    // 0x00557080 (PDB: 0x00559170 / ?Perturb@Rope@@QAEXM@Z)
    void Perturb(float magnitude);

    void Wind(const cdc::Vector3& wind);

    // 0x00557090 (PDB: 0x00559180 / ?Kick@Rope@@QAEXABVVector3@cdc@@M0@Z)
    void Kick(const cdc::Vector3& position, float radius, const cdc::Vector3& impulse);

    // 0x005570a0 (PDB: 0x00559190 / ?Draw@Rope@@QAEXXZ)
    void Draw();

    // 0x00557a00 (PDB: 0x00559af0 / ?DisconnectAnchor1@Rope@@QAEXXZ)
    void DisconnectAnchor1();

    // 0x00557b00 (PDB: 0x00559bf0 / ?DisconnectAnchor2@Rope@@QAEXXZ)
    void DisconnectAnchor2();

    // 0x005569d0 (PDB: 0x00558ac0 / ?GetEndPoint1@Rope@@QBE?AVVector3@cdc@@XZ)
    cdc::Vector3 GetEndPoint1() const;

    // 0x00556a40 (PDB: 0x00558b30 / ?GetEndPoint2@Rope@@QBE?AVVector3@cdc@@XZ)
    cdc::Vector3 GetEndPoint2() const;

    cdc::Vector3 GetBottomPoint() const;

    // 0x00557330 (PDB: 0x00559420 / ?GetMarkupEndPoints@Rope@@QBEXPAVVector3@cdc@@0@Z)
    void GetMarkupEndPoints(cdc::Vector3* outP1, cdc::Vector3* outP2) const;

    // 0x005579c0 (PDB: 0x00559ab0 / ?Relocate@Rope@@QAEXABVVector3@cdc@@@Z)
    void Relocate(const cdc::Vector3& offset);

    float GetLength() const { return m_ropeLength; }

    void RopeJointDestroyed();

    // 0x005571e0 (PDB: 0x005592d0 / ?SetGrappler@Rope@@QAEXPAUInstance@@@Z)
    void SetGrappler(Instance* inst);

    // 0x00557200 (PDB: 0x005592f0 / ?GetDistanceFromTop@Rope@@QBEMXZ)
    float GetDistanceFromTop() const;

    // 0x00556da0 (PDB: 0x00558e90 / ?GetRopeGeometry@Rope@@QBEXPAVVector3@cdc@@00PAMPA_N@Z)
    void GetRopeGeometry(
        cdc::Vector3* p1,
        cdc::Vector3* p2,
        cdc::Vector3* axis,
        float* length,
        bool* reversed) const;

    const cdc::Vector3& GetClimberPosition() const { return m_newClimberPosition; }
    const cdc::Euler& GetClimberRotation() const { return m_newClimberRotation; }
    ParticleString* GetParticleString() { return &m_particleString; }
    void ApplyDamping(bool enable) { m_applyDamping = enable; }
    void SetGravityMultiplier(float mult) { m_gravityMultiplier = mult; }
    float GetGravityMultiplier() const { return m_gravityMultiplier; }

private:
    // 0x00556c70 (PDB: 0x00558d60 / ?Clear@Rope@@AAEXXZ)
    void Clear();

    // 0x00556ee0 (PDB: 0x00558fd0 / ?EmergencyCleanUp@Rope@@AAEXXZ)
    void EmergencyCleanUp();

    // 0x00557810 (PDB: 0x00559900 / ?UpdateUniversal@Rope@@AAEXXZ)
    void UpdateUniversal();

    // 0x00556bd0 (PDB: 0x00558cc0 / ?InitParticleString@Rope@@AAEXABVVector3@cdc@@000@Z)
    void InitParticleString(
        const cdc::Vector3& p1,
        const cdc::Vector3& v1,
        const cdc::Vector3& p2,
        const cdc::Vector3& v2);

public:
    RopeParameters m_params;                    // 0x0000
    GeometryClientData m_geometryClientData;    // 0x0080
    float m_ropeLength;                         // 0x0090
    float m_ropeMass;                           // 0x0094
    uint32_t pad098[2];                         // 0x0098..0x009f
    cdc::Vector3 m_bodyAnchor1;                 // 0x00a0
    cdc::Vector3 m_bodyAnchor2;                 // 0x00b0
    unsigned int m_anchorType1;                 // 0x00c0
    unsigned int m_anchorType2;                 // 0x00c4
    uint32_t pad0c8[2];                         // 0x00c8..0x00cf
    Climber m_climber;                          // 0x00d0
    Body* m_ropeBody;                           // 0x0130
    Body* m_climberBody;                        // 0x0134
    Geometry* m_climberGeometry;                // 0x0138
    Joint* m_ropeJoint;                         // 0x013c
    Joint* m_climberJoint;                      // 0x0140
    uint32_t pad144[3];                         // 0x0144..0x014f
    ParticleString m_particleString;            // 0x0150
    float m_windTimer;                          // 0x2780
    float m_swingTimer;                         // 0x2784
    float m_climberTranslationDesired;          // 0x2788
    float m_climbSpeed;                         // 0x278c
    float m_rotationAngle;                      // 0x2790
    float m_rotationSpeed;                      // 0x2794
    float m_pumpTime;                           // 0x2798
    float m_climberAngle;                       // 0x279c
    bool m_pumpLast;                            // 0x27a0
    bool m_swing;                               // 0x27a1
    bool m_climbingLast;                        // 0x27a2
    bool m_swingable;                           // 0x27a3
    bool m_stringReversed;                      // 0x27a4
    uint8_t pad27a5[3];                         // 0x27a5..0x27a7
    InstanceHandle m_grapplerInst;              // 0x27a8
    cdc::Vector3 m_newClimberPosition;          // 0x27b0
    cdc::Euler m_newClimberRotation;            // 0x27c0
    bool m_applyDamping;                        // 0x27d0
    uint8_t pad27d1[3];                         // 0x27d1..0x27d3
    float m_gravityMultiplier;                  // 0x27d4
    uint32_t pad27d8[2];                        // 0x27d8..0x27df
};

static_assert(offsetof(Rope, m_geometryClientData) == 0x0080, "Rope::m_geometryClientData offset mismatch");
static_assert(offsetof(Rope, m_ropeLength) == 0x0090, "Rope::m_ropeLength offset mismatch");
static_assert(offsetof(Rope, m_bodyAnchor1) == 0x00a0, "Rope::m_bodyAnchor1 offset mismatch");
static_assert(offsetof(Rope, m_anchorType1) == 0x00c0, "Rope::m_anchorType1 offset mismatch");
static_assert(offsetof(Rope, m_climber) == 0x00d0, "Rope::m_climber offset mismatch");
static_assert(offsetof(Rope, m_ropeBody) == 0x0130, "Rope::m_ropeBody offset mismatch");
static_assert(offsetof(Rope, m_climberJoint) == 0x0140, "Rope::m_climberJoint offset mismatch");
static_assert(offsetof(Rope, m_particleString) == 0x0150, "Rope::m_particleString offset mismatch");
static_assert(offsetof(Rope, m_windTimer) == 0x2780, "Rope::m_windTimer offset mismatch");
static_assert(offsetof(Rope, m_pumpLast) == 0x27a0, "Rope::m_pumpLast offset mismatch");
static_assert(offsetof(Rope, m_grapplerInst) == 0x27a8, "Rope::m_grapplerInst offset mismatch");
static_assert(offsetof(Rope, m_newClimberPosition) == 0x27b0, "Rope::m_newClimberPosition offset mismatch");
static_assert(offsetof(Rope, m_newClimberRotation) == 0x27c0, "Rope::m_newClimberRotation offset mismatch");
static_assert(offsetof(Rope, m_applyDamping) == 0x27d0, "Rope::m_applyDamping offset mismatch");
static_assert(offsetof(Rope, m_gravityMultiplier) == 0x27d4, "Rope::m_gravityMultiplier offset mismatch");
static_assert(sizeof(Rope) == 0x27e0, "Rope size mismatch");

#endif // GAME_PHYSICS_ROPE_H
