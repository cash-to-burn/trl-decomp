#include "game/Multibody/particle/ParticleString.h"
#include "game/Multibody/src/ContactJoint.h"

#include <cfloat>
#include <cmath>
#include <cstdlib>

ParticleString* ParticleString::head = nullptr;

namespace {

// 0x0051b8a0 (PDB: 0x0051d3d0 / ?RandomVector3@?A0x...@YAXPAVVector3@cdc@@M@Z)
cdc::Vector3 RandomVector3(float scale)
{
    const float kInvRandMax2 = 3.05185e-5f * 2.0f;
    float rz = (static_cast<float>(std::rand()) * kInvRandMax2 - 1.0f) * scale;
    float ry = (static_cast<float>(std::rand()) * kInvRandMax2 - 1.0f) * scale;
    float rx = (static_cast<float>(std::rand()) * kInvRandMax2 - 1.0f) * scale;
    return cdc::Vector3::Make(rx, ry, rz);
}

} // namespace

// 0x0051bd40 (PDB: 0x0051d870 / ??0ParticleString@@QAE@XZ)
ParticleString::ParticleString()
{
    next = head;
    head = this;
    numCollisionPlanes = 0;
    n = 0;
    sleepTimer = 0.0f;
    sleeping = false;
}

// 0x0051b960 (PDB: 0x0051d490 / ??1ParticleString@@QAE@XZ)
ParticleString::~ParticleString()
{
    ParticleString** prev = &head;
    while (*prev) {
        if (*prev == this) {
            *prev = next;
            return;
        }
        prev = &(*prev)->next;
    }
}

// 0x0051bd70 (PDB: 0x0051d8a0 / ?Init@ParticleString@@QAEXABUParticleStringParameters@@ABVVector3@cdc@@111@Z)
void ParticleString::Init(const ParticleStringParameters& p, const cdc::Vector3& p1, const cdc::Vector3& v1, const cdc::Vector3& p2, const cdc::Vector3& v2)
{
    params = p;
    cdc::Vector3 dir = p2 - p1;
    totalLength = dir.Len3();
    dir.Normalize3();

    if (totalLength < params.minSegmentLength) {
        params.minSegmentLength = totalLength;
    }

    const float invTaper = 1.0f / params.taper;
    const float maxSeg = params.minSegmentLength * 0.95f;

    if (totalLength * 0.45f > params.minSegmentLength) {
        n = MAX_PARTICLES;
        for (;;) {
            if (params.taper == 1.0f) {
                minSegmentLength = totalLength / static_cast<float>(n - 1);
            } else {
                minSegmentLength = totalLength * (1.0f - invTaper) / (1.0f - std::pow(invTaper, static_cast<float>(n - 1)));
            }
            if (minSegmentLength >= maxSeg) {
                break;
            }
            --n;
        }
    } else {
        n = 2;
        minSegmentLength = totalLength;
    }

    smallLength = minSegmentLength * 0.01f;
    const cdc::Vector3 dv = v2 - v1;
    const float invTotalLength = 1.0f / totalLength;
    float segLen = minSegmentLength;
    float dist = 0.0f;
    float massScale = 1.0f;
    cdc::Vector3 pos = p1;
    cdc::Vector3 vel = v1;

    for (int i = 0; i < n; ++i) {
        particle[i].x = pos;
        particle[i].v = vel;
        particle[i].f = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        particle[i].length0 = segLen;
        particle[i].mass = massScale * segLen * params.linearDensity;
        particle[i].invMass = 1.0f / particle[i].mass;
        particle[i].lambda[0] = 0.0f;
        particle[i].lambda[1] = 0.0f;
        particle[i].lambda[2] = 0.0f;
        particle[i].lambda[3] = 0.0f;
        particle[i].plane = -1;
        particle[i].animated = false;

        pos = pos + dir * segLen;
        dist += segLen;
        vel = v1 + dv * (dist * invTotalLength);
        segLen *= invTaper;
        massScale *= 1.2f;
    }

    inv_dt = 0.0f;
    numCollisionPlanes = 0;
    sleepTimer = 0.0f;
    sleeping = false;
}

