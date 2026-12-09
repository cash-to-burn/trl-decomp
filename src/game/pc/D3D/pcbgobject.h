#ifndef GAME_PC_D3D_PCBGOBJECT_H
#define GAME_PC_D3D_PCBGOBJECT_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct CameraCore;
struct Instance;
struct MultiSpline;
struct Terrain;

namespace cdc {
class ISceneEntity;
} // namespace cdc

// PDB struct PCBGLightInfo (sizeof == 0x20)
struct PCBGLightInfo {
    cdc::Vector3 pos; // +0x00
    float radius;     // +0x10
    float r;          // +0x14
    float g;          // +0x18
    float b;          // +0x1c

    PCBGLightInfo() = default;
};
static_assert(sizeof(PCBGLightInfo) == 0x20, "PCBGLightInfo size mismatch");
static_assert(offsetof(PCBGLightInfo, radius) == 0x10, "PCBGLightInfo::radius offset mismatch");
static_assert(offsetof(PCBGLightInfo, r) == 0x14, "PCBGLightInfo::r offset mismatch");

// PDB struct BGObjectStripInfo (sizeof == 0x1c)
struct BGObjectStripInfo {
    int numVertices;                // +0x00
    int16_t sortVertexX;            // +0x04 (SKUVertex sortVertex)
    int16_t sortVertexY;            // +0x06
    int16_t sortVertexZ;            // +0x08
    int16_t sortVertexPad;          // +0x0a
    int tpageid;                    // +0x0c
    int sortPush;                   // +0x10
    float scrollOffset;             // +0x14
    BGObjectStripInfo* nextTexture; // +0x18
};
static_assert(sizeof(BGObjectStripInfo) == 0x1c, "BGObjectStripInfo size mismatch");
static_assert(offsetof(BGObjectStripInfo, tpageid) == 0x0c, "BGObjectStripInfo::tpageid offset mismatch");
static_assert(offsetof(BGObjectStripInfo, nextTexture) == 0x18, "BGObjectStripInfo::nextTexture offset mismatch");

// Retail BGObject vertex layout (12 bytes per vertex, used in BGOBJECT_Draw).
struct PcBgoVertex12 {
    int16_t x;          // +0x00
    int16_t y;          // +0x02
    int16_t z;          // +0x04
    int16_t windPacked; // +0x06 (bits 0..2 = wind index, bits 3..15 = signed weight)
    int16_t u;          // +0x08 (fixed-point / 4096.0f)
    int16_t v;          // +0x0a (fixed-point / 4096.0f)
};
static_assert(sizeof(PcBgoVertex12) == 0x0c, "PcBgoVertex12 size mismatch");

// Retail dynamic vertex written into D3D_GetVB buffer (24 bytes per vertex).
struct BONEVERTEX {
    float x;        // +0x00
    float y;        // +0x04
    float z;        // +0x08
    uint32_t color; // +0x0c
    float u;        // +0x10
    float v;        // +0x14
};
static_assert(sizeof(BONEVERTEX) == 0x18, "BONEVERTEX size mismatch");

// PDB struct BGObject (sizeof == 0x60)
struct BGObject {
    cdc::Vector3 objectScale;               // +0x00
    cdc::Vector3 pivotOffset;               // +0x10
    int flags;                              // +0x20
    void* animatedListInfo;                 // +0x24
    void* animatedInfo;                     // +0x28
    void* scrollInfo;                       // +0x2c
    BGObjectStripInfo* bgObjectStripInfo[3];// +0x30
    float lodDistance[2];                   // +0x3c
    PcBgoVertex12* vertexList;              // +0x44
    int vertexCount;                        // +0x48
    uint32_t* colorLists;                   // +0x4c
    void* envMappedVertices;                // +0x50
    void* eyeRefEnvMappedVertices;          // +0x54
    uint32_t cdcRenderDataID;               // +0x58
    void* cdcRenderObjectData;              // +0x5c
};
static_assert(sizeof(BGObject) == 0x60, "BGObject size mismatch");
static_assert(offsetof(BGObject, bgObjectStripInfo) == 0x30, "BGObject::bgObjectStripInfo offset mismatch");
static_assert(offsetof(BGObject, vertexList) == 0x44, "BGObject::vertexList offset mismatch");
static_assert(offsetof(BGObject, envMappedVertices) == 0x50, "BGObject::envMappedVertices offset mismatch");
static_assert(offsetof(BGObject, cdcRenderObjectData) == 0x5c, "BGObject::cdcRenderObjectData offset mismatch");

// PDB struct BGInstance (sizeof == 0xf0)
struct BGInstance {
    cdc::Matrix introMatrix;        // +0x00
    cdc::Matrix matrix;             // +0x40
    cdc::Matrix invMatrix;          // +0x80
    BGObject* bgObject;             // +0xc0
    uint32_t flags;                 // +0xc4
    MultiSpline* multiSpline;       // +0xc8
    float originalRadius;           // +0xcc
    float radius;                   // +0xd0
    uint16_t id;                    // +0xd4
    uint16_t BGflags;               // +0xd6
    int16_t targetFrame;            // +0xd8
    int16_t clipBeg;                // +0xda
    int16_t clipEnd;                // +0xdc
    int16_t linkSeg;                // +0xde
    Instance* linkInstance;         // +0xe0
    int16_t colorDataIndex;         // +0xe4
    int16_t lod;                    // +0xe6
    cdc::ISceneEntity* pEntity;     // +0xe8
    uint32_t activeLightBitField;   // +0xec
};
static_assert(sizeof(BGInstance) == 0xf0, "BGInstance size mismatch");
static_assert(offsetof(BGInstance, bgObject) == 0xc0, "BGInstance::bgObject offset mismatch");
static_assert(offsetof(BGInstance, radius) == 0xd0, "BGInstance::radius offset mismatch");
static_assert(offsetof(BGInstance, BGflags) == 0xd6, "BGInstance::BGflags offset mismatch");
static_assert(offsetof(BGInstance, colorDataIndex) == 0xe4, "BGInstance::colorDataIndex offset mismatch");

// Retail: 0x00412660 | PDB: 0x00411a30
uint32_t CullBGInstanceShadows(const BGInstance* bgInstance);

// Retail: 0x004127a0 | PDB: 0x00411b70
uint32_t CullBGInstanceLights(const BGInstance* bgInstance);

// Retail: 0x004128e0 | PDB: 0x00411cd0
int SetupBGInstanceLights(const BGInstance* bgInstance, uint32_t lightMask, PCBGLightInfo* outLights);

// Retail: 0x00412b30 | PDB: 0x00411f20
void BGOBJECT_Draw(Terrain* terrain, CameraCore* cameraCore);

#endif // GAME_PC_D3D_PCBGOBJECT_H
