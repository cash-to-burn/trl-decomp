#ifndef GAME_PC_D3D_D3DINSTANCE_H
#define GAME_PC_D3D_D3DINSTANCE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/pc/D3D/pcbgobject.h"

#include <cstddef>
#include <cstdint>

struct Instance;
struct Model;
struct Object;

// Retail 16-byte model vertex layout (Model::vertexList at +0x24)
struct D3DModelVertex16 {
    int16_t x;        // +0x00
    int16_t y;        // +0x02
    int16_t z;        // +0x04
    int8_t nx;        // +0x06
    int8_t ny;        // +0x07
    int8_t nz;        // +0x08
    int8_t pad09;     // +0x09
    int16_t segIndex; // +0x0a
    uint32_t packedUV;// +0x0c (low 16 bits << 16 = float u, high 16 bits & 0xffff0000 = float v)
};
static_assert(sizeof(D3DModelVertex16) == 0x10, "D3DModelVertex16 size mismatch");
static_assert(offsetof(D3DModelVertex16, nx) == 0x06, "D3DModelVertex16::nx offset mismatch");
static_assert(offsetof(D3DModelVertex16, segIndex) == 0x0a, "D3DModelVertex16::segIndex offset mismatch");
static_assert(offsetof(D3DModelVertex16, packedUV) == 0x0c, "D3DModelVertex16::packedUV offset mismatch");

// Retail 0x14-byte model strip header (Model::stripList at +0x58, followed by uint16_t indices[])
struct D3DModelStripInfo {
    int16_t numIndices;           // +0x00
    uint8_t drawGroup;            // +0x02
    uint8_t pad03;                // +0x03
    uint32_t tpageId;             // +0x04
    int32_t sortPush;             // +0x08
    uint32_t stripFlags;          // +0x0c
    D3DModelStripInfo* nextStrip; // +0x10
};
static_assert(sizeof(D3DModelStripInfo) == 0x14, "D3DModelStripInfo size mismatch");
static_assert(offsetof(D3DModelStripInfo, drawGroup) == 0x02, "D3DModelStripInfo::drawGroup offset mismatch");
static_assert(offsetof(D3DModelStripInfo, tpageId) == 0x04, "D3DModelStripInfo::tpageId offset mismatch");
static_assert(offsetof(D3DModelStripInfo, sortPush) == 0x08, "D3DModelStripInfo::sortPush offset mismatch");
static_assert(offsetof(D3DModelStripInfo, stripFlags) == 0x0c, "D3DModelStripInfo::stripFlags offset mismatch");
static_assert(offsetof(D3DModelStripInfo, nextStrip) == 0x10, "D3DModelStripInfo::nextStrip offset mismatch");

// Retail 0x40-byte model segment entry (Model::segmentList at +0x0c)
struct D3DModelSegment {
    uint8_t pad00[0x34];
    int16_t firstVertex; // +0x34
    int16_t lastVertex;  // +0x36 (0xffff = empty segment)
    uint8_t pad38[0x08];
};
static_assert(sizeof(D3DModelSegment) == 0x40, "D3DModelSegment size mismatch");
static_assert(offsetof(D3DModelSegment, firstVertex) == 0x34, "D3DModelSegment::firstVertex offset mismatch");
static_assert(offsetof(D3DModelSegment, lastVertex) == 0x36, "D3DModelSegment::lastVertex offset mismatch");

// Retail: 0x004081c0 | PDB: 0x00408980
void TransformBoneVerticesLightSrcColor(
    const D3DModelVertex16* startVert,
    const D3DModelVertex16* endVert,
    BONEVERTEX* dstVerts,
    const uint32_t* srcColors,
    const cdc::Matrix* boneMvp,
    const cdc::Vector* lightRegList,
    const cdc::Matrix* worldBoneMat);

// Retail: 0x004085c0 | PDB: 0x00408d80
void TransformBoneVerticesLightSrcColor_ISSE(
    const D3DModelVertex16* startVert,
    BONEVERTEX* dstVerts,
    const D3DModelVertex16* endVert,
    const cdc::Matrix* boneMvp,
    const cdc::Vector* lightRegList,
    const uint32_t* srcColors,
    const cdc::Matrix* worldBoneMat);

// Retail: 0x00408770 | PDB: 0x00408f30
void DRAW_ReleaseObject(Object* object);

// Retail: 0x00408780 | PDB: 0x00408f40
void DRAW_PrepareObjectForDraw(Object* object);

// Retail: 0x00408790 | PDB: 0x00408f50
void D3DINSTANCE_Init();

// Retail: 0x004087f0 | PDB: 0x00408fb0
void D3DINSTANCE_Shutdown();

// Retail: 0x00408900 | PDB: 0x004090c0
void InstanceDraw(
    Model* model,
    cdc::Vector* lightRegList,
    cdc::Matrix* viewMat,
    cdc::Matrix* boneMatrices,
    uint32_t hideDrawGroupMask,
    float alpha,
    uint32_t drawFlags,
    Instance* instance,
    uint8_t* fadeColors,
    float zBias,
    cdc::Matrix* extraBoneMatrices);

// Retail: 0x0040a040 | PDB: 0x0040a800
void DRAW_DrawInstance(
    Instance* instance,
    int32_t unused1,
    int32_t unused2,
    int32_t fadeValue,
    uint32_t drawFlags,
    Model* overrideModel,
    int32_t unused6,
    uint8_t* fadeColors,
    cdc::Matrix* extraBoneMatrices);

#endif // GAME_PC_D3D_D3DINSTANCE_H