// 0x0051b990 (PDB: 0x0051d4c0 / ?AddCollisionPlane@ParticleString@@QAEXABVVector3@cdc@@M@Z)
void ParticleString::AddCollisionPlane(const cdc::Vector3& normal, float offset)
{
    if (numCollisionPlanes >= MAX_COLLISION_PLANES) {
        return;
    }
    collisionPlane[numCollisionPlanes].normal = normal;
    collisionPlane[numCollisionPlanes].offset = offset;
    ++numCollisionPlanes;
}

// 0x0051b9e0 (PDB: 0x0051d510 / ?GetCollisionPlanes@ParticleString@@QAEHPAVVector3@cdc@@PAM@Z)
int ParticleString::GetCollisionPlanes(cdc::Vector3* normals, float* offsets)
{
    for (int i = 0; i < numCollisionPlanes; ++i) {
        normals[i] = collisionPlane[i].normal;
        offsets[i] = collisionPlane[i].offset;
    }
    return numCollisionPlanes;
}

// 0x0051c070 (PDB: 0x0051dba0 / ?Perturb@ParticleString@@QAEXM@Z)
void ParticleString::Perturb(float magnitude)
{
    for (int i = 0; i < n; ++i) {
        particle[i].v += RandomVector3(magnitude);
    }
}

// 0x0051c0d0 (PDB: 0x0051dc00 / ?Explosion@ParticleString@@QAEXABVVector3@cdc@@MM@Z)
void ParticleString::Explosion(const cdc::Vector3& position, float radius, float force)
{
    if (n < 2) {
        return;
    }

    cdc::Vector3 minB;
    cdc::Vector3 maxB;
    minB.x = particle[0].x.x < particle[n - 1].x.x ? particle[0].x.x : particle[n - 1].x.x;
    minB.y = particle[0].x.y < particle[n - 1].x.y ? particle[0].x.y : particle[n - 1].x.y;
    minB.z = particle[0].x.z < particle[n - 1].x.z ? particle[0].x.z : particle[n - 1].x.z;
    maxB.x = particle[0].x.x > particle[n - 1].x.x ? particle[0].x.x : particle[n - 1].x.x;
    maxB.y = particle[0].x.y > particle[n - 1].x.y ? particle[0].x.y : particle[n - 1].x.y;
    maxB.z = particle[0].x.z > particle[n - 1].x.z ? particle[0].x.z : particle[n - 1].x.z;

    if (position.x + radius < minB.x || position.x - radius > maxB.x ||
        position.y + radius < minB.y || position.y - radius > maxB.y ||
        position.z + radius < minB.z || position.z - radius > maxB.z) {
        return;
    }

    for (int i = 0; i < n; ++i) {
        if (particle[i].animated) {
            continue;
        }
        cdc::Vector3 dir = particle[i].x - position;
        const float dist = dir.Len3();
        if (dist <= radius) {
            dir.z += dist * 0.5f;
            dir.Normalize3();
            float impulse = (1.0f - dist / radius) * (particle[i].length0 * 157.08f) * force * 0.0004f;
            const float maxImpulse = particle[i].mass * 200.0f;
            if (impulse > maxImpulse) {
                impulse = maxImpulse;
            }
            particle[i].v += dir * (impulse * particle[i].invMass);
        }
    }
}

// 0x0051c350 (PDB: 0x0051de80 / ?Wind@ParticleString@@QAEXABVVector3@cdc@@@Z)
void ParticleString::Wind(const cdc::Vector3& wind)
{
    for (int i = 0; i < n; ++i) {
        if (!particle[i].animated) {
            particle[i].v += wind;
        }
    }
}

// 0x0051c2a0 (PDB: 0x0051ddd0 / ?Kick@ParticleString@@QAEXABVVector3@cdc@@M0@Z)
void ParticleString::Kick(const cdc::Vector3& position, float radius, const cdc::Vector3& impulse)
{
    if (n < 2) {
        return;
    }
    const float radiusSq = radius * radius;
    for (int i = 0; i < n; ++i) {
        if (!particle[i].animated) {
            const cdc::Vector3 d = particle[i].x - position;
            if (d.Len3Squared() <= radiusSq) {
                particle[i].v += impulse * particle[i].invMass;
            }
        }
    }
}

// 0x00556940 (PDB: 0x00558a30 / ?SetAnimated@ParticleString@@QAEXHABVVector3@cdc@@0@Z)
void ParticleString::SetAnimated(int i, const cdc::Vector3& pos, const cdc::Vector3& vel)
{
    particle[i].x = pos;
    particle[i].v = vel;
    particle[i].animated = true;
}

