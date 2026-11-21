#pragma once

#ifndef GAME_OBJECTS_RIGIDBODYBREAKABLE_H
#define GAME_OBJECTS_RIGIDBODYBREAKABLE_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/zipline.h"

struct BaseInstance;
struct Contact;
struct GameTracker;
struct Instance;
struct Joint;
struct Message;
struct RigidBodyProp;
struct evExternalForceData;
struct evMonsterHitData;

// PDB: AtomBreakState (size: 0x0c, TI: 0x75cf)
struct AtomBreakState {
    /* 0x00 */ float percentHealth;
    /* 0x04 */ int newModel;
    /* 0x08 */ uint8_t breakAnim;
    /* 0x09 */ uint8_t pad09[3];
};
static_assert(sizeof(AtomBreakState) == 0x0c, "AtomBreakState size mismatch");

// PDB: BreakConditionFlags (TI: 0x7a3b)
enum BreakConditionFlags {
    ScriptDamage = 1,
    ExplosionFlag = 4,
    LaraStanding = 8,
    LaraVerticalPole = 16,
    LaraHorizontalPole = 32,
    LaraLedgeHang = 64,
    LaraJump = 128,
    LaraLanding = 256,
    MagGun = 512,
    CollisionForce = 1024,
    CollisionDamage = 2048,
    LaraLightDamage = 4096,
    LaraMediumDamage = 8192,
    LaraHeavyDamage = 16384,
    EnemyLightDamage = 65536,
    EnemyMediumDamage = 131072,
    EnemyHeavyDamage = 262144,
};

// PDB: BreakCondition (size: 0x14, TI: 0x7a3d)
struct BreakCondition {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ float forceThreshold;
    /* 0x08 */ float impulseThreshold;
    /* 0x0c */ unsigned int uNumDamageTypes;
    /* 0x10 */ int* pDamageTypeList;
};
static_assert(sizeof(BreakCondition) == 0x14, "BreakCondition size mismatch");
static_assert(offsetof(BreakCondition, impulseThreshold) == 0x08, "BreakCondition::impulseThreshold offset mismatch");
static_assert(offsetof(BreakCondition, pDamageTypeList) == 0x10, "BreakCondition::pDamageTypeList offset mismatch");

// PDB: AtomProp (size: 0x1c, TI: 0x765e)
struct AtomProp {
    /* 0x00 */ RigidBodyProp* rigidBodyProp;
    /* 0x04 */ int16_t lifetime;
    /* 0x06 */ int16_t fadeduration;
    /* 0x08 */ int16_t maxHitPoints;
    /* 0x0a */ uint8_t modelIndex;
    /* 0x0b */ uint8_t deathAnim;
    /* 0x0c */ int numAtomBreakStates;
    /* 0x10 */ AtomBreakState* atomBreakStates;
    /* 0x14 */ unsigned int numBreakConditions;
    /* 0x18 */ BreakCondition* breakCondition;
};
static_assert(sizeof(AtomProp) == 0x1c, "AtomProp size mismatch");
static_assert(offsetof(AtomProp, modelIndex) == 0x0a, "AtomProp::modelIndex offset mismatch");
static_assert(offsetof(AtomProp, atomBreakStates) == 0x10, "AtomProp::atomBreakStates offset mismatch");

// PDB: AtomState (size: 0x0c, TI: 0x78d3)
struct AtomState {
    // PDB: AtomState::AtomStateType (TI: 0x78d1)
    enum AtomStateType {
        Attached = 0,
        JointControlled = 1,
        Detached = 2,
        FadingOut = 3,
        Dead = 4,
    };

    /* 0x00 */ unsigned int state;
    /* 0x04 */ unsigned int timeToDie;
    /* 0x08 */ int16_t hitPoints;
    /* 0x0a */ uint16_t pad0a;
};
static_assert(sizeof(AtomState) == 0x0c, "AtomState size mismatch");

// PDB: AtomGroup (size: 0x1c4, TI: 0x7bb4)
struct AtomGroup {
    /* 0x000 */ BaseInstance* atoms[28];
    /* 0x070 */ AtomState atomState[28];
    /* 0x1c0 */ int numAtoms;
};
static_assert(sizeof(AtomGroup) == 0x1c4, "AtomGroup size mismatch");
static_assert(offsetof(AtomGroup, atomState) == 0x70, "AtomGroup::atomState offset mismatch");
static_assert(offsetof(AtomGroup, numAtoms) == 0x1c0, "AtomGroup::numAtoms offset mismatch");

// PDB: BreakResultType (TI: 0x77ad)
enum BreakResultType {
    Shatter = 0,
    Explode = 1,
    RumbleThenShatter = 2,
    RumbleThenExplode = 3,
};

