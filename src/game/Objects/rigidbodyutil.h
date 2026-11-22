#pragma once

#ifndef GAME_OBJECTS_RIGIDBODYUTIL_H
#define GAME_OBJECTS_RIGIDBODYUTIL_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/rigidbodybreakable.h"
#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct HMarker;
struct Instance;
struct Message;
struct evExternalForceData;
struct evMonsterHitData;

// PDB: evHideAtomData (size: 0x08, TI: 0x9546)
struct evHideAtomData {
    /* 0x00 */ int whichAtom;
    /* 0x04 */ int bHide;
};
static_assert(sizeof(evHideAtomData) == 0x08, "evHideAtomData size mismatch");

// PDB: evSetAtomStateData (size: 0x08, TI: 0x957b)
struct evSetAtomStateData {
    /* 0x00 */ int whichAtom;
    /* 0x04 */ int whichState;
};
static_assert(sizeof(evSetAtomStateData) == 0x08, "evSetAtomStateData size mismatch");

// PDB: evGetAtomDataData (size: 0x0c, TI: 0x6423)
struct evGetAtomDataData {
    /* 0x00 */ int m_whichModel;
    /* 0x04 */ BaseInstance* m_atom;
    /* 0x08 */ AtomState* m_atomState;
};
static_assert(sizeof(evGetAtomDataData) == 0x0c, "evGetAtomDataData size mismatch");
static_assert(offsetof(evGetAtomDataData, m_atomState) == 0x08, "evGetAtomDataData::m_atomState offset mismatch");

// PDB: GetManualKnockbackData (size: 0x14, TI: 0x682c)
struct GetManualKnockbackData {
    /* 0x00 */ bool m_bHasData;
    /* 0x01 */ uint8_t pad01[3];
    /* 0x04 */ float m_throwEnergy;
    /* 0x08 */ float m_throwDir;
    /* 0x0c */ float m_throwAngle;
    /* 0x10 */ Instance* m_victim;
};
static_assert(sizeof(GetManualKnockbackData) == 0x14, "GetManualKnockbackData size mismatch");
static_assert(offsetof(GetManualKnockbackData, m_throwEnergy) == 0x04, "GetManualKnockbackData::m_throwEnergy offset mismatch");
static_assert(offsetof(GetManualKnockbackData, m_victim) == 0x10, "GetManualKnockbackData::m_victim offset mismatch");

// 0x0053b4c0 (PDB: 0x0053d2b0 / ?RBUTIL_CreateRigidBodies@@YAXAAVAtomGroup@@ABVVector3@cdc@@_NPBUAtomProp@@I@Z)
void RBUTIL_CreateRigidBodies(
    AtomGroup& atomGroup,
    const cdc::Vector3& initialVelocity,
    bool terrainOnly,
    const AtomProp* atomProps,
    unsigned int initialState);

// 0x0053b5b0 (PDB: 0x0053d3a0 / ?RBUTIL_Detach@@YAXHAAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_Detach(int atomIndex, AtomGroup& atomGroup, const AtomProp* atomProps);

// 0x0053b620 (PDB: 0x0053d410 / ?RBUTIL_DetachAll@@YAXAAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_DetachAll(AtomGroup& atomGroup, const AtomProp* atomProps);

// 0x0053b660 (PDB: 0x0053d450 / ?RBUTIL_HandleWakeup@@YAXPAUMessage@@AAVAtomGroup@@@Z)
void RBUTIL_HandleWakeup(Message* msg, AtomGroup& atomGroup);

// 0x0053b700 (PDB: 0x0053d4f0 / ?RBUTIL_HandleDestroyAtom@@YAXPAUMessage@@AAVAtomGroup@@@Z)
void RBUTIL_HandleDestroyAtom(Message* msg, AtomGroup& atomGroup);

// PDB: 0x0053d550 / ?RBUTIL_HandleDebugSync@@YAXAAVAtomGroup@@PBUAtomProp@@@Z (stripped in retail)
void RBUTIL_HandleDebugSync(AtomGroup& atomGroup, const AtomProp* atomProps);

// 0x0053b760 (PDB: 0x0053d5a0 / ?RBUTIL_EvalMonsterHit@@YA_NPBUBreakCondition@@PAUevMonsterHitData@@@Z)
bool RBUTIL_EvalMonsterHit(const BreakCondition* condition, evMonsterHitData* hitData);

