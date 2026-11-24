#include "cdc/runtime/cdcPlanner/Obstacle.h"
#include "cdc/runtime/cdcPlanner/Boolean.h"
#include "cdc/runtime/cdcPlanner/Convexify2d.h"
#include "cdc/runtime/cdcPlanner/PlanMath.h"
#include "cdc/runtime/cdcPlanner/WriteAreas.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cdc {

// 0x005f06d0 (PDB: 0x005f34a0)
bool EdgesMatch(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1)
{
    static constexpr float kTol = 24.0f; // 0x00f18884

    const bool directMatch =
        std::fabs(a0.x - b0.x) < kTol &&
        std::fabs(a0.y - b0.y) < kTol &&
        std::fabs(a1.x - b1.x) < kTol &&
        std::fabs(a1.y - b1.y) < kTol;
    if (directMatch) {
        return true;
    }

    const bool reverseMatch =
        std::fabs(a0.x - b1.x) < kTol &&
        std::fabs(a0.y - b1.y) < kTol &&
        std::fabs(a1.x - b0.x) < kTol &&
        std::fabs(a1.y - b0.y) < kTol;
    return reverseMatch;
}

// 0x005f0a20 (PDB: 0x005f37f0)
Obstacle::Obstacle(const Vector3& pos, const Euler& rot, const Box& bbox, AreaDBase* pAreaDBase)
    : m_pos(pos)
    , m_rot(rot)
    , m_bbox(bbox)
    , m_radius2d(0.0f)
    , m_pAreaDBase(pAreaDBase)
    , m_areas()
{
    std::memset(m_pad, 0, sizeof(m_pad));

    const float maxAbsX = std::max(std::fabs(bbox.m_min.x), std::fabs(bbox.m_max.x));
    const float maxAbsY = std::max(std::fabs(bbox.m_min.y), std::fabs(bbox.m_max.y));
    m_radius2d = std::sqrt(maxAbsX * maxAbsX + maxAbsY * maxAbsY);
}

// 0x005f09e0 (PDB: 0x005f37b0)
Obstacle::~Obstacle()
{
}

// 0x005f0b20 (PDB: 0x005f38f0)
void CreatePolylineForArea(const Area* pArea, Polyline& outPoly)
{
    if (!pArea) {
        return;
    }

    const Vector3 areaPos = pArea->GetPos();
    const int numEdges = pArea->GetNumEdges();
    const AEdge* edges = pArea->GetEdges();

    for (int i = 0; i < numEdges; ++i) {
        Vector3 v = areaPos + edges[i].GetLocalStartPos();
        v.z += 24.0f; // 0x00f18884
        outPoly.m_pts.push_back(PolySeg(v, static_cast<uint32_t>(edges[i].m_type)));
    }
}

// 0x005f0bd0 (PDB: 0x005f39a0)
void GetSiblingEdgeRecordViaEdgePtrs(
    BasePtr basePtr,
    const Area* pArea,
    const AEdge* pEdge,
    Array<EdgeRecord>& outRecords)
{
    if (!pArea || !pEdge) {
        return;
    }

    Area* pAdjArea = pEdge->GetAdjArea(basePtr);
    if (!pAdjArea) {
        return;
    }

    const Vector3 adjPos = pAdjArea->GetPos();
    const int numAdjEdges = pAdjArea->GetNumEdges();
    const AEdge* adjEdges = pAdjArea->GetEdges();

    for (int i = 0; i < numAdjEdges; ++i) {
        if (adjEdges[i].m_type != 0) {
            continue;
        }
        if (adjEdges[i].GetAdjArea(basePtr) == pArea) {
            const int nextIdx = (i + 1 < numAdjEdges) ? (i + 1) : 0;
            EdgeRecord rec;
            rec.m_pArea = pAdjArea;
            rec.m_edgeIndex = i;
            rec.m_pad[0] = 0;
            rec.m_pad[1] = 0;
            rec.m_v0 = adjPos + adjEdges[i].GetLocalStartPos();
            rec.m_v1 = adjPos + adjEdges[nextIdx].GetLocalStartPos();
            outRecords.push_back(rec);
        }
    }
}

// 0x005f0d40 (PDB: 0x005f3b10)
void DeleteAreaSets(Array<AreaSet*>& areaSets)
{
    for (uint32_t i = 0; i < areaSets.size; ++i) {
        AreaSet* pSet = areaSets[i];
        if (pSet) {
            pSet->~AreaSet();
            Alloc::Default()->Free(pSet);
        }
    }
    areaSets.size = 0;
}

