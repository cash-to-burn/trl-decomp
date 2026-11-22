#include "game/Objects/rigidbodycompound.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Objects/rigidbodyutil.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/miniInstance.h"
#include "game/player/player.h"
#include "game/script.h"
#include "game/spline.h"
#include "game/state.h"

#include <cstring>

struct evSetJointMotorData;

extern MultibodySystem* gMultibodySystem; // 0x01116f50
extern unsigned int INSTANCE_QueryArg;    // 0x010c5e40 (PDB: 0x01116b80)

// 0x004383a0 (PDB: 0x00439570 / ?FX_EndFXInstanceEffects@@YAXPAUBaseInstance@@H@Z)
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int modelId);
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);
// 0x00531eb0 (PDB: 0x00533b80 / ?OBJ_SetRADScanTarget@@YAXPAUInstance@@_N@Z)
extern void OBJ_SetRADScanTarget(Instance* instance, bool scanTarget);

enum JointSoundSource {
    JSS_FORCE = 0,
    JSS_VELOCITY = 1,
    JSS_ROPE = 2,
};

struct PhysicsSoundSystem {
    // 0x005c6af0 (PDB: 0x005c90a0 / ?AddJoint@PhysicsSoundSystem@@QAE_NPBVJoint@@AAULayeredSound@@W4JointSoundSource@@@Z)
    bool AddJoint(const Joint* joint, LayeredSound& sound, JointSoundSource source);
    // 0x005c6b40 (PDB: 0x005c90f0 / ?RemoveJoint@PhysicsSoundSystem@@QAEXPBVJoint@@@Z)
    void RemoveJoint(const Joint* joint);
};

extern PhysicsSoundSystem gPhysicsSoundSystem; // 0x0114d1a4

namespace {

// PDB: ModelTarget (size: 0x20, TI: 0x59d3)
struct ModelTarget {
    /* 0x00 */ uint16_t segment;
    /* 0x02 */ uint16_t flags;
    /* 0x04 */ float px;
    /* 0x08 */ float py;
    /* 0x0c */ float pz;
    /* 0x10 */ float rx;
    /* 0x14 */ float ry;
    /* 0x18 */ float rz;
    /* 0x1c */ unsigned int uniqueId;
};
static_assert(sizeof(ModelTarget) == 0x20, "ModelTarget size mismatch");

static constexpr float kDegToRad = 0.0174532924f;        // 0x00f17170 / 0x00f05040
static constexpr float kDegPerFrameToRadSec = 0.00058177643f; // 0x00f17174
static constexpr float kUnitScale = 1.0f;                // 0x00f17178
static constexpr float kRadToDeg = 57.2957802f;          // 0x00f1717c
static constexpr float kFramesPerSec = 30.0f;            // 0x00f17180
static constexpr float kRadSecToDegPerFrame = 1718.87329f; // 0x00f17184
static constexpr float kFrameScale = 0.0333333351f;      // 1 / 30 s (0x00f05058 / 0x3d088889)
static constexpr float kVelEpsSq = 0.001f;               // 0x00efda40
static constexpr float kMaxFloat = 3.402823466e+38f;     // 0x7f7fffff

// 0x00537230 (PDB: 0x00538f50 / RbCompoundJointDestroyCallback)
void RbCompoundJointDestroyCallback(void* clientData, Joint* joint)
{
    RbCompoundJointClientData* cd = static_cast<RbCompoundJointClientData*>(clientData);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(cd->mainInstance->extraData);
    if (data->joints[cd->jointId] == joint) {
        data->joints[cd->jointId] = nullptr;
    }
}

// 0x00537260 (PDB: 0x00538f80 / RIGIDBODYCOMPOUND_SetSplineJointPlayback)
// Note: Retail body at 0x00537260 jumps to SecuROM stub (ds:0x1bf5cc4).
void RIGIDBODYCOMPOUND_SetSplineJointPlayback(Instance* instance, int16_t playback)
{
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    data->splineJointData.playback = static_cast<uint8_t>(playback);
}

// 0x005372c0 (PDB: 0x00538fe0 / RIGIDBODYCOMPOUND_HookupLinkN)
void RIGIDBODYCOMPOUND_HookupLinkN(
    int jointIndex,
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data)
{
    const RigidBodyCompoundJoint* jointProp = prop->GetJointList()[jointIndex];
    if (jointProp->jointType != RCJT_Link) {
        return;
    }

    Joint* joint = gMultibodySystem->CreateJoint();
    data->jointClientData[jointIndex].mainInstance = instance;
    data->jointClientData[jointIndex].jointId = jointIndex;
    joint->SetClientData(&data->jointClientData[jointIndex]);
    joint->SetDestructionCallback(RbCompoundJointDestroyCallback);

    Joint* j0 = data->joints[jointProp->linkJoint0];
    Joint* j1 = data->joints[jointProp->linkJoint1];
    if (!j0 || !j1) {
        data->joints[jointIndex] = nullptr;
        return;
    }

    float ratio = jointProp->linkJointRatio;
    const bool isRev0 = (j0->GetType() == Joint::RevoluteJoint);
    const bool isRev1 = (j1->GetType() == Joint::RevoluteJoint);
    if ((isRev0 || isRev1) && !(isRev0 && isRev1)) {
        ratio *= kDegToRad;
    }

    joint->SetLink(j0, j1, ratio);
    joint->SetCollideConnected((jointProp->flags >> 6) & 1u);
    data->joints[jointIndex] = joint;
}

// 0x00537400 (PDB: 0x00539120 / RIGIDBODYCOMPOUND_SaveJoints)
void RIGIDBODYCOMPOUND_SaveJoints(
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData)
{
    for (int i = 0; i < prop->numJoints; ++i) {
        Joint* joint = data->joints[i];
        JointSaveData* sj = &saveData->jointData[i];
        if (!joint || (data->jointDestroyedBits & (1u << i)) != 0u) {
            sj->jointSaveFlags |= JSF_Destroyed;
            continue;
        }

        if (joint->IsMotorEnabled(0)) {
            sj->jointSaveFlags |= JSF_Motor0Enabled;
        }
        if (joint->IsMotorEnabled(1)) {
            sj->jointSaveFlags |= JSF_Motor1Enabled;
        }
        if (joint->IsMotorEnabled(2)) {
            sj->jointSaveFlags |= JSF_Motor2Enabled;
        }

        for (int axis = 0; axis < 3; ++axis) {
            sj->genericJoint.motorVelocity[axis] = joint->GetMotor(axis);
            sj->genericJoint.motorMaxForce[axis] = joint->GetMotorMaxForce(axis);
        }

        if (joint->IsLimitEnabled(0)) {
            sj->jointSaveFlags |= JSF_Limit0Enabled;
        }
        if (joint->IsLimitEnabled(1)) {
            sj->jointSaveFlags |= JSF_Limit1Enabled;
        }
        if (joint->IsLimitEnabled(2)) {
            sj->jointSaveFlags |= JSF_Limit2Enabled;
        }

        for (int axis = 0; axis < 3; ++axis) {
            joint->GetLimit(axis, sj->genericJoint.limitMin[axis], sj->genericJoint.limitMax[axis]);
        }

        if (joint->GetType() == Joint::LinkJoint) {
            joint->GetLinkData(sj->linkCoord1, sj->linkCoord2);
        }
    }
}

// 0x005379c0 (PDB: 0x005396e0 / RIGIDBODYCOMPOUND_UnInit)
void RIGIDBODYCOMPOUND_UnInit(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);

    instance->iflags2 &= ~0x08000000;
    RIGIDBODYCOMPOUND_DestroyAtoms(instance);

