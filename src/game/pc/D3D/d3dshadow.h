#ifndef GAME_PC_D3D_D3DSHADOW_H
#define GAME_PC_D3D_D3DSHADOW_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct BGInstance;
struct BGObjectStripInfo;
struct Model;
struct Terrain;
struct TerrainGroup;
struct _ShadowData;
struct _ShadowTracker;

// PDB struct TerrainRenderVertex (sizeof == 0x14 / 20 B)
struct TerrainRenderVertex {
    int16_t x;          // +0x00
    int16_t y;          // +0x02
    int16_t z;          // +0x04
    int16_t w;          // +0x06
    int32_t color;      // +0x08
    int16_t u;          // +0x0c
    int16_t v;          // +0x0e
    uint16_t bend;      // +0x10
    uint16_t bendindex; // +0x12
};
static_assert(sizeof(TerrainRenderVertex) == 0x14, "TerrainRenderVertex size mismatch");

// PDB struct TerrainVMORenderVertex (sizeof == 0x24 / 36 B)
struct TerrainVMORenderVertex {
    int16_t x;        // +0x00
    int16_t y;        // +0x02
    int16_t z;        // +0x04
    int16_t w;        // +0x06
    int32_t color;    // +0x08
    int16_t u;        // +0x0c
    int16_t v;        // +0x0e
    uint16_t vmoBase; // +0x10
    uint16_t vmoFrac; // +0x12
    int16_t vx;       // +0x14
    int16_t vy;       // +0x16
    int16_t vz;       // +0x18
    int16_t vw;       // +0x1a
    int32_t vcolor;   // +0x1c
    int16_t vu;       // +0x20
    int16_t vv;       // +0x22
};
static_assert(sizeof(TerrainVMORenderVertex) == 0x24, "TerrainVMORenderVertex size mismatch");

// PDB struct TerrainTextureStripInfo (sizeof == 0x2c / 44 B)
struct TerrainTextureStripInfo {
    int32_t vertexCount;                  // +0x00
    int32_t vmoObjectIndex;               // +0x04
    float texScrollOffset;                // +0x08
    uint32_t lightFlags;                  // +0x0c
    int32_t stripFlags;                   // +0x10
    int32_t matIdx;                       // +0x14
    int16_t sortVertexMaterial[3];        // +0x18 (SKUVertex)
    int16_t sortVertexSpectral[3];        // +0x1e (SKUVertex)
    int32_t sortPush;                     // +0x24
    TerrainTextureStripInfo* nextTexture; // +0x28
};
static_assert(sizeof(TerrainTextureStripInfo) == 0x2c, "TerrainTextureStripInfo size mismatch");
static_assert(offsetof(TerrainTextureStripInfo, nextTexture) == 0x28, "TerrainTextureStripInfo::nextTexture offset mismatch");

// PDB struct SHADOWVERTEX (sizeof == 0x20 / 32 B)
struct SHADOWVERTEX {
    float x;        // +0x00
    float y;        // +0x04
    float z;        // +0x08
    uint32_t color; // +0x0c
    float u;        // +0x10
    float v;        // +0x14
    float tz;       // +0x18
    float tw;       // +0x1c
};
static_assert(sizeof(SHADOWVERTEX) == 0x20, "SHADOWVERTEX size mismatch");

// PDB struct CpuShadowVertex (sizeof == 0x2c / 44 B)
struct CpuShadowVertex {
    float wx;       // +0x00
    float wy;       // +0x04
    float wz;       // +0x08
    float x;        // +0x0c
    float y;        // +0x10
    float z;        // +0x14
    float tu;       // +0x18
    float tv;       // +0x1c
    float tz;       // +0x20
    float tw;       // +0x24
    int32_t outcode;// +0x28
};
static_assert(sizeof(CpuShadowVertex) == 0x2c, "CpuShadowVertex size mismatch");

// PDB struct BGObjectShadow (sizeof == 0x0c / 12 B)
struct BGObjectShadow {
    BGObjectStripInfo* bgObjectStrips; // +0x00
    BGInstance* bgInstance;            // +0x04
    uint32_t shadows;                  // +0x08
};
static_assert(sizeof(BGObjectShadow) == 0x0c, "BGObjectShadow size mismatch");

// PDB struct ShadowSphere (sizeof == 0x10 / 16 B)
struct ShadowSphere {
    TerrainTextureStripInfo* strip; // +0x00
    uint32_t shadows;               // +0x04
    TerrainGroup* terrainGroup;     // +0x08
    Terrain* terrain;               // +0x0c
};
static_assert(sizeof(ShadowSphere) == 0x10, "ShadowSphere size mismatch");

static constexpr int D3DSHADOW_MAX_VERTICES = 16384; // 720,896 B at retail 0x00f49650
static constexpr int D3DSHADOW_MAX_SPHERES = 256;    // 4,096 B at retail 0x00ff9650
static constexpr int D3DSHADOW_MAX_BGOBJECTS = 256;  // 3,072 B at retail 0x00f48a50

// Retail: 0x0040c990 | PDB: 0x0040d150
int TransformTerrainVertices_shadow_x87(
    int16_t* indices,
    int count,
    cdc::Matrix* viewMat,
    cdc::Matrix* shadowMat,
    CpuShadowVertex* outVerts,
    TerrainRenderVertex* srcVerts);

// Retail: 0x0040cba0 | PDB: 0x0040d360
int TransformVMOVertices_shadow_x87(
    int16_t* indices,
    int count,
    cdc::Matrix* viewMat,
    cdc::Matrix* shadowMat,
    CpuShadowVertex* outVerts,
    TerrainVMORenderVertex* srcVerts,
    int vmoObjectIndex);

// Retail: 0x0040cef0 | PDB: 0x0040d6b0
void ShadowInstanceDraw(
    void* shadowHandle,
    Model* model,
    uint32_t color,
    const cdc::Matrix& shadowMat,
    cdc::Matrix* boneMatrices,
    uint32_t hideGroupMask);

// Retail: 0x0040d440 | PDB: 0x0040dc00
void ShadowTerrainDraw(void* shadowHandle, uint32_t shadowIndex, _ShadowData* shadowData);

// Retail: 0x0040d5f0 | PDB: 0x0040ddb0
void D3DShadow_ResetShadowLists();

// Retail: 0x0040d610 | PDB: 0x0040ddd0
void D3DShadow_AddTerrainStrip(
    TerrainTextureStripInfo* strip,
    uint32_t shadowMask,
    TerrainGroup* terrainGroup,
    Terrain* terrain);

// Retail: 0x0040d660 | PDB: 0x0040de20
void D3DShadow_AddBgInstance(
    BGObjectStripInfo* strip,
    BGInstance* bgInstance,
    uint32_t shadowMask);

// Retail: 0x0040d6a0 | PDB: 0x0040de60
void ShadowBGObjectDraw(void* shadowHandle, uint32_t shadowIndex, _ShadowData* shadowData);

// Retail: 0x0040df20 | PDB: 0x0040e6e0
void Shadow_Draw(_ShadowTracker* shadowTracker);

#endif // GAME_PC_D3D_D3DSHADOW_H