// 0x005f0d80 (PDB: 0x005f3b50)
void AddOutgoingPortals(const Area* pStaticArea, Array<AreaSet*> areaSets, BasePtr basePtr)
{
    (void)basePtr;
    if (!pStaticArea || !pStaticArea->m_hasPortals) {
        return;
    }

    const Vector3 staticPos = pStaticArea->GetPos();
    const APortal* pPortal = pStaticArea->GetPortals();
    for (;;) {
        const Vector3 portalWorldPos = staticPos + pPortal->GetPortalSrcPos();

        // Find the BuildArea inside areaSets that contains this portal source position
        for (uint32_t s = 0; s < areaSets.size; ++s) {
            AreaSet* pSet = areaSets[s];
            if (!pSet) {
                continue;
            }
            for (uint32_t a = 0; a < pSet->m_buildAreas.size; ++a) {
                BuildArea* pBuildArea = pSet->m_buildAreas[a];
                if (!pBuildArea) {
                    continue;
                }
                if (IsPosInsideNonConvexPolyline2D(pBuildArea->m_polyline, portalWorldPos)) {
                    PortalLink link;
                    link.m_srcPos = portalWorldPos;
                    link.m_pDstArea = nullptr;
                    link.m_userData = pPortal->m_userData;
                    link.m_portalID = pPortal->m_portalID;
                    link.m_usable = pPortal->m_usable != 0;
                    pBuildArea->m_portalLinks.push_back(link);
                    goto next_portal;
                }
            }
        }

    next_portal:
        if (pPortal->m_lastPortal) {
            break;
        }
        ++pPortal;
    }
}

// 0x005f0f30 (PDB: 0x005f3d00)
void GetPolylineForBox(const Vector3& pos, const Euler& rot, const Box& bbox, Polyline& outPoly)
{
    const float cosZ = std::cos(rot.z);
    const float sinZ = std::sin(rot.z);

    // 4 local corners in CW order for obstacle subtraction
    const float corners[4][2] = {
        { bbox.m_min.x, bbox.m_min.y },
        { bbox.m_min.x, bbox.m_max.y },
        { bbox.m_max.x, bbox.m_max.y },
        { bbox.m_max.x, bbox.m_min.y },
    };

    for (int i = 0; i < 4; ++i) {
        const float lx = corners[i][0];
        const float ly = corners[i][1];
        const float wx = pos.x + lx * cosZ - ly * sinZ;
        const float wy = pos.y + lx * sinZ + ly * cosZ;
        outPoly.m_pts.push_back(PolySeg(Vector3::Make(wx, wy, pos.z), static_cast<uint32_t>(BLOCKED_EDGE)));
    }
}

// 0x005f1270 (PDB: 0x005f4040)
void CreatePolylineForObstacle(const Obstacle* pObstacle, Polyline& outPoly)
{
    if (!pObstacle) {
        return;
    }
    GetPolylineForBox(pObstacle->m_pos, pObstacle->m_rot, pObstacle->m_bbox, outPoly);
}