// 0x0053b820 (PDB: 0x0053d660 / ?RBUTIL_EvalForce@@YA_NPBUBreakCondition@@PAUevExternalForceData@@@Z)
bool RBUTIL_EvalForce(const BreakCondition* condition, evExternalForceData* forceData);

// 0x0053b8f0 (PDB: 0x0053d730 / ?RBUTIL_HasAnimatedAtoms@@YA_NPAUInstance@@PBUAtomProp@@H@Z)
bool RBUTIL_HasAnimatedAtoms(Instance* instance, const AtomProp* atomProps, int numAtoms);

// 0x0053bab0 (PDB: 0x0053d800 / ?RBUTIL_SetAtomState@@YAXPAUInstance@@PBUevSetAtomStateData@@PAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_SetAtomState(
    Instance* instance,
    const evSetAtomStateData* stateData,
    AtomGroup* atomGroup,
    const AtomProp* atomProps);

// 0x0053b9c0 (PDB: 0x0053d890 / ?RBUTIL_SetAtomStateDead@@YAXPAUInstance@@HPAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_SetAtomStateDead(Instance* instance, int atomId, AtomGroup* atomGroup, const AtomProp* atomProps);

// 0x0053ba50 (PDB: 0x0053d8f0 / ?RBUTIL_GetAtomData@@YAXPAUInstance@@PAUevGetAtomDataData@@PAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_GetAtomData(
    Instance* instance,
    evGetAtomDataData* outData,
    AtomGroup* atomGroup,
    const AtomProp* atomProps);

// 0x0053bb30 (PDB: 0x0053d970 / ?RBUTIL_MarkerPos2World@@YAXPAUBaseInstance@@PAUHMarker@@PAVMatrix@cdc@@_N@Z)
void RBUTIL_MarkerPos2World(BaseInstance* inst, HMarker* marker, cdc::Matrix* mat, bool useOldMat = false);

// 0x0053bbd0 (PDB: 0x0053da10 / ?IsFadedToDeath@@YA_NHPAVAtomGroup@@PBUAtomProp@@@Z)
bool IsFadedToDeath(int index, AtomGroup* atomGroup, const AtomProp* atomProps);

// 0x0053bcd0 (PDB: 0x0053db10 / ?RBUTIL_CheckForFallenAtoms@@YAXPAUInstance@@AAVAtomGroup@@@Z)
void RBUTIL_CheckForFallenAtoms(Instance* instance, AtomGroup& atomGroup);

// 0x0053bd70 (PDB: 0x0053dbb0 / ?RBUTIL_HandleHitAtoms@@YAXPAUMessage@@AAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_HandleHitAtoms(Message* msg, AtomGroup& atomGroup, const AtomProp* atomProps);

// 0x0053bf20 (PDB: 0x0053dd60 / ?RBUTIL_GetMovingMarker@@YAHPAPAUBaseInstance@@PAU2@HPAVMatrix@cdc@@_N@Z)
int RBUTIL_GetMovingMarker(
    BaseInstance** outInst,
    BaseInstance* instance,
    int markerID,
    cdc::Matrix* mat,
    bool useOldMat);

// PDB: 0x0053de50 / ?RBUTIL_DebugDrawMovingMarkers@@YAXPAUInstance@@AAVAtomGroup@@PBUAtomProp@@@Z (stripped in retail)
void RBUTIL_DebugDrawMovingMarkers(Instance* instance, AtomGroup& atomGroup, const AtomProp* atomProps);

// 0x0053c010 (PDB: 0x0053df70 / ?RBUTIL_GetManualKnockback@@YAXPAUInstance@@PAUGetManualKnockbackData@@HH@Z)
void RBUTIL_GetManualKnockback(Instance* instance, GetManualKnockbackData* knockbackData, int radius, int throwEnergy);

// 0x0053c110 (PDB: 0x0053e070 / ?RBUTIL_Update@@YAXPAUInstance@@AAVAtomGroup@@PBUAtomProp@@_N@Z)
void RBUTIL_Update(Instance* instance, AtomGroup& atomGroup, const AtomProp* atomProps, bool broken);

#endif // GAME_OBJECTS_RIGIDBODYUTIL_H
