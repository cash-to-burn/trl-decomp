#pragma once

#ifndef CDC_PLANNER_PLANMANAGER_H
#define CDC_PLANNER_PLANMANAGER_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/AreaDBase.h"
#include "cdc/runtime/cdcPlanner/Obstacle.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

// Size: 0x08 bytes
struct AreaHandle {
    /* 0x00 */ Area* m_pArea;
    /* 0x04 */ AreaDBase* m_pAreaDBase;

    AreaHandle() : m_pArea(nullptr), m_pAreaDBase(nullptr) {}
    AreaHandle(Area* pArea, AreaDBase* pDBase) : m_pArea(pArea), m_pAreaDBase(pDBase) {}

    bool IsValid() const { return m_pArea != nullptr && m_pAreaDBase != nullptr; }
};
static_assert(sizeof(AreaHandle) == 0x08, "cdc::AreaHandle size mismatch");

// Size: 0x08 bytes (TI: 0x46ce)
struct DBaseDist {
    /* 0x00 */ AreaDBase* m_pAreaDBase;
    /* 0x04 */ float m_dist;

    DBaseDist() : m_pAreaDBase(nullptr), m_dist(0.0f) {}
    DBaseDist(AreaDBase* pDBase, float dist) : m_pAreaDBase(pDBase), m_dist(dist) {}
};
static_assert(sizeof(DBaseDist) == 0x08, "cdc::DBaseDist size mismatch");

// Open list node for cross-unit Gateway A* search (8 bytes)
struct GatewayOpenNode {
    /* 0x00 */ Gateway* m_pGateway;
    /* 0x04 */ float m_fCost;

    GatewayOpenNode() : m_pGateway(nullptr), m_fCost(0.0f) {}
    GatewayOpenNode(Gateway* pGw, float fCost) : m_pGateway(pGw), m_fCost(fCost) {}
};
static_assert(sizeof(GatewayOpenNode) == 0x08, "cdc::GatewayOpenNode size mismatch");

// 0x005f3ba0 (PDB: 0x005f6a00)
bool IsGatewayReachableFromGateway(const Gateway* pGwA, const Gateway* pGwB);

// 0x005f3c10 (PDB: 0x005f6a70)
void ExpandGatewayNode(
    const GatewayOpenNode& curNode,
    List<GatewayOpenNode>& openList,
    const Vector3& endPos);

// 0x005f3f90 (PDB: 0x005f6df0)
void FindDBPath(
    const Vector3& startPos,
    AreaDBase* pStartDB,
    const Vector3& endPos,
    AreaDBase* pEndDB,
    Array<Gateway*>& outGateways);

// Size: 0x0c bytes (TI: 0x4762)
class PlanManager {
public:
    // 0x005f3480 (PDB: 0x005f62b0)
    PlanManager();
    // 0x005f32f0 (PDB: 0x005eceb0)
    ~PlanManager();

    // 0x005f3ab0 (PDB: 0x005f6910)
    AreaDBase* CreateAreaDBase(char* pData, bool freeDataOnExit);
    // 0x005f3f00 (PDB: 0x005f6d60)
    void DestroyAreaDBase(AreaDBase* pDBase);
    // 0x005f3150 (PDB: 0x005f5fb0)
    void RelocateAreaDBase(AreaDBase* pDBase, const Vector3& newCenterPos);

    // 0x005f34a0 (PDB: 0x005f62d0)
    AreaDBase* GetAreaDBaseByName(const char* name) const;

    // 0x005f3520 (PDB: 0x005f6350)
    AreaHandle GetClosestAreaToPos(const Vector3& pos) const;
    // 0x005f36f0 (PDB: 0x005f6520)
    AreaHandle GetClosestReachableAreaToPos(
        const Vector3& pos,
        const AreaHandle& fromHandle,
        const PathGenSpec& spec) const;

    // 0x005f31c0 (PDB: 0x005f6020)
    Vector3 SnapPosIntoArea(const Vector3& pos, const AreaHandle& handle) const;
    // 0x005f3170 (PDB: 0x005f5fd0)
    Vector3 RayCastThroughAreas(
        const AreaHandle& startHandle,
        const Vector3& startPos,
        const Vector3& endPos) const;
    // 0x005f3230 (PDB: 0x005f6090)
    float GetDistInside(const Vector3& pos, const AreaHandle& handle) const;

    // 0x005f3210 (PDB: 0x005f6070)
    int GetIsland(const AreaHandle& handle) const;
    // 0x005f3270 (PDB: 0x005f60d0)
    int GetBuildIsland(const AreaHandle& handle) const;
    // 0x005f3da0 (PDB: 0x005f6c00)
    bool IsIslandReachable(
        const AreaDBase* pStartDB,
        uint8_t startIsland,
        const AreaDBase* pEndDB,
        uint8_t endIsland) const;

    // 0x005f3900 (PDB: 0x005f6730)
    Obstacle* CreateObstacle(const Vector3& pos, const Euler& rot, const Box& bbox);
    // 0x005f3250 (PDB: 0x005f60b0)
    void RemoveObstacle(Obstacle* pObstacle);

    // 0x005f43c0 (PDB: 0x005f7220)
    Path* GetNewPath(const Vector3& startPos, const Vector3& endPos, const PathGenSpec& spec) const;

    // 0x005f3930 / PDB 0x005f6770
    void ClearDebugDrawCache();

    /* 0x00 */ Array<AreaDBase*> m_areaDBases;
};
static_assert(sizeof(PlanManager) == 0x0c, "cdc::PlanManager size mismatch");

} // namespace cdc

#endif // CDC_PLANNER_PLANMANAGER_H