// 0x005f12f0 (PDB: 0x005f40c0)
void SetExternalEdgeAdjacencyInfo(
    const Array<Area*>& affectedStaticAreas,
    Array<EdgeRecord>& inwardEdges,
    BasePtr basePtr)
{
    Array<Area*> activeAreas;
    GetActiveAreas(affectedStaticAreas, activeAreas, basePtr);

    // Collect all open/connected exterior edges of active areas in affectedStaticAreas
    Array<EdgeRecord> activeEdges;
    for (uint32_t a = 0; a < activeAreas.size; ++a) {
        Area* pArea = activeAreas[a];
        if (!pArea) {
            continue;
        }
        const Vector3 areaPos = pArea->GetPos();
        const int numEdges = pArea->GetNumEdges();
        const AEdge* edges = pArea->GetEdges();
        for (int e = 0; e < numEdges; ++e) {
            if (edges[e].m_type != 0) {
                continue;
            }
            if (edges[e].GetAdjArea(basePtr) != nullptr) {
                continue;
            }
            const int nextIdx = (e + 1 < numEdges) ? (e + 1) : 0;
            EdgeRecord rec;
            rec.m_pArea = pArea;
            rec.m_edgeIndex = e;
            rec.m_pad[0] = 0;
            rec.m_pad[1] = 0;
            rec.m_v0 = areaPos + edges[e].GetLocalStartPos();
            rec.m_v1 = areaPos + edges[nextIdx].GetLocalStartPos();
            activeEdges.push_back(rec);
        }
    }

    // Match inward perimeter edges against active edges
    for (uint32_t i = 0; i < inwardEdges.size; ++i) {
        EdgeRecord& inRec = inwardEdges[i];
        AEdge* pInEdge = inRec.m_pArea->GetEdge(inRec.m_edgeIndex);
        pInEdge->SetAdjAreaRef(AreaRef()); // reset to invalid first

        for (uint32_t j = 0; j < activeEdges.size; ++j) {
            EdgeRecord& actRec = activeEdges[j];
            if (EdgesMatch(inRec.m_v0, inRec.m_v1, actRec.m_v0, actRec.m_v1)) {
                const AreaRef actRef(static_cast<uint16_t>(
                    (reinterpret_cast<char*>(actRec.m_pArea) - basePtr.m_basePtr) >> 2));
                const AreaRef inRef(static_cast<uint16_t>(
                    (reinterpret_cast<char*>(inRec.m_pArea) - basePtr.m_basePtr) >> 2));
                pInEdge->SetAdjAreaRef(actRef);
                actRec.m_pArea->GetEdge(actRec.m_edgeIndex)->SetAdjAreaRef(inRef);
                break;
            }
        }
    }

    // Also match remaining active edges with each other (across adjacent affected static areas)
    for (uint32_t i = 0; i < activeEdges.size; ++i) {
        EdgeRecord& recA = activeEdges[i];
        AEdge* pEdgeA = recA.m_pArea->GetEdge(recA.m_edgeIndex);
        if (pEdgeA->GetAdjArea(basePtr) != nullptr) {
            continue;
        }
        for (uint32_t j = i + 1; j < activeEdges.size; ++j) {
            EdgeRecord& recB = activeEdges[j];
            if (recA.m_pArea == recB.m_pArea) {
                continue;
            }
            AEdge* pEdgeB = recB.m_pArea->GetEdge(recB.m_edgeIndex);
            if (pEdgeB->GetAdjArea(basePtr) != nullptr) {
                continue;
            }
            if (EdgesMatch(recA.m_v0, recA.m_v1, recB.m_v0, recB.m_v1)) {
                const AreaRef refA(static_cast<uint16_t>(
                    (reinterpret_cast<char*>(recA.m_pArea) - basePtr.m_basePtr) >> 2));
                const AreaRef refB(static_cast<uint16_t>(
                    (reinterpret_cast<char*>(recB.m_pArea) - basePtr.m_basePtr) >> 2));
                pEdgeA->SetAdjAreaRef(refB);
                pEdgeB->SetAdjAreaRef(refA);
                break;
            }
        }
    }
}

// 0x005f18b0 (PDB: 0x005f4680)
void FloodFillAndSetIsland(Area* pStartArea, uint8_t island, BasePtr basePtr)
{
    Array<Area*> openStack;
    Array<Area*> visited;

    openStack.push_back(pStartArea);

    while (openStack.size > 0) {
        Area* pCur = openStack[openStack.size - 1];
        --openStack.size;

        pCur->m_searchCost = 0;
        pCur->m_island = island;
        pCur->ClearFloodIsland();
        visited.push_back(pCur);

        const int numEdges = pCur->GetNumEdges();
        const AEdge* edges = pCur->GetEdges();
        for (int i = 0; i < numEdges; ++i) {
            if (edges[i].m_type != 0) {
                continue;
            }
            Area* pAdj = edges[i].GetAdjArea(basePtr);
            if (pAdj && pAdj->m_searchCost == 0x7fffu) {
                openStack.push_back(pAdj);
            }
        }
    }

    for (uint32_t i = 0; i < visited.size; ++i) {
        visited[i]->m_searchCost = 0x7fffu;
    }
}

// 0x005f1aa0 (PDB: 0x005f4870)
void GetActiveAreas(const Array<Area*>& staticAreas, Array<Area*>& outActiveAreas, BasePtr basePtr)
{
    outActiveAreas.reserve(staticAreas.size * 8u);
    for (uint32_t i = 0; i < staticAreas.size; ++i) {
        Area* pStatic = staticAreas[i];
        if (pStatic->m_dynAreas.m_data == nullptr || pStatic->m_dynAreas.size() == 0) {
            outActiveAreas.push_back(pStatic);
        } else {
            const int numDyn = pStatic->m_dynAreas.size();
            for (int d = 0; d < numDyn; ++d) {
                outActiveAreas.push_back(pStatic->m_dynAreas[d].GetArea(basePtr));
            }
        }
    }
}

