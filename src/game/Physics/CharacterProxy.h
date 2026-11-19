#ifndef GAME_PHYSICS_CHARACTERPROXY_H
#define GAME_PHYSICS_CHARACTERPROXY_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Physics/MultibodyClient.h"

struct Body;
struct Contact;
struct Geometry;
struct Instance;
struct Joint;
struct Mesh;

// PDB: CharacterContact (size: 0x50, TI: 0x7168)
struct alignas(16) CharacterContact {
    cdc::Vector3 normal;        // 0x00
    cdc::Vector3 position;      // 0x10
    cdc::Vector3 velocity;      // 0x20
    float separation;           // 0x30
    Geometry* geometry;         // 0x34
    unsigned short faceIndex;   // 0x38
    uint16_t pad03a;            // 0x3a
    Mesh* mesh;                 // 0x3c
    int meshCollection;         // 0x40
    uint32_t pad044[3];         // 0x44..0x4f

    CharacterContact() = default;
};
static_assert(offsetof(CharacterContact, separation) == 0x30, "CharacterContact::separation offset mismatch");
static_assert(offsetof(CharacterContact, geometry) == 0x34, "CharacterContact::geometry offset mismatch");
static_assert(offsetof(CharacterContact, faceIndex) == 0x38, "CharacterContact::faceIndex offset mismatch");
static_assert(offsetof(CharacterContact, mesh) == 0x3c, "CharacterContact::mesh offset mismatch");
static_assert(offsetof(CharacterContact, meshCollection) == 0x40, "CharacterContact::meshCollection offset mismatch");
static_assert(sizeof(CharacterContact) == 0x50, "CharacterContact size mismatch");

// PDB: CharacterProxy (size: 0x710, TI: 0x7190)
struct alignas(16) CharacterProxy {
    static const int k_maxContacts = 20;

    CharacterContact m_contacts[20];    // 0x000
    cdc::Vector3 m_target;              // 0x640
    float m_maxForce;                   // 0x650
    float m_maxTouchForce;              // 0x654
    float m_mass;                       // 0x658
    float m_radius;                     // 0x65c
    float m_length;                     // 0x660
    float m_zRotation;                  // 0x664
    uint32_t pad668[2];                 // 0x668..0x66f
    cdc::Vector3 m_positionOffset;      // 0x670
    cdc::Vector3 m_position;            // 0x680
    cdc::Quat m_orientation;            // 0x690
    float m_newRadius;                  // 0x6a0
    float m_newLength;                  // 0x6a4
    float m_newZRotation;               // 0x6a8
    uint32_t pad6ac;                    // 0x6ac
    cdc::Vector3 m_newPositionOffset;   // 0x6b0
    cdc::Vector3 m_newPosition;         // 0x6c0
    cdc::Quat m_newOrientation;         // 0x6d0
    float m_gravity;                    // 0x6e0
    float m_velocityFactor;             // 0x6e4
    GeometryClientData m_gcd;           // 0x6e8
    Body* m_body;                       // 0x6f8
    Geometry* m_geometry;               // 0x6fc
    Joint* m_joint;                     // 0x700
    float m_contactSeparation;          // 0x704
    int m_numContacts;                  // 0x708
    bool m_disabled;                    // 0x70c
    uint8_t pad70d[3];                  // 0x70d..0x70f

    // 0x0054ff00 (PDB: 0x00551f00)
    CharacterProxy();
    // 0x0054ff30 (PDB: 0x00551f30)
    ~CharacterProxy();

    // 0x005514b0 (PDB: 0x005534b0)
    void Init(
        Instance* instance,
        float radius,
        float length,
        float mass,
        float gravity,
        float maxForce,
        float maxTouchForce,
        short category,
        unsigned int contactRank);

    // 0x00550050 (PDB: 0x00552050)
    cdc::Vector3 GetPosition() const;
    // 0x00550150 (PDB: 0x00552150)
    cdc::Vector3 GetVelocity() const;

    cdc::Vector3 GetTarget() const { return m_target; }
    float GetRadius() const { return m_radius; }
    float GetMass() const { return m_mass; }
    Geometry* GetGeometry() const { return m_geometry; }
    const CharacterContact* GetContacts() const { return m_contacts; }
    int GetNumContacts() const { return m_numContacts; }

    // 0x00550ac0 (PDB: 0x00552ac0)
    void Hit(Contact* contacts, int numContacts);

    // 0x005501f0 (PDB: 0x005521f0)
    void DisableCollision();
    // 0x00550210 (PDB: 0x00552210)
    void EnableCollision();
    // 0x00550230 (PDB: 0x00552230)
    void DisableNonProbeCollision();
    void EnableNonProbeCollision();

    // 0x00550250 (PDB: 0x00552250)
    void Resize(float radius, float length);
    // 0x00550270 (PDB: 0x00552270)
    void SetPositionOffset(const cdc::Vector3& offset);
    // 0x005502a0 (PDB: 0x005522a0)
    void SetZRotation(float zRotation);
    // 0x005502b0 (PDB: 0x005522b0)
    void SetPosition(const cdc::Vector3& pos);
    // 0x00551490 (PDB: 0x00553490)
    void SetOrientation(const cdc::Quat& orient);

    // 0x00551920 (PDB: 0x00553920)
    void TeleportToNewSettings();
    // 0x00551940 (PDB: 0x00553940)
    void MoveToNewSettings();

    // 0x00550b80 (PDB: 0x00552b80)
    void ProjectConstraints(cdc::Vector3* velocity, float mu, float e);

    // 0x0054ff50 (PDB: 0x00551f50)
    void ClearContacts();

    // 0x005502e0 (PDB: 0x005522e0)
    void UpdateSettingsWithoutClamping();
    // 0x00550450 (PDB: 0x00552450)
    void UpdateSettings();
    void TeleportTo();
    // 0x00550900 (PDB: 0x00552900)
    void MoveTo();

private:
    // 0x0054ff60 (PDB: 0x00551f60)
    void CopyContact(CharacterContact* dst, Contact* src);
};

static_assert(offsetof(CharacterProxy, m_target) == 0x640, "CharacterProxy::m_target offset mismatch");
static_assert(offsetof(CharacterProxy, m_positionOffset) == 0x670, "CharacterProxy::m_positionOffset offset mismatch");
static_assert(offsetof(CharacterProxy, m_orientation) == 0x690, "CharacterProxy::m_orientation offset mismatch");
static_assert(offsetof(CharacterProxy, m_gravity) == 0x6e0, "CharacterProxy::m_gravity offset mismatch");
static_assert(offsetof(CharacterProxy, m_gcd) == 0x6e8, "CharacterProxy::m_gcd offset mismatch");
static_assert(offsetof(CharacterProxy, m_body) == 0x6f8, "CharacterProxy::m_body offset mismatch");
static_assert(offsetof(CharacterProxy, m_disabled) == 0x70c, "CharacterProxy::m_disabled offset mismatch");
static_assert(sizeof(CharacterProxy) == 0x710, "CharacterProxy size mismatch");

#endif // GAME_PHYSICS_CHARACTERPROXY_H
