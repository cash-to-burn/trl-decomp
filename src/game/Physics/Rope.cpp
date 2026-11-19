#include "game/Physics/Rope.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MassProperties.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/g2/quatg2.h"

extern float s_timeScale; // 0x010e53d8

// 0x004462b0 (PDB: 0x004475d0 / ?MATH3D_RandFloat@@YAMMM@Z)
extern float MATH3D_RandFloat(float minVal, float maxVal);

// PDB: 0x0044b1f0 / ?FXDRAW_Rope@@YAXPAURopeRenderParameters@@0PAUObject@@PAVParticleString@@PAVVector3@cdc@@3@Z
extern void FXDRAW_Rope(
    RopeRenderParameters* introParams,
    RopeRenderParameters* objectParams,
    Object* object,
    ParticleString* particleString,
    cdc::Vector3* p1,
    cdc::Vector3* p2);

enum JointSoundSource {
    JSS_FORCE = 0,
    JSS_VELOCITY = 1,
    JSS_ROPE = 2
};

struct PhysicsSoundSystem {
    // 0x005c6af0 (PDB: 0x005c90a0 / ?AddJoint@PhysicsSoundSystem@@QAE_NPBVJoint@@AAULayeredSound@@W4JointSoundSource@@@Z)
    bool AddJoint(const Joint* joint, LayeredSound& sound, JointSoundSource source);
    // 0x005c6b40 (PDB: 0x005c90f0 / ?RemoveJoint@PhysicsSoundSystem@@QAEXPBVJoint@@@Z)
    void RemoveJoint(const Joint* joint);
    // 0x005c6b70 (PDB: 0x005c9120 / ?SetJointMinMax@PhysicsSoundSystem@@QAEXPBVJoint@@MM@Z)
    void SetJointMinMax(const Joint* joint, float minVal, float maxVal);
};

extern PhysicsSoundSystem gPhysicsSoundSystem; // 0x0114d1a4

// 0x00557440 (PDB: 0x00559530 / ?RopeJointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
static void RopeJointDestroyedCallback(void* clientData, Joint* /*joint*/)
{
    static_cast<Rope*>(clientData)->RopeJointDestroyed();
}

// 0x00556ac0 (PDB: 0x00558bb0 / ??0Rope@@QAE@XZ)
Rope::Rope()
    : m_ropeLength(0.0f)
    , m_ropeMass(0.0f)
    , m_anchorType1(ANCHOR_UNKNOWN)
    , m_anchorType2(ANCHOR_UNKNOWN)
    , m_ropeBody(nullptr)
    , m_climberBody(nullptr)
    , m_climberGeometry(nullptr)
    , m_ropeJoint(nullptr)
    , m_climberJoint(nullptr)
    , m_windTimer(0.0f)
    , m_swingTimer(0.0f)
    , m_climberTranslationDesired(0.0f)
    , m_climbSpeed(0.0f)
    , m_rotationAngle(0.0f)
    , m_rotationSpeed(0.0f)
    , m_pumpTime(0.0f)
    , m_climberAngle(0.0f)
    , m_pumpLast(false)
    , m_swing(false)
    , m_climbingLast(false)
    , m_swingable(false)
    , m_stringReversed(false)
    , m_applyDamping(true)
    , m_gravityMultiplier(1.0f)
{
    std::memset(&m_params, 0, sizeof(m_params));
    std::memset(&m_geometryClientData, 0, sizeof(m_geometryClientData));
    std::memset(&m_climber, 0, sizeof(m_climber));
    m_bodyAnchor1 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    m_bodyAnchor2 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    m_newClimberPosition = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    m_newClimberRotation.SetZero();
}

// 0x00556b50 (PDB: 0x00558c40 / ??1Rope@@QAE@XZ)
Rope::~Rope()
{
    if (m_ropeJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_ropeJoint);
    }
    if (m_climberJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_climberJoint);
    }
    if (m_climberGeometry != nullptr) {
        gMultibodySystem->DestroyGeometry(m_climberGeometry);
    }
    if (m_ropeBody != nullptr) {
        gMultibodySystem->DestroyBody(m_ropeBody);
    }
    if (m_climberBody != nullptr) {
        gMultibodySystem->DestroyBody(m_climberBody);
    }
}

// 0x00556bd0 (PDB: 0x00558cc0 / ?InitParticleString@Rope@@AAEXABVVector3@cdc@@000@Z)
void Rope::InitParticleString(
    const cdc::Vector3& p1,
    const cdc::Vector3& v1,
    const cdc::Vector3& p2,
    const cdc::Vector3& v2)
{
    ParticleStringParameters psParams;
    psParams.linearDensity = m_params.linearDensity;
    psParams.damping = 0.02f;
    psParams.softness = 0.0f;
    psParams.beta = 0.0f;
    psParams.mu = 0.1f;
    psParams.gravity = m_params.gravity;
    psParams.bendingStiffness = 1.0f;
    psParams.taper = 0.95f;
    psParams.minSegmentLength = m_params.gravity * 10.0f;
    psParams.iterations = 5;
    psParams.sleepVelocity = 1.0f;
    psParams.sleepTime = 30.0f;
    psParams.allowSleep = true;

    m_particleString.Init(psParams, p1, v1, p2, v2);
}