// 0x005f1ba0 (PDB: 0x005f4970)
void SetIslandInfo(const Array<Area*>& affectedStaticAreas, AreaDBase* pAreaDBase)
{
    Array<Area*> activeAreas;
    GetActiveAreas(affectedStaticAreas, activeAreas, pAreaDBase->m_basePtr);

    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        activeAreas[i]->SetFloodIsland();
    }

    bool islandsInUseInitialized = false;
    IDSet islandsInUse(255, 255);
    IDSet assignedIslands(255, 255);
    Array<Area*> floodRoots;

    // Pass 1: flood from active areas that border an unaffected neighbor
    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        Area* pArea = activeAreas[i];
        if (!pArea->ShouldFloodIsland()) {
            continue;
        }

        const int numEdges = pArea->GetNumEdges();
        const AEdge* edges = pArea->GetEdges();
        for (int e = 0; e < numEdges; ++e) {
            if (edges[e].m_type != 0) {
                continue;
            }
            Area* pAdj = edges[e].GetAdjArea(pAreaDBase->m_basePtr);
            if (pAdj && !pAdj->ShouldFloodIsland()) {
                uint8_t targetIsland = pAdj->GetIsland();
                if (assignedIslands.IsIDInUse(targetIsland)) {
                    if (!islandsInUseInitialized) {
                        pAreaDBase->GetIslandsInUse(islandsInUse);
                        islandsInUseInitialized = true;
                    }
                    const uint8_t newIsland = static_cast<uint8_t>(islandsInUse.AquireNewID());
                    pAreaDBase->SetBuildIsland(newIsland, targetIsland);
                    targetIsland = newIsland;
                }
                FloodFillAndSetIsland(pArea, targetIsland, pAreaDBase->m_basePtr);
                assignedIslands.MarkIDAsUsed(targetIsland);
                floodRoots.push_back(pArea);
                break;
            }
        }
    }

    // Pass 2: any remaining disconnected active areas get brand-new island IDs
    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        Area* pArea = activeAreas[i];
        if (!pArea->ShouldFloodIsland()) {
            continue;
        }
        if (!islandsInUseInitialized) {
            pAreaDBase->GetIslandsInUse(islandsInUse);
            islandsInUseInitialized = true;
        }
        const uint8_t newIsland = static_cast<uint8_t>(islandsInUse.AquireNewID());
        pAreaDBase->SetBuildIsland(newIsland, pArea->GetIsland());
        FloodFillAndSetIsland(pArea, newIsland, pAreaDBase->m_basePtr);
        floodRoots.push_back(pArea);
    }

    // If multiple islands were touched/created, rebuild island map entries for each root
    if (floodRoots.size > 1) {
        for (uint32_t i = 0; i < floodRoots.size; ++i) {
            pAreaDBase->FixUpIslandMapForOneIsland(floodRoots[i]);
        }
    }
}

// 0x005f1ef0 (PDB: 0x005f4cc0)
void GetExistingObstaclesForArea(const Area* pStaticArea, BasePtr basePtr, Array<Obstacle*>& outObstacles)
{
    if (!pStaticArea || pStaticArea->m_dynAreas.m_data == nullptr) {
        return;
    }

    const int numDyn = pStaticArea->m_dynAreas.size();
    if (numDyn <= 0) {
        return;
    }

    // Trailing obstacle pointer list is stored immediately after the last dynamic Area (4-byte aligned)
    const Area* pLastDyn = pStaticArea->m_dynAreas[numDyn - 1].GetArea(basePtr);
    if (!pLastDyn) {
        return;
    }

    const int lastDynBytes = pLastDyn->GetNumBytes();
    const uintptr_t alignedAddr =
        (reinterpret_cast<uintptr_t>(pLastDyn) + static_cast<uintptr_t>(lastDynBytes) + 3u) & ~static_cast<uintptr_t>(3u);
    const int* pCount = reinterpret_cast<const int*>(alignedAddr);
    const int numObstacles = *pCount;
    Obstacle* const* ppObstacles = reinterpret_cast<Obstacle* const*>(pCount + 1);

    outObstacles.reserve(static_cast<uint32_t>(numObstacles));
    for (int i = 0; i < numObstacles; ++i) {
        outObstacles.push_back(ppObstacles[i]);
    }
}