// 0x005569a0 (PDB: 0x00558a90 / ?ClearAnimated@ParticleString@@QAEXXZ)
void ParticleString::ClearAnimated()
{
    for (int i = 0; i < n; ++i) {
        particle[i].animated = false;
    }
}

// 0x00556870 (PDB: 0x00558960 / ?GetFloatingPoint1@ParticleString@@QBE?AVVector3@cdc@@XZ)
cdc::Vector3 ParticleString::GetFloatingPoint1() const
{
    for (int i = 0; i < n; ++i) {
        if (!particle[i].animated) {
            return particle[i].x;
        }
    }
    return particle[0].x;
}

// 0x005568d0 (PDB: 0x005589c0 / ?GetFloatingPoint2@ParticleString@@QBE?AVVector3@cdc@@XZ)
cdc::Vector3 ParticleString::GetFloatingPoint2() const
{
    for (int i = n - 1; i >= 0; --i) {
        if (!particle[i].animated) {
            return particle[i].x;
        }
    }
    return particle[n - 1].x;
}

float ParticleString::ComputeLength() const
{
    float len = 0.0f;
    for (int i = 0; i < n - 1; ++i) {
        len += (particle[i + 1].x - particle[i].x).Len3();
    }
    return len;
}

// 0x0051d080 (PDB: 0x0051ebb0 / ?Relocate@ParticleString@@QAEXABVVector3@cdc@@@Z)
void ParticleString::Relocate(const cdc::Vector3& offset)
{
    for (int i = 0; i < n; ++i) {
        particle[i].x += offset;
    }
    for (int i = 0; i < numCollisionPlanes; ++i) {
        collisionPlane[i].offset += cdc::Dot3(collisionPlane[i].normal, offset);
    }
}

// 0x0051bc60 (PDB: 0x0051d790 / ?UpdateSleep@ParticleString@@AAEXM@Z)
void ParticleString::UpdateSleep(float dt)
{
    if (!params.allowSleep) {
        sleeping = false;
        sleepTimer = 0.0f;
        return;
    }

    const float vSqMax = params.sleepVelocity * params.sleepVelocity;
    for (int i = 0; i < n; ++i) {
        if (particle[i].v.Len3Squared() > vSqMax) {
            sleepTimer = 0.0f;
            sleeping = false;
            return;
        }
    }

    if (!sleeping) {
        if (sleepTimer >= params.sleepTime) {
            sleeping = true;
            sleepTimer = 0.0f;
        } else {
            sleepTimer += dt;
        }
    }
}

// 0x0051c3a0 (PDB: 0x0051ded0 / ?ComputeForces@ParticleString@@AAEXXZ)
void ParticleString::ComputeForces()
{
    for (int i = 0; i < n; ++i) {
        particle[i].f = cdc::Vector3::Make(0.0f, 0.0f, -particle[i].mass * params.gravity);
    }

    for (int i = 1; i < n - 1; ++i) {
        const cdc::Vector3 d1 = particle[i + 1].x - particle[i].x;
        const cdc::Vector3 d0 = particle[i - 1].x - particle[i].x;
        const float dot = cdc::Dot3(d0, d1);
        if (dot > 0.0f) {
            cdc::Vector3 dir = particle[i + 1].x - particle[i - 1].x;
            dir.Normalize3();
            const float scale = (dot / (particle[i].length0 * particle[i - 1].length0)) * params.bendingStiffness;
            const cdc::Vector3 force = dir * scale;
            particle[i - 1].f = particle[i - 1].f - force;
            particle[i + 1].f = particle[i + 1].f + force;
        }
    }
}

