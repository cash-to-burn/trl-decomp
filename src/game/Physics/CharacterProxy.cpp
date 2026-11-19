#include "game/Physics/CharacterProxy.h"

#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MassProperties.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/player/player.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

inline float ClampFloat(float v, float lo, float hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

inline cdc::Quat BuildZRotationQuat(float angle)
{
    cdc::Quat q;
    q.Build(cdc::Vector3::Make(0.0f, 0.0f, 1.0f), angle);
    return q;
}

inline unsigned int DefaultCharacterCollisionFlags()
{
    return Geometry::COLLIDE_MESH
         | Geometry::COLLIDE_GEOMETRY
         | Geometry::COLLIDE_PROBES
         | Geometry::CHECK_MESH_TUNNEL
         | Geometry::CHECK_MESH_TUNNEL_ALWAYS;
}

} // namespace

// 0x0054ff00 (PDB: 0x00551f00)
CharacterProxy::CharacterProxy()
    : m_body(nullptr)
    , m_geometry(nullptr)
    , m_joint(nullptr)
    , m_contactSeparation(0.0f)
    , m_numContacts(0)
    , m_disabled(false)
{
}

// 0x0054ff30 (PDB: 0x00551f30)
CharacterProxy::~CharacterProxy()
{
    if (m_geometry != nullptr) {
        gMultibodySystem->DestroyGeometry(m_geometry);
    }
    if (m_joint != nullptr) {
        gMultibodySystem->DestroyJoint(m_joint);
    }
    if (m_body != nullptr) {
        gMultibodySystem->DestroyBody(m_body);
    }
    m_geometry = nullptr;
    m_joint = nullptr;
    m_body = nullptr;
}

// 0x0054ff50 (PDB: 0x00551f50)
void CharacterProxy::ClearContacts()
{
    m_numContacts = 0;
}

// 0x0054ff60 (PDB: 0x00551f60)
void CharacterProxy::CopyContact(CharacterContact* dst, Contact* src)
{
    if (src->geometry1 == m_geometry) {
        dst->normal = src->cp.normal * -1.0f;
        dst->velocity = src->velocity * -1.0f;
        dst->geometry = src->geometry2;
    } else {
        dst->normal = src->cp.normal;
        dst->velocity = src->velocity;
        dst->geometry = src->geometry1;
    }
    dst->position = src->cp.position;
    dst->separation = src->cp.separation;
    dst->faceIndex = src->cp.faceIndex;
    dst->mesh = src->mesh;
    dst->meshCollection = src->meshCollection;
}

// 0x00550050 (PDB: 0x00552050)
cdc::Vector3 CharacterProxy::GetPosition() const
{
    if (m_body == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }
    const cdc::Quat qz = BuildZRotationQuat(m_zRotation);
    return m_body->GetPosition() - qz.Rotate(m_positionOffset);
}

// 0x00550150 (PDB: 0x00552150)
cdc::Vector3 CharacterProxy::GetVelocity() const
{
    if (m_body == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }
    return m_body->GetLinearVelocity() * m_velocityFactor;
}

// 0x005501f0 (PDB: 0x005521f0)
void CharacterProxy::DisableCollision()
{
    m_disabled = true;
    if (m_geometry != nullptr) {
        m_geometry->SetFlags(Geometry::NO_COLLIDE);
    }
}

// 0x00550210 (PDB: 0x00552210)
void CharacterProxy::EnableCollision()
{
    m_disabled = false;
    if (m_geometry != nullptr) {
        m_geometry->SetFlags(static_cast<uint8_t>(DefaultCharacterCollisionFlags()));
    }
}

// 0x00550230 (PDB: 0x00552230)
void CharacterProxy::DisableNonProbeCollision()
{
    if (m_geometry != nullptr) {
        m_geometry->SetFlags(Geometry::COLLIDE_PROBES);
    }
}

void CharacterProxy::EnableNonProbeCollision()
{
    if (m_geometry != nullptr) {
        m_geometry->SetFlags(static_cast<uint8_t>(DefaultCharacterCollisionFlags()));
    }
}

// 0x00550250 (PDB: 0x00552250)
void CharacterProxy::Resize(float radius, float length)
{
    m_newRadius = radius;
    m_newLength = length;
}