    for (int i = 0; i < prop->numJoints; ++i) {
        data->joints[i] = nullptr;
    }

    if (data->atomProps) {
        cdc::Alloc::Default()->Free(data->atomProps);
    }
}

// 0x00538260 (PDB: 0x00539f80 / RIGIDBODYCOMPOUND_HookupSplineJoint)
void RIGIDBODYCOMPOUND_HookupSplineJoint(
    Instance* instance,
    Body* body,
    Joint* joint,
    int jointIndex)
{
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    const RigidBodyCompoundJoint* jointProp = prop->GetJointList()[jointIndex];
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);

    RIGIDBODYCOMPOUND_SetSplineJointPlayback(instance, static_cast<int16_t>(jointProp->splinePlayback));
    data->splineJointData.velocityOverride = jointProp->splineVelocityOverride * kFrameScale;
    data->splineJointData.state = jointProp->splineState;
    data->splineJointData.jointIndex = static_cast<int8_t>(jointIndex);
    data->splineJointData.maxMotorForce =
        (jointProp->splineMaxMotorForce >= 0.0f) ? jointProp->splineMaxMotorForce : kMaxFloat;

    MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
    spline->SetFrameNumber(0.0f);

    const cdc::Vector3 anchor = spline->positional ? spline->GetPoint() : body->GetPosition();
    if (spline->AtBegin()) {
        data->splineJointData.status = SplineJointAtBegin;
    } else if (spline->AtEnd()) {
        data->splineJointData.status = SplineJointAtEnd;
    } else {
        data->splineJointData.status = SplineJointBetween;
    }

    joint->SetSpline(body, anchor, RigidBodySplineJointCallback);
}

// 0x00538510 (PDB: 0x0053a230 / RIGIDBODYCOMPOUND_HookupJointN)
void RIGIDBODYCOMPOUND_HookupJointN(
    int jointIndex,
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data)
{
    const RigidBodyCompoundJoint* jointProp = prop->GetJointList()[jointIndex];
    if (jointProp->jointType == RCJT_Link) {
        return;
    }

    cdc::Matrix jointMat;
    if (jointProp->jointType == RCJT_Spline) {
        if (!SCRIPT_GetMultiSpline(instance)) {
            data->joints[jointIndex] = nullptr;
            return;
        }
        jointMat.Identity();
    } else if (jointProp->jointMarker >= 0) {
        if (instance->matrix) {
            jointMat = instance->matrix[jointProp->jointMarker];
        } else {
            jointMat.Identity();
        }
    } else {
        cdc::Matrix tempMat;
        if (COLLIDE_GetHMarkerTransformFromID(instance, -static_cast<int>(jointProp->jointMarker), &tempMat, false)) {
            jointMat = tempMat;
        } else {
            jointMat.Identity();
        }
    }

    Joint* joint = gMultibodySystem->CreateJoint();
    data->jointClientData[jointIndex].mainInstance = instance;
    data->jointClientData[jointIndex].jointId = jointIndex;
    joint->SetClientData(&data->jointClientData[jointIndex]);
    joint->SetDestructionCallback(RbCompoundJointDestroyCallback);

    Body* body0 = (jointProp->model0 < 0xffu) ? data->atomGroup.atoms[jointProp->model0]->body : nullptr;
    Body* body1 = data->atomGroup.atoms[jointProp->model1]->body;

    float limitScale[3] = {kUnitScale, kUnitScale, kUnitScale};
    float velScale[3] = {kFrameScale, kFrameScale, kFrameScale};
    float softness[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

    const cdc::Vector3 axisX = cdc::Vector3::Make(jointMat.col0.x, jointMat.col0.y, jointMat.col0.z, 0.0f);
    const cdc::Vector3 axisY = cdc::Vector3::Make(jointMat.col1.x, jointMat.col1.y, jointMat.col1.z, 0.0f);
    const cdc::Vector3 axisZ = cdc::Vector3::Make(jointMat.col2.x, jointMat.col2.y, jointMat.col2.z, 0.0f);
    const cdc::Vector3 anchor = cdc::Vector3::Make(jointMat.col3.x, jointMat.col3.y, jointMat.col3.z, 1.0f);

    switch (jointProp->jointType) {
    case RCJT_Revolute:
        limitScale[0] = kDegToRad;
        velScale[0] = kDegPerFrameToRadSec;
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        joint->SetRevolute(body0, body1, anchor, axisZ);
        break;

    case RCJT_Prismatic:
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        joint->SetPrismatic(body0, body1, anchor, axisZ);
        break;

    case RCJT_Planar:
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        joint->SetPlanar(body0, body1, anchor, axisY, axisX);
        break;

    case RCJT_Spherical:
        softness[1] = softness[2] = softness[4] = jointProp->linearSoftness;
        joint->SetSpherical(body0, body1, anchor);
        break;

    case RCJT_Universal:
        limitScale[0] = limitScale[2] = kDegToRad;
        velScale[0] = velScale[2] = kDegPerFrameToRadSec;
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        joint->SetUniversal(body0, body1, anchor, axisZ, axisY);
        break;

    case RCJT_Swing:
        limitScale[1] = limitScale[2] = kDegToRad;
        velScale[1] = velScale[2] = kDegPerFrameToRadSec;
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        joint->SetSwing(body0, body1, anchor, axisZ, axisY);
        break;

    case RCJT_Cartesian:
        softness[1] = softness[2] = softness[4] = jointProp->angularSoftness;
        joint->SetCartesian(body0, body1, anchor);
        break;

    case RCJT_Weld:
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        joint->SetWeld(body0, body1, anchor);
        break;

    case RCJT_PointMotor:
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        joint->SetPointMotor(body0, body1, anchor, anchor);
        break;

    case RCJT_Spline: {
        MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
        if (!spline || (!spline->positional && !spline->rotational)) {
            gMultibodySystem->DestroyJoint(joint);
            data->joints[jointIndex] = nullptr;
            return;
        }
        softness[0] = softness[1] = softness[2] = jointProp->linearSoftness;
        softness[3] = softness[4] = softness[5] = jointProp->angularSoftness;
        RIGIDBODYCOMPOUND_HookupSplineJoint(instance, body1, joint, jointIndex);
        break;
    }

    default:
        break;
    }

    joint->SetSoftness(softness);
    joint->SetStepIterations(jointProp->iterations);
    joint->SetRelaxation(jointProp->relaxation);
    joint->SetCollideConnected((jointProp->flags >> 6) & 1u);
    joint->SetSmoothLimits((jointProp->flags >> 7) & 1u);

    joint->SetLimit(0, jointProp->limitLow0 * limitScale[0], jointProp->limitHigh0 * limitScale[0]);
    joint->EnableLimit(0, (jointProp->flags & RigidBodyCompoundJoint::LimitEnable0) != 0);

    joint->SetLimit(1, jointProp->limitLow1 * limitScale[1], jointProp->limitHigh1 * limitScale[1]);
    joint->EnableLimit(1, (jointProp->flags & RigidBodyCompoundJoint::LimitEnable1) != 0);

    joint->SetLimit(2, jointProp->limitLow2 * limitScale[2], jointProp->limitHigh2 * limitScale[2]);
    joint->EnableLimit(2, (jointProp->flags & RigidBodyCompoundJoint::LimitEnable2) != 0);

    const float maxF0 = (jointProp->motorMaxForce0 >= 0.0f) ? jointProp->motorMaxForce0 : kMaxFloat;
    joint->SetMotor(0, jointProp->motorVel0 * velScale[0]);
    joint->SetMotorMaxForce(0, maxF0);
    joint->EnableMotor(0, (jointProp->flags & RigidBodyCompoundJoint::MotorEnable0) != 0);

    const float maxF1 = (jointProp->motorMaxForce1 >= 0.0f) ? jointProp->motorMaxForce1 : kMaxFloat;
    joint->SetMotor(1, jointProp->motorVel1 * velScale[1]);
    joint->SetMotorMaxForce(1, maxF1);
    joint->EnableMotor(1, (jointProp->flags & RigidBodyCompoundJoint::MotorEnable1) != 0);

    const float maxF2 = (jointProp->motorMaxForce2 >= 0.0f) ? jointProp->motorMaxForce2 : kMaxFloat;
    joint->SetMotor(2, jointProp->motorVel2 * velScale[2]);
    joint->SetMotorMaxForce(2, maxF2);
    joint->EnableMotor(2, (jointProp->flags & RigidBodyCompoundJoint::MotorEnable2) != 0);

    data->joints[jointIndex] = joint;

    if (jointProp->sound &&
        gPhysicsSoundSystem.AddJoint(joint, *jointProp->sound, static_cast<JointSoundSource>(jointProp->soundSource))) {
        joint->SetHasLimitListener(true);
    }
}

// 0x00538cb0 (PDB: 0x0053a9d0 / RIGIDBODYCOMPOUND_HookupJoints)
// Note: Retail body at 0x00538cb0 jumps to SecuROM stub (ds:0x1bf5cdc).
void RIGIDBODYCOMPOUND_HookupJoints(Instance* instance)
{
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);

    for (int i = 0; i < prop->numJoints; ++i) {
        RIGIDBODYCOMPOUND_HookupJointN(i, instance, prop, data);
    }
    for (int i = 0; i < prop->numJoints; ++i) {
        RIGIDBODYCOMPOUND_HookupLinkN(i, instance, prop, data);
    }
}

