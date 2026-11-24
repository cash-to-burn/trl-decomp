#pragma once

#ifndef CDC_PLANNER_AREADBASE_H
#define CDC_PLANNER_AREADBASE_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/Island.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

struct Obstacle;
class AreaDBase;

// Size: 0x460 bytes (TI: 0x4869) — minimal interface for dynamic obstacle area heap
class MemHeapAllocator : public Allocator {
public:
    // 0x005db880 (PDB: 0x005de3c0)
    MemHeapAllocator(void* pMem, unsigned int size, unsigned int align);
    ~MemHeapAllocator() override;

    int GetType() const override;
    unsigned int GetAlignment() const override;
    unsigned int MaxAllocSize() const override;
    unsigned int GetPoolSize() const override;
    void GetOverhead(Overhead& out) const override;
    bool InAddressSpace(const void* ptr) const override;
    bool IsAllocation(const void* ptr) const override;
    unsigned int PtrSize(const void* ptr) const override;
    void* Alloc(unsigned int size, MemTag tag) override;
    void Free(void* ptr) override;
    bool IsEmpty() const override;
    void* GetContext(void* ptr) const override;
    void* GetPtr(void* ctx) const override;

    /* 0x010 */ uint8_t m_pad[0x450];
};
static_assert(sizeof(MemHeapAllocator) == 0x460, "cdc::MemHeapAllocator size mismatch");

// Size: 0x30 bytes (TI: 0x423f)
struct alignas(16) DebugLine {
    /* 0x00 */ Vector3 m_p0;
    /* 0x10 */ Vector3 m_p1;
    /* 0x20 */ unsigned int m_color;
    /* 0x24 */ uint32_t m_pad[3];
};
static_assert(sizeof(DebugLine) == 0x30, "cdc::DebugLine size mismatch");

// Size: 0x01 bytes (TI: 0x4dca)
struct DrawContext {
    static int s_depth; // 0x0117a3e8

    // 0x005e97d0 (PDB: 0x005ec5a0)
    ~DrawContext();
};
static_assert(sizeof(DrawContext) == 0x01, "cdc::DrawContext size mismatch");

// Size: 0x08 bytes (TI: 0x435a) — area path link produced by FindAreaPath / consumed by ExtractPath
struct APLink {
    enum Type {
        EDGE_LINK   = 0,
        PORTAL_LINK = 1,
        END_LINK    = 2,
    };

    /* 0x00 */ Area* m_pArea;
    /* 0x04 */ uint32_t m_type : 4;
    /* 0x04 */ uint32_t m_index : 8;
    /* 0x04 */ uint32_t m_pad : 20;

    APLink()
        : m_pArea(nullptr)
        , m_type(END_LINK)
        , m_index(0xffu)
        , m_pad(0)
    {}

    APLink(Area* pArea, uint32_t type, uint32_t index)
        : m_pArea(pArea)
        , m_type(type & 0xfu)
        , m_index(index & 0xffu)
        , m_pad(0)
    {}
};
static_assert(sizeof(APLink) == 0x08, "cdc::APLink size mismatch");

// Size: 0x30 bytes (TI: 0x3e4c)
struct alignas(16) PathSegment {
    enum Type {
        WALKING = 0,
        PLAN_PORTAL = 1,
    };

    /* 0x00 */ Vector3 m_startPos;
    /* 0x10 */ Vector3 m_endPos;
    /* 0x20 */ Type m_type;
    /* 0x24 */ uint16_t m_userData;
    /* 0x26 */ uint8_t m_pad[10];
};
static_assert(sizeof(PathSegment) == 0x30, "cdc::PathSegment size mismatch");
static_assert(offsetof(PathSegment, m_type) == 0x20, "PathSegment::m_type offset mismatch");
static_assert(offsetof(PathSegment, m_userData) == 0x24, "PathSegment::m_userData offset mismatch");

// Size: 0x0c bytes (TI: 0x3e62)
struct Path {
    /* 0x00 */ Array<PathSegment> m_segments;
};
static_assert(sizeof(Path) == 0x0c, "cdc::Path size mismatch");

// Size: 0x0c bytes (TI: 0x4146)
struct PathGenSpec {
    typedef bool (*PortalCallback)(uint16_t userData, void* pUserData);

