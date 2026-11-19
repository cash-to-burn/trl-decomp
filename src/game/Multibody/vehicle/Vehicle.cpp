#include "game/Multibody/vehicle/Vehicle.h"

#include <cmath>
#include <cstdint>

#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MultibodyTypes.h"

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.2831854820251465f;
constexpr float kDegToRad = 0.01745329238474369f;
constexpr float kSteerRateScale = 0.0005817764322273433f; // (pi / 180) / 30
constexpr float kTimeScale = 30.0f;

// Unit conversions matching Vehicle.obj LDATA
constexpr float kConvertToMPH = 0.23967857658863068f;
constexpr float kConvertFromMPH = 4.17225456237793f;
constexpr float kConvertToRPM = 286.4788818359375f;
constexpr float kConvertFromHz = 0.20943951606750488f;
constexpr float kConvertFromN = 0.31111112236976624f;
constexpr float kConvertFromNM = 87.11111450195312f;
constexpr float kDensityOfAir = 5.644132627935505e-08f;

// 0x0051db70 (PDB: 0x0051f6a0 / ?IgnoreChassis@@YA_NPAVGeometry@@PAX@Z)
bool IgnoreChassis(Geometry* geom, void* clientData)
{
    return geom->GetBody() != static_cast<Body*>(clientData);
}

// 0x0051db90 (PDB: 0x0051f6c0 / ?WheelJointDestroyed@@YAXPAXPAVJoint@@@Z)
void WheelJointDestroyed(void* clientData, Joint* /*joint*/)
{
    static_cast<Wheel*>(clientData)->joint = nullptr;
}

} // namespace

// 0x0051dc00..0x0051dd94 (PDB: 0x0051f6d0)
Vehicle::Vehicle(
    MultibodySystem* multibody,
    const VehicleParams* params,
    Body* chassis,
    const cdc::Vector3& localUp,
    const cdc::Vector3& localForward)
    : m_localUp(localUp)
    , m_localForward(localForward)
    , m_localRight()
    , m_multibody(multibody)
    , m_chassis(chassis)
    , m_params(params)
    , m_frontalArea(0.0f)
    , m_conicalJoint(nullptr)
    , m_numWheels(0)
    , m_steer(0.0f)
    , m_maxSteer(params->maxSteeringAngle)
    , m_gear(0)
    , m_engineRPM(params->rpmLow)
    , m_relativeMPH(0.0f)
    , m_mph(0.0f)
    , m_state(Unmounted)
    , m_nearGeomCB(IgnoreChassis)
    , m_nearGeomData(chassis)
    , m_nearMeshCB(nullptr)
    , m_nearMeshData(nullptr)
    , m_faceFlags(-1)
{
    cdc::Cross3(&m_localRight, m_localForward, m_localUp);
    for (Geometry* geom = m_chassis->GetFirstGeometry(); geom != nullptr; geom = m_chassis->GetNextGeometry(geom)) {
        m_frontalArea += geom->GetSurfaceArea() * 0.25f;
    }

    const cdc::Quat savedQuat = m_chassis->GetQuaternion();
    m_chassis->SetQuaternion(cdc::Quat::Identity());

    m_conicalJoint = m_multibody->CreateJoint();
    if (m_conicalJoint != nullptr) {
        m_conicalJoint->SetConicalLimit(
            nullptr,
            m_chassis,
            m_localUp,
            cdc::Vector3::Make(0.0f, 0.0f, 1.0f),
            m_params->maxTiltAngle * kDegToRad);
        m_conicalJoint->SetCollideConnected(true);
        m_conicalJoint->SetClientData(this);
    }

    m_chassis->SetQuaternion(savedQuat);
}

// 0x0051dda0 (PDB: 0x0051f8d0)
float Vehicle::OverrideReverseTorque(float torque)
{
    return torque;
}

