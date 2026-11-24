#pragma once

#ifndef CDC_PLANNER_AREA_H
#define CDC_PLANNER_AREA_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

struct Area;
struct IRT;

// Context passed to AreaRef::GetDistanceToPos (basePtr + optional IRT filter)
struct AreaQueryContext {
    /* 0x00 */ BasePtr m_basePtr;
    /* 0x04 */ const IRT* m_pIRT;
};
static_assert(sizeof(AreaQueryContext) == 0x08, "cdc::AreaQueryContext size mismatch");

// Size: 0x08 bytes (TI: 0x3c2b) — Island Reachability Table entry
struct IRT {
    /* 0x00 */ uint8_t m_thisIsland;
    /* 0x01 */ uint8_t m_pad[3];
    /* 0x04 */ const uint8_t* m_pReachableIslands;

    // 0x005e8690 (PDB: 0x005eb3d0)
    bool IsIslandReachable(uint8_t island) const;
};
static_assert(sizeof(IRT) == 0x08, "cdc::IRT size mismatch");

// Size: 0x02 bytes (TI: 0x3cb9) — compact 4-byte-aligned offset into AreaDBase area block
struct AreaRef {
    static constexpr uint16_t kInvalidOffset = 0xffffu;

    /* 0x00 */ uint16_t m_offset;

    AreaRef() : m_offset(kInvalidOffset) {}
    explicit AreaRef(uint16_t offset) : m_offset(offset) {}

    bool IsValid() const { return m_offset != kInvalidOffset; }
    bool operator==(const AreaRef& other) const { return m_offset == other.m_offset; }
    bool operator!=(const AreaRef& other) const { return m_offset != other.m_offset; }

    Area* GetArea(BasePtr basePtr) const
    {
        if (m_offset == kInvalidOffset) {
            return nullptr;
        }
        return reinterpret_cast<Area*>(basePtr.m_basePtr + static_cast<size_t>(m_offset) * 4u);
    }

    // 0x005e8e70 (PDB: 0x005ebbb0)
    float GetDistanceToPos(const Vector3& pos, const AreaQueryContext* pCtx) const;
};
static_assert(sizeof(AreaRef) == 0x02, "cdc::AreaRef size mismatch");

// Size: 0x08 bytes (TI: 0x3f80)
struct AEdge {
    /* 0x00 */ int16_t m_startX : 13;
    /* 0x00 */ uint16_t m_padX : 3;
    /* 0x02 */ int16_t m_startY : 13;
    /* 0x02 */ uint16_t m_type : 3;
    /* 0x04 */ AreaRef m_adjAreaRef;
    /* 0x06 */ uint16_t m_pad;

    Area* GetAdjArea(BasePtr basePtr) const { return m_adjAreaRef.GetArea(basePtr); }
    void SetAdjAreaRef(AreaRef ref) { m_adjAreaRef = ref; }

    // 0x005e84e0 (PDB: 0x005eb220)
    Vector3 GetLocalStartPos() const;
};
static_assert(sizeof(AEdge) == 0x08, "cdc::AEdge size mismatch");

// Size: 0x0c bytes (TI: 0x3cdd)
struct APortal {
    /* 0x00 */ int16_t m_srcX : 15;
    /* 0x00 */ uint16_t m_lastPortal : 1;
    /* 0x02 */ int16_t m_srcY : 15;
    /* 0x02 */ uint16_t m_padY : 1;
    /* 0x04 */ int16_t m_srcZ : 15;
    /* 0x04 */ uint16_t m_usable : 1;
    /* 0x06 */ AreaRef m_adjAreaRef;
    /* 0x08 */ uint16_t m_userData;
    /* 0x0a */ uint16_t m_portalID : 9;
    /* 0x0a */ uint16_t m_siblingPortalIndex : 7;

    AreaRef GetAdjAreaRef() const { return m_adjAreaRef; }
    Area* GetAdjArea(BasePtr basePtr) const { return m_adjAreaRef.GetArea(basePtr); }
    void SetAdjAreaRef(AreaRef ref) { m_adjAreaRef = ref; }
    uint16_t GetSiblingPortalIndex() const { return m_siblingPortalIndex; }
    void SetSiblingPortalIndex(uint16_t idx) { m_siblingPortalIndex = idx & 0x7fu; }
    bool IsUsable() const { return m_usable != 0; }
    uint16_t GetUserData() const { return m_userData; }
    uint16_t GetPortalID() const { return m_portalID; }