// 0x00550270 (PDB: 0x00552270)
void CharacterProxy::SetPositionOffset(const cdc::Vector3& offset)
{
    m_newPositionOffset = offset;
}

// 0x005502a0 (PDB: 0x005522a0)
void CharacterProxy::SetZRotation(float zRotation)
{
    m_newZRotation = zRotation;
}

// 0x005502b0 (PDB: 0x005522b0)
void CharacterProxy::SetPosition(const cdc::Vector3& pos)
{
    m_newPosition = pos;
}

// 0x00551490 (PDB: 0x00553490)
void CharacterProxy::SetOrientation(const cdc::Quat& orient)
{
    m_newOrientation = orient;
}

// 0x005502e0 (PDB: 0x005522e0)
void CharacterProxy::UpdateSettingsWithoutClamping()
{
    m_radius = m_newRadius;
    m_geometry->SetCapsuleRadius(m_radius);

    m_length = m_newLength;
    m_geometry->SetCapsuleLength(m_length);

    m_orientation = m_newOrientation;
    m_zRotation = m_newZRotation;
    m_positionOffset = m_newPositionOffset;

    const cdc::Quat qz = BuildZRotationQuat(m_zRotation);
    m_target = m_newPosition + qz.Rotate(m_positionOffset);

    cdc::Quat relQuat = qz * m_orientation;
    relQuat.Normalize();
    m_geometry->SetRelativeQuaternion(relQuat);
}

// 0x00550450 (PDB: 0x00552450)
void CharacterProxy::UpdateSettings()
{
    const float minRadiusDelta = -20.0f * s_timeScale;
    const float maxRadiusDelta = 20.0f * s_timeScale;
    const float minLengthDelta = -40.0f * s_timeScale;
    const float maxLengthDelta = 40.0f * s_timeScale;
    const float minAngleDelta = -0.2f * s_timeScale;
    const float maxAngleDelta = 0.2f * s_timeScale;

    if (m_newRadius != m_radius) {
        const float dRadius = ClampFloat(m_newRadius - m_radius, minRadiusDelta, maxRadiusDelta);
        m_radius += dRadius;
        m_geometry->SetCapsuleRadius(m_radius);
    }

    if (m_newLength != m_length) {
        const float dLength = ClampFloat(m_newLength - m_length, minLengthDelta, maxLengthDelta);
        m_length += dLength;
        m_geometry->SetCapsuleLength(m_length);
    }

    if (m_newOrientation.x != m_orientation.x
        || m_newOrientation.y != m_orientation.y
        || m_newOrientation.z != m_orientation.z
        || m_newOrientation.w != m_orientation.w)
    {
        cdc::Quat deltaQ = m_newOrientation * m_orientation.Inverse();
        if (deltaQ.w < 0.0f) {
            deltaQ.x = -deltaQ.x;
            deltaQ.y = -deltaQ.y;
            deltaQ.z = -deltaQ.z;
            deltaQ.w = -deltaQ.w;
        }
        cdc::Vector3 axis;
        float angle = 0.0f;
        deltaQ.ConvertToAxisAngle(&axis, &angle);

        if (angle < minAngleDelta) {
            cdc::Quat clampedStep;
            clampedStep.Build(axis, minAngleDelta);
            m_orientation = clampedStep * m_orientation;
        } else if (angle > maxAngleDelta) {
            cdc::Quat clampedStep;
            clampedStep.Build(axis, maxAngleDelta);
            m_orientation = clampedStep * m_orientation;
        } else {
            m_orientation = m_newOrientation;
        }
    }

    if (m_newPositionOffset.x != m_positionOffset.x
        || m_newPositionOffset.y != m_positionOffset.y
        || m_newPositionOffset.z != m_positionOffset.z)
    {
        const cdc::Vector3 diff = m_newPositionOffset - m_positionOffset;
        const float dist = diff.Len3();
        const float clampedDist = ClampFloat(dist, minRadiusDelta, maxRadiusDelta);
        if (dist != clampedDist && dist > 0.0f) {
            m_positionOffset = m_positionOffset + diff * (clampedDist / dist);
        } else {
            m_positionOffset = m_newPositionOffset;
        }
    }

    m_zRotation = m_newZRotation;
    const cdc::Quat qz = BuildZRotationQuat(m_zRotation);
    m_target = m_newPosition + qz.Rotate(m_positionOffset);

    cdc::Quat relQuat = qz * m_orientation;
    relQuat.Normalize();
    m_geometry->SetRelativeQuaternion(relQuat);
}

