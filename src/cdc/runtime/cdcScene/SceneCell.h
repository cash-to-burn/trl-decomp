#ifndef CDC_SCENE_SCENECELL_H
#define CDC_SCENE_SCENECELL_H

#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CookedBSP.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"
#include "cdc/runtime/cdcScene/SceneCellContainer.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class IRenderDevice;
class IRenderLight;
class ISceneCell;
class ISceneCellGroup;
class ISceneTerrainCallback;
struct LightInfo;
class SceneCell;
class SceneCellGroup;
class SceneEntity;
class SceneLight;

// Minimal IRenderTerrain vtable interface used by cdcScene (exact retail slots)
class IRenderTerrain {
public:
    virtual void Release() = 0;                                                                   // +0x00
    virtual void Slot04() = 0;                                                                    // +0x04
    virtual void Slot08() = 0;                                                                    // +0x08
    virtual void BeginDraw(const Matrix& transform) = 0;                                          // +0x0c
    virtual void EndDraw() = 0;                                                                   // +0x10
    virtual void* GetNodes(uint32_t* pOutCount) = 0;                                              // +0x14
    virtual void DrawNode(void* pNode) = 0;                                                       // +0x18
    virtual void DrawNodeShadows(void* pNode, IRenderLight** ppLights, uint32_t numLights) = 0;   // +0x1c
    virtual void GetScaleOffset(Vector* pOutScale, Vector* pOutOffset) = 0;                       // +0x20
};
static_assert(sizeof(IRenderTerrain) == 0x04, "cdc::IRenderTerrain size mismatch");

// 16-byte quantized terrain octree node returned by IRenderTerrain::GetNodes
struct TerrainOctreeNode {
    int16_t minBounds[3];   // 0x00
    int16_t maxBounds[3];   // 0x06
    uint16_t firstChild;    // 0x0c
    uint8_t numChildren;    // 0x0e
    uint8_t flags;          // 0x0f (bit 0 = has geometry)
};
static_assert(sizeof(TerrainOctreeNode) == 0x10, "cdc::TerrainOctreeNode size mismatch");

// PDB TI: 0x1c59 / size: 0x10 (16 bytes)
struct CellTerrainData {
    IRenderTerrain* pTerrain;  // 0x00
    uint32_t flags;            // 0x04 (bit 0 = non-static / dynamic terrain)
    uint32_t lightMask;        // 0x08
    void* pUserData;           // 0x0c
};
static_assert(sizeof(CellTerrainData) == 0x10, "cdc::CellTerrainData size mismatch");

// PDB TI: 0x1c69 / size: 0x50 (80 bytes)
struct alignas(16) CellPortalData {
    CullingPlane plane;         // 0x00 (0x20 bytes)
    Vector mins;                // 0x20 (0x10 bytes)
    Vector maxs;                // 0x30 (0x10 bytes)
    uint32_t packedToCell;      // 0x40 (bits 28..31: 0=parent, 1=sibling, 2=child; bits 0..27: index)
    uint32_t numVertices;       // 0x44
    uint32_t vertexIndexStart;  // 0x48
    uint32_t pad4c;             // 0x4c
};
static_assert(sizeof(CellPortalData) == 0x50, "cdc::CellPortalData size mismatch");

// PDB TI: 0x1c71 / size: 0x1c (28 bytes)
struct CellDataHeader {
    uint32_t cellIndex;         // 0x00
    uint32_t numTerrainGroups;  // 0x04
    uint32_t numPortals;        // 0x08
    uint32_t numPortalVerts;    // 0x0c
    uint32_t numBSPNodes;       // 0x10
    uint32_t numChildCells;     // 0x14
    uint32_t firstChildIndex;   // 0x18
};
static_assert(sizeof(CellDataHeader) == 0x1c, "cdc::CellDataHeader size mismatch");

// PDB TI: 0x1c45 / size: 0x2c (44 bytes)
struct CellData {
    CellDataHeader header;         // 0x00 (0x1c bytes)
    CellTerrainData* pTerrainData; // 0x1c
    CellPortalData* pPortals;      // 0x20
    Vector* pPortalVerts;          // 0x24
    CookedBSP::Node* pBSPNodes;    // 0x28
};
static_assert(sizeof(CellData) == 0x2c, "cdc::CellData size mismatch");