// 0x0051ddb0 (PDB: 0x0051f8e0)
Vehicle::~Vehicle()
{
    if (m_conicalJoint != nullptr) {
        m_multibody->DestroyJoint(m_conicalJoint);
    }
    for (int i = 0; i < m_numWheels; ++i) {
        if (m_wheels[i].joint != nullptr) {
            m_multibody->DestroyJoint(m_wheels[i].joint);
        }
    }
}

// 0x0051de10 (PDB: 0x0051f940)
void Vehicle::SetNearGeometryCallback(bool (*cb)(Geometry*, void*), void* data)
{
    m_nearGeomCB = cb;
    m_nearGeomData = data;
}

// 0x0051de30 (PDB: 0x0051f960)
void Vehicle::SetNearMeshCallback(bool (*cb)(Mesh*, void*), void* data, short faceFlags)
{
    m_nearMeshCB = cb;
    m_nearMeshData = data;
    m_faceFlags = faceFlags;
}

// 0x0051de60 (PDB: 0x0051f990)
void Vehicle::Mount()
{
    m_state = Idle;
}

// 0x0051de70 (PDB: 0x0051f9a0)
void Vehicle::Dismount()
{
    m_state = Unmounted;
}

// 0x0051de80 (PDB: 0x0051f9b0)
void Vehicle::Die()
{
    m_state = Dead;
    if (m_conicalJoint != nullptr) {
        m_multibody->DestroyJoint(m_conicalJoint);
        m_conicalJoint = nullptr;
    }
    for (int i = 0; i < m_numWheels; ++i) {
        if (m_wheels[i].joint != nullptr) {
            m_multibody->DestroyJoint(m_wheels[i].joint);
            m_wheels[i].joint = nullptr;
        }
    }
}

// 0x0051def0 (PDB: 0x0051fa20)
cdc::Vector3 Vehicle::ComputeDragForce() const
{
    const cdc::Vector3 vel = m_chassis->GetLinearVelocity();
    const float speed = std::sqrt(cdc::Dot3(vel, vel));
    const float dynamicPressure = 0.5f * kDensityOfAir * m_frontalArea * speed;
    return m_localUp * (m_params->liftCoefficient * dynamicPressure) -
           vel * (m_params->dragCoefficient * dynamicPressure);
}

// 0x0051dfa0 (PDB: 0x0051fad0)
float Vehicle::ComputeTransmissionRatio() const
{
    float avgRadius = 0.0f;
    for (int i = 0; i < m_numWheels; ++i) {
        avgRadius += m_wheelParams[i]->torqueFraction * m_wheels[i].radius;
    }

    float targetSpeed;
    float finalGear;
    if (m_state == Reversing) {
        targetSpeed = kConvertFromMPH * m_params->maxReverseMPH;
        finalGear = m_params->gears[0];
    } else {
        targetSpeed = kConvertFromMPH * m_params->maxMPH;
        finalGear = m_params->gears[m_params->numGears - 1];
    }

    return m_params->rpmHigh / ((kConvertToRPM / avgRadius) * targetSpeed * finalGear);
}

// 0x0051e130 (PDB: 0x0051fc60)
void Vehicle::AddWheel(const WheelParams* params, const cdc::Vector3& anchor, float initialLength, float radius)
{
    m_wheelParams[m_numWheels] = params;
    Wheel& wheel = m_wheels[m_numWheels];
    wheel.anchor = anchor;
    wheel.initialLength = initialLength;
    wheel.radius = radius;
    wheel.joint = nullptr;
    wheel.face = nullptr;
    wheel.mesh = nullptr;
    wheel.brakeRamp = 0.0f;
    wheel.q = m_chassis->GetQuaternion();
    wheel.spinAngle = 0.0f;
    wheel.spinSpeed = 0.0f;
    wheel.suspensionForce = 0.0f;
    wheel.suspensionSpeed = 0.0f;
    wheel.length = params->springLength;
    wheel.floor = nullptr;
    wheel.contact = false;
    wheel.forwardSpeed = 0.0f;
    wheel.slideSpeed = 0.0f;

    const cdc::Vector3 worldAnchor = m_chassis->LocalToGlobalPoint(wheel.anchor);
    const cdc::Vector3 worldUp = wheel.q.Rotate(m_localUp);
    wheel.point = worldAnchor - worldUp * (wheel.length + wheel.radius);

    ++m_numWheels;
}

