#include "cdc/runtime/cdcPlanner/PlanManager.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

namespace cdc {

namespace {

inline float Dist3D(const Vector3& a, const Vector3& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x005f3980 — insert GatewayOpenNode sorted by ascending m_fCost
void InsertGatewayOpenNode(List<GatewayOpenNode>& openList, const GatewayOpenNode& node)
{
    for (auto it = openList.begin(); it != openList.end(); ++it) {
        if (node.m_fCost < it->m_fCost) {
            openList.insert(it, node);
            return;
        }
    }
    openList.push_back(node);
}

// 0x005f39e0 — update existing GatewayOpenNode and reposition by ascending m_fCost
void UpdateGatewayOpenNode(List<GatewayOpenNode>& openList, const GatewayOpenNode& node)
{
    for (auto it = openList.begin(); it != openList.end(); ++it) {
        if (it->m_pGateway == node.m_pGateway) {
            openList.erase(it);
            break;
        }
    }
    InsertGatewayOpenNode(openList, node);
}

} // namespace

// 0x005f3940 (PDB: 0x005f67a0)
Area* Gateway::CalcActiveArea() const
{
    Area* pStatic = GetStaticArea();
    if (!pStatic || pStatic->m_dynAreas.m_data == nullptr) {
        return pStatic;
    }
    const Vector3 worldPos = GetWorldPos();
    return m_pAreaDBase->GetClosestDynAreaInStaticArea(worldPos - m_pAreaDBase->m_curCenterPos, pStatic, nullptr);
}

// 0x005f3ba0 (PDB: 0x005f6a00)
bool IsGatewayReachableFromGateway(const Gateway* pGwA, const Gateway* pGwB)
{
    Area* pAreaA = pGwA->CalcActiveArea();
    Area* pAreaB = pGwB->CalcActiveArea();
    return pGwA->m_pAreaDBase->CheckReachabilityBetweenAreas(pAreaA, pAreaB);
}

// 0x005f3c10 (PDB: 0x005f6a70)
void ExpandGatewayNode(
    const GatewayOpenNode& curNode,
    List<GatewayOpenNode>& openList,
    const Vector3& endPos)
{
    Gateway* pCur = curNode.m_pGateway;
    const int numLinks = static_cast<int>(pCur->m_numLinks);
    for (int i = 0; i < numLinks; ++i) {
        Gateway* pDest = pCur->m_links[i].m_pDestGateway;
        if (!pDest) {
            continue;
        }
        if (pDest->m_searchCost != FLT_MAX && !pDest->m_inOpenList) {
            continue;
        }
        if (pCur->m_pAreaDBase == pDest->m_pAreaDBase) {
            if (!IsGatewayReachableFromGateway(pCur, pDest)) {
                continue;
            }
        }

        const float linkCost = static_cast<float>(static_cast<uint32_t>(pCur->m_links[i].m_cost) << 3);
        const float gCost = pCur->m_searchCost + linkCost;
        const float hCost = Dist3D(endPos, pDest->GetWorldPos());
        const float fCost = gCost + hCost;

        if (pDest->m_searchCost == FLT_MAX) {
            InsertGatewayOpenNode(openList, GatewayOpenNode(pDest, fCost));
            pDest->m_searchCost = gCost;
            pDest->m_inOpenList = 1;
            pDest->m_parentGateway = pCur;
        } else if (gCost < pDest->m_searchCost) {
            UpdateGatewayOpenNode(openList, GatewayOpenNode(pDest, fCost));
            pDest->m_searchCost = gCost;
            pDest->m_parentGateway = pCur;
        }
    }
}

// 0x005f3f90 (PDB: 0x005f6df0)
void FindDBPath(
    const Vector3& startPos,
    AreaDBase* pStartDB,
    const Vector3& endPos,
    AreaDBase* pEndDB,
    Array<Gateway*>& outGateways)
{
    Area* pStartArea = pStartDB->GetClosestAreaToPos(startPos, nullptr);
    Area* pEndArea = pEndDB->GetClosestAreaToPos(endPos, nullptr);

    List<GatewayOpenNode> openList;
    for (uint32_t i = 0; i < pStartDB->m_gateways.size; ++i) {
        Gateway* pGw = pStartDB->m_gateways[i];
        if (!pGw) {
            continue;
        }
        Area* pGwArea = pGw->CalcActiveArea();
        if (!pStartDB->CheckReachabilityBetweenAreas(pStartArea, pGwArea)) {
            continue;
        }
        const Vector3 gwPos = pGw->GetWorldPos();
        const float gCost = Dist3D(gwPos, startPos);
        const float hCost = Dist3D(endPos, gwPos);
        InsertGatewayOpenNode(openList, GatewayOpenNode(pGw, gCost + hCost));
        pGw->m_searchCost = gCost;
        pGw->m_inOpenList = 1;
    }

    Array<Gateway*> closedList;
    closedList.reserve(100u);

    while (!openList.empty()) {
        const GatewayOpenNode curNode = *openList.begin();
        openList.erase(openList.begin());

        Gateway* pCur = curNode.m_pGateway;
        pCur->m_inOpenList = 0;
        closedList.push_back(pCur);

        if (pCur->m_pAreaDBase == pEndDB) {
            Area* pCurArea = pCur->CalcActiveArea();
            if (pEndDB->CheckReachabilityBetweenAreas(pCurArea, pEndArea)) {
                // Reconstruct gateway chain from pCur back to root, then reverse
                Gateway* pWalk = pCur;
                while (pWalk) {
                    outGateways.push_back(pWalk);
                    pWalk = pWalk->m_parentGateway;
                }
                const int half = static_cast<int>(outGateways.size) / 2;
                for (int i = 0; i < half; ++i) {
                    Gateway* tmp = outGateways[i];
                    outGateways[i] = outGateways[outGateways.size - 1u - static_cast<uint32_t>(i)];
                    outGateways[outGateways.size - 1u - static_cast<uint32_t>(i)] = tmp;
                }
                break;
            }
        }

        ExpandGatewayNode(curNode, openList, endPos);
    }

    // Clear search state on all touched gateways
    for (auto it = openList.begin(); it != openList.end(); ++it) {
        it->m_pGateway->ClearSearchData();
    }
    for (uint32_t i = 0; i < closedList.size; ++i) {
        closedList[i]->ClearSearchData();
    }
}

// 0x005f3480 (PDB: 0x005f62b0)
PlanManager::PlanManager()
    : m_areaDBases()
{
    m_areaDBases.reserve(8u);
}

// 0x005f32f0 (PDB: 0x005eceb0)
PlanManager::~PlanManager()
{
}

// 0x005f3ab0 (PDB: 0x005f6910)
AreaDBase* PlanManager::CreateAreaDBase(char* pData, bool freeDataOnExit)
{
    AreaDBase* pDBase = AreaDBase::CreateFromBinaryImage(pData, freeDataOnExit);
    if (!pDBase) {
        return nullptr;
    }

    m_areaDBases.push_back(pDBase);

    for (uint32_t i = 0; i < pDBase->m_gateways.size; ++i) {
        Gateway* pGw = pDBase->m_gateways[i];
        if (!pGw) {
            continue;
        }
        pGw->m_pAreaDBase = pDBase;

        AreaDBase* pDestDB = GetAreaDBaseByName(pGw->m_destUnitName);
        if (pDestDB) {
            Gateway* pSibling = pDestDB->GetGatewayWithName(pGw->m_siblingGatewayName);
            if (pSibling) {
                pGw->m_links[0].m_pDestGateway = pSibling;
                pSibling->m_links[0].m_pDestGateway = pGw;
            }
        }

        for (int l = 1; l < static_cast<int>(pGw->m_numLinks); ++l) {
            const int dstIdx = static_cast<int>(pGw->m_links[l].m_dstGatewayIndex);
            pGw->m_links[l].m_pDestGateway = pDBase->m_gateways[dstIdx];
        }
    }

    return pDBase;
}

// 0x005f3f00 (PDB: 0x005f6d60)
void PlanManager::DestroyAreaDBase(AreaDBase* pDBase)
{
    if (!pDBase) {
        return;
    }

    // Unlink sibling gateways in other units pointing to this DBase
    for (uint32_t i = 0; i < pDBase->m_gateways.size; ++i) {
        Gateway* pGw = pDBase->m_gateways[i];
        if (pGw && pGw->m_links[0].m_pDestGateway) {
            pGw->m_links[0].m_pDestGateway->m_links[0].m_pDestGateway = nullptr;
        }
    }

    for (uint32_t i = 0; i < m_areaDBases.size; ++i) {
        if (m_areaDBases[i] == pDBase) {
            pDBase->~AreaDBase();
            Alloc::Default()->Free(pDBase);
            for (uint32_t j = i + 1; j < m_areaDBases.size; ++j) {
                m_areaDBases[j - 1] = m_areaDBases[j];
            }
            --m_areaDBases.size;
            return;
        }
    }
}

// 0x005f3150 (PDB: 0x005f5fb0)
void PlanManager::RelocateAreaDBase(AreaDBase* pDBase, const Vector3& newCenterPos)
{
    if (pDBase) {
        pDBase->RelocateCenterPos(newCenterPos);
    }
}

// 0x005f34a0 (PDB: 0x005f62d0)
AreaDBase* PlanManager::GetAreaDBaseByName(const char* name) const
{
    if (!name) {
        return nullptr;
    }
    for (uint32_t i = 0; i < m_areaDBases.size; ++i) {
        AreaDBase* pDBase = m_areaDBases[i];
        if (pDBase && pDBase->m_pHeader && std::strcmp(name, pDBase->m_pHeader->m_name) == 0) {
            return pDBase;
        }
    }
    return nullptr;
}

// 0x005f3520 (PDB: 0x005f6350)
AreaHandle PlanManager::GetClosestAreaToPos(const Vector3& pos) const
{
    Array<DBaseDist> sortedDBs;
    sortedDBs.reserve(m_areaDBases.size);
    for (uint32_t i = 0; i < m_areaDBases.size; ++i) {
        AreaDBase* pDB = m_areaDBases[i];
        sortedDBs.push_back(DBaseDist(pDB, pDB->GetDistToBBox(pos)));
    }

    std::sort(
        sortedDBs.begin(),
        sortedDBs.end(),
        [](const DBaseDist& a, const DBaseDist& b) { return a.m_dist < b.m_dist; });

    AreaHandle bestHandle;
    float bestDist = FLT_MAX;
    for (uint32_t i = 0; i < sortedDBs.size; ++i) {
        if (sortedDBs[i].m_dist >= bestDist) {
            break;
        }
        AreaDBase* pDB = sortedDBs[i].m_pAreaDBase;
        Area* pArea = pDB->GetClosestAreaToPos(pos, nullptr);
        if (!pArea) {
            continue;
        }
        const Vector3 snapped = pDB->SnapPosIntoAreaGCoord(pos, pArea);
        const float dist = Dist3D(snapped, pos);
        if (dist < bestDist) {
            bestDist = dist;
            bestHandle.m_pArea = pArea;
            bestHandle.m_pAreaDBase = pDB;
        }
    }
    return bestHandle;
}

// 0x005f36f0 (PDB: 0x005f6520)
AreaHandle PlanManager::GetClosestReachableAreaToPos(
    const Vector3& pos,
    const AreaHandle& fromHandle,
    const PathGenSpec& spec) const
{
    Array<DBaseDist> sortedDBs;
    sortedDBs.reserve(m_areaDBases.size);
    for (uint32_t i = 0; i < m_areaDBases.size; ++i) {
        AreaDBase* pDB = m_areaDBases[i];
        sortedDBs.push_back(DBaseDist(pDB, pDB->GetDistToBBox(pos)));
    }

    std::sort(
        sortedDBs.begin(),
        sortedDBs.end(),
        [](const DBaseDist& a, const DBaseDist& b) { return a.m_dist < b.m_dist; });

    AreaHandle bestHandle;
    float bestDist = FLT_MAX;
    for (uint32_t i = 0; i < sortedDBs.size; ++i) {
        if (sortedDBs[i].m_dist >= bestDist) {
            break;
        }
        AreaDBase* pDB = sortedDBs[i].m_pAreaDBase;
        Area* pArea = nullptr;
        if (pDB == fromHandle.m_pAreaDBase && fromHandle.m_pArea) {
            if (spec.m_usePortals) {
                pArea = pDB->GetClosestReachableAreaToPos(pos, fromHandle.m_pArea, nullptr);
            } else {
                pArea = pDB->GetClosestReachableAreaToPos(pos, fromHandle.m_pArea, nullptr);
            }
        } else {
            pArea = pDB->GetClosestAreaToPos(pos, nullptr);
        }
        if (!pArea) {
            continue;
        }
        const Vector3 snapped = pDB->SnapPosIntoAreaGCoord(pos, pArea);
        const float dist = Dist3D(snapped, pos);
        if (dist < bestDist) {
            bestDist = dist;
            bestHandle.m_pArea = pArea;
            bestHandle.m_pAreaDBase = pDB;
        }
    }
    return bestHandle;
}

// 0x005f31c0 (PDB: 0x005f6020)
Vector3 PlanManager::SnapPosIntoArea(const Vector3& pos, const AreaHandle& handle) const
{
    return handle.m_pAreaDBase->SnapPosIntoAreaGCoord(pos, handle.m_pArea);
}

// 0x005f3170 (PDB: 0x005f5fd0)
Vector3 PlanManager::RayCastThroughAreas(
    const AreaHandle& startHandle,
    const Vector3& startPos,
    const Vector3& endPos) const
{
    Vector3 hitPos = startPos;
    startHandle.m_pAreaDBase->RayCastThroughAreas(startPos, endPos, startHandle.m_pArea, &hitPos, nullptr);
    return hitPos;
}

// 0x005f3230 (PDB: 0x005f6090)
float PlanManager::GetDistInside(const Vector3& pos, const AreaHandle& handle) const
{
    return handle.m_pAreaDBase->GetDistInside(pos, handle.m_pArea);
}

// 0x005f3210 (PDB: 0x005f6070)
int PlanManager::GetIsland(const AreaHandle& handle) const
{
    const uint8_t island = handle.m_pArea->GetIsland();
    return (island == 0xffu) ? -1 : static_cast<int>(island);
}

// 0x005f3270 (PDB: 0x005f60d0)
int PlanManager::GetBuildIsland(const AreaHandle& handle) const
{
    if (!handle.m_pAreaDBase || !handle.m_pArea) {
        return -1;
    }
    const uint8_t island = handle.m_pArea->GetIsland();
    if (island == 0xffu) {
        return -1;
    }
    const uint8_t buildIsland = handle.m_pAreaDBase->GetBuildIsland(island);
    return (buildIsland == 0xffu) ? -1 : static_cast<int>(buildIsland);
}

// 0x005f3da0 (PDB: 0x005f6c00)
bool PlanManager::IsIslandReachable(
    const AreaDBase* pStartDB,
    uint8_t startIsland,
    const AreaDBase* pEndDB,
    uint8_t endIsland) const
{
    if (!pStartDB || !pEndDB || startIsland == 0xffu || endIsland == 0xffu) {
        return false;
    }

    if (pStartDB == pEndDB) {
        if (startIsland == endIsland) {
            return true;
        }
        const IRT irt = pStartDB->GetIRT(startIsland);
        return irt.IsIslandReachable(endIsland);
    }

    for (uint32_t i = 0; i < pStartDB->m_gateways.size; ++i) {
        Gateway* pGw = pStartDB->m_gateways[i];
        if (!pGw || !pGw->m_links[0].m_pDestGateway) {
            continue;
        }
        Gateway* pDestGw = pGw->m_links[0].m_pDestGateway;
        if (pDestGw->m_pAreaDBase != pEndDB) {
            continue;
        }
        Area* pGwArea = pGw->CalcActiveArea();
        const IRT startIrt = pStartDB->GetIRT(startIsland);
        if (!startIrt.IsIslandReachable(pGwArea->GetIsland())) {
            continue;
        }
        Area* pDestArea = pDestGw->CalcActiveArea();
        const IRT destIrt = pEndDB->GetIRT(pDestArea->GetIsland());
        if (destIrt.IsIslandReachable(endIsland)) {
            return true;
        }
    }

    return false;
}

// 0x005f3900 (PDB: 0x005f6730)
Obstacle* PlanManager::CreateObstacle(const Vector3& pos, const Euler& rot, const Box& bbox)
{
    const AreaHandle handle = GetClosestAreaToPos(pos);
    if (!handle.m_pAreaDBase) {
        return nullptr;
    }
    return handle.m_pAreaDBase->CreateObstacle(pos, rot, bbox);
}

// 0x005f3250 (PDB: 0x005f60b0)
void PlanManager::RemoveObstacle(Obstacle* pObstacle)
{
    if (pObstacle && pObstacle->m_pAreaDBase) {
        pObstacle->m_pAreaDBase->RemoveObstacle(pObstacle);
    }
}

// 0x005f43c0 (PDB: 0x005f7220)
Path* PlanManager::GetNewPath(const Vector3& startPos, const Vector3& endPos, const PathGenSpec& spec) const
{
    const AreaHandle startHandle = GetClosestAreaToPos(startPos);
    const AreaHandle endHandle = GetClosestReachableAreaToPos(endPos, startHandle, spec);

    if (!startHandle.IsValid() || !endHandle.IsValid()) {
        return nullptr;
    }

    static constexpr float kAgentRadius = 160.0f; // 0x00f188c8
    const Vector3 snappedEnd = endHandle.m_pAreaDBase->SnapPosInsideAreaByRadius(
        endPos,
        endHandle.m_pArea,
        kAgentRadius);

    if (startHandle.m_pAreaDBase == endHandle.m_pAreaDBase) {
        return startHandle.m_pAreaDBase->GetNewPath(
            startPos,
            startHandle.m_pArea,
            snappedEnd,
            endHandle.m_pArea,
            spec);
    }

    Array<Gateway*> dbPath;
    FindDBPath(startPos, startHandle.m_pAreaDBase, endPos, endHandle.m_pAreaDBase, dbPath);

    if (dbPath.size == 0) {
        // Fallback: route to closest reachable area within startHandle's own AreaDBase
        Area* pFallbackArea = startHandle.m_pAreaDBase->GetClosestReachableAreaToPos(
            endPos,
            startHandle.m_pArea,
            nullptr);
        const Vector3 fallbackEnd = startHandle.m_pAreaDBase->SnapPosInsideAreaByRadius(
            endPos,
            pFallbackArea,
            kAgentRadius);
        return startHandle.m_pAreaDBase->GetNewPath(
            startPos,
            startHandle.m_pArea,
            fallbackEnd,
            pFallbackArea,
            spec);
    }

    Array<Path*> subPaths;
    subPaths.reserve(dbPath.size + 1u);

    // First leg: startPos -> dbPath[0]
    {
        Gateway* pFirstGw = dbPath[0];
        const Vector3 gwPos = pFirstGw->GetWorldPos();
        Area* pGwArea = pFirstGw->CalcActiveArea();
        subPaths.push_back(startHandle.m_pAreaDBase->GetNewPath(
            startPos,
            startHandle.m_pArea,
            gwPos,
            pGwArea,
            spec));
    }

    // Intermediate legs: dbPath[1] -> dbPath[2], dbPath[3] -> dbPath[4], ...
    for (int i = 1; i < static_cast<int>(dbPath.size) - 1; i += 2) {
        Gateway* pGwA = dbPath[i];
        Gateway* pGwB = dbPath[i + 1];
        const Vector3 posA = pGwA->GetWorldPos();
        const Vector3 posB = pGwB->GetWorldPos();
        Area* pAreaA = pGwA->CalcActiveArea();
        Area* pAreaB = pGwB->CalcActiveArea();
        subPaths.push_back(pGwA->m_pAreaDBase->GetNewPath(posA, pAreaA, posB, pAreaB, spec));
    }

    // Final leg: dbPath.back() -> snappedEnd
    {
        Gateway* pLastGw = dbPath[dbPath.size - 1u];
        const Vector3 gwPos = pLastGw->GetWorldPos();
        Area* pGwArea = pLastGw->CalcActiveArea();
        subPaths.push_back(endHandle.m_pAreaDBase->GetNewPath(
            gwPos,
            pGwArea,
            snappedEnd,
            endHandle.m_pArea,
            spec));
    }

    // Sum total segments across valid sub-paths
    uint32_t totalSegs = 0;
    for (uint32_t i = 0; i < subPaths.size; ++i) {
        if (!subPaths[i]) {
            break;
        }
        totalSegs += subPaths[i]->m_segments.size;
    }

    void* mem = Alloc::Default()->Alloc(sizeof(Path), kMemTagDefault);
    Path* pCombined = mem ? new (mem) Path() : nullptr;
    if (pCombined) {
        pCombined->m_segments.reserve(totalSegs);
        for (uint32_t i = 0; i < subPaths.size; ++i) {
            Path* pSub = subPaths[i];
            if (!pSub) {
                break;
            }
            if (i > 0 && pCombined->m_segments.size > 0 && pSub->m_segments.size > 0) {
                // Stitch previous leg's final endPos to this leg's first startPos
                pCombined->m_segments[pCombined->m_segments.size - 1u].m_endPos =
                    pSub->m_segments[0].m_startPos;
            }
            for (uint32_t s = 0; s < pSub->m_segments.size; ++s) {
                pCombined->m_segments.push_back(pSub->m_segments[s]);
            }
        }
    }

    for (uint32_t i = 0; i < subPaths.size; ++i) {
        Path* pSub = subPaths[i];
        if (pSub) {
            pSub->~Path();
            Alloc::Default()->Free(pSub);
        }
    }

    return pCombined;
}

// PDB 0x005f6770
void PlanManager::ClearDebugDrawCache()
{
    for (uint32_t i = 0; i < m_areaDBases.size; ++i) {
        if (m_areaDBases[i]) {
            m_areaDBases[i]->ClearDebugDrawCache();
        }
    }
}

} // namespace cdc
