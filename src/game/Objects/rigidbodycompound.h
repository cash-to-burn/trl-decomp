#pragma once

#ifndef GAME_OBJECTS_RIGIDBODYCOMPOUND_H
#define GAME_OBJECTS_RIGIDBODYCOMPOUND_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Joint.h"
#include "game/Objects/objects.h"
#include "game/Objects/rigidbodybreakable.h"
#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct Body;
struct Flammable;
struct GameTracker;
struct Instance;
struct LayeredSound;
struct RigidBodyProp;
struct evHideAtomData;

// PDB: RigidBodyCompoundJointType (TI: 0x95b0)
enum RigidBodyCompoundJointType {
    RCJT_Revolute = 0,
    RCJT_Prismatic = 1,
    RCJT_Planar = 2,
    RCJT_Spherical = 3,
    RCJT_Universal = 4,
    RCJT_Swing = 5,
    RCJT_Cartesian = 6,
    RCJT_Weld = 7,
    RCJT_PointMotor = 8,
    RCJT_Spline = 9,
    RCJT_Link = 10,
};

// PDB: RigidBodyCompoundFlags (TI: 0x95b6)
enum RigidBodyCompoundFlags {
    RIGIDBODYCOMPOUND_AnimIsPlaying = 1,
};

// PDB: SplineJointStatus (TI: 0x9535)
enum SplineJointStatus {
    SplineJointBetween = 0,
    SplineJointAtBegin = 1,
    SplineJointAtEnd = 2,
};

// PDB: SplineJointPlayback (TI: 0x9539)
enum SplineJointPlayback {
    SplineJointPlaybackPingPong = 0,
    SplineJointPlaybackOnce = 1,
    SplineJointPlaybackLoop = 2,
};

// PDB: SplineJointState (TI: 0x953b)
enum SplineJointState {
    SplineJointStateForward = 0,
    SplineJointStateBackward = 1,
    SplineJointStateStopped = 2,
    SplineJointStateVelocityControl = 3,
    SplineJointStateStayNearPlayer = 4,
};

// PDB: JointSaveFlags (TI: 0x95bd)
enum JointSaveFlags {
    JSF_Destroyed = 1,
    JSF_Motor0Enabled = 2,
    JSF_Motor1Enabled = 4,
    JSF_Motor2Enabled = 8,
    JSF_Unused = 16,
    JSF_Limit0Enabled = 32,
    JSF_Limit1Enabled = 64,
    JSF_Limit2Enabled = 128,
};

// PDB: evRigidBodyJointData (size: 0x10, TI: 0x953e)
struct evRigidBodyJointData {
    /* 0x00 */ int jointNum;
    /* 0x04 */ int limitOrMotorNum;
    /* 0x08 */ int value1;
    /* 0x0c */ int value2;
};
static_assert(sizeof(evRigidBodyJointData) == 0x10, "evRigidBodyJointData size mismatch");

// PDB: RigidBodyCompoundJoint (size: 0x68, TI: 0x76b3)
struct RigidBodyCompoundJoint {
    // PDB: RigidBodyCompoundJoint::RigidBodyCompoundJointFlags (TI: 0x76b0)
    enum RigidBodyCompoundJointFlags {
        LimitEnable0 = 1,
        LimitEnable1 = 2,
        LimitEnable2 = 4,
        MotorEnable0 = 8,
        MotorEnable1 = 16,
        MotorEnable2 = 32,
        CollideConnected = 64,
        SmoothLimits = 128,
        UpdateAnchor = 256,
    };