// 0x005f1f90 (PDB: 0x005f4d60)
void CollectInwardPerimeterEdges(
    const Array<Area*>& staticAreas,
    const Array<Area*>& activeAreas,
    BasePtr basePtr,
    Array<EdgeRecord>& outEdges)
{
    outEdges.reserve(staticAreas.size * 10u);

    auto isInActiveAreas = [&activeAreas](Area* pArea) -> bool {
        for (uint32_t i = 0; i < activeAreas.size; ++i) {
            if (activeAreas[i] == pArea) {
                return true;
            }
        }
        return false;
    };

    for (uint32_t i = 0; i < staticAreas.size; ++i) {
        Area* pStatic = staticAreas[i];
        if (pStatic->m_dynAreas.m_data == nullptr || pStatic->m_dynAreas.size() == 0) {
            const int numEdges = pStatic->GetNumEdges();
            const AEdge* edges = pStatic->GetEdges();
            for (int e = 0; e < numEdges; ++e) {
                if (edges[e].m_type != 0) {
                    continue;
                }
                Area* pAdj = edges[e].GetAdjArea(basePtr);
                if (!isInActiveAreas(pAdj)) {
                    GetSiblingEdgeRecordViaEdgePtrs(basePtr, pStatic, &edges[e], outEdges);
                }
            }
        } else {
            const int numDyn = pStatic->m_dynAreas.size();
            for (int d = 0; d < numDyn; ++d) {
                Area* pDyn = pStatic->m_dynAreas[d].GetArea(basePtr);
                const int numEdges = pDyn->GetNumEdges();
                const AEdge* edges = pDyn->GetEdges();
                for (int e = 0; e < numEdges; ++e) {
                    if (edges[e].m_type != 0) {
                        continue;
                    }
                    Area* pAdj = edges[e].GetAdjArea(basePtr);
                    if (!isInActiveAreas(pAdj)) {
                        GetSiblingEdgeRecordViaEdgePtrs(basePtr, pDyn, &edges[e], outEdges);
                    }
                }
            }
        }
    }
}

// 0x005f2130 (PDB: 0x005f4f00)
void CollectInwardPortals(
    const Array<Area*>& activeAreas,
    BasePtr basePtr,
    Array<PortalRecord>& outPortals)
{
    auto isInActiveAreas = [&activeAreas](Area* pArea) -> bool {
        for (uint32_t i = 0; i < activeAreas.size; ++i) {
            if (activeAreas[i] == pArea) {
                return true;
            }
        }
        return false;
    };

    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        Area* pArea = activeAreas[i];
        if (!pArea || !pArea->m_hasPortals) {
            continue;
        }
        const APortal* pPortal = pArea->GetPortals();
        for (;;) {
            Area* pAdj = pPortal->GetAdjArea(basePtr);
            if (!isInActiveAreas(pAdj)) {
                PortalRecord rec;
                rec.m_pArea = pAdj;
                rec.m_portalIndex = static_cast<int>(pPortal->GetSiblingPortalIndex());
                rec.m_portalID = pPortal->GetPortalID();
                rec.m_pad = 0;
                outPortals.push_back(rec);
            }
            if (pPortal->m_lastPortal) {
                break;
            }
            ++pPortal;
        }
    }
}

// 0x005f2230 (PDB: 0x005f5000)
bool GetAreaAndPortalIndexMatchingID(
    const Array<Area*>& activeAreas,
    const APortal* pExcludePortal,
    uint16_t portalID,
    Area*& outArea,
    int& outPortalIndex)
{
    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        Area* pArea = activeAreas[i];
        if (!pArea || !pArea->m_hasPortals) {
            continue;
        }
        const APortal* pPortal = pArea->GetPortals();
        int idx = 0;
        for (;;) {
            if (pPortal->GetPortalID() == portalID && pPortal != pExcludePortal) {
                outArea = pArea;
                outPortalIndex = idx;
                return true;
            }
            if (pPortal->m_lastPortal) {
                break;
            }
            ++pPortal;
            ++idx;
        }
    }
    return false;
}