// 0x0051e240 (PDB: 0x0051fd70)
void Vehicle::ComputeMPH()
{
    const cdc::Quat q = m_chassis->GetQuaternion();
    const cdc::Vector3 worldFwd = q.Rotate(m_localForward);
    const cdc::Vector3 vel = m_chassis->GetLinearVelocity();

    m_mph = cdc::Dot3(worldFwd, vel) * kConvertToMPH;

    cdc::Vector3 floorVel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    float count = 0.0f;
    for (int i = 0; i < m_numWheels; ++i) {
        if (m_wheels[i].floor != nullptr) {
            floorVel = floorVel + m_wheels[i].floor->GetLinearVelocity();
            count += 1.0f;
        }
    }
    if (count > 0.0f) {
        floorVel *= (1.0f / count);
    }

    m_relativeMPH = cdc::Dot3(vel - floorVel, worldFwd) * kConvertToMPH;
}

// 0x0051e390 (PDB: 0x0051fec0)
void Vehicle::UpdateState(bool throttle, bool reverse)
{
    ComputeMPH();

    switch (m_state) {
    case Reversing:
        if (reverse) {
            if (m_relativeMPH > m_params->idleMPH) {
                m_state = Braking;
            }
        } else if (throttle) {
            if (m_relativeMPH < -m_params->idleMPH) {
                m_state = Braking;
            } else {
                m_state = Accelerating;
            }
        } else if (std::fabs(m_relativeMPH) <= m_params->idleMPH) {
            m_state = Idle;
        } else {
            m_state = Coasting;
        }
        break;

    case Idle:
        if (reverse) {
            m_state = Reversing;
        } else if (throttle) {
            m_state = Accelerating;
        } else if (std::fabs(m_relativeMPH) > m_params->idleMPH) {
            m_state = Coasting;
        }
        break;

    case Coasting:
        if (reverse) {
            if (m_relativeMPH > m_params->idleMPH) {
                m_state = Braking;
            } else {
                m_state = Reversing;
            }
        } else if (throttle) {
            if (m_relativeMPH <= m_params->idleMPH) {
                m_state = Braking;
            } else {
                m_state = Accelerating;
            }
        } else if (std::fabs(m_relativeMPH) <= m_params->idleMPH) {
            m_state = Idle;
        }
        break;

    case Braking:
        if (reverse) {
            if (m_relativeMPH <= m_params->idleMPH) {
                m_state = Reversing;
            }
        } else if (throttle) {
            if (m_relativeMPH >= -m_params->idleMPH) {
                m_state = Accelerating;
            }
        } else if (std::fabs(m_relativeMPH) <= m_params->idleMPH) {
            m_state = Idle;
        }
        break;

    case Accelerating:
        if (reverse) {
            if (m_relativeMPH > m_params->idleMPH) {
                m_state = Braking;
            }
        } else if (throttle) {
            if (m_relativeMPH < -m_params->idleMPH) {
                m_state = Braking;
            }
        } else if (std::fabs(m_relativeMPH) <= m_params->idleMPH) {
            m_state = Idle;
        } else {
            m_state = Coasting;
        }
        break;

    default:
        break;
    }
}