// PDB: BreakResultFlags (TI: 0x77af)
enum BreakResultFlags {
    ExplosionAppliesForceToOthers = 1,
    ExplosionAppliesDamageToOthers = 2,
    ExplodeAtPointOfImpact = 4,
    DisableTargets = 8,
    DisableMarkup = 16,
    AtomsCollideWithTerrainOnly = 32,
    StopRumblingIfConditionFalse = 64,
};

// PDB: UnbrokenBreakResult (size: 0x3c, TI: 0x77b1)
struct UnbrokenBreakResult {
    /* 0x00 */ uint16_t id;
    /* 0x02 */ uint16_t breakType;
    /* 0x04 */ uint8_t breakAnim;
    /* 0x05 */ uint8_t rumbleAnim;
    /* 0x06 */ uint16_t pad06;
    /* 0x08 */ unsigned int flags;
    /* 0x0c */ float explosionDamage;
    /* 0x10 */ float explosionMagnitude;
    /* 0x14 */ float explosionRadius;
    /* 0x18 */ int explosionMarkerId;
    /* 0x1c */ unsigned int rumbleTime;
    /* 0x20 */ float rumbleAmplitudeX;
    /* 0x24 */ float rumbleAmplitudeY;
    /* 0x28 */ float rumbleAmplitudeZ;
    /* 0x2c */ float rumbleFrequencyX;
    /* 0x30 */ float rumbleFrequencyY;
    /* 0x34 */ float rumbleFrequencyZ;
    /* 0x38 */ int stopRumblingDelay;
};
static_assert(sizeof(UnbrokenBreakResult) == 0x3c, "UnbrokenBreakResult size mismatch");
static_assert(offsetof(UnbrokenBreakResult, explosionMarkerId) == 0x18, "UnbrokenBreakResult::explosionMarkerId offset mismatch");
static_assert(offsetof(UnbrokenBreakResult, stopRumblingDelay) == 0x38, "UnbrokenBreakResult::stopRumblingDelay offset mismatch");

// PDB: BreakTransition (size: 0x18, TI: 0x7ba8)
struct BreakTransition {
    /* 0x00 */ BreakCondition condition;
    /* 0x14 */ UnbrokenBreakResult* result;
};
static_assert(sizeof(BreakTransition) == 0x18, "BreakTransition size mismatch");
static_assert(offsetof(BreakTransition, result) == 0x14, "BreakTransition::result offset mismatch");

// PDB: ManualKnockback (size: 0x08, TI: 0x7847)
struct ManualKnockback {
    /* 0x00 */ int detectorRadius;
    /* 0x04 */ int throwEnergy;
};
static_assert(sizeof(ManualKnockback) == 0x08, "ManualKnockback size mismatch");

// PDB: RigidBodyBreakableProp (size: 0x28, TI: 0x7bc0)
struct RigidBodyBreakableProp {
    // PDB: RigidBodyBreakableProp::Flags (TI: 0x7bbc)
    enum Flags {
        WeldToGround = 1,
    };

    /* 0x00 */ ObjProp prop;
    /* 0x08 */ RigidBodyProp* unbrokenRigidBodyProp;
    /* 0x0c */ int16_t maxHitPoints;
    /* 0x0e */ uint16_t flags;
    /* 0x10 */ AtomProp* atomProps;
    /* 0x14 */ int numAtomProps;
    /* 0x18 */ ManualKnockback manualKnockback;
    /* 0x20 */ unsigned int numTransitions;
    /* 0x24 */ BreakTransition* transitions;
};
static_assert(sizeof(RigidBodyBreakableProp) == 0x28, "RigidBodyBreakableProp size mismatch");
static_assert(offsetof(RigidBodyBreakableProp, flags) == 0x0e, "RigidBodyBreakableProp::flags offset mismatch");
static_assert(offsetof(RigidBodyBreakableProp, manualKnockback) == 0x18, "RigidBodyBreakableProp::manualKnockback offset mismatch");
static_assert(offsetof(RigidBodyBreakableProp, transitions) == 0x24, "RigidBodyBreakableProp::transitions offset mismatch");

// PDB: RigidBodyBreakableDataFlags (TI: 0x7bab)
enum RigidBodyBreakableDataFlags {
    Rumble = 4,
    BreakAnimPlaying = 8,
    Broken = 16,
    RumbleAllowed = 32,
    DisabledTargets = 64,
    DisabledMarkup = 128,
    BreakableInvincible = 256,
};