// 0x0051c4f0 (PDB: 0x0051e020 / ?ComputeConstraints@ParticleString@@AAEHXZ)
int ParticleString::ComputeConstraints()
{
    int m = 0;

    for (int i = 0; i < n - 1; ++i) {
        if (particle[i].animated && particle[i + 1].animated) {
            continue;
        }

        cdc::Vector3 dir = particle[i + 1].x - particle[i].x;
        const float len = dir.Len3();
        particle[i].length = len;
        if (len < smallLength) {
            continue;
        }

        dir.Normalize3();
        if (particle[i + 1].animated) {
            J[m][1] = dir * -1.0f;
            JMap[m][0] = -1;
            JMap[m][1] = i;
            c[m] = -cdc::Dot3(dir, particle[i + 1].v) - (len - particle[i].length0) * params.beta;
        } else if (particle[i].animated) {
            J[m][1] = dir;
            JMap[m][0] = -1;
            JMap[m][1] = i + 1;
            c[m] = cdc::Dot3(dir, particle[i].v) - (len - particle[i].length0) * params.beta;
        } else {
            J[m][0] = dir * -1.0f;
            J[m][1] = dir;
            JMap[m][0] = i;
            JMap[m][1] = i + 1;
            c[m] = -((len - particle[i].length0) * params.beta);
        }

        lo[m] = -FLT_MAX;
        hi[m] = FLT_MAX;
        lambda[m] = particle[i].lambda[0];
        softness[m] = params.softness;
        ++m;
    }

    for (int i = 0; i < n; ++i) {
        if (particle[i].animated) {
            continue;
        }

        particle[i].plane = -1;
        float minSep = 0.0f;
        cdc::Vector3 planeNormal = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);

        for (int j = 0; j < numCollisionPlanes; ++j) {
            const float sep = cdc::Dot3(particle[i].x, collisionPlane[j].normal) - collisionPlane[j].offset;
            if (sep <= minSep) {
                minSep = sep;
                planeNormal = collisionPlane[j].normal;
                particle[i].plane = static_cast<signed char>(j);
            }
        }

        if (particle[i].plane >= 0) {
            cdc::Vector3 u;
            cdc::Vector3 v;
            ComputeBasis(&u, &v, planeNormal);

            JMap[m + 0][0] = -1;
            JMap[m + 0][1] = i;
            JMap[m + 1][0] = -1;
            JMap[m + 1][1] = i;
            JMap[m + 2][0] = -1;
            JMap[m + 2][1] = i;

            J[m + 0][0] = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            J[m + 0][1] = planeNormal;
            J[m + 1][0] = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            J[m + 1][1] = u;
            J[m + 2][0] = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            J[m + 2][1] = v;

            if (minSep > -1.0f) {
                minSep = 0.0f;
            }
            c[m + 0] = -(minSep * params.beta);
            c[m + 1] = 0.0f;
            c[m + 2] = 0.0f;

            const float frictionLimit = particle[i].mass * params.gravity * params.mu;
            lo[m + 0] = 0.0f;
            hi[m + 0] = FLT_MAX;
            lo[m + 1] = -frictionLimit;
            hi[m + 1] = frictionLimit;
            lo[m + 2] = -frictionLimit;
            hi[m + 2] = frictionLimit;

            lambda[m + 0] = particle[i].lambda[1];
            lambda[m + 1] = particle[i].lambda[2];
            lambda[m + 2] = particle[i].lambda[3];

            softness[m + 0] = 0.0f;
            softness[m + 1] = 0.0f;
            softness[m + 2] = 0.0f;

            m += 3;
        }
    }

    return m;
}

// 0x0051ba40 (PDB: 0x0051d570 / ?ComputeRHS@ParticleString@@AAEXH@Z)
void ParticleString::ComputeRHS(int m)
{
    for (int i = 0; i < m; ++i) {
        const int i0 = JMap[i][0];
        const int i1 = JMap[i][1];
        float jv = 0.0f;
        if (i0 >= 0) {
            const cdc::Vector3 v0 = particle[i0].f * particle[i0].invMass + particle[i0].v * inv_dt;
            jv = cdc::Dot3(J[i][0], v0);
        }
        const cdc::Vector3 v1 = particle[i1].f * particle[i1].invMass + particle[i1].v * inv_dt;
        jv += cdc::Dot3(J[i][1], v1);
        b[i] = c[i] * inv_dt - jv;
    }
}