    /* 0x00 */ uint8_t jointType;
    /* 0x01 */ uint8_t model0;
    /* 0x02 */ uint8_t model1;
    /* 0x03 */ int8_t jointMarker;
    /* 0x04 */ float limitLow0;
    /* 0x08 */ float limitHigh0;
    /* 0x0c */ float limitLow1;
    /* 0x10 */ float limitHigh1;
    /* 0x14 */ float limitLow2;
    /* 0x18 */ float limitHigh2;
    /* 0x1c */ float motorVel0;
    /* 0x20 */ float motorMaxForce0;
    /* 0x24 */ float motorVel1;
    /* 0x28 */ float motorMaxForce1;
    /* 0x2c */ float motorVel2;
    /* 0x30 */ float motorMaxForce2;
    /* 0x34 */ unsigned int flags;
    /* 0x38 */ float linkJointRatio;
    /* 0x3c */ uint8_t linkJoint0;
    /* 0x3d */ uint8_t linkJoint1;
    /* 0x3e */ uint16_t pad3e;
    /* 0x40 */ float splineVelocityOverride;
    /* 0x44 */ float splineMaxMotorForce;
    /* 0x48 */ float splineMaxLateralForce;
    /* 0x4c */ float splineMaxTorque;
    /* 0x50 */ uint8_t splinePlayback;
    /* 0x51 */ uint8_t splineState;
    /* 0x52 */ uint16_t pad52;
    /* 0x54 */ float linearSoftness;
    /* 0x58 */ float angularSoftness;
    /* 0x5c */ float relaxation;
    /* 0x60 */ uint8_t iterations;
    /* 0x61 */ uint8_t soundSource;
    /* 0x62 */ uint16_t pad62;
    /* 0x64 */ LayeredSound* sound;
};
static_assert(sizeof(RigidBodyCompoundJoint) == 0x68, "RigidBodyCompoundJoint size mismatch");
static_assert(offsetof(RigidBodyCompoundJoint, flags) == 0x34, "RigidBodyCompoundJoint::flags offset mismatch");
static_assert(offsetof(RigidBodyCompoundJoint, splinePlayback) == 0x50, "RigidBodyCompoundJoint::splinePlayback offset mismatch");
static_assert(offsetof(RigidBodyCompoundJoint, sound) == 0x64, "RigidBodyCompoundJoint::sound offset mismatch");

// PDB: RBCompoundSoundHookProp (size: 0x04, TI: 0x7a2d)
struct RBCompoundSoundHookProp {
    /* 0x00 */ uint8_t idleAnim;
    /* 0x01 */ uint8_t breakAnim;
    /* 0x02 */ uint16_t flags;
};
static_assert(sizeof(RBCompoundSoundHookProp) == 0x04, "RBCompoundSoundHookProp size mismatch");

// PDB: RigidBodyCompoundProp (size: 0x2c, TI: 0x76f0)
struct RigidBodyCompoundProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ RBCompoundSoundHookProp soundHooks;
    /* 0x0c */ ManualKnockback manualKnockback;
    /* 0x14 */ RigidBodyProp* rigidBodyProp;
    /* 0x18 */ Flammable* flammableProp;
    /* 0x1c */ AtomProp* atomProps;
    /* 0x20 */ int numAtomProps;
    /* 0x24 */ uint16_t flags;
    /* 0x26 */ uint16_t pad26;
    /* 0x28 */ int numJoints;

    RigidBodyCompoundJoint* const* GetJointList() const
    {
        return reinterpret_cast<RigidBodyCompoundJoint* const*>(this + 1);
    }
};
static_assert(sizeof(RigidBodyCompoundProp) == 0x2c, "RigidBodyCompoundProp size mismatch");
static_assert(offsetof(RigidBodyCompoundProp, atomProps) == 0x1c, "RigidBodyCompoundProp::atomProps offset mismatch");
static_assert(offsetof(RigidBodyCompoundProp, flags) == 0x24, "RigidBodyCompoundProp::flags offset mismatch");
static_assert(offsetof(RigidBodyCompoundProp, numJoints) == 0x28, "RigidBodyCompoundProp::numJoints offset mismatch");

// PDB: SplineJointData (size: 0x14, TI: 0x79e3)
struct SplineJointData {
    /* 0x00 */ float velocityOverride;
    /* 0x04 */ float maxMotorForce;
    /* 0x08 */ float currentVelocity;
    /* 0x0c */ float currentMotorForce;
    /* 0x10 */ int8_t status;
    /* 0x11 */ int8_t jointIndex;
    /* 0x12 */ uint8_t playback;
    /* 0x13 */ uint8_t state;
};
static_assert(sizeof(SplineJointData) == 0x14, "SplineJointData size mismatch");
static_assert(offsetof(SplineJointData, status) == 0x10, "SplineJointData::status offset mismatch");
static_assert(offsetof(SplineJointData, state) == 0x13, "SplineJointData::state offset mismatch");

// PDB: RbCompoundJointClientData (size: 0x08, TI: 0x7bc2)
struct RbCompoundJointClientData {
    /* 0x00 */ Instance* mainInstance;
    /* 0x04 */ int jointId;
};
static_assert(sizeof(RbCompoundJointClientData) == 0x08, "RbCompoundJointClientData size mismatch");