// PDB: RigidBodyBreakableData (size: 0x280, TI: 0x7bb0)
struct alignas(16) RigidBodyBreakableData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ AtomGroup atomGroup;
    /* 0x218 */ // 8-byte alignment padding to 0x220
    /* 0x220 */ cdc::Vector3 unbrokenCenterOfMass;
    /* 0x230 */ int16_t hitPoints;
    /* 0x232 */ uint16_t pad232;
    /* 0x234 */ _WasHitData wasHitData;
    /* 0x240 */ unsigned int flags;
    /* 0x244 */ unsigned int rumbleTimer;
    /* 0x248 */ UnbrokenBreakResult* rumbleResult;
    /* 0x24c */ float rumbleStopTimer;
    /* 0x250 */ cdc::Vector3 m_fakeIntroPos;
    /* 0x260 */ cdc::Vector3 pendingBreakPosition;
    /* 0x270 */ UnbrokenBreakResult* pendingBreakResult;
    /* 0x274 */ Joint* weldJoint;
    /* 0x278 */ uint8_t pad278[8];
};
static_assert(sizeof(RigidBodyBreakableData) == 0x280, "RigidBodyBreakableData size mismatch");
static_assert(offsetof(RigidBodyBreakableData, atomGroup) == 0x54, "RigidBodyBreakableData::atomGroup offset mismatch");
static_assert(offsetof(RigidBodyBreakableData, unbrokenCenterOfMass) == 0x220, "RigidBodyBreakableData::unbrokenCenterOfMass offset mismatch");
static_assert(offsetof(RigidBodyBreakableData, wasHitData) == 0x234, "RigidBodyBreakableData::wasHitData offset mismatch");
static_assert(offsetof(RigidBodyBreakableData, flags) == 0x240, "RigidBodyBreakableData::flags offset mismatch");
static_assert(offsetof(RigidBodyBreakableData, m_fakeIntroPos) == 0x250, "RigidBodyBreakableData::m_fakeIntroPos offset mismatch");
static_assert(offsetof(RigidBodyBreakableData, pendingBreakResult) == 0x270, "RigidBodyBreakableData::pendingBreakResult offset mismatch");
static_assert(offsetof(RigidBodyBreakableData, weldJoint) == 0x274, "RigidBodyBreakableData::weldJoint offset mismatch");

// PDB: RBAtomSaveData (size: 0x20, TI: 0x95e9)
struct RBAtomSaveData {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0c */ float qx;
    /* 0x10 */ float qy;
    /* 0x14 */ float qz;
    /* 0x18 */ float qw;
    /* 0x1c */ int16_t atomSaveFlags;
    /* 0x1e */ uint16_t pad1e;
};
static_assert(sizeof(RBAtomSaveData) == 0x20, "RBAtomSaveData size mismatch");

// PDB: RBBreakableSaveGuts (size: 0x34, TI: 0x95ed)
struct RBBreakableSaveGuts {
    /* 0x00 */ uint32_t stateMode;
    /* 0x04 */ unsigned int rumbleTimer;
    /* 0x08 */ int breakResultIdx;
    /* 0x0c */ float cx;
    /* 0x10 */ float cy;
    /* 0x14 */ float cz;
    /* 0x18 */ RBAtomSaveData* atomData;
    /* 0x1c */ int16_t hitPoints;
    /* 0x1e */ uint16_t pad1e;
    /* 0x20 */ _WasHitData wasHitData;
    /* 0x2c */ unsigned int flags;
    /* 0x30 */ float rumbleStopTimer;
};
static_assert(sizeof(RBBreakableSaveGuts) == 0x34, "RBBreakableSaveGuts size mismatch");
static_assert(offsetof(RBBreakableSaveGuts, atomData) == 0x18, "RBBreakableSaveGuts::atomData offset mismatch");
static_assert(offsetof(RBBreakableSaveGuts, wasHitData) == 0x20, "RBBreakableSaveGuts::wasHitData offset mismatch");

extern int whichAtomToFollow; // 0x00f17154

