#pragma once

#ifndef GAME_MINIINSTANCE_H
#define GAME_MINIINSTANCE_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct Model;
struct Object;
struct Intro;
struct StreamUnit;

// PDB: MiniInstanceList (size: 0xa010)
struct MiniInstanceList {
    int numInstances;           // 0x0000
    int nextInstanceID;         // 0x0004
    BaseInstance* first;        // 0x0008
    BaseInstance* first_free;   // 0x000c
    BaseInstance instance[160]; // 0x0010
};
static_assert(offsetof(MiniInstanceList, instance) == 0x0010, "MiniInstanceList::instance offset mismatch");
static_assert(sizeof(MiniInstanceList) == 0xa010, "MiniInstanceList size mismatch");

// Globals (defined in game/miniInstance.cpp)
extern MiniInstanceList gMiniInstanceList;          // 0x010e5bc0 (PDB: 0x010e69c0 / ?gMiniInstanceList@@3UMiniInstanceList@@A)
extern short gMiniInstanceIntroUniqueIDs[160];      // 0x010e5940 (PDB: 0x010e6740 / ?gMiniInstanceIntroUniqueIDs@@3PAFA)
extern short gMiniInstanceStreamIDs[160];           // 0x010e5a80 (PDB: 0x010e6880 / ?gMiniInstanceStreamIDs@@3PAFA)

// Subsystem functions (23 procs from game/miniInstance.obj)
// 0x004608f0 (PDB: 0x00462270 / ?MINIINSTANCE_NewInstance@@YAPAUBaseInstance@@XZ)
BaseInstance* MINIINSTANCE_NewInstance();

// 0x00460950 (PDB: 0x004622d0 / ?MINIINSTANCE_SetModel@@YAXPAUBaseInstance@@H@Z)
void MINIINSTANCE_SetModel(BaseInstance* instance, int modelNum);

// 0x00460b40 (PDB: 0x00462500 / ?MINIINSTANCE_KillInstance@@YAXPAUBaseInstance@@@Z)
void MINIINSTANCE_KillInstance(BaseInstance* instance);

// 0x00460b70 (PDB: 0x00462530 / ?MINIINSTANCE_InitInstanceList@@YAXXZ)
void MINIINSTANCE_InitInstanceList();

// 0x00460bf0 (PDB: 0x004625b0 / ?MINIINSTANCE_Find@@YAPAUBaseInstance@@H@Z)
BaseInstance* MINIINSTANCE_Find(int introUniqueID);

// 0x00460c20 (PDB: 0x004625e0 / ?MINIINSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
void MINIINSTANCE_UnlinkFromParent(BaseInstance* instance);

// 0x00460c40 (PDB: 0x00462600 / ?MINIINSTANCE_LinkToParentMarker@@YAXPAUBaseInstance@@PAUInstance@@H@Z)
void MINIINSTANCE_LinkToParentMarker(BaseInstance* instance, Instance* parent, int marker);

// 0x00460c70 (PDB: 0x00462630 / ?MINIINSTANCE_LinkToParent@@YAXPAUBaseInstance@@PAUInstance@@H@Z)
void MINIINSTANCE_LinkToParent(BaseInstance* instance, Instance* parent, int node);

// 0x00460ca0 (PDB: 0x00462660 / ?MINIINSTANCE_RelocateInstances@@YAXABVVector3@cdc@@H@Z)
void MINIINSTANCE_RelocateInstances(const cdc::Vector3& offset, int unitID);

// 0x00460d10 (PDB: 0x004626d0 / ?MINIINSTANCE_DynamicLinkToParentMarker@@YAXPAUBaseInstance@@PAUInstance@@H@Z)
void MINIINSTANCE_DynamicLinkToParentMarker(BaseInstance* baseInstance, Instance* parent, int segment);

// 0x00460df0 (PDB: 0x004627b0 / ?MINIINSTANCE_SetupAnimation@@YAXPAUBaseInstance@@H@Z)
void MINIINSTANCE_SetupAnimation(BaseInstance* instance, int modelNum);

// 0x00460e70 (PDB: 0x00462830 / ?MINIINSTANCE_SetMatrices@@YAXPAUBaseInstance@@PAUModel@@@Z)
void MINIINSTANCE_SetMatrices(BaseInstance* instance, Model* model);

// 0x00460f90 (PDB: 0x00462950 / ?MINIINSTANCE_UpdateMatrices@@YAXPAUBaseInstance@@PAUModel@@@Z)
void MINIINSTANCE_UpdateMatrices(BaseInstance* instance, Model* model);

// 0x004610c0 (PDB: 0x00462a80 / ?MINIINSTANCE_UpdateMatricesLinked@@YAXPAUBaseInstance@@PAUModel@@PAVMatrix@cdc@@@Z)
void MINIINSTANCE_UpdateMatricesLinked(BaseInstance* instance, Model* model, cdc::Matrix* root);

// 0x004611d0 (PDB: 0x00462b90 / ?MINIINSTANCE_RemoveInstance@@YAXPAUBaseInstance@@@Z)
void MINIINSTANCE_RemoveInstance(BaseInstance* instance);

// 0x00461390 (PDB: 0x00462d50 / ?MINIINSTANCE_SetPosition@@YAXPAUBaseInstance@@PAVVector3@cdc@@@Z)
void MINIINSTANCE_SetPosition(BaseInstance* instance, cdc::Vector3* pos);

// 0x004613f0 (PDB: 0x00462db0 / ?MINIINSTANCE_SetPositionAndRotation@@YAXPAUBaseInstance@@PAVMatrix@cdc@@@Z)
void MINIINSTANCE_SetPositionAndRotation(BaseInstance* instance, cdc::Matrix* matrix);

// 0x00461450 (PDB: 0x00462e10 / ?MINIINSTANCE_ProcessInstanceList@@YAXXZ)
void MINIINSTANCE_ProcessInstanceList();

// 0x004615e0 (PDB: 0x00462fa0 / ?MINIINSTANCE_RemoveInstancesWithIDInInstanceList@@YAXPAUStreamUnit@@@Z)
void MINIINSTANCE_RemoveInstancesWithIDInInstanceList(StreamUnit* streamUnit);

// 0x00461660 (PDB: 0x00463020 / ?MINIINSTANCE_PlayAnimOnce@@YAXPAUBaseInstance@@E@Z)
void MINIINSTANCE_PlayAnimOnce(BaseInstance* instance, uint8_t anim);

// 0x004616c0 (PDB: 0x00463080 / ?MINIINSTANCE_PlayAnimLoop@@YAXPAUBaseInstance@@E@Z)
void MINIINSTANCE_PlayAnimLoop(BaseInstance* instance, uint8_t anim);

// 0x00461720 (PDB: 0x004630e0 / ?MINIINSTANCE_IntroduceInstance@@YAPAUBaseInstance@@PAUIntro@@F@Z)
BaseInstance* MINIINSTANCE_IntroduceInstance(Intro* intro, short streamUnitID);

// 0x004619b0 (PDB: 0x00463370 / ?MINIINSTANCE_BirthObjectNoParent@@YAPAUBaseInstance@@IPAVVector3@cdc@@PAVEuler@3@PAUObject@@HHHH@Z)
BaseInstance* MINIINSTANCE_BirthObjectNoParent(unsigned int streamUnitID, cdc::Vector3* pos, cdc::Euler* rot, Object* obj, int modelNum, int initEffects, int unusedParam, int skipMarkup);

#endif // GAME_MINIINSTANCE_H