// 0x00556c70 (PDB: 0x00558d60 / ?Clear@Rope@@AAEXXZ)
void Rope::Clear()
{
    if (m_ropeJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_ropeJoint);
        m_ropeJoint = nullptr;
    }
    if (m_climberJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_climberJoint);
        m_climberJoint = nullptr;
    }
    if (m_climberGeometry != nullptr) {
        gMultibodySystem->DestroyGeometry(m_climberGeometry);
        m_climberGeometry = nullptr;
    }
    if (m_ropeBody != nullptr) {
        gMultibodySystem->DestroyBody(m_ropeBody);
        m_ropeBody = nullptr;
    }
    if (m_climberBody != nullptr) {
        gMultibodySystem->DestroyBody(m_climberBody);
        m_climberBody = nullptr;
    }

    m_climber.instance = nullptr;
    m_anchorType1 = ANCHOR_UNKNOWN;
    m_anchorType2 = ANCHOR_UNKNOWN;
    m_windTimer = 0.0f;
    m_swingTimer = 0.0f;
    m_climberTranslationDesired = 0.0f;
    m_climbSpeed = 0.0f;
    m_rotationAngle = 0.0f;
    m_rotationSpeed = 0.0f;
    m_pumpTime = 0.0f;
    m_climberAngle = 0.0f;
    m_pumpLast = false;
    m_swing = false;
    m_climbingLast = false;
    m_swingable = false;
    m_stringReversed = false;
    m_applyDamping = true;
    m_gravityMultiplier = 1.0f;
    m_particleString.ClearAnimated();
}

// 0x00556d90 (PDB: 0x00558e80 / ?AddCollisionPlane@Rope@@QAEXABVVector3@cdc@@M@Z)
void Rope::AddCollisionPlane(const cdc::Vector3& normal, float offset)
{
    m_particleString.AddCollisionPlane(normal, offset);
}

// 0x005569d0 (PDB: 0x00558ac0 / ?GetEndPoint1@Rope@@QBE?AVVector3@cdc@@XZ)
cdc::Vector3 Rope::GetEndPoint1() const
{
    switch (m_anchorType1) {
    case ANCHOR_GROUND:
        return m_params.anchor1;
    case ANCHOR_BODY:
        return m_params.body1->LocalToGlobalPoint(m_bodyAnchor1);
    case ANCHOR_AIR:
        return m_stringReversed ? m_particleString.GetFloatingPoint2() : m_particleString.GetFloatingPoint1();
    default:
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
}

// 0x00556a40 (PDB: 0x00558b30 / ?GetEndPoint2@Rope@@QBE?AVVector3@cdc@@XZ)
cdc::Vector3 Rope::GetEndPoint2() const
{
    switch (m_anchorType2) {
    case ANCHOR_GROUND:
        return m_params.anchor2;
    case ANCHOR_BODY:
        return m_params.body2->LocalToGlobalPoint(m_bodyAnchor2);
    case ANCHOR_AIR:
        return m_stringReversed ? m_particleString.GetFloatingPoint1() : m_particleString.GetFloatingPoint2();
    default:
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
}

cdc::Vector3 Rope::GetBottomPoint() const
{
    const cdc::Vector3 p1 = GetEndPoint1();
    const cdc::Vector3 p2 = GetEndPoint2();
    return (p1.z < p2.z) ? p1 : p2;
}

// 0x00556da0 (PDB: 0x00558e90 / ?GetRopeGeometry@Rope@@QBEXPAVVector3@cdc@@00PAMPA_N@Z)
void Rope::GetRopeGeometry(
    cdc::Vector3* p1,
    cdc::Vector3* p2,
    cdc::Vector3* axis,
    float* length,
    bool* reversed) const
{
    *p1 = GetEndPoint1();
    *p2 = GetEndPoint2();

    if (p1->z >= p2->z) {
        *axis = *p1 - *p2;
        *reversed = false;
    } else {
        *axis = *p2 - *p1;
        *reversed = true;
    }

    *length = axis->Len3();
    if (*length == 0.0f) {
        *axis = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
    } else {
        axis->Normalize3();
    }
}

// 0x00556ee0 (PDB: 0x00558fd0 / ?EmergencyCleanUp@Rope@@AAEXXZ)
void Rope::EmergencyCleanUp()
{
    if (m_ropeJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_ropeJoint);
        m_ropeJoint = nullptr;
    }
    if (m_climberJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_climberJoint);
        m_climberJoint = nullptr;
    }
    if (m_climberGeometry != nullptr) {
        gMultibodySystem->DestroyGeometry(m_climberGeometry);
        m_climberGeometry = nullptr;
    }
    if (m_ropeBody != nullptr) {
        gMultibodySystem->DestroyBody(m_ropeBody);
        m_ropeBody = nullptr;
    }
    if (m_climberBody != nullptr) {
        gMultibodySystem->DestroyBody(m_climberBody);
        m_climberBody = nullptr;
    }
    m_climber.instance = nullptr;
}

// 0x00556f80 (PDB: 0x00559070 / ?DetachClimber@Rope@@QAEXXZ)
void Rope::DetachClimber()
{
    if (m_swingable) {
        if (m_ropeJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_ropeJoint);
            m_ropeJoint = nullptr;
        }
        if (m_climberJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_climberJoint);
            m_climberJoint = nullptr;
        }
        if (m_climberGeometry != nullptr) {
            gMultibodySystem->DestroyGeometry(m_climberGeometry);
            m_climberGeometry = nullptr;
        }
        if (m_ropeBody != nullptr) {
            gMultibodySystem->DestroyBody(m_ropeBody);
            m_ropeBody = nullptr;
        }
        if (m_climberBody != nullptr) {
            gMultibodySystem->DestroyBody(m_climberBody);
            m_climberBody = nullptr;
        }
        m_particleString.ClearAnimated();
    }

    m_climber.instance = nullptr;
    m_swing = false;
    m_pumpLast = false;
    m_climbingLast = false;
    m_climbSpeed = 0.0f;
    m_rotationSpeed = 0.0f;
}

