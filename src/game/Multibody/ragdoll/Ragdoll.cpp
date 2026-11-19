#include "game/Multibody/ragdoll/Ragdoll.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MassProperties.h"
#include "game/Multibody/src/MultibodyTypes.h"

#include <cstdio>
#include <cstring>

// 0x0051d350 (PDB: 0x0051ee80 / ??0Ragdoll@@QAE@XZ)
Ragdoll::Ragdoll()
{
    m_params.m_multibody = nullptr;
    m_numBones = 0;
}

// 0x0051d120 (PDB: 0x0051ec50 / ??1Ragdoll@@QAE@XZ)
Ragdoll::~Ragdoll()
{
    if (m_params.m_multibody != nullptr) {
        for (int i = 0; i < m_numBones; ++i) {
            if (m_bones[i].m_body != nullptr) {
                m_params.m_multibody->DestroyBody(m_bones[i].m_body);
            }
        }
    }
}

// 0x0051d170 (PDB: 0x0051eca0 / ?Init@Ragdoll@@QAEXABURagdollParams@@@Z)
void Ragdoll::Init(const RagdollParams& params)
{
    if (m_params.m_multibody != nullptr) {
        for (int i = 0; i < m_numBones; ++i) {
            if (m_bones[i].m_body != nullptr) {
                m_params.m_multibody->DestroyBody(m_bones[i].m_body);
            }
        }
    }

    m_params = params;
    std::memset(static_cast<void*>(m_bones), 0, sizeof(m_bones));
    m_numBones = 0;
}

void Ragdoll::MultibodyDestroyed()
{
    m_params.m_multibody = nullptr;
    std::memset(static_cast<void*>(m_bones), 0, sizeof(m_bones));
    m_numBones = 0;
}

// 0x0051d5b0 (PDB: 0x0051f0e0 / ?AddBone@Ragdoll@@QAEHABURagdollBone@@@Z)
int Ragdoll::AddBone(const RagdollBone& bone)
{
    if (m_numBones >= MAX_BONES) {
        return -1;
    }

    RagdollBone& dst = m_bones[m_numBones];
    dst = bone;
    if (dst.m_parent >= m_numBones) {
        return -1;
    }

    Body* body = m_params.m_multibody->CreateBody();
    if (body == nullptr) {
        return -1;
    }

    const cdc::Vector3 span = dst.m_endPoint2 - dst.m_endPoint1;
    const float length = span.Len3();

    MassProperties mp;
    mp.SetCapsule(1.0f, dst.m_radius, length);

    cdc::Quat q;
    q.Build(cdc::Vector3::Make(0.0f, 0.0f, 1.0f), span);

    cdc::Matrix R;
    R.Build(q);
    mp.Rotate(R);
    mp.I *= (m_params.m_inertiaScale / mp.mass) * dst.m_mass;
    mp.mass = dst.m_mass;

    body->SetMassProperties(mp);
    body->SetAngularDamping(m_params.m_angularDamping);
    body->SetLinearDamping(m_params.m_linearDamping);
    body->SetSleepProperties(m_params.m_sleepProps);
    body->SetPosition((dst.m_endPoint1 + dst.m_endPoint2) * 0.5f);

    char name[64];
    std::sprintf(name, "ragdoll bone %d", m_numBones);
    body->SetName(name);
    body->SetClientData(dst.m_bodyClientData);
    body->SetLinearVelocity(dst.m_linearVelocity);
    body->SetAngularVelocity(dst.m_angularVelocity);
    body->SetContactRank(2);

    Geometry* geom = m_params.m_multibody->CreateGeometry();
    if (geom == nullptr) {
        m_params.m_multibody->DestroyBody(body);
        return -1;
    }

    geom->SetCapsule(dst.m_radius, length);
    geom->SetRelativeQuaternion(q);
    geom->SetFriction(dst.m_mu);
    geom->SetCategory(static_cast<uint8_t>(m_params.m_geometryCategory));
    geom->SetClientData(dst.m_geometryClientData);
    geom->SetFlags(11);
    body->AttachGeometry(geom);

    dst.m_body = body;
    Body* parentBody = (dst.m_parent >= 0) ? m_bones[dst.m_parent].m_body : nullptr;

    Joint* joint = nullptr;
    if (dst.m_jointType == RagdollBone::RevoluteJointType) {
        joint = m_params.m_multibody->CreateJoint();
        if (joint == nullptr) {
            m_params.m_multibody->DestroyBody(body);
            return -1;
        }
        joint->SetRevolute(parentBody, body, dst.m_jointPosition, dst.m_jointAxis1);
        joint->EnableLimit(0, true);
        joint->SetLimit(0, dst.m_low1, dst.m_high1);
        joint->EnableMotor(0, true);
        joint->SetMotor(0, 0.0f);
        const float maxF = dst.m_jointFriction > 0.01f ? dst.m_jointFriction : 0.01f;
        joint->SetMotorMaxForce(0, maxF);
        joint->SetStepIterations(static_cast<uint8_t>(m_params.m_iterations));
    } else if (dst.m_jointType == RagdollBone::UniversalJointType) {
        joint = m_params.m_multibody->CreateJoint();
        if (joint == nullptr) {
            m_params.m_multibody->DestroyBody(body);
            return -1;
        }
        joint->SetUniversal(parentBody, body, dst.m_jointPosition, dst.m_jointAxis1, dst.m_jointAxis2);
        joint->EnableLimit(0, true);
        joint->SetLimit(0, dst.m_low1, dst.m_high1);
        joint->EnableLimit(1, true);
        joint->SetLimit(1, dst.m_low2, dst.m_high2);
        joint->EnableMotor(0, true);
        joint->SetMotor(0, 0.0f);
        const float maxF0 = dst.m_jointFriction > 0.01f ? dst.m_jointFriction : 0.01f;
        joint->SetMotorMaxForce(0, maxF0);
        joint->EnableMotor(1, true);
        joint->SetMotor(1, 0.0f);
        const float maxF1 = dst.m_jointFriction > 0.01f ? dst.m_jointFriction : 0.01f;
        joint->SetMotorMaxForce(1, maxF1);
        joint->SetStepIterations(static_cast<uint8_t>(m_params.m_iterations));
    } else if (dst.m_jointType == RagdollBone::ShoulderJointType) {
        joint = m_params.m_multibody->CreateJoint();
        if (joint == nullptr) {
            m_params.m_multibody->DestroyBody(body);
            return -1;
        }

        cdc::Vector3 twistAxis = dst.m_endPoint2 - dst.m_endPoint1;
        if (twistAxis.IsZero3()) {
            twistAxis = dst.m_jointAxis1;
        } else {
            twistAxis.Normalize3();
        }

        ShoulderParams sp;
        sp.anchor = dst.m_jointPosition;
        sp.coneAxis = dst.m_jointAxis1;
        sp.twistAxis = twistAxis;
        sp.parent = parentBody;
        sp.child = body;
        sp.coneAngle = dst.m_coneAngle;
        sp.twistLow = dst.m_low1;
        sp.twistHigh = dst.m_high1;
        sp.friction = dst.m_jointFriction;
        joint->SetShoulder(sp);
        joint->SetStepIterations(static_cast<uint8_t>(m_params.m_iterations));
    }

    dst.m_joint = joint;
    dst.m_ragdoll = this;
    return m_numBones++;
}