void DetachUnlinkedAtom(RigidBodyCompoundData* data, const RigidBodyCompoundProp* prop, const AtomProp* atomProps, int atomIdx)
{
    if (atomIdx < data->atomGroup.numAtoms && !AnyJointsAttachedToAtom(data, prop, atomIdx)) {
        RBUTIL_Detach(atomIdx, data->atomGroup, atomProps);
    }
}

// 0x00539120 (PDB: 0x0053ae40 / RIGIDBODYCOMPOUND_Idle)
Message* RIGIDBODYCOMPOUND_Idle(Instance* instance, Message* message)
{
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    const AtomProp* atomProps = data->atomProps ? data->atomProps : prop->atomProps;
    const int msgId = message->ID;

    switch (msgId) {
    case 0x40003:
        data->flags |= RIGIDBODYCOMPOUND_AnimIsPlaying;
        GenericPlayHostAnimationData(
            reinterpret_cast<evActionPlayHostAnimationData*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x4000a:
        STREAM_SetInstancePosition(
            instance, *reinterpret_cast<const cdc::Vector3*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x4000b:
        INSTANCE_SetRotation(instance, *reinterpret_cast<const cdc::Euler*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x40013:
    case 0x400a0:
        if (message->Data) {
            RIGIDBODY_HideAtoms(
                instance,
                reinterpret_cast<const evHideAtomData*>(static_cast<uintptr_t>(message->Data)),
                data->atomGroup.atoms,
                data->atomGroup.numAtoms);
        }
        return nullptr;

    case 0x40084:
        OBJ_SetRADScanTarget(instance, message->Data != 0);
        return nullptr;

    case 0x400a2:
        if (message->Data) {
            RBUTIL_SetAtomStateDead(instance, message->Data, &data->atomGroup, atomProps);
        }
        return nullptr;

    case 0x400a3:
        RBUTIL_GetAtomData(
            instance,
            reinterpret_cast<evGetAtomDataData*>(static_cast<uintptr_t>(message->Data)),
            &data->atomGroup,
            atomProps);
        return nullptr;

    case 0x100007: {
        const evControlSaveDataData* incoming =
            reinterpret_cast<const evControlSaveDataData*>(static_cast<uintptr_t>(message->Data));
        evControlSaveDataData* storage = gSaveDataWorkSpace.GetStorage(incoming->length);
        RigidBodySaveData* saveData = static_cast<RigidBodySaveData*>(storage->data);
        std::memcpy(saveData, incoming->data, static_cast<size_t>(incoming->length));
        saveData->atomData = reinterpret_cast<AtomSaveData*>(saveData + 1);
        saveData->jointData = reinterpret_cast<JointSaveData*>(saveData->atomData + data->atomGroup.numAtoms);
        RIGIDBODYCOMPOUND_RestoreAll(instance, prop, data, saveData);
        return nullptr;
    }

    case 0x100008:
        data->m_fakeIntroPos += *reinterpret_cast<const cdc::Vector3*>(static_cast<uintptr_t>(message->Data));
        return nullptr;

    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~2;
        return nullptr;

    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 2;
        return nullptr;

    case 0x800083: {
        evExternalForceData* forceData =
            reinterpret_cast<evExternalForceData*>(static_cast<uintptr_t>(message->Data));
        if (forceData->pAtom) {
            if (forceData->pAtom->owner == instance && forceData->pAtom->body) {
                ApplyForceToAtom(forceData->pAtom, forceData);
            }
            return nullptr;
        }
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            if (data->atomGroup.atoms[i]) {
                ApplyForceToAtom(data->atomGroup.atoms[i], forceData);
            }
        }
        return nullptr;
    }

    case 0x800088:
        instance->iflags3 |= 2;
        return nullptr;

    case 0x800089:
        instance->iflags3 &= ~2;
        return nullptr;

    case 0x8000a3: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        Joint* joint = data->joints[jd->jointNum];
        if (!joint) {
            return nullptr;
        }
        float scale = kDegPerFrameToRadSec;
        const Joint::Type jt = joint->GetType();
        if (jt == Joint::RevoluteJoint || jt == Joint::PrismaticJoint || jt == Joint::PlanarJoint ||
            jt == Joint::UniversalJoint || jt == Joint::SwingJoint || jt == Joint::CartesianJoint) {
            if (jt == Joint::PrismaticJoint || jt == Joint::CartesianJoint ||
                (jt == Joint::PlanarJoint && jd->limitOrMotorNum < 2) ||
                (jt == Joint::SwingJoint && jd->limitOrMotorNum == 0)) {
                scale = kFrameScale;
            }
        }
        joint->SetMotor(jd->limitOrMotorNum, static_cast<float>(jd->value1) * scale);
        return nullptr;
    }

    case 0x8000a4: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        Joint* joint = data->joints[jd->jointNum];
        if (joint) {
            joint->SetMotorMaxForce(jd->limitOrMotorNum, static_cast<float>(jd->value1));
        }
        return nullptr;
    }

    case 0x8000a5: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        Joint* joint = data->joints[jd->jointNum];
        if (joint) {
            joint->EnableLimit(jd->limitOrMotorNum, jd->value1 != 0);
        }
        return nullptr;
    }

    case 0x8000a6: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        Joint* joint = data->joints[jd->jointNum];
        if (!joint) {
            return nullptr;
        }
        float scale = kDegToRad;
        const Joint::Type jt = joint->GetType();
        if (jt == Joint::PrismaticJoint || jt == Joint::CartesianJoint ||
            (jt == Joint::PlanarJoint && jd->limitOrMotorNum < 2) ||
            (jt == Joint::SwingJoint && jd->limitOrMotorNum == 0)) {
            scale = kUnitScale;
        }
        joint->SetLimit(
            jd->limitOrMotorNum,
            static_cast<float>(jd->value1) * scale,
            static_cast<float>(jd->value2) * scale);
        return nullptr;
    }

    case 0x8000a8: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        Joint* joint = data->joints[jd->jointNum];
        if (joint) {
            joint->SetCollideConnected(jd->value1 != 0);
            joint->EnableLimit(jd->limitOrMotorNum, jd->value1 != 0);
        }
        return nullptr;
    }

    case 0x8000b0: {
        const float* vec = reinterpret_cast<const float*>(static_cast<uintptr_t>(message->Data));
        const cdc::Vector3 vel = cdc::Vector3::Make(vec[0], vec[1], vec[2]) * kFrameScale;
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            BaseInstance* atom = data->atomGroup.atoms[i];
            if (atom && atom->body) {
                atom->body->SetLinearVelocity(vel);
            }
        }
        return nullptr;
    }

    case 0x8000b1:
        RBUTIL_HandleWakeup(message, data->atomGroup);
        return nullptr;

    case 0x8000b2:
        RBUTIL_HandleDestroyAtom(message, data->atomGroup);
        return nullptr;

    case 0x8000b4:
        RIGIDBODYCOMPOUND_SetSplineJointPlayback(instance, static_cast<int16_t>(message->Data & 0xff));
        return nullptr;

    case 0x8000b5:
        data->splineJointData.state = static_cast<uint8_t>(message->Data & 0xff);
        return nullptr;

    case 0x8000b7:
        data->splineJointData.velocityOverride = static_cast<float>(message->Data) * kFrameScale;
        return nullptr;

    case 0x8000b8:
        data->splineJointData.maxMotorForce = (message->Data < 0) ? kMaxFloat : static_cast<float>(message->Data);
        return nullptr;

    case 0x8000ba: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        const int jointIdx = jd->jointNum;
        if (!data->joints[jointIdx]) {
            return nullptr;
        }
        gPhysicsSoundSystem.RemoveJoint(data->joints[jointIdx]);
        gMultibodySystem->DestroyJoint(data->joints[jointIdx]);
        data->joints[jointIdx] = nullptr;
        data->jointDestroyedBits |= (1u << jointIdx);

        if ((data->flags & RIGIDBODYCOMPOUND_AnimIsPlaying) != 0) {
            if (prop->soundHooks.flags & 0x2) {
                RIGIDBODYCOMPOUND_StopAnim(instance);
                RIGIDBODYCOMPOUND_PlayBreakAnim(instance);
            } else if (prop->soundHooks.flags & 0x4) {
                int destroyedCount = 0;
                for (int i = 0; i < prop->numJoints; ++i) {
                    if ((data->jointDestroyedBits & (1u << i)) != 0u) {
                        ++destroyedCount;
                        if (destroyedCount >= prop->numJoints) {
                            break;
                        }
                    }
                }
                if (destroyedCount == prop->numJoints) {
                    RIGIDBODYCOMPOUND_StopAnim(instance);
                    RIGIDBODYCOMPOUND_PlayBreakAnim(instance);
                }
            }
        }

        const RigidBodyCompoundJoint* jointProp = prop->GetJointList()[jointIdx];
        if (jointProp->model0 != 0xffu) {
            DetachUnlinkedAtom(data, prop, atomProps, jointProp->model0);
        }
        if (jointProp->model1 != 0xffu) {
            DetachUnlinkedAtom(data, prop, atomProps, jointProp->model1);
        }
        return nullptr;
    }

    case 0x8000bc: {
        const evRigidBodyJointData* jd =
            reinterpret_cast<const evRigidBodyJointData*>(static_cast<uintptr_t>(message->Data));
        Joint* joint = data->joints[jd->jointNum];
        if (joint) {
            joint->EnableMotor(jd->limitOrMotorNum, jd->value1 != 0);
        }
        if (jd->value1 != 0) {
            if ((prop->soundHooks.flags & 0x8) && !(data->flags & RIGIDBODYCOMPOUND_AnimIsPlaying) &&
                prop->soundHooks.idleAnim != 0xffu) {
                OBJ_PlayAnimLoop(instance, prop->soundHooks.idleAnim);
                data->flags |= RIGIDBODYCOMPOUND_AnimIsPlaying;
            }
        } else if ((prop->soundHooks.flags & 0x10) && (data->flags & RIGIDBODYCOMPOUND_AnimIsPlaying)) {
            RIGIDBODYCOMPOUND_StopAnim(instance);
        }
        return nullptr;
    }

    case 0x800150:
        if (message->Data > -1 && message->Data < 7) {
            instance->iflags3 |= static_cast<int>((0u << message->Data) & 0xffffu);
        }
        return nullptr;

    case 0x800151:
        if (message->Data > -1 && message->Data < 7) {
            instance->iflags3 &= ~static_cast<int>((0u << message->Data) & 0xffffu);
        }
        return nullptr;

    case 0x800152:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x800170:
        RBUTIL_SetAtomState(
            instance,
            reinterpret_cast<const evSetAtomStateData*>(static_cast<uintptr_t>(message->Data)),
            &data->atomGroup,
            atomProps);
        return nullptr;

    case 0x800301:
        RBUTIL_GetManualKnockback(
            instance,
            reinterpret_cast<GetManualKnockbackData*>(static_cast<uintptr_t>(message->Data)),
            prop->manualKnockback.detectorRadius,
            prop->manualKnockback.throwEnergy);
        return nullptr;

    case 0x1000000: {
        evMonsterHitData* hitData =
            reinterpret_cast<evMonsterHitData*>(static_cast<uintptr_t>(message->Data));
        SetWasHitData(hitData, data->wasHitData);
        data->wasHitData.iLastHitAtom = -1;
        if (hitData->atom) {
            for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
                if (data->atomGroup.atoms[i] == hitData->atom) {
                    data->wasHitData.iLastHitAtom = static_cast<int16_t>(i);
                    break;
                }
            }
        }
        RBUTIL_HandleHitAtoms(message, data->atomGroup, atomProps);
        return nullptr;
    }

    default:
        return message;
    }
}