void CharacterProxy::TeleportTo()
{
    m_position = m_target;
    if (m_body != nullptr) {
        m_body->SetPosition(m_position);
        m_body->SetLinearVelocity(cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f));
    }
    if (m_joint != nullptr) {
        m_joint->SetCartesian(nullptr, m_body, m_position);
    }
    ClearContacts();
    m_contactSeparation = 0.0f;
}

// 0x00550900 (PDB: 0x00552900)
void CharacterProxy::MoveTo()
{
    if (m_body == nullptr) {
        return;
    }

    m_position = m_body->GetPosition();

    const float dtClamped = (s_timeScale < 2.0f) ? s_timeScale : 2.0f;
    m_velocityFactor = dtClamped / s_timeScale;

    const cdc::Vector3 targetVel = (m_target - m_position) * (1.0f / dtClamped);
    m_joint->SetMotor(0, targetVel.x);
    m_joint->SetMotor(1, targetVel.y);
    m_joint->SetMotor(2, targetVel.z);

    const float maxForce = (m_numContacts > 0) ? m_maxTouchForce : m_maxForce;
    m_joint->SetMotorMaxForce(0, maxForce);
    m_joint->SetMotorMaxForce(1, maxForce);
    m_joint->SetMotorMaxForce(2, maxForce);

    m_body->AddForce(cdc::Vector3::Make(0.0f, 0.0f, m_mass * 3.0f, 0.0f));
    m_numContacts = 0;
    m_contactSeparation = 0.0f;
}

// 0x00550ac0 (PDB: 0x00552ac0)
void CharacterProxy::Hit(Contact* contacts, int numContacts)
{
    if (m_body == nullptr) {
        return;
    }

    for (int i = 0; i < numContacts && m_numContacts < k_maxContacts; ++i) {
        CharacterContact* dst = &m_contacts[m_numContacts];
        CopyContact(dst, &contacts[i]);
        if (dst->separation < m_contactSeparation) {
            m_contactSeparation = dst->separation;
        }
        ++m_numContacts;
    }

    m_joint->SetMotorMaxForce(0, m_maxTouchForce);
    m_joint->SetMotorMaxForce(1, m_maxTouchForce);
    m_joint->SetMotorMaxForce(2, m_maxTouchForce);
}

