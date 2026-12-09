#ifndef GAME_PC_D3D_D3DTERRAIN_H
#define GAME_PC_D3D_D3DTERRAIN_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/pc/D3D/d3dshadow.h"

#include <cstddef>
#include <cstdint>

struct AnimatedInfo;
struct Instance;
struct Level;
struct Mesh;
struct OctreeSphere;
struct ScrollInfo;
struct Terrain;

namespace cdc {
class PCDrawable;
class PCDrawableList;
class PCIndexBuffer;
class PCStaticVertexBuffer;
class PCStaticVertexBufferPool;
class PCVertexFormat;
class PCVertexShader;
class PCVertexShaderTable;
} // namespace cdc

// PDB struct XboxPcMaterialStripList (sizeof == 0x14 / 20 B)
struct XboxPcMaterialStripList {
    uint32_t tpageid;                 // +0x00
    uint32_t flags;                   // +0x04
    uint32_t vbBaseOffset;            // +0x08
    uint32_t numStrips;               // +0x0c
    TerrainTextureStripInfo** strips; // +0x10
};
static_assert(sizeof(XboxPcMaterialStripList) == 0x14, "XboxPcMaterialStripList size mismatch");
static_assert(offsetof(XboxPcMaterialStripList, flags) == 0x04, "XboxPcMaterialStripList::flags offset mismatch");
static_assert(offsetof(XboxPcMaterialStripList, vbBaseOffset) == 0x08, "XboxPcMaterialStripList::vbBaseOffset offset mismatch");
static_assert(offsetof(XboxPcMaterialStripList, numStrips) == 0x0c, "XboxPcMaterialStripList::numStrips offset mismatch");
static_assert(offsetof(XboxPcMaterialStripList, strips) == 0x10, "XboxPcMaterialStripList::strips offset mismatch");

// Variable-length material list pointed to by TerrainGroup::XboxPcMaterialList
struct XboxPcMaterialListHeader {
    int32_t numMaterials;               // +0x00
    XboxPcMaterialStripList materials[1]; // +0x04
};
static_assert(offsetof(XboxPcMaterialListHeader, materials) == 0x04, "XboxPcMaterialListHeader::materials offset mismatch");

// PDB struct TerrainGroup (sizeof == 0xb0 / 176 B)
struct TerrainGroup {
    cdc::Vector3 globalOffset;               // +0x00
    cdc::Vector3 localOffset;                // +0x10
    int32_t flags;                           // +0x20
    int32_t ID;                              // +0x24
    int32_t uniqueID;                        // +0x28
    int32_t splineID;                        // +0x2c
    Instance* instanceSpline;                // +0x30
    Level* level;                            // +0x34
    Mesh* mesh;                              // +0x38
    float textureMorphValue;                 // +0x3c
    float textureMorphStep;                  // +0x40
    OctreeSphere* octreeSphere;              // +0x44
    ScrollInfo* octreeScrollInfo;            // +0x48
    AnimatedInfo* octreeAnimatedInfo;        // +0x4c
    cdc::Matrix matrix;                      // +0x50
    XboxPcMaterialListHeader* XboxPcMaterialList; // +0x90
    int16_t* sortedMaterials;                // +0x94
    uint32_t cdcRenderDataID;                // +0x98
    void* cdcRenderTerrainData;              // +0x9c
    float groupOriginX;                      // +0xa0
    float groupOriginY;                      // +0xa4
    float groupOriginZ;                      // +0xa8
    uint32_t padAC;                          // +0xac
};
static_assert(sizeof(TerrainGroup) == 0xb0, "TerrainGroup size mismatch");
static_assert(offsetof(TerrainGroup, flags) == 0x20, "TerrainGroup::flags offset mismatch");
static_assert(offsetof(TerrainGroup, octreeSphere) == 0x44, "TerrainGroup::octreeSphere offset mismatch");
static_assert(offsetof(TerrainGroup, matrix) == 0x50, "TerrainGroup::matrix offset mismatch");
static_assert(offsetof(TerrainGroup, XboxPcMaterialList) == 0x90, "TerrainGroup::XboxPcMaterialList offset mismatch");
static_assert(offsetof(TerrainGroup, sortedMaterials) == 0x94, "TerrainGroup::sortedMaterials offset mismatch");

// Retail OctreeSphere node layout (0x18 B header followed by numChildren OctreeSphere* pointers)
struct OctreeSphere {
    int16_t x;                      // +0x00
    int16_t y;                      // +0x02
    int16_t z;                      // +0x04
    uint16_t radius;                // +0x06
    uint32_t pad08;                 // +0x08
    TerrainTextureStripInfo* strip; // +0x0c
    uint32_t pad10;                 // +0x10
    int32_t numChildren;            // +0x14
    OctreeSphere* children[1];      // +0x18
};
static_assert(offsetof(OctreeSphere, radius) == 0x06, "OctreeSphere::radius offset mismatch");
static_assert(offsetof(OctreeSphere, strip) == 0x0c, "OctreeSphere::strip offset mismatch");
static_assert(offsetof(OctreeSphere, numChildren) == 0x14, "OctreeSphere::numChildren offset mismatch");
static_assert(offsetof(OctreeSphere, children) == 0x18, "OctreeSphere::children offset mismatch");