// 0x00557030 (PDB: 0x00559120 / ?BeginPump@Rope@@QAEXXZ)
void Rope::BeginPump()
{
    m_swing = true;
    m_swingTimer = 0.0f;
}

// 0x00557050 (PDB: 0x00559140 / ?EndPump@Rope@@QAEXXZ)
void Rope::EndPump()
{
    m_swing = false;
    m_swingTimer = 0.0f;
}

// 0x00557060 (PDB: 0x00559150 / ?Climb@Rope@@QAEXM@Z)
void Rope::Climb(float speed)
{
    m_climbSpeed = speed;
}

// 0x00557070 (PDB: 0x00559160 / ?Rotate@Rope@@QAEXM@Z)
void Rope::Rotate(float speed)
{
    m_rotationSpeed = speed;
}

// 0x00557080 (PDB: 0x00559170 / ?Perturb@Rope@@QAEXM@Z)
void Rope::Perturb(float magnitude)
{
    m_particleString.Perturb(magnitude);
}

void Rope::Wind(const cdc::Vector3& wind)
{
    m_particleString.Wind(wind);
}

// 0x00557090 (PDB: 0x00559180 / ?Kick@Rope@@QAEXABVVector3@cdc@@M0@Z)
void Rope::Kick(const cdc::Vector3& position, float radius, const cdc::Vector3& impulse)
{
    m_particleString.Kick(position, radius, impulse);
}

// 0x005570a0 (PDB: 0x00559190 / ?Draw@Rope@@QAEXXZ)
void Rope::Draw()
{
    if (m_anchorType1 == ANCHOR_UNKNOWN || m_anchorType2 == ANCHOR_UNKNOWN) {
        return;
    }

    cdc::Vector3 p1 = GetEndPoint1();
    cdc::Vector3 p2 = GetEndPoint2();
    ParticleString* ps =
        ((m_anchorType1 == ANCHOR_AIR || m_anchorType2 == ANCHOR_AIR) && m_particleString.GetNumParticles() > 0)
            ? &m_particleString
            : nullptr;

    FXDRAW_Rope(
        static_cast<RopeRenderParameters*>(m_params.introRenderParams),
        static_cast<RopeRenderParameters*>(m_params.objectRenderParams),
        m_params.object,
        ps,
        &p1,
        &p2);
}

// 0x005571e0 (PDB: 0x005592d0 / ?SetGrappler@Rope@@QAEXPAUInstance@@@Z)
void Rope::SetGrappler(Instance* inst)
{
    m_grapplerInst.Set(inst);
}

// 0x00557200 (PDB: 0x005592f0 / ?GetDistanceFromTop@Rope@@QBEMXZ)
float Rope::GetDistanceFromTop() const
{
    cdc::Vector3 topPt = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    switch (m_anchorType1) {
    case ANCHOR_GROUND:
        topPt = m_params.anchor1;
        break;
    case ANCHOR_BODY:
        topPt = m_params.body1->LocalToGlobalPoint(m_bodyAnchor1);
        break;
    case ANCHOR_AIR:
        topPt = m_params.anchor1;
        break;
    default:
        break;
    }

    if (m_climberBody != nullptr) {
        return (m_climberBody->GetPosition() - topPt).Len3();
    }
    return (m_newClimberPosition - topPt).Len3();
}

// 0x00557330 (PDB: 0x00559420 / ?GetMarkupEndPoints@Rope@@QBEXPAVVector3@cdc@@0@Z)
void Rope::GetMarkupEndPoints(cdc::Vector3* outP1, cdc::Vector3* outP2) const
{
    const cdc::Vector3 p1 = GetEndPoint1();
    const cdc::Vector3 p2 = GetEndPoint2();
    cdc::Vector3 dir = p2 - p1;

    if (dir.Len3Squared() > 0.001f) {
        dir.Normalize3();
        *outP1 = p1 + dir * m_params.maxClimbOffset;
        *outP2 = p2 + dir * (-m_params.minClimbOffset);
    } else {
        *outP1 = p1;
        *outP2 = p2;
    }
}

void Rope::RopeJointDestroyed()
{
    if (m_params.sound != nullptr) {
        gPhysicsSoundSystem.RemoveJoint(m_ropeJoint);
    }
    m_ropeJoint = nullptr;
}