// 0x0053a920 (PDB: 0x0053c690 / RIGIDBODYCOMPOUND_ReallyInit)
void RIGIDBODYCOMPOUND_ReallyInit(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    if (instance->intro) {
        instance->initialPos = instance->intro->position;
        instance->oldPos = instance->intro->position;
        instance->position = instance->intro->position;
        instance->oldRotation = instance->intro->rotation;
        instance->rotation = instance->intro->rotation;
    }

    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(
        cdc::Alloc::Default()->Alloc(sizeof(RigidBodyCompoundData), cdc::kMemTagDefault));
    instance->extraData = data;
    std::memset(data, 0, sizeof(RigidBodyCompoundData));

    data->state.mode = 0x1001u;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, RIGIDBODYCOMPOUND_Idle, 0u);

    data->flags = 0;
    data->wasHitData.lastHitTime = 0u;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;
    data->jointDestroyedBits = static_cast<unsigned int>(-1);
    data->splineJointData.jointIndex = -1;
    data->splineJointData.maxMotorForce = kMaxFloat;
    data->splineJointData.status = SplineJointBetween;
    data->splineJointData.state = SplineJointStateForward;
    data->splineJointData.playback = SplineJointPlaybackPingPong;
    data->splineJointData.currentMotorForce = 0.0f;
    data->splineJointData.currentVelocity = 0.0f;
    data->splineJointData.velocityOverride = 0.0f;
    data->atomProps = nullptr;
    data->m_fakeIntroPos = instance->position;

    if (!prop->atomProps) {
        const int numModels = instance->object->numModels;
        data->atomProps = static_cast<AtomProp*>(
            cdc::Alloc::Default()->Alloc(static_cast<size_t>(numModels) * sizeof(AtomProp), cdc::kMemTagDefault));
        std::memset(data->atomProps, 0, static_cast<size_t>(numModels) * sizeof(AtomProp));
        for (int i = 0; i < numModels; ++i) {
            data->atomProps[i].modelIndex = static_cast<uint8_t>(i);
            data->atomProps[i].rigidBodyProp = prop->rigidBodyProp;
        }
    }

    instance->object->oflags |= 0x40000000;
    if (instance->body || instance->animatedGeoms) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }

    if (prop->rigidBodyProp && (instance->object->oflags2 & 0x200000u) != 0u) {
        RIGIDBODYCOMPOUND_CreateAtoms(instance);
        RIGIDBODYCOMPOUND_CreateRigidBodiesForEachAtom(instance);
        RIGIDBODYCOMPOUND_HookupJoints(instance);
        data->jointDestroyedBits = 0u;
    }

    instance->iflags2 |= 0x08000000;
    instance->maxCheckeeDistance = 4096.0f;

    if (prop->soundHooks.idleAnim != 0xffu && (prop->soundHooks.flags & 0x1) != 0) {
        OBJ_PlayAnimLoop(instance, prop->soundHooks.idleAnim);
        data->flags |= RIGIDBODYCOMPOUND_AnimIsPlaying;
    }

    OBJ_InitRADData(instance);
}