    /* 0x00 */ bool m_usePortals;
    /* 0x04 */ void* m_portalCallbackUserData;
    /* 0x08 */ PortalCallback m_portalCallback;

    PathGenSpec()
        : m_usePortals(true)
        , m_portalCallbackUserData(nullptr)
        , m_portalCallback(nullptr)
    {}
};
static_assert(sizeof(PathGenSpec) == 0x0c, "cdc::PathGenSpec size mismatch");
static_assert(offsetof(PathGenSpec, m_portalCallback) == 0x08, "PathGenSpec::m_portalCallback offset mismatch");

struct Gateway;

// Size: 0x08 bytes (TI: 0x4019)
struct GLink {
    /* 0x00 */ Gateway* m_pDestGateway;
    /* 0x04 */ int16_t m_dstGatewayIndex;
    /* 0x06 */ uint16_t m_cost;
};
static_assert(sizeof(GLink) == 0x08, "cdc::GLink size mismatch");

// Size: 0x88 bytes (TI: 0x3fa3)
struct Gateway {
    static constexpr int kMaxLinks = 5;

    // 0x005e9830 (PDB: 0x005ec600)
    void ClearSearchData();
    // 0x005e9850 (PDB: 0x005ec620)
    Area* GetStaticArea() const;
    // 0x005f3070 (PDB: 0x005f5ed0)
    Vector3 GetLocalPos() const;
    // 0x005f3100 (PDB: 0x005f5f60)
    Vector3 GetWorldPos() const;
    // 0x005f3940 (PDB: 0x005f67a0 — PlanManager.cpp)
    Area* CalcActiveArea() const;

    /* 0x00 */ char m_name[24];
    /* 0x18 */ char m_destUnitName[24];
    /* 0x30 */ char m_siblingGatewayName[24];
    /* 0x48 */ int16_t m_posX;
    /* 0x4a */ int16_t m_posY;
    /* 0x4c */ int16_t m_posZ;
    /* 0x4e */ char m_numLinks;
    /* 0x4f */ char m_inOpenList;
    /* 0x50 */ GLink m_links[kMaxLinks];
    /* 0x78 */ AreaDBase* m_pAreaDBase;
    /* 0x7c */ AreaRef m_staticAreaRef;
    /* 0x7e */ int16_t m_pad;
    /* 0x80 */ float m_searchCost;
    /* 0x84 */ Gateway* m_parentGateway;
};
static_assert(sizeof(Gateway) == 0x88, "cdc::Gateway size mismatch");
static_assert(offsetof(Gateway, m_links) == 0x50, "Gateway::m_links offset mismatch");
static_assert(offsetof(Gateway, m_pAreaDBase) == 0x78, "Gateway::m_pAreaDBase offset mismatch");
static_assert(offsetof(Gateway, m_staticAreaRef) == 0x7c, "Gateway::m_staticAreaRef offset mismatch");
static_assert(offsetof(Gateway, m_searchCost) == 0x80, "Gateway::m_searchCost offset mismatch");

// Size: 0x08 bytes (TI: 0x44f4 for KDNode<AreaRef>)
template <typename PrimType>
struct KDNode {
    /* 0x00 */ uint16_t m_posChildOffset; // 0 => leaf node (m_axis holds PrimType)
    /* 0x02 */ uint16_t m_axis;           // 0/1/2 for internal node, or PrimType bits for leaf
    /* 0x04 */ int16_t m_negOffset;       // plane = m_negOffset << 3
    /* 0x06 */ int16_t m_posOffset;       // plane = m_posOffset << 3

    bool IsLeaf() const { return m_posChildOffset == 0; }
    PrimType GetPrim() const
    {
        PrimType p;
        p.m_offset = m_axis;
        return p;
    }
    const KDNode* GetNegChild() const { return this + 1; }
    const KDNode* GetPosChild() const { return this + m_posChildOffset; }
    float GetNegPlane() const { return static_cast<float>(static_cast<int>(m_negOffset) << 3); }
    float GetPosPlane() const { return static_cast<float>(static_cast<int>(m_posOffset) << 3); }
};
typedef KDNode<AreaRef> AreaKDNode;
static_assert(sizeof(AreaKDNode) == 0x08, "cdc::KDNode<AreaRef> size mismatch");