// 0x00557470 (PDB: 0x00559560 / ?Init@Rope@@QAE_NABURopeParameters@@@Z)
bool Rope::Init(const RopeParameters& params)
{
    m_params = params;
    Clear();

    m_ropeLength = (m_params.anchor1 - m_params.anchor2).Len3();
    if (m_ropeLength == 0.0f || m_params.maxClimbOffset + m_params.minClimbOffset >= m_ropeLength) {
        m_anchorType1 = ANCHOR_UNKNOWN;
        m_anchorType2 = ANCHOR_UNKNOWN;
        return false;
    }

    if (m_params.body1 != nullptr) {
        m_anchorType1 = ANCHOR_BODY;
        m_bodyAnchor1 = m_params.body1->GlobalToLocalPoint(m_params.anchor1);
    } else if (m_params.ground1) {
        m_anchorType1 = ANCHOR_GROUND;
    } else {
        m_anchorType1 = ANCHOR_AIR;
    }

    if (m_params.body2 != nullptr) {
        m_anchorType2 = ANCHOR_BODY;
        m_bodyAnchor2 = m_params.body2->GlobalToLocalPoint(m_params.anchor2);
    } else if (m_params.ground2) {
        m_anchorType2 = ANCHOR_GROUND;
    } else {
        m_anchorType2 = ANCHOR_AIR;
    }

    bool createdRopeJoint = false;
    if (m_anchorType1 == ANCHOR_GROUND && m_anchorType2 == ANCHOR_BODY) {
        if (m_ropeJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_ropeJoint);
        }
        m_ropeJoint = gMultibodySystem->CreateJoint();
        if (m_ropeJoint == nullptr) {
            m_anchorType1 = ANCHOR_UNKNOWN;
            m_anchorType2 = ANCHOR_UNKNOWN;
            return false;
        }
        m_ropeJoint->SetRope(nullptr, m_params.body2, m_params.anchor1, m_params.anchor2, 0.0f);
        createdRopeJoint = true;
    } else if (m_anchorType1 == ANCHOR_BODY && m_anchorType2 == ANCHOR_GROUND) {
        if (m_ropeJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_ropeJoint);
        }
        m_ropeJoint = gMultibodySystem->CreateJoint();
        if (m_ropeJoint == nullptr) {
            m_anchorType1 = ANCHOR_UNKNOWN;
            m_anchorType2 = ANCHOR_UNKNOWN;
            return false;
        }
        m_ropeJoint->SetRope(nullptr, m_params.body1, m_params.anchor1, m_params.anchor2, 0.0f);
        createdRopeJoint = true;
    } else if (m_anchorType1 == ANCHOR_BODY && m_anchorType2 == ANCHOR_BODY) {
        if (m_ropeJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_ropeJoint);
        }
        m_ropeJoint = gMultibodySystem->CreateJoint();
        if (m_ropeJoint == nullptr) {
            m_anchorType1 = ANCHOR_UNKNOWN;
            m_anchorType2 = ANCHOR_UNKNOWN;
            return false;
        }
        m_ropeJoint->SetRope(m_params.body1, m_params.body2, m_params.anchor1, m_params.anchor2, 0.0f);
        createdRopeJoint = true;
    }

    if (createdRopeJoint) {
        m_ropeJoint->SetCollideConnected(true);
        m_ropeJoint->SetClientData(this);
        m_ropeJoint->SetDestructionCallback(RopeJointDestroyedCallback);

        float softness[7] = { m_params.softness, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        m_ropeJoint->SetSoftness(softness);

        if (m_params.sound != nullptr) {
            gPhysicsSoundSystem.AddJoint(m_ropeJoint, *m_params.sound, JSS_ROPE);
            gPhysicsSoundSystem.SetJointMinMax(m_ropeJoint, m_params.soundInputMin, m_params.soundInputMax);
        }
    }

    m_swingable = (m_anchorType1 == ANCHOR_AIR) != (m_anchorType2 == ANCHOR_AIR);

    if (m_anchorType1 == ANCHOR_AIR || m_anchorType2 == ANCHOR_AIR) {
        const cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        if (m_anchorType1 != ANCHOR_AIR) {
            m_stringReversed = true;
            InitParticleString(m_params.anchor2, zero, m_params.anchor1, zero);
        } else {
            m_stringReversed = false;
            InitParticleString(m_params.anchor1, zero, m_params.anchor2, zero);
        }
    }

    return true;
}

// 0x00557810 (PDB: 0x00559900 / ?UpdateUniversal@Rope@@AAEXXZ)
void Rope::UpdateUniversal()
{
    if (m_ropeBody == nullptr || m_climberJoint == nullptr) {
        return;
    }

    const float angle = m_climberJoint->GetSwingAngle1();
    const float c = std::cos(angle);
    const float s = std::sin(angle);

    const cdc::Vector3 bx2 = cdc::Vector3::Make(-s, c, 0.0f);
    const cdc::Vector3 by2 = cdc::Vector3::Make(c, s, 0.0f);

    cdc::Vector3 bx1;
    cdc::Vector3 by1;
    Body* body1 = m_ropeJoint->GetBody1();
    if (body1 != nullptr) {
        const cdc::Quat invQ = ~body1->GetQuaternion();
        bx1 = invQ.Rotate(bx2);
        by1 = invQ.Rotate(by2);
    } else {
        bx1 = bx2;
        by1 = by2;
    }

    m_ropeJoint->UpdateUniversal(bx1, by1, bx2, by2);
}

// 0x005579c0 (PDB: 0x00559ab0 / ?Relocate@Rope@@QAEXABVVector3@cdc@@@Z)
void Rope::Relocate(const cdc::Vector3& offset)
{
    m_params.anchor1 += offset;
    m_params.anchor2 += offset;
    m_particleString.Relocate(offset);
}

// 0x00557a00 (PDB: 0x00559af0 / ?DisconnectAnchor1@Rope@@QAEXXZ)
void Rope::DisconnectAnchor1()
{
    if (m_anchorType1 == ANCHOR_UNKNOWN || m_anchorType1 == ANCHOR_AIR) {
        return;
    }

    const cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    const cdc::Vector3 p1 = GetEndPoint1();
    const cdc::Vector3 p2 = GetEndPoint2();
    const cdc::Vector3 v1 = (m_anchorType1 == ANCHOR_BODY && m_params.body1 != nullptr)
                                ? m_params.body1->LocalPointVelocity(m_bodyAnchor1)
                                : zero;
    const cdc::Vector3 v2 = (m_anchorType2 == ANCHOR_BODY && m_params.body2 != nullptr)
                                ? m_params.body2->LocalPointVelocity(m_bodyAnchor2)
                                : zero;

    if (m_climber.instance != nullptr) {
        DetachClimber();
    }
    if (m_ropeJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_ropeJoint);
        m_ropeJoint = nullptr;
    }

    m_anchorType1 = ANCHOR_AIR;
    m_params.body1 = nullptr;
    m_params.ground1 = false;
    m_swingable = (m_anchorType1 == ANCHOR_AIR) != (m_anchorType2 == ANCHOR_AIR);

    if (m_particleString.GetNumParticles() == 0) {
        m_stringReversed = false;
        InitParticleString(p1, v1, p2, v2);
    } else {
        m_particleString.ClearAnimated();
    }
}

