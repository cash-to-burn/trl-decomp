#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/PlanMath.h"
#include <cmath>

namespace cdc {

// 0x005e84e0 (PDB: 0x005eb220)
Vector3 AEdge::GetLocalStartPos() const
{
    const float x = static_cast<float>(static_cast<int>(m_startX) * 8);
    const float y = static_cast<float>(static_cast<int>(m_startY) * 8);
    return Vector3::Make(x, y, 0.0f, 0.0f);
}

// 0x005e8560 (PDB: 0x005eb2a0)
Vector3 APortal::GetPortalSrcPos() const
{
    const float x = static_cast<float>(static_cast<int>(m_srcX) * 8);
    const float y = static_cast<float>(static_cast<int>(m_srcY) * 8);
    const float z = static_cast<float>(static_cast<int>(m_srcZ) * 8);
    return Vector3::Make(x, y, z, 0.0f);
}

// 0x005e8600 (PDB: 0x005eb340)
Vector3 Area::GetPos() const
{
    const float x = static_cast<float>(static_cast<int>(m_posX) * 128);
    const float y = static_cast<float>(static_cast<int>(m_posY) * 128);
    const float z = static_cast<float>(static_cast<int>(m_posZ) * 32);
    return Vector3::Make(x, y, z, 0.0f);
}

// 0x005e8690 (PDB: 0x005eb3d0)
bool IRT::IsIslandReachable(uint8_t island) const
{
    if (island == m_thisIsland) {
        return true;
    }
    if (m_pReachableIslands == nullptr) {
        return false;
    }
    for (int i = 0; i < 8; ++i) {
        const uint8_t entry = m_pReachableIslands[i];
        if (entry == 0xffu) {
            return false;
        }
        if (entry == island) {
            return true;
        }
    }
    return false;
}

// 0x005e86d0 (PDB: 0x005eb410)
int Area::CountPortals() const
{
    if (!m_hasPortals) {
        return 0;
    }
    int count = 0;
    const APortal* portal = GetPortals();
    for (;;) {
        ++count;
        if (portal->m_lastPortal != 0) {
            break;
        }
        ++portal;
    }
    return count;
}

// 0x005e8700 (PDB: 0x005eb440)
bool IsPosInArea2D(const Area* pArea, const Vector3& pos)
{
    const int numEdges = pArea->m_numEdges;
    if (numEdges == 0) {
        return true;
    }

    const Vector3 areaPos = pArea->GetPos();
    const AEdge* edges = pArea->GetEdges();
    for (int i = 0; i < numEdges; ++i) {
        const int nextIdx = (i + 1 < numEdges) ? (i + 1) : 0;
        const Vector3 v0 = areaPos + edges[i].GetLocalStartPos();
        const Vector3 v1 = areaPos + edges[nextIdx].GetLocalStartPos();
        const Vector3 edgeVec = v1 - v0;
        // Outward/inward 2D normal = (0, 0, 1) x edgeVec = (-edgeVec.y, edgeVec.x, 0)
        const float nx = -edgeVec.y;
        const float ny = edgeVec.x;
        const float dotV0 = nx * v0.x + ny * v0.y;
        const float dotPos = nx * pos.x + ny * pos.y;
        if (dotPos - dotV0 < 0.0f) {
            return false;
        }
    }
    return true;
}

// 0x005e8890 (PDB: 0x005eb5d0)
Vector3 GetClosest2DPosInArea(const Vector3& pos, const Area* pArea)
{
    const Vector3 areaPos = pArea->GetPos();
    const int numEdges = pArea->m_numEdges;
    if (numEdges == 0) {
        return areaPos;
    }

    const Vector3 relPos = pos - areaPos;
    const AEdge* edges = pArea->GetEdges();
    const Vector3 v0 = edges[0].GetLocalStartPos();
    const Vector3 v1 = edges[1].GetLocalStartPos();
    const Vector3 v2 = edges[2].GetLocalStartPos();

    const Vector3 toPosFromV1 = relPos - v1;
    const Vector3 d01 = v0 - v1;
    const Vector3 d21 = v2 - v1;
    const float dotPrev = d01.x * toPosFromV1.x + d01.y * toPosFromV1.y + d01.z * toPosFromV1.z;
    const float dotNext = d21.x * toPosFromV1.x + d21.y * toPosFromV1.y + d21.z * toPosFromV1.z;

    if (dotPrev <= 0.0f && dotNext <= 0.0f) {
        return v1 + areaPos;
    }

    const int dir = (dotPrev <= dotNext) ? 1 : -1;
    const float dirF = static_cast<float>(dir);
    Vector3 curVert = v1;
    Vector3 bestCorner = v1;
    bool passedEdge = false;
    bool foundCorner = false;
    int idx = 1 + dir;

    for (;;) {
        const Vector3 nextVert = edges[idx].GetLocalStartPos();
        const Vector3 edgeVec = nextVert - curVert;
        const Vector3 toPos = relPos - curVert;
        const float edgeLen = std::sqrt(edgeVec.x * edgeVec.x + edgeVec.y * edgeVec.y + edgeVec.z * edgeVec.z);
        const float invLen = 1.0f / edgeLen;

        // 2D perpendicular = edgeVec x (0, 0, 1) = (edgeVec.y, -edgeVec.x, 0)
        const Vector3 edgeNormal = Vector3::Make(edgeVec.y, -edgeVec.x, 0.0f, 0.0f);
        const float signedDist =
            (toPos.x * edgeNormal.x + toPos.y * edgeNormal.y + toPos.z * edgeNormal.z) * invLen * dirF;

        if (signedDist > 0.0f) {
            passedEdge = true;
            const float proj = (toPos.x * edgeVec.x + toPos.y * edgeVec.y + toPos.z * edgeVec.z) * invLen;
            if (proj >= 0.0f && proj <= edgeLen) {
                const float scale = (dirF / edgeLen) * signedDist;
                const Vector3 snapped = Vector3::Make(
                    relPos.x - edgeNormal.x * scale,
                    relPos.y - edgeNormal.y * scale,
                    relPos.z - edgeNormal.z * scale,
                    relPos.w);
                return snapped + areaPos;
            }
        }

        const float dotAlong = edgeVec.x * toPos.x + edgeVec.y * toPos.y + edgeVec.z * toPos.z;
        if (dotAlong <= 0.0f && !foundCorner) {
            bestCorner = curVert;
            foundCorner = true;
        }

        if (passedEdge && foundCorner) {
            return bestCorner + areaPos;
        }

        curVert = nextVert;
        if (idx == 1) {
            return relPos + areaPos;
        }

        if (dir > 0) {
            ++idx;
            if (idx >= numEdges) {
                idx = 0;
            }
        } else {
            --idx;
            if (idx < 0) {
                idx = numEdges - 1;
            }
        }
    }
}

// 0x005e8c90 (PDB: 0x005eb9d0)
Vector3 SnapPosIntoArea(const Vector3& pos, const Area* pArea)
{
    Vector3 snapped = GetClosest2DPosInArea(pos, pArea);
    const Vector3 areaPos = pArea->GetPos();
    const float maxZ = areaPos.z + kPlanMaxHeadHeight;
    float clampedZ = pos.z;
    if (clampedZ < areaPos.z) {
        clampedZ = areaPos.z;
    } else if (clampedZ > maxZ) {
        clampedZ = maxZ;
    }
    snapped.z = clampedZ;
    return snapped;
}

// 0x005e8d20 (PDB: 0x005eba60)
Vector3 GetOtherEndOfPortal(const Area* /*pArea*/, const APortal* pPortal, BasePtr basePtr)
{
    const Area* pAdjArea = pPortal->GetAdjArea(basePtr);
    const APortal* pSibling = pAdjArea->GetPortal(pPortal->GetSiblingPortalIndex());
    return pSibling->GetPortalSrcPos();
}

// 0x005e8d90 (PDB: 0x005ebad0)
Vector3 GetOtherEndOfPortal(const Area* pArea, int portalIdx, BasePtr basePtr)
{
    return GetOtherEndOfPortal(pArea, pArea->GetPortal(portalIdx), basePtr);
}

// 0x005e8dd0 (PDB: 0x005ebb10)
bool AnyDynAreaIslandMatches(const Area* pArea, const IRT* pIRT, const AreaQueryContext* pCtx)
{
    const int numDyn = pArea->m_dynAreas.size();
    for (int i = 0; i < numDyn; ++i) {
        const Area* pDyn = pArea->m_dynAreas[i].GetArea(pCtx->m_basePtr);
        if (pIRT->IsIslandReachable(pDyn->GetIsland())) {
            return true;
        }
    }
    return false;
}

// 0x005e8e70 (PDB: 0x005ebbb0)
float AreaRef::GetDistanceToPos(const Vector3& pos, const AreaQueryContext* pCtx) const
{
    const Area* pArea = GetArea(pCtx->m_basePtr);
    const IRT* pIRT = pCtx->m_pIRT;
    if (pIRT != nullptr) {
        const bool hasDyn = (pArea->m_dynAreas.m_data != nullptr);
        const bool reachable = hasDyn ? AnyDynAreaIslandMatches(pArea, pIRT, pCtx)
                                      : pIRT->IsIslandReachable(pArea->GetIsland());
        if (!reachable) {
            return kPlanMaxFloat;
        }
    }

    const Vector3 snapped = SnapPosIntoArea(pos, pArea);
    const float dx = snapped.x - pos.x;
    const float dy = snapped.y - pos.y;
    const float dz = snapped.z - pos.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x005e8f40 (PDB: 0x005ebc80)
void FloodFillToFindObstacleEdgesWithinDist2D(
    const Vector3& pos,
    Area* pStartArea,
    float maxDist,
    BasePtr basePtr,
    List<Area*>& visitedAreas,
    Array<LineSegment>& outEdges)
{
    List<Area*> openList;
    openList.push_back(pStartArea);
    pStartArea->m_inOpenList = 1;

    while (openList.m_head != nullptr) {
        Area* pArea = openList.front();
        openList.pop_front();
        visitedAreas.push_back(pArea);

        const int numEdges = pArea->m_numEdges;
        const Vector3 areaPos = pArea->GetPos();
        const AEdge* edges = pArea->GetEdges();

        for (int i = 0; i < numEdges; ++i) {
            const int nextIdx = (i + 1 < numEdges) ? (i + 1) : 0;
            const Vector3 v0 = areaPos + edges[i].GetLocalStartPos();
            const Vector3 v1 = areaPos + edges[nextIdx].GetLocalStartPos();
            const float dist = DistanceFromPointToLineSegment2D(pos, v0, v1);

            if (dist < maxDist) {
                Area* pAdj = edges[i].GetAdjArea(basePtr);
                if (pAdj != nullptr) {
                    if (pAdj->m_inOpenList == 0) {
                        openList.push_back(pAdj);
                        pAdj->m_inOpenList = 1;
                    }
                } else {
                    LineSegment seg;
                    seg.m_v0 = v0;
                    seg.m_v1 = v1;
                    outEdges.push_back(seg);
                }
            }
        }
    }

    if (visitedAreas.m_head != nullptr) {
        for (auto* node = visitedAreas.m_head->m_next; node != visitedAreas.m_head; node = node->m_next) {
            node->m_data->m_inOpenList = 0;
        }
    }
}

// 0x005e9290 (PDB: 0x005ebfd0)
Vector3 FloodFillToFindClosestEdgePos2D(
    const Vector3& pos,
    Area* pStartArea,
    BasePtr basePtr)
{
    if (!IsPosInArea2D(pStartArea, pos)) {
        return pos;
    }

    Vector3 bestPos = pos;
    float bestDist = kPlanMaxFloat;

    List<Area*> openList;
    List<Area*> visitedAreas;
    openList.push_back(pStartArea);
    pStartArea->m_inOpenList = 1;

    while (openList.m_head != nullptr) {
        Area* pArea = openList.front();
        openList.pop_front();
        visitedAreas.push_back(pArea);

        const int numEdges = pArea->m_numEdges;
        const Vector3 areaPos = pArea->GetPos();
        const AEdge* edges = pArea->GetEdges();

        for (int i = 0; i < numEdges; ++i) {
            if (edges[i].GetAdjArea(basePtr) != nullptr) {
                continue;
            }
            const int nextIdx = (i + 1 < numEdges) ? (i + 1) : 0;
            const Vector3 v0 = areaPos + edges[i].GetLocalStartPos();
            const Vector3 v1 = areaPos + edges[nextIdx].GetLocalStartPos();
            const Vector3 closest = GetClosestPointToLineSegment(pos, v0, v1);
            const float dx = closest.x - pos.x;
            const float dy = closest.y - pos.y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < bestDist) {
                bestDist = dist;
                bestPos = closest;
            }
        }

        for (int i = 0; i < numEdges; ++i) {
            Area* pAdj = edges[i].GetAdjArea(basePtr);
            if (pAdj == nullptr || pAdj->m_inOpenList != 0) {
                continue;
            }
            const int nextIdx = (i + 1 < numEdges) ? (i + 1) : 0;
            const Vector3 v0 = areaPos + edges[i].GetLocalStartPos();
            const Vector3 v1 = areaPos + edges[nextIdx].GetLocalStartPos();
            const float dist = DistanceFromPointToLineSegment2D(pos, v0, v1);
            if (dist < bestDist) {
                openList.push_back(pAdj);
                pAdj->m_inOpenList = 1;
            }
        }
    }

    if (visitedAreas.m_head != nullptr) {
        for (auto* node = visitedAreas.m_head->m_next; node != visitedAreas.m_head; node = node->m_next) {
            node->m_data->m_inOpenList = 0;
        }
    }

    return bestPos;
}

} // namespace cdc