// 0x0051e620 (PDB: 0x00520150)
float Vehicle::ComputeDriveTorque(const cdc::Vector3& forward)
{
    float wheelRPM = 0.0f;
    for (int i = 0; i < m_numWheels; ++i) {
        Wheel& w = m_wheels[i];
        const cdc::Vector3 wheelFwd = w.q.Rotate(m_localForward);
        const cdc::Vector3 chassisVel = m_chassis->GlobalPointVelocity(w.point);
        const cdc::Vector3 floorVel =
            (w.floor != nullptr) ? w.floor->GlobalPointVelocity(w.point) : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        const float relFwd = cdc::Dot3(chassisVel - floorVel, wheelFwd);
        w.forwardSpeed = relFwd;
        w.spinSpeed = relFwd / w.radius;
        wheelRPM += m_wheelParams[i]->torqueFraction * w.spinSpeed * kConvertToRPM;
    }
    (void)forward;

    const float gearRatio = (m_state == Reversing) ? m_params->gears[0] : m_params->gears[m_gear];
    const float totalRatio = ComputeTransmissionRatio() * gearRatio;

    float rpm = std::fabs(wheelRPM) * totalRatio;
    const bool overRev = (rpm > m_params->rpmHigh);

    if (rpm > m_params->rpmHigh) {
        rpm = m_params->rpmHigh;
    }
    if (rpm < m_params->rpmLow) {
        rpm = m_params->rpmLow;
    }
    m_engineRPM = rpm;

    const float x0 = m_params->rpmLow;
    const float x1 = m_params->rpmMid;
    const float x2 = m_params->rpmHigh;
    const float y0 = m_params->torqueLow;
    const float y1 = m_params->torqueMid;
    const float y2 = m_params->torqueHigh;

    const float d0 = rpm - x0;
    const float d1 = rpm - x1;
    const float d2 = rpm - x2;

    const float interpTorque =
        (y0 * d1 * d2) / ((x0 - x1) * (x0 - x2)) +
        (y1 * d0 * d2) / ((x1 - x0) * (x1 - x2)) +
        (y2 * d0 * d1) / ((x2 - x0) * (x2 - x1));

    float engineTorque = interpTorque * kConvertFromNM;
    if (m_state == Reversing) {
        engineTorque = OverrideReverseTorque(engineTorque);
    }

    float outTorque = engineTorque * totalRatio;
    if (m_state == Reversing) {
        outTorque = -outTorque;
    }
    if (overRev) {
        outTorque = 0.0f;
    }

    if (m_state == Reversing) {
        m_gear = 0;
    } else if (m_engineRPM < m_params->downShiftRPM && m_gear > 0) {
        --m_gear;
    } else if (m_engineRPM > m_params->upShiftRPM && m_gear < m_params->numGears - 1) {
        ++m_gear;
    }

    return outTorque;
}