// 0x00557b00 (PDB: 0x00559bf0 / ?DisconnectAnchor2@Rope@@QAEXXZ)
void Rope::DisconnectAnchor2()
{
    if (m_anchorType2 == ANCHOR_UNKNOWN || m_anchorType2 == ANCHOR_AIR) {
        return;
    }

    const cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    const cdc::Vector3 p1 = GetEndPoint1();
    const cdc::Vector3 p2 = GetEndPoint2();
    const cdc::Vector3 v1 = (m_anchorType1 == ANCHOR_BODY && m_params.body1 != nullptr)
                                ? m_params.body1->LocalPointVelocity(m_bodyAnchor1)
                                : zero;
    const cdc::Vector3 v2 = (m_anchorType2 == ANCHOR_BODY && m_params.body2 != nullptr)
                                ? m_params.body2->LocalPointVelocity(m_bodyAnchor2)
                                : zero;

    if (m_climber.instance != nullptr) {
        DetachClimber();
    }
    if (m_ropeJoint != nullptr) {
        gMultibodySystem->DestroyJoint(m_ropeJoint);
        m_ropeJoint = nullptr;
    }

    m_anchorType2 = ANCHOR_AIR;
    m_params.body2 = nullptr;
    m_params.ground2 = false;
    m_swingable = (m_anchorType1 == ANCHOR_AIR) != (m_anchorType2 == ANCHOR_AIR);

    if (m_particleString.GetNumParticles() == 0) {
        m_stringReversed = true;
        InitParticleString(p2, v2, p1, v1);
    } else {
        m_particleString.ClearAnimated();
    }
}

// ?GetClimberLinearVelocity@Rope@@QBE?AVVector3@cdc@@XZ
cdc::Vector3 Rope::GetClimberLinearVelocity() const
{
    if (m_climberBody != nullptr) {
        return m_climberBody->GetLinearVelocity();
    }
    return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
}

// 0x00557c00 (PDB: 0x00559cf0 / ?GetClimberHeadingSpeed@Rope@@QBEMXZ)
float Rope::GetClimberHeadingSpeed() const
{
    if (m_climber.instance == nullptr || m_climberBody == nullptr) {
        return 0.0f;
    }

    const cdc::Vector3 negForward = m_climber.instance->matrix->col1 * -1.0f;
    const cdc::Vector3 vel = m_climberBody->GetLinearVelocity();
    return cdc::Dot3(vel, negForward);
}