// 0x00550b80 (PDB: 0x00552b80)
void CharacterProxy::ProjectConstraints(cdc::Vector3* velocity, float mu, float e)
{
    if (m_disabled) {
        return;
    }

    m_body->SetQuaternion(cdc::Quat::Identity());

    cdc::Vector3 resolvedPos = m_position;
    cdc::Vector3 target = m_target;
    if ((resolvedPos - target).IsZero3()) {
        return;
    }

    cdc::Vector3 normals[k_maxContacts];
    float dists[k_maxContacts];
    float pen[k_maxContacts];
    float lambdas[k_maxContacts];
    float limits[k_maxContacts];
    m_numContacts = 0;

    for (int pass = 0; pass < 2; ++pass) {
        if (pass > 0) {
            for (int i = 0; i < m_numContacts; ++i) {
                m_contacts[i].separation = cdc::Dot3(normals[i], resolvedPos) - dists[i] - 2.0f;
            }
        }

        m_body->SetPosition(resolvedPos);

        Contact contacts[k_maxContacts];
        std::memset(contacts, 0, sizeof(contacts));
        const int numQuery = gMultibodySystem->QueryGeometry(contacts, k_maxContacts, m_geometry);
        bool addedOrUpdated = false;

        for (int i = 0; i < numQuery && m_numContacts < k_maxContacts; ++i) {
            const cdc::Vector3 n = contacts[i].cp.normal;
            int matchIdx = -1;
            for (int j = 0; j < m_numContacts; ++j) {
                if (limits[j] == FLT_MAX && contacts[i].mesh != nullptr) {
                    continue;
                }
                if (cdc::Dot3(n, normals[j]) > 0.99f) {
                    matchIdx = j;
                    break;
                }
            }

            if (matchIdx >= 0) {
                if (contacts[i].cp.separation + 1.0f < m_contacts[matchIdx].separation) {
                    normals[matchIdx] = n;
                    dists[matchIdx] = cdc::Dot3(n, resolvedPos) - contacts[i].cp.separation - 2.0f;
                    pen[matchIdx] = dists[matchIdx] - cdc::Dot3(n, target);
                    limits[matchIdx] = (contacts[i].mesh != nullptr) ? 500.0f : FLT_MAX;
                    addedOrUpdated = true;
                    CopyContact(&m_contacts[matchIdx], &contacts[i]);
                }
            } else {
                const int idx = m_numContacts;
                normals[idx] = n;
                dists[idx] = cdc::Dot3(n, resolvedPos) - contacts[i].cp.separation - 2.0f;
                pen[idx] = dists[idx] - cdc::Dot3(n, target);
                lambdas[idx] = 0.0f;
                limits[idx] = (contacts[i].mesh != nullptr) ? 500.0f : FLT_MAX;
                addedOrUpdated = true;
                CopyContact(&m_contacts[idx], &contacts[i]);
                ++m_numContacts;
            }
        }

        if (pass > 0 && !addedOrUpdated) {
            break;
        }

        cdc::Vector3 delta = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        if (pass > 0) {
            for (int i = 0; i < m_numContacts; ++i) {
                delta += normals[i] * lambdas[i];
            }
        }

        for (int iter = 0; iter < 100; ++iter) {
            float maxErr = 0.0f;
            for (int i = 0; i < m_numContacts; ++i) {
                const float err = pen[i] - cdc::Dot3(normals[i], delta);
                const float oldLambda = lambdas[i];
                const float newLambda = std::max(0.0f, std::min(oldLambda + err, limits[i]));
                lambdas[i] = newLambda;
                const float dLambda = newLambda - oldLambda;
                if (dLambda > maxErr) {
                    maxErr = dLambda;
                }
                delta += normals[i] * dLambda;
            }
            if (maxErr <= 1.0f) {
                break;
            }
        }

        cdc::Vector3 probePos = target + delta;
        int probeCount = 0;
        bool probeHit = false;
        do {
            LineProbeResult result;
            probeHit = MULTIBODY_LineProbe(0x67, &m_position, &probePos, &result, m_gcd.instance);
            if (probeHit) {
                probePos = result.point + result.normal * (m_radius * 0.5f);
            }
            ++probeCount;
        } while (probeHit && probeCount < k_maxContacts);

        if (probeHit || probeCount >= k_maxContacts) {
            break;
        }
        resolvedPos = probePos;
        if (m_numContacts == k_maxContacts) {
            break;
        }
    }

    const float frictionFactor = 1.0f - std::pow(1.0f - mu, s_timeScale);
    cdc::Vector3 v = *velocity;
    m_contactSeparation = 0.0f;

    for (int i = 0; i < m_numContacts; ++i) {
        m_contacts[i].separation = cdc::Dot3(normals[i], resolvedPos) - dists[i] - 2.0f;
        if (m_contacts[i].separation < m_contactSeparation) {
            m_contactSeparation = m_contacts[i].separation;
        }

        if (m_contacts[i].mesh != nullptr
            && m_contacts[i].separation < 0.0f
            && m_contacts[i].normal.z >= 0.0f)
        {
            cdc::Vector3 horizN = m_contacts[i].normal;
            horizN.z = 0.0f;
            if (!horizN.IsZero3()) {
                horizN.Normalize3();
                const float vn = cdc::Dot3(v, horizN);
                if (vn < 0.0f) {
                    v = v - horizN * ((frictionFactor + e) * vn);
                }
            }
        }
    }

    *velocity = v;
    m_body->SetPosition(resolvedPos);
    m_body->SetLinearVelocity((resolvedPos - m_position) * (1.0f / s_timeScale));
}