int QueryJointMetric(const Joint* joint, float (Joint::*getter)() const, float scale)
{
    if (!joint) {
        return 0;
    }
    return static_cast<int>((joint->*getter)() * scale);
}

} // namespace

// 0x00537580 (PDB: 0x005392a0 / ?RIGIDBODYCOMPOUND_CreateRigidBodiesForEachAtom@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_CreateRigidBodiesForEachAtom(Instance* instance)
{
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    AtomProp* atomProps = data->atomProps ? data->atomProps : prop->atomProps;
    const cdc::Vector3 zeroVel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    RBUTIL_CreateRigidBodies(data->atomGroup, zeroVel, false, atomProps, AtomState::JointControlled);
}

// 0x00537610 (PDB: 0x00539330 / ?RIGIDBODYCOMPOUND_CreateAtoms@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_CreateAtoms(Instance* instance)
{
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);

    instance->noDrawGroups = static_cast<unsigned int>(-1);
    instance->iflags2 |= 0x20000000;
    instance->object->oflags &= ~0x20000000;
    instance->object->oflags2 &= ~0x00200000;

    void* savedModelData = instance->object->data;
    instance->object->data = nullptr;

    data->atomGroup.numAtoms = 0;
    const AtomProp* atomProps = data->atomProps ? data->atomProps : prop->atomProps;
    const int numAtoms = data->atomProps ? instance->object->numModels : prop->numAtomProps;
    const bool hasAnim = RBUTIL_HasAnimatedAtoms(instance, atomProps, numAtoms);

    for (int i = 0; i < numAtoms; ++i) {
        BaseInstance* atom = MINIINSTANCE_BirthObjectNoParent(
            static_cast<unsigned int>(instance->currentStreamUnitID),
            &instance->position,
            &instance->rotation,
            instance->object,
            atomProps[i].modelIndex,
            0,
            0,
            0);
        if ((instance->iflags3 & 0x4) != 0) {
            atom->iflags3 |= 0x4;
        }
        data->atomGroup.atoms[i] = atom;
        if (hasAnim && !atom->animComponent) {
            MINIINSTANCE_SetupAnimation(atom, atom->currentBaseModel);
        }
        ++data->atomGroup.numAtoms;

        atom->position = instance->position;
        atom->rotation = instance->rotation;
        atom->owner = instance;
        atom->introNum = instance->introNum;
        atom->intro = instance->intro;
    }

    instance->object->oflags2 |= 0x00200000;
    instance->object->oflags |= 0x20000000;
    instance->object->data = savedModelData;
}

// 0x005377d0 (PDB: 0x005394f0 / ?RIGIDBODYCOMPOUND_DestroyAtoms@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x005377d0 jumps to SecuROM stub (ds:0x1bf5ee4).
void RIGIDBODYCOMPOUND_DestroyAtoms(Instance* instance)
{
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        if (atom) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(atom);
            MINIINSTANCE_KillInstance(atom);
            data->atomGroup.atoms[i] = nullptr;
        }
        data->atomGroup.atomState[i].state = AtomState::Dead;
    }
    data->atomGroup.numAtoms = 0;
}

// 0x00537830 (PDB: 0x00539550 / ?RIGIDBODY_HideAtoms@@YAXPAUInstance@@PBUevHideAtomData@@PAPAUBaseInstance@@H@Z)
// Note: Retail body at 0x00537830 jumps to SecuROM stub (ds:0x1bf59bc).
void RIGIDBODY_HideAtoms(Instance* instance, const evHideAtomData* hideData, BaseInstance** atoms, int numAtoms)
{
    (void)instance;
    if (!hideData || !atoms || numAtoms <= 0) {
        return;
    }

    const bool hide = (hideData->bHide != 0);
    for (int i = 0; i < numAtoms; ++i) {
        if (hideData->whichAtom != -1 && hideData->whichAtom != i) {
            continue;
        }
        BaseInstance* atom = atoms[i];
        if (!atom) {
            continue;
        }
        if (hide) {
            atom->iflags2 |= 0x20000000;
            atom->iflags |= 0x40800;
        } else {
            atom->iflags2 &= ~0x20000000;
            atom->iflags &= ~0x40800;
        }
        if (atom->body) {
            const uint8_t geomFlags = hide ? 0 : 0xf;
            for (Geometry* g = atom->body->GetFirstGeometry(); g; g = atom->body->GetNextGeometry(g)) {
                g->SetFlags(geomFlags);
            }
        }
    }
}

// 0x00537950 (PDB: 0x00539670 / ?AnyJointsAttachedToAtom@@YA_NPAURigidBodyCompoundData@@PBURigidBodyCompoundProp@@H@Z)
// Note: Retail body at 0x00537950 jumps to SecuROM stub (ds:0x1bf5bdc).
bool AnyJointsAttachedToAtom(RigidBodyCompoundData* data, const RigidBodyCompoundProp* prop, int atomIndex)
{
    const RigidBodyCompoundJoint* const* jointList = prop->GetJointList();
    for (int i = 0; i < prop->numJoints; ++i) {
        if (!data->joints[i]) {
            continue;
        }
        const RigidBodyCompoundJoint* jp = jointList[i];
        if (jp->model0 == atomIndex || jp->model1 == atomIndex) {
            return true;
        }
    }
    return false;
}

// 0x00537a40 (PDB: 0x00539760 / ?RIGIDBODYCOMPOUND_StopAnim@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_StopAnim(Instance* instance)
{
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    data->flags &= ~RIGIDBODYCOMPOUND_AnimIsPlaying;
    FX_EndFXInstanceEffects(instance, 0);
    if (instance->animComponent) {
        reinterpret_cast<AnimProcessor*>(instance->animComponent)->Stop();
    }
}

// 0x00537a80 (PDB: 0x005397a0 / ?RIGIDBODYCOMPOUND_PlayBreakAnim@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x00537a80 jumps to SecuROM stub (ds:0x1bf5fc0).
void RIGIDBODYCOMPOUND_PlayBreakAnim(Instance* instance)
{
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    if (prop->soundHooks.breakAnim != 0xffu) {
        OBJ_PlayAnimOnce(instance, prop->soundHooks.breakAnim);
        data->flags |= RIGIDBODYCOMPOUND_AnimIsPlaying;
    }
}