// 0x00557c90 (PDB: 0x00559d80 / ?AttachClimber@Rope@@QAE_NABUClimber@@@Z)
bool Rope::AttachClimber(const Climber& climber)
{
    if (m_anchorType1 == ANCHOR_UNKNOWN || m_anchorType2 == ANCHOR_UNKNOWN) {
        return false;
    }
    if (m_anchorType1 == ANCHOR_AIR && m_anchorType2 == ANCHOR_AIR) {
        return false;
    }

    m_climber = climber;

    cdc::Vector3 p1;
    cdc::Vector3 p2;
    cdc::Vector3 axis;
    float length = 0.0f;
    bool reversed = false;
    GetRopeGeometry(&p1, &p2, &axis, &length, &reversed);

    if (m_swingable) {
        if (reversed) {
            p1 = m_climber.instance->position;
            axis = p2 - p1;
        } else {
            p2 = m_climber.instance->position;
            axis = p1 - p2;
        }
        length = axis.Len3();
        if (length > FLT_EPSILON) {
            axis.Normalize3();
        } else {
            axis = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
        }
    }

    cdc::Matrix climberMat;
    climberMat.Build_XYZOrder(m_climber.instance->rotation);
    const cdc::Vector3 worldAnchorOffset = cdc::Mul3x4(climberMat, m_climber.localAnchorPoint);
    const cdc::Vector3 climberWorldAnchor = m_climber.instance->position + worldAnchorOffset;

    float d = reversed ? cdc::Dot3(climberWorldAnchor - p1, axis) : cdc::Dot3(climberWorldAnchor - p2, axis);
    d = std::max(d, m_params.minClimbOffset);
    d = std::min(d, length - m_params.maxClimbOffset);
    d = std::max(d, 0.0f);
    d = std::min(d, length);

    m_climberTranslationDesired = 0.0f;
    m_newClimberPosition = m_climber.instance->position;
    m_newClimberRotation = m_climber.instance->rotation;

    const cdc::Vector3 negCol1 = climberMat.col1 * -1.0f;
    cdc::Vector3 right;
    cdc::Cross3(&right, negCol1, axis);
    if (right.Len3() == 0.0f) {
        right = cdc::Vector3::Make(climberMat.col0.x, climberMat.col0.y, climberMat.col0.z);
    }
    right.Normalize3();

    cdc::Vector3 fwd;
    cdc::Cross3(&fwd, axis, right);

    if (m_swingable) {
        climberMat.SetCol0(right * -1.0f);
        climberMat.SetCol1(fwd * -1.0f);
        climberMat.SetCol2(axis);

        cdc::Quat climberQuat;
        climberQuat.Build(climberMat);

        if (m_ropeBody != nullptr) {
            gMultibodySystem->DestroyBody(m_ropeBody);
        }
        m_ropeBody = gMultibodySystem->CreateBody();
        if (m_ropeBody == nullptr) {
            EmergencyCleanUp();
            return false;
        }

        if (m_climberBody != nullptr) {
            gMultibodySystem->DestroyBody(m_climberBody);
        }
        m_climberBody = gMultibodySystem->CreateBody();
        if (m_climberBody == nullptr) {
            EmergencyCleanUp();
            return false;
        }

        m_ropeMass = m_params.linearDensity * m_ropeLength;
        MassProperties ropeMassProps;
        ropeMassProps.SetSphere(1.0f, m_ropeLength * 0.5f);
        ropeMassProps.I *= (m_ropeMass / ropeMassProps.mass);
        ropeMassProps.mass = m_ropeMass;
        m_ropeBody->SetMassProperties(ropeMassProps);
        m_ropeBody->SetClientData(m_climber.instance);
        m_ropeBody->SetName("Rope Proxy");

        MassProperties climberMassProps;
        climberMassProps.SetCapsule(1.0f, m_climber.length * 0.05f, m_climber.length);
        climberMassProps.I *= (m_climber.mass / climberMassProps.mass);
        climberMassProps.mass = m_climber.mass;
        m_climberBody->SetMassProperties(climberMassProps);
        m_climberBody->SetClientData(m_climber.instance);
        m_climberBody->SetName("Climber Proxy");

        SleepProperties sleepProps;
        sleepProps.linearThreshold = 0.5f;
        sleepProps.angularThreshold = 0.01f;
        sleepProps.autoSleep = false;
        m_ropeBody->SetSleepProperties(sleepProps);
        m_climberBody->SetSleepProperties(sleepProps);
        m_climberBody->SetContactRank(2);

        const cdc::Vector3 topPoint = reversed ? p2 : p1;
        m_ropeBody->SetPosition(topPoint);

        const cdc::Vector3 ropePoint = (reversed ? p1 : p2) + axis * d;
        const float distFromTop = cdc::Dot3(topPoint - ropePoint, axis);
        const cdc::Vector3 climberRefPos = topPoint - cdc::Vector3::Make(0.0f, 0.0f, distFromTop);
        m_climberBody->SetPosition(climberRefPos);

        if (m_climberGeometry != nullptr) {
            gMultibodySystem->DestroyGeometry(m_climberGeometry);
        }
        m_climberGeometry = gMultibodySystem->CreateGeometry();
        if (m_climberGeometry == nullptr) {
            EmergencyCleanUp();
            return false;
        }

        m_climberGeometry->SetBox(m_climber.width);
        const float capLen = std::max(0.0f, m_climber.width.z - 200.0f);
        m_climberGeometry->SetCapsule(100.0f, capLen);
        m_climberGeometry->SetFriction(0.0f);
        m_climberGeometry->SetRestitution(0.5f);
        m_climberGeometry->SetCategory(5);
        m_geometryClientData.instance = m_climber.instance;
        m_climberGeometry->SetClientData(&m_geometryClientData);
        m_climberBody->AttachGeometry(m_climberGeometry);

        if (m_ropeJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_ropeJoint);
        }
        m_ropeJoint = gMultibodySystem->CreateJoint();
        if (m_ropeJoint == nullptr) {
            EmergencyCleanUp();
            return false;
        }
        m_ropeJoint->SetClientData(this);
        m_ropeJoint->SetDestructionCallback(RopeJointDestroyedCallback);

        if (m_climberJoint != nullptr) {
            gMultibodySystem->DestroyJoint(m_climberJoint);
        }
        m_climberJoint = gMultibodySystem->CreateJoint();
        if (m_climberJoint == nullptr) {
            EmergencyCleanUp();
            return false;
        }

        const cdc::Vector3 uAxis1 = cdc::Vector3::Make(0.0f, 1.0f, 0.0f);
        const cdc::Vector3 uAxis2 = cdc::Vector3::Make(1.0f, 0.0f, 0.0f);
        if (reversed) {
            m_ropeJoint->SetUniversal(m_params.body2, m_ropeBody, p2, uAxis1, uAxis2);
        } else {
            m_ropeJoint->SetUniversal(m_params.body1, m_ropeBody, p1, uAxis1, uAxis2);
        }

        if (m_params.sound != nullptr) {
            gPhysicsSoundSystem.AddJoint(m_ropeJoint, *m_params.sound, JSS_ROPE);
        }

        m_climberJoint->SetSwing(
            m_ropeBody,
            m_climberBody,
            climberRefPos,
            cdc::Vector3::Make(0.0f, 0.0f, 1.0f),
            cdc::Vector3::Make(-1.0f, 0.0f, 0.0f));

        m_climberJoint->EnableMotor(0, true);
        m_climberJoint->SetMotor(0, 0.0f);
        m_climberJoint->SetMotorMaxForce(0, m_params.gravity * m_climber.mass * 8.0f);
        m_climberJoint->EnableMotor(1, true);
        m_climberJoint->SetMotor(1, 0.0f);
        m_climberJoint->EnableMotor(2, true);
        m_climberJoint->SetMotor(2, 0.0f);

        m_ropeJoint->SetStepIterations(20);
        m_climberJoint->SetStepIterations(20);

        const float theta = std::atan2(axis.x, axis.z);
        const float s = std::sin(theta);
        const float c = std::cos(theta);
        const cdc::Vector3 c0 = cdc::Vector3::Make(c, 0.0f, -s);
        const cdc::Vector3 c1 = cdc::Vector3::Make(-s * axis.y, c * axis.z + s * axis.x, -c * axis.y);

        cdc::Matrix ropeMat;
        ropeMat.Build(c0, c1, axis);

        cdc::Quat ropeQuat;
        ropeQuat.Build(ropeMat);

        m_ropeBody->SetQuaternion(ropeQuat);
        m_climberBody->SetPosition(ropePoint);
        m_climberBody->SetQuaternion(climberQuat);
        m_climberBody->SetLinearVelocity(m_climber.initialVelocity);
        UpdateUniversal();
    } else {
        m_climberTranslationDesired = d;
        m_rotationAngle = std::atan2(-right.y, -fwd.y);
    }

    m_swingTimer = 0.0f;
    m_climbSpeed = 0.0f;
    m_rotationSpeed = 0.0f;
    m_pumpTime = 0.0f;
    m_swing = false;
    m_climbingLast = false;
    m_pumpLast = false;
    return true;
}