// PDB TI: 0x10f1 / size: 0x04 (4 bytes)
// Exact retail vtable order (0x00f093c4):
//   +0x00 Release
//   +0x04 IsEnabled
//   +0x08 SetEnabled
//   +0x0c GetOwner
//   +0x10 GetToCell
//   +0x14 SetToCell
//   +0x18 ~IScenePortal
class IScenePortal {
public:
    virtual void Release() = 0;
    virtual bool IsEnabled() const = 0;
    virtual void SetEnabled(bool enabled) = 0;
    virtual ISceneCell* GetOwner() const = 0;
    virtual ISceneCell* GetToCell() const = 0;
    virtual void SetToCell(ISceneCell* pToCell) = 0;
    virtual ~IScenePortal() = default;
};
static_assert(sizeof(IScenePortal) == 0x04, "cdc::IScenePortal size mismatch");

// PDB TI: 0x1c1c / size: 0xd0 (208 bytes)
class alignas(16) SceneDynamicPortal : public IScenePortal {
public:
    // 0x00ed2810 (PDB: 0x00ed5140 / ??0SceneDynamicPortal@cdc@@QAE@PAVSceneCell@1@0PBVVector@1@I@Z)
    SceneDynamicPortal(SceneCell* pOwner, SceneCell* pToCell, const Vector* pVerts, uint32_t numVerts);

    // 0x00ed2980 (scalar deleting dtor)
    ~SceneDynamicPortal() override = default;

    // 0x00ed29b0 (PDB: 0x00ed52e0 / ?Release@SceneDynamicPortal@cdc@@UAEXXZ)
    void Release() override;

    // 0x00ed1730 (PDB: 0x00ed4060 / ?IsEnabled@SceneDynamicPortal@cdc@@UBE_NXZ)
    bool IsEnabled() const override;

    // 0x00ed1740 (PDB: 0x00ed4070 / ?SetEnabled@SceneDynamicPortal@cdc@@UAEX_N@Z)
    void SetEnabled(bool enabled) override;

    // 0x00ed1760 (PDB: 0x00ed4090 / ?GetOwner@SceneDynamicPortal@cdc@@UBEPAVISceneCell@2@XZ)
    ISceneCell* GetOwner() const override;

    // 0x00ed1770 (PDB: 0x00ed40a0 / ?GetToCell@SceneDynamicPortal@cdc@@UBEPAVISceneCell@2@XZ)
    ISceneCell* GetToCell() const override;

    // 0x00ed1780 (PDB: 0x00ed40b0 / ?SetToCell@SceneDynamicPortal@cdc@@UAEXPAVISceneCell@2@@Z)
    void SetToCell(ISceneCell* pToCell) override;

    uint32_t m_pad04[3];         // 0x04..0x0f
    ScenePortal m_portal;        // 0x10 (0xa0 bytes)
    bool m_enabled;              // 0xb0
    uint8_t m_padb1[3];          // 0xb1..0xb3
    SceneCell* m_pOwner;         // 0xb4
    Array<Vector> m_vertices;    // 0xb8 (0x0c bytes)
    uint32_t m_padc4[3];         // 0xc4..0xcf
};
static_assert(sizeof(SceneDynamicPortal) == 0xd0, "cdc::SceneDynamicPortal size mismatch");