// 0x00537ac0 (PDB: 0x005397e0 / ?RIGIDBODYCOMPOUND_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYCOMPOUND_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);

    if ((data->flags & RIGIDBODYCOMPOUND_AnimIsPlaying) != 0) {
        G2EmulationInstancePlayAnimation(instance);
        if ((data->state.mode & 0x100000u) != 0u) {
            RIGIDBODYCOMPOUND_StopAnim(instance);
        }
    }

    OBJ_DisplayRADData(instance);

    if ((instance->iflags3 & 0x1fc0000) != 0) {
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            BaseInstance* atom = data->atomGroup.atoms[i];
            if (atom) {
                atom->fadeType = instance->fadeType;
                atom->fadeValue = instance->fadeValue;
                atom->instanceRed = instance->instanceRed;
                atom->instanceGreen = instance->instanceGreen;
                atom->instanceBlue = instance->instanceBlue;
            }
        }
    }
}

// 0x00537ba0 (PDB: 0x005398c0 / ?RIGIDBODYCOMPOUND_AdditionalProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYCOMPOUND_AdditionalCollide(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    const AtomProp* atomProps = data->atomProps ? data->atomProps : prop->atomProps;

    RBUTIL_Update(instance, data->atomGroup, atomProps, true);

    const RigidBodyCompoundJoint* const* jointList = prop->GetJointList();
    for (int i = 0; i < prop->numJoints; ++i) {
        Joint* joint = data->joints[i];
        if ((jointList[i]->flags & RigidBodyCompoundJoint::UpdateAnchor) != 0 && joint &&
            joint->GetType() == Joint::PrismaticJoint) {
            joint->UpdatePrismaticAnchor();
        }
    }

    bool anyAtomAlive = false;
    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        if (atom) {
            instance->position = atom->position;
            instance->rotation = atom->rotation;
            if (instance->matrix && atom->matrix) {
                *instance->matrix = *atom->matrix;
            }
            anyAtomAlive = true;
            break;
        }
    }

    RBUTIL_CheckForFallenAtoms(instance, data->atomGroup);

    if (data->splineJointData.jointIndex >= 0) {
        Joint* splineJoint = data->joints[data->splineJointData.jointIndex];
        if (splineJoint) {
            data->splineJointData.currentMotorForce = splineJoint->GetSplineMotorForce();
            MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
            if (!anyAtomAlive) {
                data->splineJointData.currentMotorForce = 0.0f;
                data->splineJointData.currentVelocity = 0.0f;
                data->splineJointData.state = SplineJointStateStopped;
                return;
            }

            if (spline->positional) {
                cdc::Vector3 tangent = spline->GetVelocity();
                if (!tangent.IsZero3()) {
                    tangent.Normalize3();
                }
                const cdc::Vector3 vel = splineJoint->GetBody2()->GetLinearVelocity();
                data->splineJointData.currentVelocity = cdc::Dot3(vel, tangent);
            } else {
                data->splineJointData.currentVelocity = 0.0f;
            }

            if (data->splineJointData.playback == SplineJointPlaybackPingPong) {
                if (data->splineJointData.state == SplineJointStateForward && spline->AtEnd()) {
                    data->splineJointData.state = SplineJointStateBackward;
                } else if (data->splineJointData.state == SplineJointStateBackward && spline->AtBegin()) {
                    data->splineJointData.state = SplineJointStateForward;
                }
            }
        }
    }
}

// 0x00537e10 (PDB: 0x00539b30 / ?ApplyForceToAtom@@YAXPAUBaseInstance@@PAUevExternalForceData@@@Z)
// Note: Retail body at 0x00537e10 jumps to SecuROM stub (ds:0x1bf5b44).
void ApplyForceToAtom(BaseInstance* atom, evExternalForceData* forceData)
{
    if (!atom || !atom->body || !forceData) {
        return;
    }

    Body* body = atom->body;
    const cdc::Vector3 point =
        forceData->vImpactPos.IsZero3() ? body->GetPosition() : forceData->vImpactPos;
    body->WakeUp();
    if (!forceData->vImpulse.IsZero3()) {
        body->AddImpulseForce(forceData->vImpulse, point);
    }
    if (!forceData->vForce.IsZero3()) {
        body->AddForce(forceData->vForce, point);
    }
    if (!forceData->vTorque.IsZero3()) {
        body->AddTorque(forceData->vTorque);
    }
}

// 0x00537ec0 (PDB: 0x00539be0 / ?RigidBodySplineJointCallback@@YAXPAUSplineJointParams@@PBVJoint@@M@Z)
void RigidBodySplineJointCallback(SplineJointParams* params, const Joint* joint, float dt)
{
    Instance* instance = joint->GetBody2()->GetClientData()
                             ? static_cast<BaseInstance*>(joint->GetBody2()->GetClientData())->owner
                             : nullptr;
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    const RbCompoundJointClientData* clientData = static_cast<const RbCompoundJointClientData*>(joint->GetClientData());
    const RigidBodyCompoundJoint* jointProp = prop->GetJointList()[clientData->jointId];

    MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
    const bool atBegin = spline->AtBegin();
    const bool atEnd = spline->AtEnd();

    params->minMotorForce = -data->splineJointData.maxMotorForce;
    params->maxMotorForce = data->splineJointData.maxMotorForce;
    params->maxLateralForce = (jointProp->splineMaxLateralForce >= 0.0f) ? jointProp->splineMaxLateralForce : kMaxFloat;
    params->maxTorque = (jointProp->splineMaxTorque >= 0.0f) ? jointProp->splineMaxTorque : kMaxFloat;

    if (data->splineJointData.state == SplineJointStateForward) {
        spline->Step(dt);
    } else if (data->splineJointData.state == SplineJointStateBackward) {
        spline->Step(-dt);
    }

    if (spline->positional) {
        if (data->splineJointData.state == SplineJointStateVelocityControl) {
            const cdc::Vector3 target = spline->FindTargetGlobal(joint->GetAnchor2());
            params->position = target;
            cdc::Vector3 dir = spline->GetVelocity();
            if (!dir.IsZero3()) {
                dir.Normalize3();
            }
            params->direction = dir;
            params->speed = data->splineJointData.velocityOverride;

            if (spline->AtBegin()) {
                params->maxMotorForce = kMaxFloat;
                if (params->speed < 0.0f) {
                    params->speed = 0.0f;
                }
            }
            if (spline->AtEnd()) {
                params->minMotorForce = -kMaxFloat;
                if (params->speed > 0.0f) {
                    params->speed = 0.0f;
                }
            }
        } else {
            params->position = spline->GetPoint();
            cdc::Vector3 vel = spline->GetVelocity();
            const float speed = vel.Len3();
            params->speed = speed;
            if (cdc::Dot3(vel, vel) > kVelEpsSq) {
                vel.Normalize3();
            } else {
                vel = cdc::Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
            }
            params->direction = vel;
        }
    } else {
        params->position = cdc::Vector3::Make(
            data->m_fakeIntroPos.x, data->m_fakeIntroPos.y, data->m_fakeIntroPos.z, data->m_fakeIntroPos.w);
        params->direction = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        params->speed = 0.0f;
    }

    if (spline->rotational) {
        params->quaternion = spline->GetQuaternion();
    } else {
        params->quaternion = cdc::Quat::Identity();
    }

    if (data->splineJointData.playback == SplineJointPlaybackPingPong) {
        if (data->splineJointData.state == SplineJointStateForward && atEnd) {
            data->splineJointData.state = SplineJointStateBackward;
        } else if (data->splineJointData.state == SplineJointStateBackward && atBegin) {
            data->splineJointData.state = SplineJointStateForward;
        }
    }

    if (data->splineJointData.status != SplineJointAtBegin && atBegin) {
        data->splineJointData.status = SplineJointAtBegin;
    } else if (data->splineJointData.status != SplineJointAtEnd && atEnd) {
        data->splineJointData.status = SplineJointAtEnd;
    } else {
        data->splineJointData.status = SplineJointBetween;
    }
}