// PDB: RigidBodyCompoundData (size: 0x3f0, TI: 0x7e33)
struct alignas(16) RigidBodyCompoundData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ RbCompoundJointClientData jointClientData[32];
    /* 0x154 */ SplineJointData splineJointData;
    /* 0x168 */ AtomGroup atomGroup;
    /* 0x32c */ Joint* joints[32];
    /* 0x3ac */ unsigned int jointDestroyedBits;
    /* 0x3b0 */ cdc::Vector3 centerOfMass;
    /* 0x3c0 */ int16_t flags;
    /* 0x3c2 */ uint16_t pad3c2;
    /* 0x3c4 */ _WasHitData wasHitData;
    /* 0x3d0 */ AtomProp* atomProps;
    /* 0x3d4 */ uint8_t pad3d4[12];
    /* 0x3e0 */ cdc::Vector m_fakeIntroPos;
};
static_assert(sizeof(RigidBodyCompoundData) == 0x3f0, "RigidBodyCompoundData size mismatch");
static_assert(offsetof(RigidBodyCompoundData, splineJointData) == 0x154, "RigidBodyCompoundData::splineJointData offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, atomGroup) == 0x168, "RigidBodyCompoundData::atomGroup offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, joints) == 0x32c, "RigidBodyCompoundData::joints offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, jointDestroyedBits) == 0x3ac, "RigidBodyCompoundData::jointDestroyedBits offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, centerOfMass) == 0x3b0, "RigidBodyCompoundData::centerOfMass offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, flags) == 0x3c0, "RigidBodyCompoundData::flags offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, wasHitData) == 0x3c4, "RigidBodyCompoundData::wasHitData offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, atomProps) == 0x3d0, "RigidBodyCompoundData::atomProps offset mismatch");
static_assert(offsetof(RigidBodyCompoundData, m_fakeIntroPos) == 0x3e0, "RigidBodyCompoundData::m_fakeIntroPos offset mismatch");

// PDB: AtomSaveData (size: 0x20, TI: 0x95bc)
struct AtomSaveData {
    /* 0x00 */ cdc::Quat quat;
    /* 0x10 */ float pos[3];
    /* 0x1c */ int16_t atomSaveFlags;
    /* 0x1e */ int16_t modelNum;
};
static_assert(sizeof(AtomSaveData) == 0x20, "AtomSaveData size mismatch");
static_assert(offsetof(AtomSaveData, atomSaveFlags) == 0x1c, "AtomSaveData::atomSaveFlags offset mismatch");

// PDB: JointSaveData (size: 0x48, TI: 0x95cc)
struct JointSaveData {
    struct {
        /* 0x00 */ float motorVelocity[3];
        /* 0x0c */ float motorMaxForce[3];
        /* 0x18 */ float limitMin[3];
        /* 0x24 */ float limitMax[3];
    } genericJoint;
    struct {
        /* 0x30 */ float velocityOverride;
        /* 0x34 */ float maxMotorForce;
        /* 0x38 */ uint8_t playback;
        /* 0x39 */ uint8_t state;
        /* 0x3a */ uint16_t pad3a;
    } splineJoint;
    /* 0x3c */ int16_t jointSaveFlags;
    /* 0x3e */ uint16_t pad3e;
    /* 0x40 */ float linkCoord1;
    /* 0x44 */ float linkCoord2;
};
static_assert(sizeof(JointSaveData) == 0x48, "JointSaveData size mismatch");
static_assert(offsetof(JointSaveData, jointSaveFlags) == 0x3c, "JointSaveData::jointSaveFlags offset mismatch");
static_assert(offsetof(JointSaveData, linkCoord1) == 0x40, "JointSaveData::linkCoord1 offset mismatch");

// PDB: RigidBodySaveData (size: 0x40, TI: 0x95c6)
struct RigidBodySaveData {
    /* 0x00 */ uint32_t stateMode;
    /* 0x04 */ float m_posSpline_T;
    /* 0x08 */ float m_rotSpline_T;
    /* 0x0c */ float m_scaleSpline_T;
    /* 0x10 */ AtomSaveData* atomData;
    /* 0x14 */ JointSaveData* jointData;
    /* 0x18 */ int saveFlags;
    /* 0x1c */ int pad;
    /* 0x20 */ cdc::Vector3 origPos;
    /* 0x30 */ cdc::Euler origRot;
};
static_assert(sizeof(RigidBodySaveData) == 0x40, "RigidBodySaveData size mismatch");
static_assert(offsetof(RigidBodySaveData, atomData) == 0x10, "RigidBodySaveData::atomData offset mismatch");
static_assert(offsetof(RigidBodySaveData, jointData) == 0x14, "RigidBodySaveData::jointData offset mismatch");
static_assert(offsetof(RigidBodySaveData, origRot) == 0x30, "RigidBodySaveData::origRot offset mismatch");