// PDB TI: 0x10dc / size: 0x04 (4 bytes)
// Exact retail vtable order (0x00f09394):
//   +0x00 GetCellGroup
//   +0x04 AddCellData
//   +0x08 RemoveCellData
//   +0x0c SetOwnsCellData
//   +0x10 CreateDynamicPortal
//   +0x14 GetNumDynamicPortals
//   +0x18 GetDynamicPortal
//   +0x1c SetUserData
//   +0x20 GetUserData
//   +0x24 SetName
//   +0x28 GetName
//   +0x2c ~ISceneCell
class ISceneCell {
public:
    virtual ISceneCellGroup* GetCellGroup() const = 0;
    virtual void AddCellData(CellData* pCellData, bool ownsCellData) = 0;
    virtual void RemoveCellData() = 0;
    virtual void SetOwnsCellData(bool ownsCellData) = 0;
    virtual IScenePortal* CreateDynamicPortal(ISceneCell* pToCell, const Vector* pVerts, uint32_t numVerts) = 0;
    virtual uint32_t GetNumDynamicPortals() const = 0;
    virtual IScenePortal* GetDynamicPortal(uint32_t index) const = 0;
    virtual void SetUserData(RCObject* pUserData) = 0;
    virtual RCObject* GetUserData() const = 0;
    virtual void SetName(const char* pName) = 0;
    virtual const char* GetName() const = 0;
    virtual ~ISceneCell() = default;
};
static_assert(sizeof(ISceneCell) == 0x04, "cdc::ISceneCell size mismatch");

// PDB TI: 0x1c35 / size: 0xb0 (176 bytes)
class SceneCell : public ISceneCell, public SceneCellContainer {
public:
    // PDB TI: 0x1ca2 / size: 0x30 (48 bytes)
    struct alignas(16) Node {
        CullingAABB aabb;            // 0x00 (0x20 bytes)
        uint32_t staticLightMask[2]; // 0x20 (64-bit static light bitmask)
        void* pNode;                 // 0x28 (TerrainOctreeNode*)
        uint16_t numSubNodes;        // 0x2c
        uint8_t numChildren;         // 0x2e
        uint8_t flags;               // 0x2f (bit0=isGeometry, bit1=hasStaticLights, bit2=childrenHaveStaticLights)
    };
    static_assert(sizeof(Node) == 0x30, "cdc::SceneCell::Node size mismatch");
    static_assert(offsetof(Node, staticLightMask) == 0x20, "cdc::SceneCell::Node::staticLightMask offset mismatch");
    static_assert(offsetof(Node, pNode) == 0x28, "cdc::SceneCell::Node::pNode offset mismatch");
    static_assert(offsetof(Node, numSubNodes) == 0x2c, "cdc::SceneCell::Node::numSubNodes offset mismatch");
    static_assert(offsetof(Node, numChildren) == 0x2e, "cdc::SceneCell::Node::numChildren offset mismatch");
    static_assert(offsetof(Node, flags) == 0x2f, "cdc::SceneCell::Node::flags offset mismatch");

    // PDB TI: 0x1c99 / size: 0x18 (24 bytes)
    struct TerrainGroup {
        Array<SceneLight*> staticLights; // 0x00
        Array<Node> nodes;               // 0x0c
    };
    static_assert(sizeof(TerrainGroup) == 0x18, "cdc::SceneCell::TerrainGroup size mismatch");

    // PDB TI: 0x1c8a / size: 0x10 (16 bytes)
    struct StaticLightFrustums {
        SceneLight* pLight;              // 0x00
        Array<CullingFrustum> frustums;  // 0x04
    };
    static_assert(sizeof(StaticLightFrustums) == 0x10, "cdc::SceneCell::StaticLightFrustums size mismatch");

    // PDB TI: 0x1c9d / size: 0x38 (56 bytes)
    struct DynamicDrawNodeData {
        bool isVisible;                     // 0x00
        uint8_t pad01[3];                   // 0x01
        uint32_t numViewFrustums;           // 0x04
        uint64_t lightMask;                 // 0x08
        uint64_t lightCheckMask;            // 0x10
        uint64_t shadowMask;                // 0x18
        uint64_t shadowCheckMask;           // 0x20
        uint32_t staticShadowMask[2];       // 0x28
        uint32_t staticShadowCheckMask[2];  // 0x30
    };
    static_assert(sizeof(DynamicDrawNodeData) == 0x38, "cdc::SceneCell::DynamicDrawNodeData size mismatch");

