#pragma once

#ifndef CDC_PLANNER_OBSTACLE_H
#define CDC_PLANNER_OBSTACLE_H

#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/AreaDBase.h"
#include "cdc/runtime/cdcPlanner/Polyline.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

enum ObstacleChangeSpec {
    ADD_OBSTACLE = 0,
    REMOVE_OBSTACLE = 1,
};

// Size: 0x30 bytes (TI: 0x456e)
struct alignas(16) EdgeRecord {
    /* 0x00 */ Area* m_pArea;
    /* 0x04 */ int m_edgeIndex;
    /* 0x08 */ uint32_t m_pad[2];
    /* 0x10 */ Vector3 m_v0;
    /* 0x20 */ Vector3 m_v1;
};
static_assert(sizeof(EdgeRecord) == 0x30, "cdc::EdgeRecord size mismatch");
static_assert(offsetof(EdgeRecord, m_v0) == 0x10, "EdgeRecord::m_v0 offset mismatch");
static_assert(offsetof(EdgeRecord, m_v1) == 0x20, "EdgeRecord::m_v1 offset mismatch");

// Size: 0x0c bytes (TI: 0x4592)
struct PortalRecord {
    /* 0x00 */ Area* m_pArea;
    /* 0x04 */ int m_portalIndex;
    /* 0x08 */ uint16_t m_portalID;
    /* 0x0a */ uint16_t m_pad;
};
static_assert(sizeof(PortalRecord) == 0x0c, "cdc::PortalRecord size mismatch");
static_assert(offsetof(PortalRecord, m_portalID) == 0x08, "PortalRecord::m_portalID offset mismatch");

// Size: 0x60 bytes (TI: 0x4121)
struct alignas(16) Obstacle {
    // 0x005f0a20 (PDB: 0x005f37f0)
    Obstacle(const Vector3& pos, const Euler& rot, const Box& bbox, AreaDBase* pAreaDBase);
    // 0x005f09e0 (PDB: 0x005f37b0)
    ~Obstacle();

    // 0x005f3050 (PDB: 0x005f5e30)
    void RemoveObstacleFromGraph();

    /* 0x00 */ Vector3 m_pos;
    /* 0x10 */ Euler m_rot;
    /* 0x20 */ Box m_bbox;
    /* 0x40 */ float m_radius2d;
    /* 0x44 */ AreaDBase* m_pAreaDBase;
    /* 0x48 */ Array<Area*> m_areas;
    /* 0x54 */ uint32_t m_pad[3];
};
static_assert(sizeof(Obstacle) == 0x60, "cdc::Obstacle size mismatch");
static_assert(offsetof(Obstacle, m_rot) == 0x10, "Obstacle::m_rot offset mismatch");
static_assert(offsetof(Obstacle, m_bbox) == 0x20, "Obstacle::m_bbox offset mismatch");
static_assert(offsetof(Obstacle, m_radius2d) == 0x40, "Obstacle::m_radius2d offset mismatch");
static_assert(offsetof(Obstacle, m_pAreaDBase) == 0x44, "Obstacle::m_pAreaDBase offset mismatch");
static_assert(offsetof(Obstacle, m_areas) == 0x48, "Obstacle::m_areas offset mismatch");

// 0x005f06d0 (PDB: 0x005f34a0)
bool EdgesMatch(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1);

// 0x005f0b20 (PDB: 0x005f38f0)
void CreatePolylineForArea(const Area* pArea, Polyline& outPoly);

// 0x005f0bd0 (PDB: 0x005f39a0)
void GetSiblingEdgeRecordViaEdgePtrs(
    BasePtr basePtr,
    const Area* pArea,
    const AEdge* pEdge,
    Array<EdgeRecord>& outRecords);

// 0x005f0d40 (PDB: 0x005f3b10)
void DeleteAreaSets(Array<AreaSet*>& areaSets);

// 0x005f0d80 (PDB: 0x005f3b50)
void AddOutgoingPortals(const Area* pStaticArea, Array<AreaSet*> areaSets, BasePtr basePtr);

// 0x005f0f30 (PDB: 0x005f3d00)
void GetPolylineForBox(const Vector3& pos, const Euler& rot, const Box& bbox, Polyline& outPoly);

// 0x005f1270 (PDB: 0x005f4040)
void CreatePolylineForObstacle(const Obstacle* pObstacle, Polyline& outPoly);

// 0x005f12f0 (PDB: 0x005f40c0)
void SetExternalEdgeAdjacencyInfo(
    const Array<Area*>& affectedStaticAreas,
    Array<EdgeRecord>& inwardEdges,
    BasePtr basePtr);

// 0x005f18b0 (PDB: 0x005f4680)
void FloodFillAndSetIsland(Area* pStartArea, uint8_t island, BasePtr basePtr);

// 0x005f1aa0 (PDB: 0x005f4870)
void GetActiveAreas(const Array<Area*>& staticAreas, Array<Area*>& outActiveAreas, BasePtr basePtr);

// 0x005f1ba0 (PDB: 0x005f4970)
void SetIslandInfo(const Array<Area*>& affectedStaticAreas, AreaDBase* pAreaDBase);

// 0x005f1ef0 (PDB: 0x005f4cc0)
void GetExistingObstaclesForArea(const Area* pStaticArea, BasePtr basePtr, Array<Obstacle*>& outObstacles);

// 0x005f1f90 (PDB: 0x005f4d60)
void CollectInwardPerimeterEdges(
    const Array<Area*>& staticAreas,
    const Array<Area*>& activeAreas,
    BasePtr basePtr,
    Array<EdgeRecord>& outEdges);

// 0x005f2130 (PDB: 0x005f4f00)
void CollectInwardPortals(
    const Array<Area*>& activeAreas,
    BasePtr basePtr,
    Array<PortalRecord>& outPortals);

// 0x005f2230 (PDB: 0x005f5000)
bool GetAreaAndPortalIndexMatchingID(
    const Array<Area*>& activeAreas,
    const APortal* pExcludePortal,
    uint16_t portalID,
    Area*& outArea,
    int& outPortalIndex);

// 0x005f22b0 (PDB: 0x005f5080)
void SetPortalAdjacencyInfo(
    const Array<Area*>& affectedStaticAreas,
    const Array<PortalRecord>& inwardPortals,
    BasePtr basePtr);

// 0x005f25c0 (PDB: 0x005f5390)
void GetOverlappingSubset(Array<Obstacle*>& remainingObstacles, Array<Obstacle*>& outSubset);

// 0x005f2770 (PDB: 0x005f5540)
void ComputeMergedObstaclePolylines(
    const Array<Obstacle*>& obstacles,
    List<Polyline>& outPolylines);

// 0x005f28d0 (PDB: 0x005f56a0)
bool ComputeAreaSetsWithinArea(
    const Area* pStaticArea,
    const Array<Obstacle*>& obstacles,
    Array<AreaSet*>& outAreaSets);

// 0x005f2980 (PDB: 0x005f5750)
void UpdateAreaForNewObstacleSet(
    const Array<Obstacle*>& obstacles,
    Area* pStaticArea,
    AreaDBase* pAreaDBase);

// 0x005f2e30 (PDB: 0x005f5c00)
void UpdateGraphForObstacleChange(
    Obstacle* pObstacle,
    const Array<Area*>& affectedAreas,
    ObstacleChangeSpec changeSpec);

// 0x005f3020 (PDB: 0x005f5df0)
void UpdateGraphForObstacleAddition(Obstacle* pObstacle, const Array<Area*>& affectedAreas);

} // namespace cdc

#endif // CDC_PLANNER_OBSTACLE_H