// 0x0051d1f0 (PDB: 0x0051ed20 / ?SetPose@Ragdoll@@QAEXPAVVector3@cdc@@PAVQuat@3@@Z)
void Ragdoll::SetPose(cdc::Vector3* positions, cdc::Quat* rotations)
{
    for (int i = 0; i < m_numBones; ++i) {
        Body* body = m_bones[i].m_body;
        if (body != nullptr) {
            body->SetPosition(positions[i]);
            body->SetQuaternion(rotations[i]);
        }
    }
}

// 0x0051d3d0 (PDB: 0x0051ef00 / ?Explosion@Ragdoll@@QAEXABVVector3@cdc@@MM@Z)
void Ragdoll::Explosion(const cdc::Vector3& pos, float radius, float force)
{
    if (radius <= 0.0f) {
        return;
    }

    for (int i = 0; i < m_numBones; ++i) {
        Body* body = m_bones[i].m_body;
        cdc::Vector3 dir = body->GetPosition() - pos;
        const float dist = dir.Len3();
        if (dist <= radius) {
            dir.z += dist * 0.1f;
            if (dir.IsZero3()) {
                dir = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
            }
            dir.Normalize3();
            float mag = (1.0f - dist / radius) * force;
            if (mag > 600.0f) {
                mag = 600.0f;
            }
            body->WakeUp();
            body->AddImpulseForce(dir * mag);
        }
    }
}

// 0x0051d250 (PDB: 0x0051ed80 / ?Impulse@Ragdoll@@QAEXABVVector3@cdc@@000@Z)
void Ragdoll::Impulse(const cdc::Vector3& pos, const cdc::Vector3& impulse, const cdc::Vector3& force, const cdc::Vector3& torque)
{
    Body* closest = nullptr;
    float bestDistSq = 1.0e30f;

    for (int i = 0; i < m_numBones; ++i) {
        Body* body = m_bones[i].m_body;
        const cdc::Vector3 d = pos - body->GetPosition();
        const float distSq = d.Len3Squared();
        if (distSq <= bestDistSq) {
            closest = body;
            bestDistSq = distSq;
        }
    }

    if (closest == nullptr) {
        return;
    }

    closest->WakeUp();
    if (!impulse.IsZero3()) {
        closest->AddImpulseForce(impulse, pos);
    }
    if (!force.IsZero3()) {
        closest->AddForce(force, pos);
    }
    if (!torque.IsZero3()) {
        closest->AddTorque(torque);
    }
}

void Ragdoll::SetLinearVelocity(const cdc::Vector3& vel)
{
    for (int i = 0; i < m_numBones; ++i) {
        if (m_bones[i].m_body != nullptr) {
            m_bones[i].m_body->SetLinearVelocity(vel);
        }
    }
}

void Ragdoll::ResetPose()
{
    for (int i = 0; i < m_numBones; ++i) {
        Body* body = m_bones[i].m_body;
        if (body != nullptr) {
            body->SetPosition((m_bones[i].m_endPoint1 + m_bones[i].m_endPoint2) * 0.5f);
            body->SetQuaternion(cdc::Quat::Identity());
            body->SetLinearVelocity(cdc::Vector3::Make(0.0f, 0.0f, 0.0f));
            body->SetAngularVelocity(cdc::Vector3::Make(0.0f, 0.0f, 0.0f));
        }
    }
}