// 0x005e9ec0 (PDB: 0x005ecc90)
template <typename PrimType>
void GetClosestPrimToPos(
    const KDNode<PrimType>* pNode,
    const Vector3& pos,
    PrimType& bestPrim,
    float& bestDist,
    const AreaQueryContext* pCtx);

// 0x005ea5c0 (PDB: 0x005ed390)
template <typename PrimType>
void GetPrimsNearBox(
    const KDNode<PrimType>* pNode,
    const Box& box,
    Array<PrimType>& outPrims);

// Size: 0x10 bytes (TI: 0x3e25)
struct ActiveAreaCursor {
    /* 0x00 */ char* m_pCur;
    /* 0x04 */ char* m_pEnd;
    /* 0x08 */ int m_dynAreaIndex;
    /* 0x0c */ BasePtr m_basePtr;

    ActiveAreaCursor(char* pStart, char* pEnd, BasePtr basePtr)
        : m_pCur(pStart)
        , m_pEnd(pEnd)
        , m_dynAreaIndex(0)
        , m_basePtr(basePtr)
    {}

    bool IsValid() const { return m_pCur < m_pEnd; }

    // 0x005ea190 (PDB: 0x005ecf60)
    void operator++();
    // 0x005ea200 (PDB: 0x005ecfd0)
    Area* operator*() const;
};
static_assert(sizeof(ActiveAreaCursor) == 0x10, "cdc::ActiveAreaCursor size mismatch");

// Batch 4 planner search / path extraction entry points called by AreaDBase::GetNewPath
// 0x005f5470 (PDB: 0x005f82d0 — PlanSearch.cpp)
void FindAreaPath(
    Area* pStartArea,
    Area* pEndArea,
    const Vector3& startPos,
    const Vector3& endPos,
    const PathGenSpec& spec,
    BasePtr basePtr,
    Array<APLink>& outPath);

// 0x005efd80 (PDB: 0x005f2b50 — ExtractPath.cpp)
Path* GeneratePolylinePathWithinAreaPath(
    const Vector3& startPos,
    const Vector3& endPos,
    const Array<APLink>& areaPath,
    float agentRadius,
    BasePtr basePtr);

// Size: 0x980 bytes (TI: 0x3e0c)
class alignas(16) AreaDBase {
public:
    // 0x005ea910 (PDB: 0x005ed6e0)
    AreaDBase();
    // 0x005eb150 (PDB: 0x005edf20)
    virtual ~AreaDBase();

    // 0x005eb0d0 (PDB: 0x005edea0)
    static AreaDBase* CreateFromBinaryImage(char* pData, bool freeDataOnExit);

    // 0x005eaa80 (PDB: 0x005ed850)
    bool ReadFromBinaryImage(char* pData, bool freeDataOnExit);

    // 0x005e9760 (PDB: 0x005ec530)
    Vector3 GetOrigCenterPos() const;
    // 0x005e9e90 (PDB: 0x005ecc60)
    void RelocateCenterPos(const Vector3& newCenterPos);
    // 0x005e9870 (PDB: 0x005ec640)
    float GetDistToBBox(const Vector3& pos) const;

    // 0x005e98b0 (PDB: 0x005ec680)
    bool RayCastThroughAreas(
        const Vector3& startPos,
        const Vector3& endPos,
        Area* pStartArea,
        Vector3* pOutHitPos,
        Area** pOutLastArea) const;

    // 0x005e9cd0 (PDB: 0x005ecaa0)
    IRT GetIRT(uint8_t island) const;
    // 0x005e9ce0 (PDB: 0x005ecab0)
    bool CheckReachabilityBetweenAreas(const Area* pAreaA, const Area* pAreaB) const;

    // 0x005e9d40 (PDB: 0x005ecb10)
    Vector3 SnapPosIntoAreaGCoord(const Vector3& worldPos, const Area* pArea) const;
    // 0x005e9dc0 (PDB: 0x005ecb90)
    float GetDistInside(const Vector3& worldPos, const Area* pArea) const;

    // 0x005e9e60 (PDB: 0x005ecc30)
    uint8_t GetBuildIsland(uint8_t island) const;
    // 0x005e9e70 (PDB: 0x005ecc40)
    void SetBuildIsland(uint8_t island, uint8_t buildIsland);

    // 0x005ea230 (PDB: 0x005ed000)
    void ClearDebugDrawCache();