// 0x005514b0 (PDB: 0x005534b0)
void CharacterProxy::Init(
    Instance* instance,
    float radius,
    float length,
    float mass,
    float gravity,
    float maxForce,
    float maxTouchForce,
    short category,
    unsigned int contactRank)
{
    m_mass = mass;
    m_positionOffset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_radius = radius;
    m_length = length;
    m_newPositionOffset = m_positionOffset;
    m_newRadius = radius;
    m_maxForce = maxForce;
    m_newLength = length;
    m_gravity = gravity;
    m_maxTouchForce = maxTouchForce;
    m_target = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_position = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_zRotation = 0.0f;
    m_orientation = cdc::Quat::Identity();
    m_newPosition = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_newZRotation = 0.0f;
    m_newOrientation = cdc::Quat::Identity();
    m_velocityFactor = 1.0f;
    m_contactSeparation = 0.0f;
    m_numContacts = 0;
    m_disabled = false;

    m_gcd.instance = instance;
    m_gcd.prim = nullptr;
    m_gcd.bone = nullptr;
    m_gcd.proxy = this;

    if (m_geometry != nullptr) {
        gMultibodySystem->DestroyGeometry(m_geometry);
    }
    if (m_joint != nullptr) {
        gMultibodySystem->DestroyJoint(m_joint);
    }
    if (m_body != nullptr) {
        gMultibodySystem->DestroyBody(m_body);
    }
    m_geometry = nullptr;
    m_joint = nullptr;
    m_body = nullptr;

    m_geometry = gMultibodySystem->CreateGeometry();
    if (m_geometry == nullptr) {
        return;
    }

    m_geometry->SetCapsule(m_radius, m_length);
    cdc::Quat initRelQuat;
    initRelQuat.x = 1.0f;
    initRelQuat.y = 0.0f;
    initRelQuat.z = 0.0f;
    initRelQuat.w = 0.0f;
    m_geometry->SetRelativeQuaternion(initRelQuat);
    m_geometry->SetClientData(&m_gcd);
    m_geometry->SetFriction(0.0f);
    m_geometry->SetRestitution(0.0f);
    m_geometry->SetCategory(static_cast<uint8_t>(category));
    m_geometry->SetFlags(static_cast<uint8_t>(DefaultCharacterCollisionFlags()));

    m_body = gMultibodySystem->CreateBody();
    if (m_body == nullptr) {
        gMultibodySystem->DestroyGeometry(m_geometry);
        m_geometry = nullptr;
        return;
    }

    MassProperties mp;
    mp.SetCapsule(m_mass, m_radius, m_length);
    mp.I *= 100.0f;
    m_body->SetMassProperties(mp);
    m_body->AttachGeometry(m_geometry);
    m_body->SetLinearDamping(0.0f);
    m_body->SetAngularDamping(0.0f);
    m_body->SetClientData(m_gcd.instance);

    char nameBuf[128];
    const char* objName = instance->object->name;
    if (std::strlen(objName) < 0x80) {
        std::sprintf(nameBuf, "%s%02d", objName, static_cast<int>(instance->introNum));
    } else {
        std::sprintf(nameBuf, "NAME TOO LONG");
    }
    m_body->SetName(nameBuf);

    SleepProperties sleepProps;
    sleepProps.linearThreshold = 0.5f;
    sleepProps.angularThreshold = 0.01f;
    sleepProps.autoSleep = false;
    m_body->SetSleepProperties(sleepProps);
    m_body->SetContactRank(static_cast<int>(contactRank));

    m_joint = gMultibodySystem->CreateJoint();
    if (m_joint == nullptr) {
        gMultibodySystem->DestroyBody(m_body);
        m_body = nullptr;
        m_geometry = nullptr;
        return;
    }

    m_joint->SetCartesian(nullptr, m_body, m_body->GetPosition());
    m_joint->EnableMotor(0, true);
    m_joint->EnableMotor(1, true);
    m_joint->EnableMotor(2, true);
    m_joint->SetMotorMaxForce(0, m_maxForce);
    m_joint->SetMotorMaxForce(1, m_maxForce);
    m_joint->SetMotorMaxForce(2, m_maxForce);
    m_joint->SetCollideConnected(true);
}

// 0x00551920 (PDB: 0x00553920)
void CharacterProxy::TeleportToNewSettings()
{
    UpdateSettingsWithoutClamping();
    TeleportTo();
}

// 0x00551940 (PDB: 0x00553940)
void CharacterProxy::MoveToNewSettings()
{
    UpdateSettings();
    MoveTo();
}