// 0x00538370 (PDB: 0x0053a090 / ?RIGIDBODYCOMPOUND_SaveAll@@YAXPAUInstance@@PBURigidBodyCompoundProp@@PAURigidBodyCompoundData@@PAURigidBodySaveData@@@Z)
void RIGIDBODYCOMPOUND_SaveAll(
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData)
{
    saveData->stateMode = data->state.mode;

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        if (atom && atom->body) {
            AtomSaveData* as = &saveData->atomData[i];
            const cdc::Vector3 pos = atom->body->GetPosition();
            as->pos[0] = pos.x - data->m_fakeIntroPos.x;
            as->pos[1] = pos.y - data->m_fakeIntroPos.y;
            as->pos[2] = pos.z - data->m_fakeIntroPos.z;
            as->quat = atom->body->GetQuaternion();
        }
    }

    MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
    if (spline) {
        saveData->m_posSpline_T = spline->GetFrameNumber();
    }

    if ((instance->iflags2 & 2) != 0) {
        saveData->saveFlags |= 1;
    }
    if ((instance->iflags3 & 2) != 0) {
        saveData->saveFlags |= 2;
    }

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        AtomSaveData* as = &saveData->atomData[i];
        if (!atom) {
            as->atomSaveFlags |= 4;
            continue;
        }
        if ((atom->iflags & 0x800) != 0) {
            as->atomSaveFlags |= 1;
        }
        if (atom->body && !atom->body->IsSleeping()) {
            as->atomSaveFlags |= 2;
        }
    }

    RIGIDBODYCOMPOUND_SaveJoints(prop, data, saveData);
}

// 0x00538d10 (PDB: 0x0053aa30 / ?RIGIDBODYCOMPOUND_RestoreJoints@@YAXPAUInstance@@PBURigidBodyCompoundProp@@PAURigidBodyCompoundData@@PAURigidBodySaveData@@@Z)
void RIGIDBODYCOMPOUND_RestoreJoints(
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData)
{
    for (int i = 0; i < prop->numJoints; ++i) {
        if (data->joints[i]) {
            gMultibodySystem->DestroyJoint(data->joints[i]);
            data->joints[i] = nullptr;
        }
    }

    for (int i = 0; i < prop->numJoints; ++i) {
        if ((saveData->jointData[i].jointSaveFlags & JSF_Destroyed) == 0) {
            RIGIDBODYCOMPOUND_HookupJointN(i, instance, prop, data);
        }
    }

    for (int i = 0; i < prop->numJoints; ++i) {
        if ((saveData->jointData[i].jointSaveFlags & JSF_Destroyed) == 0) {
            RIGIDBODYCOMPOUND_HookupLinkN(i, instance, prop, data);
        }
    }

    for (int i = 0; i < prop->numJoints; ++i) {
        Joint* joint = data->joints[i];
        if (!joint) {
            continue;
        }
        const JointSaveData& sj = saveData->jointData[i];
        joint->EnableMotor(0, (sj.jointSaveFlags & JSF_Motor0Enabled) != 0);
        joint->EnableMotor(1, (sj.jointSaveFlags & JSF_Motor1Enabled) != 0);
        joint->EnableMotor(2, (sj.jointSaveFlags & JSF_Motor2Enabled) != 0);

        for (int axis = 0; axis < 3; ++axis) {
            joint->SetMotor(axis, sj.genericJoint.motorVelocity[axis]);
            joint->SetMotorMaxForce(axis, sj.genericJoint.motorMaxForce[axis]);
        }

        joint->EnableLimit(0, (sj.jointSaveFlags & JSF_Limit0Enabled) != 0);
        joint->EnableLimit(1, (sj.jointSaveFlags & JSF_Limit1Enabled) != 0);
        joint->EnableLimit(2, (sj.jointSaveFlags & JSF_Limit2Enabled) != 0);

        for (int axis = 0; axis < 3; ++axis) {
            joint->SetLimit(axis, sj.genericJoint.limitMin[axis], sj.genericJoint.limitMax[axis]);
        }

        if (joint->GetType() == Joint::LinkJoint) {
            joint->SetLinkData(sj.linkCoord1, sj.linkCoord2);
        }
    }
}

// 0x00538f50 (PDB: 0x0053ac70 / ?RIGIDBODYCOMPOUND_RestoreAll@@YAXPAUInstance@@PBURigidBodyCompoundProp@@PAURigidBodyCompoundData@@PAURigidBodySaveData@@@Z)
void RIGIDBODYCOMPOUND_RestoreAll(
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData)
{
    data->state.mode = saveData->stateMode;
    RIGIDBODYCOMPOUND_RestoreJoints(instance, prop, data, saveData);

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        const AtomSaveData& as = saveData->atomData[i];
        if (atom && atom->body && (as.atomSaveFlags & 4) == 0) {
            const cdc::Vector3 pos = cdc::Vector3::Make(
                as.pos[0] + data->m_fakeIntroPos.x,
                as.pos[1] + data->m_fakeIntroPos.y,
                as.pos[2] + data->m_fakeIntroPos.z,
                0.0f);
            atom->body->SetPosition(pos);
            atom->body->SetQuaternion(as.quat);
        } else {
            Message msg;
            msg.ID = 0x8000b2;
            msg.Data = i;
            RBUTIL_HandleDestroyAtom(&msg, data->atomGroup);
        }
    }

    MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
    if (spline) {
        spline->SetFrameNumber(saveData->m_posSpline_T);
    }

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        if (!atom || !atom->body) {
            continue;
        }
        if ((saveData->atomData[i].atomSaveFlags & 2) != 0) {
            atom->body->WakeUp();
        } else {
            atom->body->PutToSleep();
        }
        MULTIBODY_UpdateInstanceMatricesFromBody(atom);
        if (atom->oldMatrix && atom->matrix) {
            *atom->oldMatrix = *atom->matrix;
        }
    }
}

