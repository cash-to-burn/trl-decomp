#pragma once

#ifndef GAME_SCRIPT_H
#define GAME_SCRIPT_H

#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;
struct MultiSpline;

namespace cdc {
class ISceneEntity;
} // namespace cdc

// 0x7121 in PDB / size: 0x60 (96 bytes)
struct BGObject {
    cdc::Vector3 objectScale;       // 0x00
    cdc::Vector3 pivotOffset;       // 0x10
    int flags;                      // 0x20
    void* animatedListInfo;         // 0x24
    void* animatedInfo;             // 0x28
    void* scrollInfo;               // 0x2c
    void* bgObjectStripInfo[3];     // 0x30
    float lodDistance[2];           // 0x3c
    void* vertexList;               // 0x44
    int vertexCount;                // 0x48
    void* colorLists;               // 0x4c
    void* envMappedVertices;        // 0x50
    void* eyeRefEnvMappedVertices;  // 0x54
    unsigned int cdcRenderDataID;   // 0x58
    void* cdcRenderObjectData;      // 0x5c
};
static_assert(sizeof(BGObject) == 0x60, "BGObject size mismatch");
static_assert(offsetof(BGObject, pivotOffset) == 0x10, "BGObject::pivotOffset offset mismatch");
static_assert(offsetof(BGObject, flags) == 0x20, "BGObject::flags offset mismatch");
static_assert(offsetof(BGObject, vertexCount) == 0x48, "BGObject::vertexCount offset mismatch");

// 0x701d in PDB / size: 0xf0 (240 bytes)
struct BGInstance {
    cdc::Matrix introMatrix;            // 0x00
    cdc::Matrix matrix;                 // 0x40
    cdc::Matrix invMatrix;              // 0x80
    BGObject* bgObject;                 // 0xc0
    unsigned int flags;                 // 0xc4
    MultiSpline* multiSpline;           // 0xc8
    float originalRadius;               // 0xcc
    float radius;                       // 0xd0
    uint16_t id;                        // 0xd4
    uint16_t BGflags;                   // 0xd6
    int16_t targetFrame;                // 0xd8
    int16_t clipBeg;                    // 0xda
    int16_t clipEnd;                    // 0xdc
    int16_t linkSeg;                    // 0xde
    Instance* linkInstance;             // 0xe0
    uint16_t colorDataIndex;            // 0xe4
    uint16_t lod;                       // 0xe6
    cdc::ISceneEntity* pEntity;         // 0xe8
    unsigned int activeLightBitField;   // 0xec
};
static_assert(sizeof(BGInstance) == 0xf0, "BGInstance size mismatch");
static_assert(offsetof(BGInstance, bgObject) == 0xc0, "BGInstance::bgObject offset mismatch");
static_assert(offsetof(BGInstance, multiSpline) == 0xc8, "BGInstance::multiSpline offset mismatch");
static_assert(offsetof(BGInstance, originalRadius) == 0xcc, "BGInstance::originalRadius offset mismatch");
static_assert(offsetof(BGInstance, radius) == 0xd0, "BGInstance::radius offset mismatch");
static_assert(offsetof(BGInstance, activeLightBitField) == 0xec, "BGInstance::activeLightBitField offset mismatch");

// 0x004652f0 (PDB: 0x00466cb0 / ?SCRIPT_CountFramesInSpline@@YAIPBUMultiSpline@@@Z)
unsigned int SCRIPT_CountFramesInSpline(const MultiSpline* multiSpline);

// 0x00465320 (PDB: 0x00466ce0 / ?SCRIPT_GetSplineFrameNumber@@YAIPBUMultiSpline@@@Z)
unsigned int SCRIPT_GetSplineFrameNumber(const MultiSpline* multiSpline);

// 0x00465330 (PDB: 0x00466cf0 / ?SCRIPT_GetMultiSpline@@YAPAUMultiSpline@@PAUInstance@@@Z)
MultiSpline* SCRIPT_GetMultiSpline(Instance* instance);

// 0x00465350 (PDB: 0x00466d10 / ?SCRIPT_InstanceSplineInit@@YAXPAUInstance@@@Z)
void SCRIPT_InstanceSplineInit(Instance* instance);

// 0x00465420 (PDB: 0x00466de0 / ?SCRIPT_InstanceSplineSet@@YAXPAUInstance@@H@Z)
void SCRIPT_InstanceSplineSet(Instance* instance, int frame);

// 0x00465550 (PDB: 0x00466f10 / ?SCRIPT_InstanceSplineProcess@@YA_NPAUInstance@@PAUMultiSpline@@M@Z)
bool SCRIPT_InstanceSplineProcess(Instance* instance, MultiSpline* spline, float time);

// 0x00465620 (PDB: 0x00466fe0 / ?SCRIPT_FadeOutProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SCRIPT_FadeOutProcess(Instance* instance, GameTracker* gameTracker);

// 0x00465660 (PDB: 0x00467020 / ?SCRIPT_KillInstance@@YAXPAUInstance@@H@Z)
void SCRIPT_KillInstance(Instance* instance, int killMode);

// 0x004656f0 (PDB: 0x004670b0 / ?SCRIPT_CountFramesInSpline@@YAIPAUInstance@@@Z)
unsigned int SCRIPT_CountFramesInSpline(Instance* instance);

// 0x00465740 (PDB: 0x00467100 / ?SCRIPT_BgInstanceSplineInit@@YAXPAUBGInstance@@@Z)
void SCRIPT_BgInstanceSplineInit(BGInstance* bgInstance);

// 0x00465990 (PDB: 0x00467350 / ?SCRIPT_BgInstanceSplineSet@@YAXPAUBGInstance@@H@Z)
void SCRIPT_BgInstanceSplineSet(BGInstance* bgInstance, int frame);

// 0x00465bc0 (PDB: 0x00467580 / ?SCRIPT_BgInstanceSplineProcess@@YA_NPAUBGInstance@@PAUMultiSpline@@M@Z)
bool SCRIPT_BgInstanceSplineProcess(BGInstance* bgInstance, MultiSpline* spline, float time);

#endif // GAME_SCRIPT_H