    // 0x005e8560 (PDB: 0x005eb2a0)
    Vector3 GetPortalSrcPos() const;
};
static_assert(sizeof(APortal) == 0x0c, "cdc::APortal size mismatch");

// Size: 0x0c bytes (TI: 0x3fe9) — variable-length record followed by AEdge[m_numEdges] and APortal[...]
struct Area {
    /* 0x00 */ int32_t m_posX : 10;
    /* 0x00 */ int32_t m_posY : 10;
    /* 0x00 */ int32_t m_posZ : 12;
    /* 0x04 */ SArray<AreaRef> m_dynAreas;
    /* 0x08 */ uint16_t m_numEdges : 6;
    /* 0x08 */ uint16_t m_hasPortals : 1;
    /* 0x08 */ uint16_t m_island : 8;
    /* 0x08 */ uint16_t m_floodIsland : 1;
    /* 0x0a */ uint16_t m_searchCost : 15;
    /* 0x0a */ uint16_t m_inOpenList : 1;

    // 0x005e8600 (PDB: 0x005eb340)
    Vector3 GetPos() const;
    // 0x005f4b50 (PDB: 0x005f79b0 — PlanSearch.cpp)
    void SetPos(const Vector3& pos);
    // 0x005e86d0 (PDB: 0x005eb410)
    int CountPortals() const;

    int GetNumEdges() const { return m_numEdges; }
    uint8_t GetIsland() const { return static_cast<uint8_t>(m_island); }
    void SetIsland(uint8_t island) { m_island = island; }

    AEdge* GetEdges()
    {
        return reinterpret_cast<AEdge*>(this + 1);
    }
    const AEdge* GetEdges() const
    {
        return reinterpret_cast<const AEdge*>(this + 1);
    }
    AEdge* GetEdge(int idx) { return GetEdges() + idx; }
    const AEdge* GetEdge(int idx) const { return GetEdges() + idx; }

    APortal* GetPortals()
    {
        return reinterpret_cast<APortal*>(GetEdges() + m_numEdges);
    }
    const APortal* GetPortals() const
    {
        return reinterpret_cast<const APortal*>(GetEdges() + m_numEdges);
    }
    APortal* GetPortal(int idx) { return GetPortals() + idx; }
    const APortal* GetPortal(int idx) const { return GetPortals() + idx; }

    int GetNumBytes() const
    {
        return static_cast<int>(sizeof(Area)) +
               static_cast<int>(m_numEdges) * static_cast<int>(sizeof(AEdge)) +
               CountPortals() * static_cast<int>(sizeof(APortal));
    }

    void SetFloodIsland() { m_floodIsland = 1; }
    void ClearFloodIsland() { m_floodIsland = 0; }
    bool ShouldFloodIsland() const { return m_floodIsland != 0; }
};
static_assert(sizeof(Area) == 0x0c, "cdc::Area size mismatch");

// 0x005e8700 (PDB: 0x005eb440)
bool IsPosInArea2D(const Area* pArea, const Vector3& pos);
// 0x005e8890 (PDB: 0x005eb5d0)
Vector3 GetClosest2DPosInArea(const Vector3& pos, const Area* pArea);
// 0x005e8c90 (PDB: 0x005eb9d0)
Vector3 SnapPosIntoArea(const Vector3& pos, const Area* pArea);
// 0x005e8d20 (PDB: 0x005eba60)
Vector3 GetOtherEndOfPortal(const Area* pArea, const APortal* pPortal, BasePtr basePtr);
// 0x005e8d90 (PDB: 0x005ebad0)
Vector3 GetOtherEndOfPortal(const Area* pArea, int portalIdx, BasePtr basePtr);
// 0x005e8dd0 (PDB: 0x005ebb10)
bool AnyDynAreaIslandMatches(const Area* pArea, const IRT* pIRT, const AreaQueryContext* pCtx);
// 0x005e8f40 (PDB: 0x005ebc80)
void FloodFillToFindObstacleEdgesWithinDist2D(
    const Vector3& pos,
    Area* pStartArea,
    float maxDist,
    BasePtr basePtr,
    List<Area*>& visitedAreas,
    Array<LineSegment>& outEdges);
// 0x005e9290 (PDB: 0x005ebfd0)
Vector3 FloodFillToFindClosestEdgePos2D(
    const Vector3& pos,
    Area* pStartArea,
    BasePtr basePtr);

} // namespace cdc

#endif // CDC_PLANNER_AREA_H