// 0x0051e8f0 (PDB: 0x00520420)
void Vehicle::Process(float timeStep, float steer, bool throttle, bool reverse)
{
    const float mass = m_chassis->GetMass();
    const float omega = m_params->suspensionFrequency * kConvertFromHz;
    const float kPerWheel = (1.0f / static_cast<float>(m_numWheels)) * mass;
    const float springK = kPerWheel * omega * omega;
    const float dampingC = 2.0f * kPerWheel * omega * m_params->suspensionDampingRatio;

    const cdc::Quat qChassis = m_chassis->GetQuaternion();
    const cdc::Vector3 worldFwd = qChassis.Rotate(m_localForward);
    const cdc::Vector3 worldUp = qChassis.Rotate(m_localUp);
    const cdc::Vector3 worldRight = qChassis.Rotate(m_localRight);

    UpdateState(throttle, reverse);
    m_chassis->AddForce(ComputeDragForce());
    const float driveTorque = ComputeDriveTorque(worldFwd);

    const float steerThresholdMPH = m_params->steeringFraction * m_params->maxMPH;
    float maxSteerDeg;
    if (m_relativeMPH < steerThresholdMPH) {
        maxSteerDeg = m_params->maxSteeringAngle;
    } else {
        float t = 0.0f;
        if (m_params->maxMPH > steerThresholdMPH) {
            t = (m_relativeMPH - steerThresholdMPH) / (m_params->maxMPH - steerThresholdMPH);
        }
        if (t > 1.0f) {
            t = 1.0f;
        } else if (t < 0.0f) {
            t = 0.0f;
        }
        maxSteerDeg = (1.0f - t) * m_params->maxSteeringAngle + t * m_params->reducedSteeringAngle;
    }
    m_maxSteer = maxSteerDeg * kDegToRad;

    const float maxSteerStep = timeStep * m_params->steeringRate * kSteerRateScale;
    const float desiredSteer = steer * m_maxSteer;
    if (desiredSteer > m_steer) {
        const float diff = desiredSteer - m_steer;
        m_steer += (diff < maxSteerStep) ? diff : maxSteerStep;
    } else {
        const float diff = m_steer - desiredSteer;
        m_steer -= (diff < maxSteerStep) ? diff : maxSteerStep;
    }
    if (m_steer > m_maxSteer) {
        m_steer = m_maxSteer;
    } else if (m_steer < -m_maxSteer) {
        m_steer = -m_maxSteer;
    }

    const float cosMaxSlope = std::cos(m_params->slopeSlide * kDegToRad);
    int contactCount = 0;

    for (int i = 0; i < m_numWheels; ++i) {
        const WheelParams* wp = m_wheelParams[i];
        Wheel& w = m_wheels[i];

        w.q = qChassis;
        if (wp->flags & WheelParams::STEER) {
            const float angle = (wp->flags & WheelParams::FRONT) ? m_steer : -m_steer;
            cdc::Quat steerQuat;
            steerQuat.Build(worldUp, angle);
            w.q = steerQuat * qChassis;
        }

        const cdc::Vector3 wheelFwd = w.q.Rotate(m_localForward);
        const cdc::Vector3 wheelRight = w.q.Rotate(m_localRight);
        const cdc::Vector3 worldAnchor = m_chassis->LocalToGlobalPoint(w.anchor);

        const float totalLen = w.radius + wp->springLength;
        cdc::Vector3 probeEnd = worldAnchor - worldUp * totalLen;
        Body* floorBody = nullptr;
        w.mesh = nullptr;
        w.face = nullptr;

        LineProbeReport report;
        const bool geomHit = m_multibody->LineProbeGeometries(
            &report,
            worldAnchor,
            probeEnd,
            SweepAndPrune::TEST_XY,
            m_nearGeomCB,
            m_nearGeomData);
        if (geomHit) {
            probeEnd = report.point;
            w.normal = report.normal;
            floorBody = report.geometry->GetBody();
        }

        const bool meshHit = m_multibody->LineProbeMeshes(
            &report,
            worldAnchor,
            probeEnd,
            m_nearMeshCB,
            m_nearMeshData,
            static_cast<unsigned char>(m_faceFlags));
        if (meshHit) {
            probeEnd = report.point;
            w.normal = report.normal;
            w.mesh = report.mesh;
            w.face = report.face;
        }

        w.point = probeEnd;
        w.contact = geomHit || meshHit;

        float forwardSpeedRaw = 0.0f;
        if (w.contact && (++contactCount, cdc::Dot3(worldUp, w.normal) > cosMaxSlope)) {
            if (m_state == Braking || m_state == Idle) {
                const float maxRamp = m_params->brakeRampUpTime * kTimeScale;
                const float nextRamp = w.brakeRamp + timeStep;
                w.brakeRamp = (nextRamp < maxRamp) ? nextRamp : maxRamp;
            } else {
                w.brakeRamp = 0.0f;
            }

            const float dist = cdc::Dot3(worldAnchor - probeEnd, worldUp);
            w.length = dist - w.radius;
            const float compression = w.length - wp->springLength;

            const cdc::Vector3 anchorPt =
                (m_state == Dead) ? probeEnd : (probeEnd + worldUp * (m_params->frictionOffset * dist));

            cdc::Vector3 relVel = m_chassis->GlobalPointVelocity(worldAnchor);
            if (floorBody != nullptr) {
                relVel = relVel - floorBody->GlobalPointVelocity(probeEnd);
            }

            w.slideSpeed = cdc::Dot3(relVel, wheelRight) * kConvertToMPH;
            w.suspensionSpeed = cdc::Dot3(relVel, worldUp) * kConvertToMPH;
            forwardSpeedRaw = cdc::Dot3(relVel, wheelFwd);

            if (m_state == Accelerating || m_state == Reversing) {
                const float wheelForce = (wp->torqueFraction * driveTorque) / w.radius;
                m_chassis->AddForce(wheelFwd * wheelForce, anchorPt);
            }

            float muFwd = wp->muForward;
            const float muLat = wp->muLateral;
            if (m_state == Braking || m_state == Idle || m_state == Unmounted) {
                muFwd = wp->muBrake;
                if (m_params->brakeRampUpTime > 0.0f && m_state != Unmounted) {
                    muFwd *= w.brakeRamp / (m_params->brakeRampUpTime * kTimeScale);
                }
            }

            const float wheelSpringK = wp->suspensionFactor * wp->suspensionFactor * springK;
            const float wheelDampingC = wp->suspensionFactor * dampingC;

            if (w.joint != nullptr && floorBody != w.floor) {
                m_multibody->DestroyJoint(w.joint);
                w.joint = nullptr;
            }

            if (w.joint != nullptr) {
                w.suspensionForce = cdc::Dot3(w.joint->GetReactionForce(), worldUp);
                w.joint->UpdateWheel2(
                    anchorPt,
                    wheelFwd,
                    wheelRight,
                    muFwd,
                    muLat,
                    worldUp,
                    compression,
                    wheelSpringK,
                    wheelDampingC);
            } else {
                w.suspensionForce = 0.0f;
                w.joint = m_multibody->CreateJoint();
                if (w.joint != nullptr) {
                    w.joint->SetWheel2(
                        floorBody,
                        m_chassis,
                        anchorPt,
                        wheelFwd,
                        wheelRight,
                        muFwd,
                        muLat,
                        worldUp,
                        compression,
                        wheelSpringK,
                        wheelDampingC);
                    w.joint->SetDestructionCallback(WheelJointDestroyed);
                    w.joint->SetClientData(&w);
                }
            }
        } else {
            if (w.joint != nullptr) {
                m_multibody->DestroyJoint(w.joint);
                w.joint = nullptr;
            }
            w.suspensionForce = 0.0f;
            w.suspensionSpeed = 0.0f;
            w.brakeRamp = 0.0f;
            forwardSpeedRaw = 0.0f;
            if (w.contact) {
                w.length = cdc::Dot3(worldAnchor - probeEnd, worldUp) - w.radius;
            } else {
                w.length = wp->springLength;
            }
        }

        w.floor = floorBody;
        w.spinAngle = std::fmod(w.spinAngle + (forwardSpeedRaw / w.radius) * timeStep, kTwoPi);
    }

    if (contactCount == 0) {
        const float airFactor = (m_steer / m_maxSteer) * (m_relativeMPH / m_params->maxMPH);
        m_chassis->AddTorque(worldUp * (airFactor * m_params->airSteerTorque * kConvertFromNM));
        m_chassis->AddForce(worldRight * (-airFactor * m_params->airSteerForce * kConvertFromN));
    }
}