// 0x00558700 (PDB: 0x0055a7f0 / ?Process@Rope@@QAE_NXZ)
bool Rope::Process()
{
    if (m_anchorType1 == ANCHOR_UNKNOWN || m_anchorType2 == ANCHOR_UNKNOWN) {
        return false;
    }

    cdc::Vector3 p1;
    cdc::Vector3 p2;
    cdc::Vector3 axis;
    float length = 0.0f;
    bool reversed = false;
    GetRopeGeometry(&p1, &p2, &axis, &length, &reversed);

    const float dt = s_timeScale;
    float distToClimber = 0.0f;

    if (m_climber.instance != nullptr) {
        cdc::Vector3 climberPos;
        cdc::Quat climberQuat;

        if (m_swingable) {
            distToClimber = (m_climberBody->GetPosition() - m_ropeBody->GetPosition()).Len3();
            const float swingTrans = m_climberJoint->GetSwingTranslation();
            m_climberAngle = m_climberJoint->GetSwingAngle2();

            const float extraGrav = -((m_params.gravity - 3.0f) * m_gravityMultiplier * m_climber.mass);
            m_climberBody->AddForce(cdc::Vector3::Make(0.0f, 0.0f, extraGrav));

            float pumpVel = 0.0f;
            if (m_swing && m_climbSpeed == 0.0f) {
                if (!m_pumpLast) {
                    m_pumpTime = 0.0f;
                }
                m_pumpLast = true;
                const float maxAngle = std::max(1.07f, 1.57f - m_climber.pumpLiftSpeed * 5.0f);
                if (m_climberAngle < maxAngle) {
                    m_pumpTime += dt;
                    pumpVel = std::min(m_pumpTime * m_climber.pumpLiftAcc, m_climber.pumpLiftSpeed);
                } else {
                    pumpVel = (1.57f - m_climberAngle) * 0.2f;
                }
            } else {
                if (m_pumpLast) {
                    m_pumpTime = 0.0f;
                }
                m_pumpLast = false;
                const float minAngle = std::min(0.5f, m_climber.pumpDropSpeed * 5.0f);
                if (m_climberAngle > minAngle) {
                    m_pumpTime += dt;
                    pumpVel = -std::min(m_pumpTime * m_climber.pumpDropAcc, m_climber.pumpDropSpeed);
                } else {
                    pumpVel = m_climberAngle * -0.2f;
                }
            }
            m_climberJoint->SetMotor(2, pumpVel);
            m_climberJoint->SetMotor(1, (m_rotationSpeed != 0.0f) ? m_rotationSpeed : 0.0f);

            const bool canClimbUp = (m_climbSpeed > 0.0f) && (distToClimber > m_params.maxClimbOffset + 1.0f);
            const bool canClimbDown =
                (m_climbSpeed < 0.0f) && ((length - distToClimber) > m_params.minClimbOffset + 1.0f);
            if (canClimbUp || canClimbDown) {
                m_climberJoint->SetMotor(0, m_climbSpeed);
                m_climbingLast = true;
            } else {
                if (m_climbingLast) {
                    m_climberTranslationDesired = swingTrans;
                }
                m_climberJoint->SetMotor(0, (m_climberTranslationDesired - swingTrans) * 0.3f);
                m_climbingLast = false;
            }

            climberQuat = m_climberBody->GetQuaternion();
            const cdc::Vector3 sideAxis = climberQuat.Rotate(cdc::Vector3::Make(1.0f, 0.0f, 0.0f));
            cdc::Vector3 linVel = m_climberBody->GetLinearVelocity();
            const float dampFactor = std::pow(1.0f - m_params.lateralDamping, dt) - 1.0f;
            const float sideSpeed = cdc::Dot3(sideAxis, linVel);
            linVel = linVel + sideAxis * (sideSpeed * dampFactor);
            m_climberBody->SetLinearVelocity(linVel);

            UpdateUniversal();

            const cdc::Vector3 ropeUp = m_ropeBody->GetQuaternion().Rotate(cdc::Vector3::Make(0.0f, 0.0f, 1.0f));
            float damping = 0.0f;
            if (ropeUp.z < 0.707f && linVel.z > 0.0f) {
                damping = 0.1f;
            } else if (m_applyDamping) {
                damping = m_params.damping;
            } else {
                damping = 0.0f;
            }
            m_ropeBody->SetLinearDamping(damping);
            m_ropeBody->SetAngularDamping(damping);
            m_climberBody->SetLinearDamping(damping);
            m_climberBody->SetAngularDamping(damping);

            cdc::Quat angleQ;
            angleQ.Build(cdc::Vector3::Make(-1.0f, 0.0f, 0.0f), -m_climberAngle);
            climberQuat = climberQuat * angleQ;
            climberPos = m_climberBody->GetPosition() - climberQuat.Rotate(m_climber.localAnchorPoint);
            m_swingTimer += dt;
        } else {
            m_climberTranslationDesired += dt * m_climbSpeed;
            m_climberTranslationDesired = std::min(m_climberTranslationDesired, length - m_params.maxClimbOffset);
            m_climberTranslationDesired = std::max(m_climberTranslationDesired, m_params.minClimbOffset);
            m_climberTranslationDesired = std::min(m_climberTranslationDesired, length);
            m_climberTranslationDesired = std::max(m_climberTranslationDesired, 0.0f);

            const cdc::Vector3 basePt = reversed ? p1 : p2;
            climberPos = basePt + axis * m_climberTranslationDesired;
            m_rotationAngle += dt * m_rotationSpeed;

            const float theta = std::atan2(axis.x, axis.z);
            const float s = std::sin(theta);
            const float c = std::cos(theta);
            const cdc::Vector3 c0 = cdc::Vector3::Make(c, 0.0f, -s);
            const cdc::Vector3 c1 = cdc::Vector3::Make(-s * axis.y, c * axis.z + s * axis.x, -c * axis.y);

            cdc::Matrix ropeMat;
            ropeMat.Build(c0, c1, axis);

            cdc::Quat baseQuat;
            baseQuat.Build(ropeMat);

            cdc::Quat spinQ;
            spinQ.Build(cdc::Vector3::Make(0.0f, 0.0f, 1.0f), m_rotationAngle);

            climberQuat = baseQuat * spinQ;
            climberPos = climberPos - climberQuat.Rotate(m_climber.localAnchorPoint);

            if (reversed) {
                if (m_params.body2 != nullptr) {
                    m_params.body2->WakeUp();
                    m_params.body2->AddForce(cdc::Vector3::Make(0.0f, 0.0f, m_climber.mass * -3.0f), p2);
                }
            } else {
                if (m_params.body1 != nullptr) {
                    m_params.body1->WakeUp();
                    m_params.body1->AddForce(cdc::Vector3::Make(0.0f, 0.0f, m_climber.mass * -3.0f), p1);
                }
            }
        }

        m_newClimberPosition = climberPos;

        cdc::Matrix rotMat;
        rotMat.Build(climberQuat);

        _G2EulerAngles_Type g2Euler;
        G2EulerAngles_FromMatrixf(&g2Euler, &rotMat, 0x15);
        m_newClimberRotation.x = g2Euler.x;
        m_newClimberRotation.y = g2Euler.y;
        m_newClimberRotation.z = g2Euler.z;
        m_newClimberRotation.w = 0.0f;

        m_climbSpeed = 0.0f;
        m_rotationSpeed = 0.0f;
    }

    if ((m_anchorType1 == ANCHOR_AIR || m_anchorType2 == ANCHOR_AIR) && m_particleString.GetNumParticles() != 0) {
        const int numParticles = m_particleString.GetNumParticles();
        m_particleString.Step(dt);
        m_particleString.ClearAnimated();

        if (m_climber.instance != nullptr && m_ropeBody != nullptr) {
            float accumDist = 0.0f;
            const float limitDist = distToClimber - 100.0f;
            for (int i = numParticles - 1; i >= 0; --i) {
                const cdc::Vector3 localPt = cdc::Vector3::Make(0.0f, 0.0f, -accumDist);
                const cdc::Vector3 worldPt = m_ropeBody->LocalToGlobalPoint(localPt);
                const cdc::Vector3 worldVel = m_ropeBody->LocalPointVelocity(localPt);
                m_particleString.SetAnimated(i, worldPt, worldVel);

                if (accumDist > limitDist) {
                    break;
                }
                if (i - 1 < 0) {
                    break;
                }
                accumDist += m_particleString.GetSegmentLength(i - 1);
            }
        } else {
            const int topIdx = numParticles - 1;
            if (m_anchorType1 == ANCHOR_BODY) {
                m_particleString.SetAnimated(topIdx, p1, m_params.body1->LocalPointVelocity(m_bodyAnchor1));
            } else if (m_anchorType2 == ANCHOR_BODY) {
                m_particleString.SetAnimated(topIdx, p2, m_params.body2->LocalPointVelocity(m_bodyAnchor2));
            } else if (m_anchorType1 == ANCHOR_GROUND) {
                m_particleString.SetAnimated(topIdx, p1, cdc::Vector3::Make(0.0f, 0.0f, 0.0f));
            } else if (m_anchorType2 == ANCHOR_GROUND) {
                m_particleString.SetAnimated(topIdx, p2, cdc::Vector3::Make(0.0f, 0.0f, 0.0f));
            }
        }

        if (m_windTimer > 30.0f) {
            const float rz = MATH3D_RandFloat(-1.0f, 1.0f);
            const float ry = MATH3D_RandFloat(-1.0f, 1.0f);
            const float rx = MATH3D_RandFloat(-1.0f, 1.0f);
            const cdc::Vector3 windDir = cdc::Vector3::Make(rx, ry, rz);
            m_particleString.Wind(windDir * m_params.windVelocity);
            m_windTimer = 0.0f;
        } else {
            m_windTimer += dt;
        }

        m_particleString.CorrectPositions();
    }

    return true;
}