// Minimal PCDrawable base layout matching retail TerrainDrawable (0x0c B base)
struct TerrainDrawableBase {
    virtual ~TerrainDrawableBase() = default;
    virtual void Draw(uint32_t pass, TerrainDrawableBase* prev) = 0;
    virtual bool Compare(uint32_t pass, TerrainDrawableBase* other) = 0;

    void* sortKeyPtr; // +0x04 (retail 0x00f127a4)
    float sortZ;      // +0x08
};
static_assert(sizeof(TerrainDrawableBase) == 0x0c, "TerrainDrawableBase size mismatch");

// PDB class TerrainDrawable (sizeof == 0x30 / 48 B)
class TerrainDrawable : public TerrainDrawableBase {
public:
    XboxPcMaterialStripList* matList; // +0x0c
    TerrainTextureStripInfo* strip;   // +0x10
    Terrain* terrain;                 // +0x14
    TerrainGroup* terrainGroup;       // +0x18
    uint32_t tpageId;                 // +0x1c
    cdc::PCIndexBuffer* indexBuffer;  // +0x20
    cdc::PCVertexShader* vertexShader;// +0x24
    cdc::PCDrawableList* drawList;    // +0x28
    uint32_t numIndices;              // +0x2c

    // Retail: 0x0040a930 | PDB: 0x0040b0f0
    TerrainDrawable(
        XboxPcMaterialStripList* matList,
        TerrainTextureStripInfo* strip,
        Terrain* terrain,
        TerrainGroup* terrainGroup);

    // Retail: 0x0040aa30 | PDB: 0x0040b1f0
    void InitAddToRenderList(uint32_t indexCount);

    // Retail: 0x0040aa60 | PDB: 0x0040b220
    void Draw(uint32_t pass, TerrainDrawableBase* prev) override;

    // Retail: 0x0040ae30 | PDB: 0x0040b5f0
    bool Compare(uint32_t pass, TerrainDrawableBase* other) override;
};
static_assert(sizeof(TerrainDrawable) == 0x30, "TerrainDrawable size mismatch");

// PDB struct HashList<TerrainDrawable> (sizeof == 0x0c / 12 B, retail 0x00f126ec)
template <typename T>
struct HashList {
    T** table;           // +0x00
    uint32_t mask;       // +0x04
    uint32_t maxIndices; // +0x08

    // Retail: 0x0040b950 | PDB: 0x0040c110
    T* Insert(T* drawable, uint32_t indexCount);
};
static_assert(sizeof(HashList<TerrainDrawable>) == 0x0c, "HashList<TerrainDrawable> size mismatch");

// Retail: 0x0040a520 | PDB: 0x0040ace0
uint32_t CreateVertexShaderFlags(uint32_t numLights, uint32_t matFlags);

// Retail: 0x0040adf0 | PDB: 0x0040b5b0
uint32_t CreateVertexShaderFlagsDOF(uint32_t matFlags);

// Retail: 0x0040a590 | PDB: 0x0040ad50
int D3D_ActivateLights(uint32_t lightMask);

// Retail: 0x0040a6a0 | PDB: 0x0040ae60
void SetupVMOPalette(TerrainTextureStripInfo* strip, Terrain* terrain);

// Retail: 0x0040a8b0 | PDB: 0x0040b070
void ClearTerrainGroupLists(TerrainGroup* terrainGroup);

// Retail: 0x0040a8f0 | PDB: 0x0040b0b0
void DrawTerrainStrip(TerrainTextureStripInfo* strip, TerrainGroup* terrainGroup, uint32_t lightMask);

// Retail: 0x0040af10 | PDB: 0x0040b6d0
uint32_t BuildLightList(OctreeSphere* sphere, uint32_t lightMask);

// Retail: 0x0040b660 | PDB: 0x0040be20
void DRAW_PrepareAreaForDraw(Level* level);

// Retail: 0x0040b720 | PDB: 0x0040bee0
void DRAW_ReleaseArea(Level* level);

// Retail: 0x0040b790 | PDB: 0x0040bf50
void D3DTERRAIN_Init();

// Retail: 0x0040b870 | PDB: 0x0040c030
void D3DTERRAIN_Shutdown();

// Retail: 0x0040bc70 | PDB: 0x0040c430
void D3DTERRAIN_ResetHash();

// Retail: 0x0040bca0 | PDB: 0x0040c460
void FinishUpTerrainGroup(TerrainGroup* terrainGroup, Terrain* terrain);

// Retail: 0x0040beb0 | PDB: 0x0040c670
uint32_t SetupShadowInfo(OctreeSphere* sphere, uint32_t shadowMask);

// Retail: 0x0040bff0 | PDB: 0x0040c7b0
void DrawOctreeSphereNoClip(OctreeSphere* sphere, uint32_t lightMask, uint32_t shadowMask);

// Retail: 0x0040c090 | PDB: 0x0040c850
void DrawOctreeSphere(OctreeSphere* sphere, uint32_t lightMask, uint32_t shadowMask);

// Retail: 0x0040c2b0 | PDB: 0x0040ca70
void DRAW_DrawTerrainGroup(Terrain* terrain, TerrainGroup* terrainGroup);

#endif // GAME_PC_D3D_D3DTERRAIN_H