// 0x0051f390 (PDB: 0x00520ec0)
float Vehicle::GetBrakeStrength() const
{
    float strength = 0.0f;
    for (int i = 0; i < m_numWheels; ++i) {
        strength += m_wheelParams[i]->torqueFraction * m_wheels[i].brakeRamp;
    }
    if (strength > 1.0f) {
        strength = 1.0f;
    } else if (strength < 0.0f) {
        strength = 0.0f;
    }
    return strength;
}

// 0x0051e080 (PDB: 0x0051fbb0)
Bike::Bike(
    MultibodySystem* multibody,
    const VehicleParams* params,
    Body* chassis,
    const cdc::Vector3& localUp,
    const cdc::Vector3& localForward)
    : Vehicle(multibody, params, chassis, localUp, localForward)
    , m_leanJoint(nullptr)
{
}

// 0x0051e5e0 (PDB: 0x00520110)
Bike::~Bike()
{
    if (m_leanJoint != nullptr) {
        m_multibody->DestroyJoint(m_leanJoint);
    }
}

// 0x0051e0c0 (PDB: 0x0051fbf0)
float Bike::OverrideReverseTorque(float /*torque*/)
{
    return m_params->bikeReverseTorque * kConvertFromNM;
}

// 0x0051e0e0 (PDB: 0x0051fc10)
void Bike::Die()
{
    Vehicle::Die();
    if (m_leanJoint != nullptr) {
        m_multibody->DestroyJoint(m_leanJoint);
        m_leanJoint = nullptr;
    }
}