// 0x005f22b0 (PDB: 0x005f5080)
void SetPortalAdjacencyInfo(
    const Array<Area*>& affectedStaticAreas,
    const Array<PortalRecord>& inwardPortals,
    BasePtr basePtr)
{
    Array<Area*> activeAreas;
    GetActiveAreas(affectedStaticAreas, activeAreas, basePtr);

    // Clear all portal adjacency refs on activeAreas
    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        Area* pArea = activeAreas[i];
        if (!pArea || !pArea->m_hasPortals) {
            continue;
        }
        APortal* pPortal = pArea->GetPortals();
        for (;;) {
            pPortal->SetAdjAreaRef(AreaRef());
            if (pPortal->m_lastPortal) {
                break;
            }
            ++pPortal;
        }
    }

    // Reconnect inward portals from unaffected neighbors
    for (uint32_t i = 0; i < inwardPortals.size; ++i) {
        const PortalRecord& rec = inwardPortals[i];
        Area* pMatchedArea = nullptr;
        int matchedIdx = 0;
        if (GetAreaAndPortalIndexMatchingID(activeAreas, nullptr, rec.m_portalID, pMatchedArea, matchedIdx)) {
            APortal* pInPortal = rec.m_pArea->GetPortal(rec.m_portalIndex);
            APortal* pOutPortal = pMatchedArea->GetPortal(matchedIdx);

            AreaRef inRef;
            if (rec.m_pArea) {
                inRef = AreaRef(static_cast<uint16_t>(
                    (reinterpret_cast<char*>(rec.m_pArea) - basePtr.m_basePtr) >> 2));
            }
            AreaRef outRef(static_cast<uint16_t>(
                (reinterpret_cast<char*>(pMatchedArea) - basePtr.m_basePtr) >> 2));

            pOutPortal->SetAdjAreaRef(inRef);
            pOutPortal->SetSiblingPortalIndex(static_cast<uint16_t>(rec.m_portalIndex));

            pInPortal->SetAdjAreaRef(outRef);
            pInPortal->SetSiblingPortalIndex(static_cast<uint16_t>(matchedIdx));
        }
    }

    // Reconnect internal portals between pairs of activeAreas
    for (uint32_t i = 0; i < activeAreas.size; ++i) {
        Area* pArea = activeAreas[i];
        if (!pArea || !pArea->m_hasPortals) {
            continue;
        }
        APortal* pPortal = pArea->GetPortals();
        int idx = 0;
        for (;;) {
            if (pPortal->GetAdjArea(basePtr) == nullptr) {
                Area* pMatchedArea = nullptr;
                int matchedIdx = 0;
                if (GetAreaAndPortalIndexMatchingID(activeAreas, pPortal, pPortal->GetPortalID(), pMatchedArea, matchedIdx)) {
                    APortal* pOther = pMatchedArea->GetPortal(matchedIdx);
                    AreaRef refA(static_cast<uint16_t>(
                        (reinterpret_cast<char*>(pArea) - basePtr.m_basePtr) >> 2));
                    AreaRef refB(static_cast<uint16_t>(
                        (reinterpret_cast<char*>(pMatchedArea) - basePtr.m_basePtr) >> 2));

                    pPortal->SetAdjAreaRef(refB);
                    pPortal->SetSiblingPortalIndex(static_cast<uint16_t>(matchedIdx));

                    pOther->SetAdjAreaRef(refA);
                    pOther->SetSiblingPortalIndex(static_cast<uint16_t>(idx));
                }
            }
            if (pPortal->m_lastPortal) {
                break;
            }
            ++pPortal;
            ++idx;
        }
    }
}

// 0x005f25c0 (PDB: 0x005f5390)
void GetOverlappingSubset(Array<Obstacle*>& remainingObstacles, Array<Obstacle*>& outSubset)
{
    if (remainingObstacles.size == 0) {
        return;
    }

    outSubset.push_back(remainingObstacles[remainingObstacles.size - 1]);
    --remainingObstacles.size;

    for (uint32_t s = 0; s < outSubset.size; ++s) {
        const Obstacle* pCur = outSubset[s];
        for (uint32_t r = 0; r < remainingObstacles.size;) {
            Obstacle* pCand = remainingObstacles[r];
            const float dx = pCur->m_pos.x - pCand->m_pos.x;
            const float dy = pCur->m_pos.y - pCand->m_pos.y;
            const float dist2d = std::sqrt(dx * dx + dy * dy);
            if (dist2d <= pCur->m_radius2d + pCand->m_radius2d) {
                outSubset.push_back(pCand);
                for (uint32_t k = r + 1; k < remainingObstacles.size; ++k) {
                    remainingObstacles[k - 1] = remainingObstacles[k];
                }
                --remainingObstacles.size;
            } else {
                ++r;
            }
        }
    }
}