// 0x00539d30 (PDB: 0x0053baa0 / ?RIGIDBODYCOMPOUND_Query@@YAIPAUInstance@@I@Z)
unsigned int RIGIDBODYCOMPOUND_Query(Instance* instance, unsigned int query)
{
    RigidBodyCompoundData* data = static_cast<RigidBodyCompoundData*>(instance->extraData);
    const RigidBodyCompoundProp* prop = static_cast<const RigidBodyCompoundProp*>(instance->data);
    const AtomProp* atomProps = data->atomProps ? data->atomProps : prop->atomProps;

    switch (query) {
    case 0x01u:
        return 0x20u;

    case 0x17u: {
        const int saveSize =
            static_cast<int>(sizeof(RigidBodySaveData)) +
            data->atomGroup.numAtoms * static_cast<int>(sizeof(AtomSaveData)) +
            prop->numJoints * static_cast<int>(sizeof(JointSaveData));
        if (saveSize > 0x3ffc) {
            return 0u;
        }
        evControlSaveDataData* storage = gSaveDataWorkSpace.GetStorage(saveSize);
        RigidBodySaveData* saveData = static_cast<RigidBodySaveData*>(storage->data);
        std::memset(saveData, 0, static_cast<size_t>(saveSize));
        saveData->atomData = reinterpret_cast<AtomSaveData*>(saveData + 1);
        saveData->jointData = reinterpret_cast<JointSaveData*>(saveData->atomData + data->atomGroup.numAtoms);
        RIGIDBODYCOMPOUND_SaveAll(instance, prop, data, saveData);
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(storage));
    }

    case 0x1du:
        return static_cast<unsigned int>(prop->numJoints);

    case 0x52u:
        return 0u;

    case 0xccu:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(prop->rigidBodyProp));

    case 0xcfu: {
        cdc::Vector3 relPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        if (instance->hModelList) {
            const HModel* hmodel = &instance->hModelList[instance->currentBaseModel];
            for (int i = 0; i < hmodel->numHPrims; ++i) {
                const HPrim* prim = &hmodel->hPrimList[i];
                if (prim->type == 1 && prim->data.hsphere && prim->data.hsphere->id == 2) {
                    const HSphere* sphere = prim->data.hsphere;
                    const cdc::Vector3 localPos = cdc::Vector3::Make(
                        static_cast<float>(sphere->pos[0]),
                        static_cast<float>(sphere->pos[1]),
                        static_cast<float>(sphere->pos[2]),
                        1.0f);
                    const cdc::Vector3 worldPos = cdc::Mul3x4(instance->matrix[0], localPos);
                    relPos = worldPos - instance->position;
                }
            }
        }
        return static_cast<unsigned int>(SetVectorData(relPos));
    }

    case 0xd1u: {
        struct TargetQueryPos {
            cdc::Vector3 pos;
            unsigned int targetId;
        };
        TargetQueryPos* tq = reinterpret_cast<TargetQueryPos*>(static_cast<uintptr_t>(INSTANCE_QueryArg));
        const int numModels = instance->object->numModels;
        for (int i = 0; i < numModels; ++i) {
            const Model* model = instance->object->modelList[i];
            const ModelTarget* targets = static_cast<const ModelTarget*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if (targets[t].uniqueId == tq->targetId && data->atomGroup.atoms[i]) {
                    const cdc::Vector3 localPos =
                        cdc::Vector3::Make(targets[t].px, targets[t].py, targets[t].pz, 1.0f);
                    tq->pos = cdc::Mul3x4(data->atomGroup.atoms[i]->matrix[targets[t].segment], localPos);
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0xd2u: {
        const uint16_t flagMask = static_cast<uint16_t>(1u << (INSTANCE_QueryArg & 31u));
        const int numModels = instance->object->numModels;
        for (int i = 0; i < numModels; ++i) {
            const Model* model = instance->object->modelList[i];
            const ModelTarget* targets = static_cast<const ModelTarget*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if ((targets[t].flags & flagMask) != 0) {
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0xebu:
        return QueryWasHit(data->wasHitData) ? 1u : 0u;

    case 0xecu:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));

    case 0xedu:
        return static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));

    case 0xeeu:
        return static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));

    case 0xf0u:
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            BaseInstance* atom = data->atomGroup.atoms[i];
            if (atom && atom->body && !atom->body->IsSleeping()) {
                return 0u;
            }
        }
        return 1u;

    case 0xf3u:
        return (data->jointDestroyedBits & (1u << INSTANCE_QueryArg)) != 0u ? 1u : 0u;

    case 0xf4u: {
        const Joint* joint = data->joints[INSTANCE_QueryArg];
        return joint ? static_cast<unsigned int>(static_cast<int>(joint->GetReactionForce().Len3())) : 0u;
    }

    case 0xf5u: {
        const Joint* joint = data->joints[INSTANCE_QueryArg];
        return joint ? static_cast<unsigned int>(static_cast<int>(joint->GetReactionTorque().Len3())) : 0u;
    }

    case 0xf6u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetRevoluteAngle, kRadToDeg));
    case 0xf7u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetRevoluteAngleSpeed, kRadSecToDegPerFrame));
    case 0xf8u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPrismaticTranslation, kUnitScale));
    case 0xf9u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPrismaticTranslationSpeed, kFramesPerSec));
    case 0xfau:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPlanarTranslation1, kUnitScale));
    case 0xfbu:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPlanarTranslation2, kUnitScale));
    case 0xfcu:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPlanarAngle, kRadToDeg));
    case 0xfdu:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPlanarTranslationSpeed1, kFramesPerSec));
    case 0xfeu:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPlanarTranslationSpeed2, kFramesPerSec));
    case 0xffu:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetPlanarAngleSpeed, kRadSecToDegPerFrame));
    case 0x100u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetSwingTranslation, kUnitScale));
    case 0x101u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetSwingAngle1, kRadToDeg));
    case 0x102u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetSwingAngle2, kRadToDeg));
    case 0x103u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetSwingTranslationSpeed, kFramesPerSec));
    case 0x104u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetSwingAngleSpeed1, kRadSecToDegPerFrame));
    case 0x105u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetSwingAngleSpeed2, kRadSecToDegPerFrame));
    case 0x106u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetUniversalAngle1, kRadToDeg));
    case 0x107u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetUniversalAngleSpeed1, kRadSecToDegPerFrame));
    case 0x108u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetUniversalAngle2, kRadToDeg));
    case 0x109u:
        return static_cast<unsigned int>(
            QueryJointMetric(data->joints[INSTANCE_QueryArg], &Joint::GetUniversalAngleSpeed2, kRadSecToDegPerFrame));

    case 0x10au:
    case 0x10bu:
    case 0x10cu:
    case 0x10du:
    case 0x10eu:
    case 0x10fu:
        return 0u;

    case 0x115u:
        return static_cast<unsigned int>(static_cast<int>(data->splineJointData.status));
    case 0x116u:
        return static_cast<unsigned int>(data->splineJointData.state);
    case 0x117u:
        return static_cast<unsigned int>(static_cast<int>(data->splineJointData.currentVelocity));
    case 0x118u:
        return static_cast<unsigned int>(static_cast<int>(data->splineJointData.currentMotorForce));

    case 0x119u:
    case 0x11au:
    case 0x11bu: {
        const int idx = static_cast<int>(INSTANCE_QueryArg);
        if (idx >= data->atomGroup.numAtoms || !data->atomGroup.atoms[idx]) {
            return 0u;
        }
        const BaseInstance* atom = data->atomGroup.atoms[idx];
        const cdc::Vector3 worldCom = cdc::Mul3x4(atom->matrix[0], atom->centerOfMass);
        if (query == 0x119u) {
            return static_cast<unsigned int>(static_cast<int>(worldCom.x));
        }
        if (query == 0x11au) {
            return static_cast<unsigned int>(static_cast<int>(worldCom.y));
        }
        return static_cast<unsigned int>(static_cast<int>(worldCom.z));
    }

    case 0x130u:
        return static_cast<unsigned int>(data->atomGroup.numAtoms);

    case 0x131u:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&data->atomGroup));

    case 0x13eu: {
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            const Model* model = instance->object->modelList[atomProps[i].modelIndex];
            const ModelTarget* targets = static_cast<const ModelTarget*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if (targets[t].uniqueId == INSTANCE_QueryArg && data->atomGroup.atoms[i]) {
                    return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(data->atomGroup.atoms[i]));
                }
            }
        }
        return 0u;
    }

    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0053abe0 (PDB: 0x0053c950 / ?RIGIDBODYCOMPOUND_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYCOMPOUND_Init(Instance* instance, GameTracker* gameTracker)
{
    if ((instance->iflags & 0x20000) == 0) {
        RIGIDBODYCOMPOUND_ReallyInit(instance, gameTracker);
    } else {
        RIGIDBODYCOMPOUND_UnInit(instance, gameTracker);
    }
}