    // PDB TI: 0x1c96 / size: 0x260 (608 bytes)
    struct alignas(16) StaticDrawNodeData {
        IRenderTerrain* pTerrain;           // 0x000
        IRenderDevice* pRD;                 // 0x004
        CullingFrustum** ppViewFrustums;    // 0x008
        LightInfo* pLights;                 // 0x00c
        LightInfo* pStaticLights;           // 0x010
        uint32_t numStaticLights;           // 0x014
        uint32_t pad18[2];                  // 0x018..0x01f
        Matrix transform;                   // 0x020 (0x40 bytes)
        IRenderLight* pLightBuffer[128];    // 0x060 (0x200 bytes)
    };
    static_assert(sizeof(StaticDrawNodeData) == 0x260, "cdc::SceneCell::StaticDrawNodeData size mismatch");
    static_assert(offsetof(StaticDrawNodeData, transform) == 0x20, "cdc::SceneCell::StaticDrawNodeData::transform offset mismatch");
    static_assert(offsetof(StaticDrawNodeData, pLightBuffer) == 0x60, "cdc::SceneCell::StaticDrawNodeData::pLightBuffer offset mismatch");

    // 0x00ed2d00 (PDB: 0x00ed5630 / ??0SceneCell@cdc@@QAE@PAVSceneCellGroup@1@@Z)
    explicit SceneCell(SceneCellGroup* pCellGroup = nullptr);

    // 0x00ed3bb0 (PDB: 0x00ed64e0 / ??1SceneCell@cdc@@UAE@XZ)
    ~SceneCell() override;

    // ISceneCell overrides
    // 0x00ed17a0 (PDB: 0x00ed40d0 / ?GetCellGroup@SceneCell@cdc@@UBEPAVISceneCellGroup@2@XZ)
    ISceneCellGroup* GetCellGroup() const override;

    // 0x00ed3ee0 (PDB: 0x00ed6810 / ?AddCellData@SceneCell@cdc@@UAEXPAUCellData@2@_N@Z)
    void AddCellData(CellData* pCellData, bool ownsCellData) override;

    // 0x00ed3120 (PDB: 0x00ed5a50 / ?RemoveCellData@SceneCell@cdc@@UAEXXZ)
    void RemoveCellData() override;

    // 0x00ed17b0 (PDB: 0x00ed40e0 / ?SetOwnsCellData@SceneCell@cdc@@UAEX_N@Z)
    void SetOwnsCellData(bool ownsCellData) override;

    // 0x00ed4480 (PDB: 0x00ed6db0 / ?CreateDynamicPortal@SceneCell@cdc@@UAEPAVIScenePortal@2@PAVISceneCell@2@PBVVector@2@I@Z)
    IScenePortal* CreateDynamicPortal(ISceneCell* pToCell, const Vector* pVerts, uint32_t numVerts) override;

    // 0x00ed17c0 (PDB: 0x00ed40f0 / ?GetNumDynamicPortals@SceneCell@cdc@@UBEIXZ)
    uint32_t GetNumDynamicPortals() const override;

    // 0x00ed17d0 (PDB: 0x00ed4100 / ?GetDynamicPortal@SceneCell@cdc@@UBEPAVIScenePortal@2@I@Z)
    IScenePortal* GetDynamicPortal(uint32_t index) const override;

    // 0x00ed17e0 (PDB: 0x00ed4110 / ?SetUserData@SceneCell@cdc@@UAEXPAVRCObject@2@@Z)
    void SetUserData(RCObject* pUserData) override;

    // 0x00ed1810 (PDB: 0x00ed4140 / ?GetUserData@SceneCell@cdc@@UBEPAVRCObject@2@XZ)
    RCObject* GetUserData() const override;

    // 0x0041e090 (PDB: 0x004209c0 / ?SetName@SceneCell@cdc@@UAEXPBD@Z)
    void SetName(const char* pName) override;

    // 0x0041e0a0 (PDB: 0x004209d0 / ?GetName@SceneCell@cdc@@UBEPBDXZ)
    const char* GetName() const override;

    // Retail non-virtual methods
    // 0x00ed2b90 (PDB: 0x00ed54c0 / ?Translate@SceneCell@cdc@@QAEXABVVector@2@@Z)
    void Translate(const Vector& delta);

    // 0x00ed33e0 (PDB: 0x00ed5d10 / ?AddEntity@SceneCell@cdc@@QAEXPAVSceneEntity@2@@Z)
    void AddEntity(SceneEntity* pEntity);