// 0x005f2770 (PDB: 0x005f5540)
void ComputeMergedObstaclePolylines(
    const Array<Obstacle*>& obstacles,
    List<Polyline>& outPolylines)
{
    Array<Obstacle*> remaining;
    remaining.reserve(obstacles.size);
    for (uint32_t i = 0; i < obstacles.size; ++i) {
        remaining.push_back(obstacles[i]);
    }

    Array<Obstacle*> subset;
    subset.reserve(obstacles.size);

    while (remaining.size > 0) {
        subset.size = 0;
        GetOverlappingSubset(remaining, subset);

        List<Polyline> groupPolys;
        for (uint32_t i = 0; i < subset.size; ++i) {
            groupPolys.push_back(Polyline());
            CreatePolylineForObstacle(subset[i], groupPolys.back());
        }

        BooleanAdd(groupPolys, true, true);
        outPolylines.splice(outPolylines.end(), groupPolys, groupPolys.begin(), groupPolys.end());
    }
}

// 0x005f28d0 (PDB: 0x005f56a0)
bool ComputeAreaSetsWithinArea(
    const Area* pStaticArea,
    const Array<Obstacle*>& obstacles,
    Array<AreaSet*>& outAreaSets)
{
    if (!pStaticArea || pStaticArea->GetNumEdges() == 0) {
        return false;
    }

    Polyline areaPoly;
    CreatePolylineForArea(pStaticArea, areaPoly);

    List<Polyline> obstaclePolys;
    ComputeMergedObstaclePolylines(obstacles, obstaclePolys);

    List<Polyline> clippedPolys;
    if (!BooleanSubtract(areaPoly, obstaclePolys, clippedPolys)) {
        return false;
    }

    Convexify2d(clippedPolys, 0u, outAreaSets);
    return true;
}

// 0x005f2980 (PDB: 0x005f5750)
void UpdateAreaForNewObstacleSet(
    const Array<Obstacle*>& obstacles,
    Area* pStaticArea,
    AreaDBase* pAreaDBase)
{
    // Free any previously allocated dynamic areas for pStaticArea
    if (pStaticArea->m_dynAreas.m_data != nullptr) {
        const int numDyn = pStaticArea->m_dynAreas.size();
        for (int i = 0; i < numDyn; ++i) {
            Area* pDyn = pStaticArea->m_dynAreas[i].GetArea(pAreaDBase->m_basePtr);
            if (pDyn && pDyn->m_dynAreas.m_data != nullptr) {
                pDyn->m_dynAreas.clear();
            }
        }
        Area* pFirstDyn = pStaticArea->m_dynAreas[0].GetArea(pAreaDBase->m_basePtr);
        if (pFirstDyn) {
            pAreaDBase->m_pDynAreaHeapAllocator->Free(pFirstDyn);
        }
        pStaticArea->m_dynAreas.clear();
    }

    if (obstacles.size == 0) {
        return;
    }

    Array<AreaSet*> areaSets;
    if (!ComputeAreaSetsWithinArea(pStaticArea, obstacles, areaSets)) {
        DeleteAreaSets(areaSets);
        return;
    }

    AddOutgoingPortals(pStaticArea, areaSets, pAreaDBase->m_basePtr);

    const int areaBlockBytes = (GetNumBytesForBinaryImage(areaSets) + 3) & ~3;
    const int trailingBytes = 4 + static_cast<int>(obstacles.size) * 4;
    const int totalAllocBytes = areaBlockBytes + trailingBytes;

    char* pDynMem = static_cast<char*>(
        pAreaDBase->m_pDynAreaHeapAllocator->Alloc(static_cast<unsigned int>(totalAllocBytes), kMemTagDefault));
    if (!pDynMem) {
        DeleteAreaSets(areaSets);
        return;
    }

    Array<char> binBuf;
    binBuf.reserve(static_cast<uint32_t>(totalAllocBytes));

    BuildAreaRefMap areaMap;
    const int baseByteOffset = static_cast<int>(pDynMem - pAreaDBase->m_basePtr.m_basePtr);
    WriteBinaryAreaBlock(areaSets, Vector3::Make(0.0f, 0.0f, 0.0f), binBuf, baseByteOffset, areaMap);

    // Pad to 4-byte boundary and append obstacle count + obstacle pointers
    while (static_cast<int>(binBuf.size) < areaBlockBytes) {
        binBuf.push_back(0);
    }
    const uint32_t obStart = binBuf.size;
    binBuf.resize(obStart + static_cast<uint32_t>(trailingBytes), 0);

    int* pOutCount = reinterpret_cast<int*>(binBuf.data + obStart);
    *pOutCount = static_cast<int>(obstacles.size);
    Obstacle** ppOutObs = reinterpret_cast<Obstacle**>(pOutCount + 1);
    for (uint32_t i = 0; i < obstacles.size; ++i) {
        ppOutObs[i] = obstacles[i];
    }

    std::memcpy(pDynMem, binBuf.data, static_cast<size_t>(totalAllocBytes));

    // Count dynamic areas written and clear their m_dynAreas pointers
    char* pCur = pDynMem;
    char* pEnd = pDynMem + areaBlockBytes;
    int numDynAreas = 0;
    while (pCur < pEnd) {
        Area* pDyn = reinterpret_cast<Area*>(pCur);
        pDyn->m_dynAreas.m_data = nullptr;
        pCur += pDyn->GetNumBytes();
        ++numDynAreas;
    }

    // Store AreaRefs in pStaticArea->m_dynAreas
    pStaticArea->m_dynAreas.clear();
    if (numDynAreas > 0) {
        pStaticArea->m_dynAreas.allocate(numDynAreas);
        pCur = pDynMem;
        int idx = 0;
        while (pCur < pEnd) {
            Area* pDyn = reinterpret_cast<Area*>(pCur);
            const AreaRef ref(static_cast<uint16_t>(
                (reinterpret_cast<char*>(pDyn) - pAreaDBase->m_basePtr.m_basePtr) >> 2));
            pStaticArea->m_dynAreas[idx] = ref;
            pCur += pDyn->GetNumBytes();
            ++idx;
        }
    }

    DeleteAreaSets(areaSets);
}