// 0x0051f480 (PDB: 0x00520fb0)
void Bike::Process(float timeStep, float steer, bool throttle, bool reverse)
{
    Vehicle::Process(timeStep, steer, throttle, reverse);

    if (m_state == Reversing) {
        m_engineRPM = m_params->rpmLow;
    }

    if (m_leanJoint != nullptr) {
        m_multibody->DestroyJoint(m_leanJoint);
        m_leanJoint = nullptr;
    }

    if (m_state == Dead) {
        return;
    }

    float contactCount = 0.0f;
    cdc::Vector3 avgNormal = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < m_numWheels; ++i) {
        if (m_wheels[i].contact) {
            avgNormal = avgNormal + m_wheels[i].normal;
            contactCount += 1.0f;
        }
    }
    if (contactCount > 0.0f) {
        avgNormal *= (1.0f / contactCount);
    }

    const cdc::Quat qChassis = m_chassis->GetQuaternion();
    const cdc::Vector3 worldFwd = qChassis.Rotate(m_localForward);
    const cdc::Vector3 worldUp = qChassis.Rotate(m_localUp);

    float leanFraction = 1.0f;
    if (m_params->bikeLeanFraction > 0.0f) {
        leanFraction = std::fabs(m_relativeMPH) / (m_params->maxMPH * m_params->bikeLeanFraction);
        if (leanFraction > 1.0f) {
            leanFraction = 1.0f;
        } else if (leanFraction < 0.0f) {
            leanFraction = 0.0f;
        }
    }

    cdc::Vector3 targetUp = m_localUp;
    if (contactCount == 2.0f) {
        targetUp = m_localUp * (1.0f - leanFraction) + avgNormal * leanFraction;
    }

    cdc::Vector3 axisY;
    cdc::Cross3(&axisY, worldFwd, targetUp);
    if (axisY.IsZero3()) {
        return;
    }
    axisY.Normalize3();

    cdc::Vector3 axisZ;
    cdc::Cross3(&axisZ, axisY, worldFwd);
    axisZ.Normalize3();

    const float currentAngle = std::atan2(cdc::Dot3(worldUp, axisY), cdc::Dot3(worldUp, axisZ));
    float targetAngle = 0.0f;
    if (contactCount > 0.0f) {
        targetAngle = -(m_steer / m_maxSteer) * leanFraction * m_params->bikeLeanAngle * kDegToRad;
    }

    m_leanJoint = m_multibody->CreateJoint();
    if (m_leanJoint != nullptr) {
        m_leanJoint->SetAngularMotor(nullptr, m_chassis, worldFwd);
        m_leanJoint->SetCollideConnected(true);
        m_leanJoint->SetMotorMaxForce(0, m_params->bikeLeanTorque * kConvertFromNM);
        m_leanJoint->SetMotor(0, ((targetAngle - currentAngle) / timeStep) * 0.1f);
        m_leanJoint->SetClientData(this);
    }
}