// 0x0051c9f0 (PDB: 0x0051e520 / ?ComputeConstraintForce@ParticleString@@AAEXH@Z)
void ParticleString::ComputeConstraintForce(int m)
{
    for (int i = 0; i < n; ++i) {
        fc[i] = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    for (int i = 0; i < m; ++i) {
        const int i0 = JMap[i][0];
        const int i1 = JMap[i][1];
        if (i0 >= 0) {
            fc[i0] += J[i][0] * (particle[i0].invMass * lambda[i]);
        }
        fc[i1] += J[i][1] * (particle[i1].invMass * lambda[i]);
    }
}

// 0x0051cb00 (PDB: 0x0051e630 / ?SolveLCP@ParticleString@@AAEXH@Z)
void ParticleString::SolveLCP(int m)
{
    ComputeConstraintForce(m);

    for (int i = 0; i < m; ++i) {
        const int i0 = JMap[i][0];
        const int i1 = JMap[i][1];
        float diag = 0.0f;
        if (i0 >= 0) {
            diag = cdc::Dot3(J[i][0], J[i][0]) * particle[i0].invMass;
        }
        diag += cdc::Dot3(J[i][1], J[i][1]) * particle[i1].invMass + softness[i] * inv_dt;
        d[i] = 1.0f / diag;
    }

    for (int iter = 0; iter < params.iterations; ++iter) {
        for (int i = 0; i < m; ++i) {
            const int i0 = JMap[i][0];
            const int i1 = JMap[i][1];
            float delta = b[i] - lambda[i] * softness[i] * inv_dt;
            if (i0 >= 0) {
                delta -= cdc::Dot3(J[i][0], fc[i0]);
            }
            delta -= cdc::Dot3(J[i][1], fc[i1]);
            delta *= d[i];

            const float oldLambda = lambda[i];
            float newLambda = oldLambda + delta;
            if (newLambda < lo[i]) {
                newLambda = lo[i];
            } else if (newLambda > hi[i]) {
                newLambda = hi[i];
            }
            lambda[i] = newLambda;

            const float diff = newLambda - oldLambda;
            if (i0 >= 0) {
                fc[i0] += J[i][0] * (diff * particle[i0].invMass);
            }
            fc[i1] += J[i][1] * (diff * particle[i1].invMass);
        }
    }
}

// 0x0051bbb0 (PDB: 0x0051d6e0 / ?StoreLambda@ParticleString@@AAEXXZ)
void ParticleString::StoreLambda()
{
    int m = 0;
    for (int i = 0; i < n - 1; ++i) {
        if ((!particle[i].animated || !particle[i + 1].animated) && particle[i].length >= smallLength) {
            particle[i].lambda[0] = lambda[m];
            ++m;
        }
    }
    for (int i = 0; i < n; ++i) {
        if (!particle[i].animated && particle[i].plane >= 0) {
            particle[i].lambda[1] = lambda[m + 0];
            particle[i].lambda[2] = lambda[m + 1];
            particle[i].lambda[3] = lambda[m + 2];
            m += 3;
        }
    }
}

// 0x0051cda0 (PDB: 0x0051e8d0 / ?CorrectPositions@ParticleString@@QAEXXZ)
void ParticleString::CorrectPositions()
{
    for (int i = n - 2; i >= 0; --i) {
        if (!particle[i].animated) {
            cdc::Vector3 dir = particle[i].x - particle[i + 1].x;
            const float len = dir.Len3();
            if (len >= smallLength) {
                dir.Normalize3();
                particle[i].x += dir * (particle[i].length0 - len);
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        if (particle[i].plane >= 0) {
            const CollisionPlane& cp = collisionPlane[particle[i].plane];
            const float sep = cdc::Dot3(particle[i].x, cp.normal) - cp.offset;
            if (sep < -1.0f) {
                particle[i].x = particle[i].x - cp.normal * (sep + 1.0f);
            }
        }
    }
}

// 0x0051cf30 (PDB: 0x0051ea60 / ?Step@ParticleString@@QAEXM@Z)
void ParticleString::Step(float dt)
{
    if (n == 0) {
        return;
    }

    inv_dt = (dt > 0.0f) ? (1.0f / dt) : 0.0f;

    UpdateSleep(dt);
    if (sleeping) {
        return;
    }

    ComputeForces();
    const int m = ComputeConstraints();
    ComputeRHS(m);
    SolveLCP(m);
    StoreLambda();

    const float damp = std::pow(1.0f - params.damping, dt);
    for (int i = 0; i < n; ++i) {
        if (!particle[i].animated) {
            particle[i].v += (fc[i] + particle[i].f * particle[i].invMass) * dt;
            particle[i].v *= damp;
            particle[i].x += particle[i].v * dt;
        }
    }
}