    // 0x005ea240 (PDB: 0x005ed010)
    Area* GetClosestReachableDynAreaInStaticArea(
        const Vector3& localPos,
        Area* pStaticArea,
        const IRT* pIRT,
        float* pOutDist) const;

    // 0x005ea380 (PDB: 0x005ed150)
    Area* GetClosestReachableAreaToPos(
        const Vector3& worldPos,
        const Area* pReachableFromArea,
        float* pOutDist) const;

    // 0x005ea440 (PDB: 0x005ed210)
    Area* GetClosestStaticAreaToPos(const Vector3& worldPos, float* pOutDist) const;
    // 0x005ea4e0 (PDB: 0x005ed2b0)
    Area* GetClosestAreaToPos(const Vector3& worldPos, float* pOutDist) const;

    // 0x005ea540 (PDB: 0x005ed310)
    void GetIslandsInUse(IDSet& outSet) const;

    // 0x005ea690 (PDB: 0x005ed460)
    Area* GetClosestDynAreaInStaticArea(const Vector3& localPos, Area* pStaticArea, float* pOutDist) const;

    // 0x005ea750 (PDB: 0x005ed520)
    Path* GetNewPath(
        const Vector3& startPos,
        Area* pStartArea,
        const Vector3& endPos,
        Area* pEndArea,
        const PathGenSpec& spec) const;

    // 0x005ea9a0 (PDB: 0x005ed770)
    Gateway* GetGatewayWithName(const char* name) const;

    // 0x005ead60 (PDB: 0x005edb30)
    void GetAreasIntersectingSphere(const Vector3& worldPos, float radius, Array<Area*>& outAreas) const;

    // 0x005eafd0 (PDB: 0x005edda0)
    Obstacle* CreateObstacle(const Vector3& pos, const Euler& rot, const Box& bbox);
    // 0x005eb6b0 (PDB: 0x005ee480)
    void RemoveObstacle(Obstacle* pObstacle);

    // 0x005eb2f0 (PDB: 0x005ee0c0)
    Vector3 SnapPosInsideAreaByRadius(const Vector3& worldPos, const Area* pArea, float radius) const;

    // 0x005f04d0 (PDB: 0x005f32a0 — Island.cpp)
    void FixUpIslandMapForOneIsland(Area* pStartArea);
    // 0x005f0560 (PDB: 0x005f3330 — Island.cpp)
    void InitializeIslandMap();

    // 0x004dee60 (PDB: 0x004702f0 — no-op in release)
    void Validate() {}

    /* 0x004 */ uint8_t m_pad004[0x0c];
    /* 0x010 */ char* m_pData;
    /* 0x014 */ bool m_freeDataOnExit;
    /* 0x018 */ AreaDBaseHeader* m_pHeader;
    /* 0x020 */ Vector3 m_curCenterPos;
    /* 0x030 */ Box m_bbox;
    /* 0x050 */ char* m_baseAreaBlockPtr;
    /* 0x054 */ char* m_baseTreePtr;
    /* 0x058 */ char* m_baseHeapPtr;
    /* 0x05c */ char* m_baseGatewayPtr;
    /* 0x060 */ BasePtr m_basePtr;
    /* 0x064 */ MemHeapAllocator* m_pDynAreaHeapAllocator;
    /* 0x068 */ List<Obstacle*> m_obstacles;
    /* 0x06c */ Array<Gateway*> m_gateways;
    /* 0x078 */ IslandMap m_islandMap;
    /* 0x870 */ BuildIslandMap m_buildIslandMap;
    /* 0x970 */ Array<DebugLine> m_debugLines;
};
static_assert(sizeof(AreaDBase) == 0x980, "cdc::AreaDBase size mismatch");

// Helper for removing an element from an Array<T> (0x005f2550 in Obstacle.obj / 0x005eb0d0+ in AreaDBase.obj)
template <typename T>
void Remove(Array<T>& arr, const T& val)
{
    for (uint32_t i = 0; i < arr.size; ++i) {
        if (arr[i] == val) {
            for (uint32_t j = i + 1; j < arr.size; ++j) {
                arr[j - 1] = arr[j];
            }
            --arr.size;
            return;
        }
    }
}

} // namespace cdc

#endif // CDC_PLANNER_AREADBASE_H