    // 0x00ed3450 (PDB: 0x00ed5d80 / ?RemoveEntity@SceneCell@cdc@@QAEXPAVSceneEntity@2@@Z)
    void RemoveEntity(SceneEntity* pEntity);

    // 0x00ed2ea0 (PDB: 0x00ed57d0 / ?AddStaticEntity@SceneCell@cdc@@QAEXPAVSceneEntity@2@@Z)
    void AddStaticEntity(SceneEntity* pEntity);

    // 0x00ed34c0 (PDB: 0x00ed5df0 / ?AddLight@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
    void AddLight(SceneLight* pLight);

    // 0x00ed3580 (PDB: 0x00ed5eb0 / ?RemoveLight@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
    void RemoveLight(SceneLight* pLight);

    // 0x00ed35f0 (PDB: 0x00ed5f20 / ?RemoveStaticLightFromTerrain@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
    void RemoveStaticLightFromTerrain(SceneLight* pLight);

    // 0x00ed2fe0 (PDB: 0x00ed5910 / ?AddStaticLightToTerrain@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
    void AddStaticLightToTerrain(SceneLight* pLight);

    // 0x00ed1b20 (PDB: 0x00ed4450 / ?AddStaticLightToTerrainNode@SceneCell@cdc@@AAE_NPAVSceneLight@2@IAAUNode@1@_N@Z)
    bool AddStaticLightToTerrainNode(SceneLight* pLight, uint32_t lightIndex, Node& node, bool testBounds);

    // 0x00ed29d0 (PDB: 0x00ed5300 / ?CreateTerrainNodes@SceneCell@cdc@@AAEIIPBUTerrainOctreeNode@2@I@Z)
    uint32_t CreateTerrainNodes(uint32_t groupIndex, const TerrainOctreeNode* pRawNodes, uint32_t rawNodeIndex);

    // 0x00ed2c40 (PDB: 0x00ed5570 / ?RemovePortal@SceneCell@cdc@@QAEXPAVSceneDynamicPortal@2@@Z)
    void RemovePortal(SceneDynamicPortal* pPortal);

    // 0x00ed37a0 (PDB: 0x00ed60d0 / ?FlushStaticLightData@SceneCell@cdc@@QAEXXZ)
    void FlushStaticLightData();

    // 0x00ed5de0 (PDB: 0x00ed8710 / ?TraverseForStaticLight@SceneCell@cdc@@QAEXPAVSceneLight@2@PBVCullingFrustum@2@@Z)
    void TraverseForStaticLight(SceneLight* pLight, const CullingFrustum* pFrustum);

    // 0x00ed5ac0 (PDB: 0x00ed83f0 / ?TraverseForLight@SceneCell@cdc@@QAEXPAVSceneLight@2@PBVCullingFrustum@2@IAAV?$Array@PAVSceneEntity@cdc@@@2@@Z)
    void TraverseForLight(
        SceneLight* pLight,
        const CullingFrustum* pFrustum,
        uint32_t lightMask,
        Array<SceneEntity*>& outEntities);

    // 0x00ed32d0 (PDB: 0x00ed5c00 / ?FindDynamicEntitiesForLight@SceneCell@cdc@@QAEXPAVSceneLight@2@IAAV?$Array@PAVSceneEntity@cdc@@@2@@Z)
    void FindDynamicEntitiesForLight(
        SceneLight* pLight,
        uint32_t lightMask,
        Array<SceneEntity*>& outEntities);

    // 0x00ed45c0 (PDB: 0x00ed6ef0 / ?TraverseForView@SceneCell@cdc@@QAEXABVVector@2@ABVCullingFrustum@2@AAV?$Array@PAVSceneEntity@cdc@@@2@AAV?$Array@PAVSceneCell@cdc@@@2@AAV?$Array@PAVSceneLight@cdc@@@2@@Z)
    void TraverseForView(
        const Vector& eye,
        const CullingFrustum& frustum,
        Array<SceneEntity*>& outEntities,
        Array<SceneCell*>& outCells,
        Array<SceneLight*>& outLights);