// 0x005f2e30 (PDB: 0x005f5c00)
void UpdateGraphForObstacleChange(
    Obstacle* pObstacle,
    const Array<Area*>& affectedAreas,
    ObstacleChangeSpec changeSpec)
{
    AreaDBase* pAreaDBase = pObstacle->m_pAreaDBase;
    const BasePtr basePtr = pAreaDBase->m_basePtr;

    Array<Area*> activeAreas;
    GetActiveAreas(affectedAreas, activeAreas, basePtr);

    Array<EdgeRecord> inwardEdges;
    CollectInwardPerimeterEdges(affectedAreas, activeAreas, basePtr, inwardEdges);

    Array<PortalRecord> inwardPortals;
    CollectInwardPortals(activeAreas, basePtr, inwardPortals);

    for (uint32_t i = 0; i < affectedAreas.size; ++i) {
        Area* pStaticArea = affectedAreas[i];
        Array<Obstacle*> areaObstacles;
        GetExistingObstaclesForArea(pStaticArea, basePtr, areaObstacles);

        if (changeSpec == ADD_OBSTACLE) {
            areaObstacles.push_back(pObstacle);
        } else {
            Remove(areaObstacles, pObstacle);
        }

        UpdateAreaForNewObstacleSet(areaObstacles, pStaticArea, pAreaDBase);
    }

    SetExternalEdgeAdjacencyInfo(affectedAreas, inwardEdges, basePtr);
    SetPortalAdjacencyInfo(affectedAreas, inwardPortals, basePtr);
    SetIslandInfo(affectedAreas, pAreaDBase);
}

// 0x005f3020 (PDB: 0x005f5df0)
void UpdateGraphForObstacleAddition(Obstacle* pObstacle, const Array<Area*>& affectedAreas)
{
    UpdateGraphForObstacleChange(pObstacle, affectedAreas, ADD_OBSTACLE);
    pObstacle->m_areas = affectedAreas;
}

// 0x005f3050 (PDB: 0x005f5e30)
void Obstacle::RemoveObstacleFromGraph()
{
    UpdateGraphForObstacleChange(this, m_areas, REMOVE_OBSTACLE);
    m_areas.size = 0;
}

} // namespace cdc