// 0x00537580 (PDB: 0x005392a0 / ?RIGIDBODYCOMPOUND_CreateRigidBodiesForEachAtom@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_CreateRigidBodiesForEachAtom(Instance* instance);

// 0x00537610 (PDB: 0x00539330 / ?RIGIDBODYCOMPOUND_CreateAtoms@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_CreateAtoms(Instance* instance);

// 0x005377d0 (PDB: 0x005394f0 / ?RIGIDBODYCOMPOUND_DestroyAtoms@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_DestroyAtoms(Instance* instance);

// 0x00537830 (PDB: 0x00539550 / ?RIGIDBODY_HideAtoms@@YAXPAUInstance@@PBUevHideAtomData@@PAPAUBaseInstance@@H@Z)
void RIGIDBODY_HideAtoms(Instance* instance, const evHideAtomData* hideData, BaseInstance** atoms, int numAtoms);

// 0x00537950 (PDB: 0x00539670 / ?AnyJointsAttachedToAtom@@YA_NPAURigidBodyCompoundData@@PBURigidBodyCompoundProp@@H@Z)
bool AnyJointsAttachedToAtom(RigidBodyCompoundData* data, const RigidBodyCompoundProp* prop, int atomIndex);

// 0x00537a40 (PDB: 0x00539760 / ?RIGIDBODYCOMPOUND_StopAnim@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_StopAnim(Instance* instance);

// 0x00537a80 (PDB: 0x005397a0 / ?RIGIDBODYCOMPOUND_PlayBreakAnim@@YAXPAUInstance@@@Z)
void RIGIDBODYCOMPOUND_PlayBreakAnim(Instance* instance);

// 0x00537ac0 (PDB: 0x005397e0 / ?RIGIDBODYCOMPOUND_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYCOMPOUND_Process(Instance* instance, GameTracker* gameTracker);

// 0x00537ba0 (PDB: 0x005398c0 / ?RIGIDBODYCOMPOUND_AdditionalProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYCOMPOUND_AdditionalCollide(Instance* instance, GameTracker* gameTracker);

// 0x00537e10 (PDB: 0x00539b30 / ?ApplyForceToAtom@@YAXPAUBaseInstance@@PAUevExternalForceData@@@Z)
void ApplyForceToAtom(BaseInstance* atom, evExternalForceData* forceData);

// 0x00537ec0 (PDB: 0x00539be0 / ?RigidBodySplineJointCallback@@YAXPAUSplineJointParams@@PBVJoint@@M@Z)
void RigidBodySplineJointCallback(SplineJointParams* params, const Joint* joint, float dt);

// 0x00538370 (PDB: 0x0053a090 / ?RIGIDBODYCOMPOUND_SaveAll@@YAXPAUInstance@@PBURigidBodyCompoundProp@@PAURigidBodyCompoundData@@PAURigidBodySaveData@@@Z)
void RIGIDBODYCOMPOUND_SaveAll(
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData);

// 0x00538d10 (PDB: 0x0053aa30 / ?RIGIDBODYCOMPOUND_RestoreJoints@@YAXPAUInstance@@PBURigidBodyCompoundProp@@PAURigidBodyCompoundData@@PAURigidBodySaveData@@@Z)
void RIGIDBODYCOMPOUND_RestoreJoints(
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData);

// 0x00538f50 (PDB: 0x0053ac70 / ?RIGIDBODYCOMPOUND_RestoreAll@@YAXPAUInstance@@PBURigidBodyCompoundProp@@PAURigidBodyCompoundData@@PAURigidBodySaveData@@@Z)
void RIGIDBODYCOMPOUND_RestoreAll(
    Instance* instance,
    const RigidBodyCompoundProp* prop,
    RigidBodyCompoundData* data,
    RigidBodySaveData* saveData);

// 0x00539d30 (PDB: 0x0053baa0 / ?RIGIDBODYCOMPOUND_Query@@YAIPAUInstance@@I@Z)
unsigned int RIGIDBODYCOMPOUND_Query(Instance* instance, unsigned int query);

// 0x0053abe0 (PDB: 0x0053c950 / ?RIGIDBODYCOMPOUND_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYCOMPOUND_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_RIGIDBODYCOMPOUND_H