// 0x00534f50 (PDB: 0x00536c00 / RIGIDBODYBREAKABLE_WeldJointDestroyed)
void RIGIDBODYBREAKABLE_WeldJointDestroyed(void* clientData, Joint* joint);
// 0x00534f80 (PDB: 0x00536c30 / ?RIGIDBODYBREAKABLE_CreateAtoms@@YAXPAUInstance@@@Z)
void RIGIDBODYBREAKABLE_CreateAtoms(Instance* instance);
// 0x00535050 (PDB: 0x00536d00 / ?RIGIDBODYBREAKABLE_DestroyAtoms@@YAXPAUInstance@@@Z)
void RIGIDBODYBREAKABLE_DestroyAtoms(Instance* instance);
// 0x005350b0 (PDB: 0x00536d60 / RIGIDBODYBREAKABLE_BrokenExtras)
void RIGIDBODYBREAKABLE_BrokenExtras(Instance* instance, RigidBodyBreakableData* data, UnbrokenBreakResult* result);
// 0x00535120 (PDB: 0x00536dd0 / RIGIDBODYBREAKABLE_Shatter)
void RIGIDBODYBREAKABLE_Shatter(Instance* instance, UnbrokenBreakResult* result, const cdc::Vector3* breakPos);
// 0x005351e0 (PDB: 0x00536e90 / RIGIDBODYBREAKABLE_Break)
void RIGIDBODYBREAKABLE_Break(Instance* instance, UnbrokenBreakResult* result, const cdc::Vector3* breakPos);
// 0x005352d0 (PDB: 0x00536f80 / ?RIGIDBODYBREAKABLE_EvaluateConditions@@YA_NPAUBreakTransition@@HPAUevMonsterHitData@@PAH@Z)
bool RIGIDBODYBREAKABLE_EvaluateConditions(BreakTransition* transitions, int numTransitions, evMonsterHitData* hitData, int* outIdx);
// 0x00535310 (PDB: 0x00536fc0 / ?RIGIDBODYBREAKABLE_EvaluateConditions@@YA_NPAUBreakTransition@@HPAUevExternalForceData@@PAH@Z)
bool RIGIDBODYBREAKABLE_EvaluateConditions(BreakTransition* transitions, int numTransitions, evExternalForceData* forceData, int* outIdx);
// 0x00535350 (PDB: 0x00537000 / ?RIGIDBODYBREAKABLE_SaveAll@@YAXPAUInstance@@PBURigidBodyBreakableProp@@PAURigidBodyBreakableData@@PAURBBreakableSaveGuts@@@Z)
void RIGIDBODYBREAKABLE_SaveAll(
    Instance* instance,
    const RigidBodyBreakableProp* prop,
    RigidBodyBreakableData* data,
    RBBreakableSaveGuts* saveData);
// 0x00535500 (PDB: 0x005371b0 / ?RIGIDBODYBREAKABLE_RestoreAll@@YAXPAUInstance@@PBURigidBodyBreakableProp@@PAURigidBodyBreakableData@@PAURBBreakableSaveGuts@@@Z)
void RIGIDBODYBREAKABLE_RestoreAll(
    Instance* instance,
    const RigidBodyBreakableProp* prop,
    RigidBodyBreakableData* data,
    RBBreakableSaveGuts* saveData);
// 0x00535870 (PDB: 0x00537520 / ?RIGIDBODYBREAKABLE_CreateUnbrokenRigidBody@@YAXPAUInstance@@@Z)
void RIGIDBODYBREAKABLE_CreateUnbrokenRigidBody(Instance* instance);
// 0x00535b10 (PDB: 0x005377c0 / RIGIDBODYBREAKABLE_Explode)
void RIGIDBODYBREAKABLE_Explode(Instance* instance, UnbrokenBreakResult* result, const cdc::Vector3* breakPos);
// 0x00535c70 (PDB: 0x00537920 / RIGIDBODYBREAKABLE_ReallyBreak)
void RIGIDBODYBREAKABLE_ReallyBreak(
    Instance* instance,
    UnbrokenBreakResult* result,
    const cdc::Vector3* breakPos,
    bool checkStopRumbling);
// 0x00535d20 (PDB: 0x005379d0 / ?RIGIDBODYBREAKABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYBREAKABLE_Process(Instance* instance, GameTracker* gameTracker);
// 0x00536130 (PDB: 0x00537de0 / ?RIGIDBODYBREAKABLE_CheckForCollisionBreak@@YAXPAUInstance@@PBUContact@@HPBUBreakTransition@@@Z)
void RIGIDBODYBREAKABLE_CheckForCollisionBreak(
    Instance* instance,
    const Contact* contacts,
    int numContacts,
    const BreakTransition* transition);
// 0x005361e0 (PDB: 0x00537e90 / RIGIDBODYBREAKABLE_Idle)
Message* RIGIDBODYBREAKABLE_Idle(Instance* instance, Message* message);
// 0x00536a70 (PDB: 0x00538790 / ?RIGIDBODYBREAKABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYBREAKABLE_Init(Instance* instance, GameTracker* gameTracker);
// 0x00536c10 (PDB: 0x00538930 / ?RIGIDBODYBREAKABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int RIGIDBODYBREAKABLE_Query(Instance* instance, unsigned int query);

#endif // GAME_OBJECTS_RIGIDBODYBREAKABLE_H