    // 0x00ed4b40 (PDB: 0x00ed7470 / ?DrawCellData@SceneCell@cdc@@QAEXPAVIRenderDevice@2@ABVCullingFrustum@2@PAVISceneTerrainCallback@2@@Z)
    void DrawCellData(
        IRenderDevice* pRenderDevice,
        const CullingFrustum& frustum,
        ISceneTerrainCallback* pCallback);

    // 0x00ed1c10 (PDB: 0x00ed4540 / ?DrawNode@SceneCell@cdc@@AAEXUDynamicDrawNodeData@1@ABUNode@1@AAUStaticDrawNodeData@1@@Z)
    void DrawNode(DynamicDrawNodeData dynData, const Node& node, StaticDrawNodeData& staticData);

    // Compatibility aliases for existing cdcScene callers
    void UpdateStaticLightingForEntity(SceneEntity* pEntity) { AddStaticEntity(pEntity); }
    void RemoveStaticLight(SceneLight* pLight) { RemoveStaticLightFromTerrain(pLight); }
    void FlushStaticLights() { FlushStaticLightData(); }
    void ProcessStaticLight(SceneLight* pLight, const CullingFrustum* pFrustum) { TraverseForStaticLight(pLight, pFrustum); }
    void ProcessDynamicLight(
        SceneLight* pLight,
        const CullingFrustum* pFrustum,
        uint32_t lightMask,
        Array<SceneEntity*>& outEntities)
    {
        TraverseForLight(pLight, pFrustum, lightMask, outEntities);
    }
    void FindDynamicEntities(
        SceneLight* pLight,
        uint32_t lightMask,
        Array<SceneEntity*>& outEntities)
    {
        FindDynamicEntitiesForLight(pLight, lightMask, outEntities);
    }
    void TraverseFromCamera(
        const Vector& eye,
        const CullingFrustum& frustum,
        Array<SceneEntity*>& outEntities,
        Array<SceneCell*>& outCells,
        Array<SceneLight*>& outLights)
    {
        TraverseForView(eye, frustum, outEntities, outCells, outLights);
    }
    void DrawTerrain(
        IRenderDevice* pRenderDevice,
        const CullingFrustum& frustum,
        ISceneTerrainCallback* pCallback)
    {
        DrawCellData(pRenderDevice, frustum, pCallback);
    }

    SceneCellGroup* m_pCellGroup;                        // 0x18
    SceneCell* m_pParentCell;                            // 0x1c
    ScenePortal* m_pPortals;                             // 0x20
    uint32_t m_numPortals;                               // 0x24
    SceneCell** m_omniPortalsToCells;                    // 0x28
    uint32_t m_numOmniPortals;                           // 0x2c
    Array<SceneDynamicPortal*> m_dynamicPortals;         // 0x30 (0x0c bytes)
    CellData* m_pCellData;                               // 0x3c
    bool m_ownsCellData;                                 // 0x40
    uint8_t m_pad41[3];                                  // 0x41..0x43
    Array<TerrainGroup> m_terrainGroups;                 // 0x44 (0x0c bytes)
    RCPtr<RCObject> m_pUserData;                         // 0x50 (0x04 bytes)
    const char* m_pName;                                 // 0x54
    uint32_t m_lastProcessed;                            // 0x58
    uint32_t m_lastVisible;                              // 0x5c
    Array<SceneEntity*> m_entities;                      // 0x60 (0x0c bytes)
    Array<SceneLight*> m_lights;                         // 0x6c (0x0c bytes)
    Array<SceneLight*> m_dynamicLights;                  // 0x78 (0x0c bytes)
    Array<CullingFrustum> m_viewFrustums;                // 0x84 (0x0c bytes)
    Array<CullingFrustum> m_lightFrustums;               // 0x90 (0x0c bytes)
    SceneLight* m_pLightForFrustums;                     // 0x9c
    bool m_visited;                                      // 0xa0
    uint8_t m_padA1[3];                                  // 0xa1..0xa3
    Array<StaticLightFrustums> m_staticLights;           // 0xa4 (0x0c bytes)
};
static_assert(sizeof(SceneCell) == 0xb0, "cdc::SceneCell size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENECELL_H
