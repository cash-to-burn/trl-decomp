#include "cdc/runtime/cdcPlanner/PlanSearch.h"
#include <cmath>

namespace cdc {

namespace {

inline float Dist3D(const Vector3& a, const Vector3& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x005f5060 — insert AreaOpenNode into openList sorted by ascending m_fCost
void InsertOpenNode(List<AreaOpenNode>& openList, const AreaOpenNode& node)
{
    for (auto it = openList.begin(); it != openList.end(); ++it) {
        if (node.m_fCost < it->m_fCost) {
            openList.insert(it, node);
            return;
        }
    }
    openList.push_back(node);
}

// 0x005f50b0 — update existing AreaOpenNode in openList and reposition by ascending m_fCost
void UpdateOpenNode(List<AreaOpenNode>& openList, const AreaOpenNode& node)
{
    for (auto it = openList.begin(); it != openList.end(); ++it) {
        if (it->m_areaRef == node.m_areaRef) {
            openList.erase(it);
            break;
        }
    }
    InsertOpenNode(openList, node);
}

} // namespace

// 0x005f4b50 (PDB: 0x005f79b0)
void Area::SetPos(const Vector3& pos)
{
    const int ix = static_cast<int>(pos.x) >> 7;
    const int iy = static_cast<int>(pos.y) >> 7;
    const int iz = static_cast<int>(pos.z) >> 5;
    m_posX = ix;
    m_posY = iy;
    m_posZ = iz;
}

// 0x005f4cb0 (PDB: 0x005f7b10)
bool ExtractAreaPath(
    Area* pEndArea,
    const PathGenSpec& spec,
    BasePtr basePtr,
    Array<APLink>& outPath)
{
    Area* pCur = pEndArea;
    while (pCur->m_searchCost > 0) {
        uint16_t bestCost = 0x7fffu;
        Area* pBestPrev = nullptr;
        uint32_t bestType = 3u;
        int bestIndex = -1;

        const Vector3 curPos = pCur->GetPos();
        const int numEdges = pCur->GetNumEdges();
        const AEdge* edges = pCur->GetEdges();

        for (int i = 0; i < numEdges; ++i) {
            if (!edges[i].m_adjAreaRef.IsValid()) {
                continue;
            }
            Area* pAdj = edges[i].GetAdjArea(basePtr);
            const float dist = Dist3D(pAdj->GetPos(), curPos);
            const uint16_t stepCost = static_cast<uint16_t>(static_cast<int>(dist)) >> 3;
            const uint16_t totalCost = static_cast<uint16_t>(pAdj->m_searchCost + stepCost);
            if (totalCost < bestCost) {
                bestCost = totalCost;
                pBestPrev = pAdj;
                bestType = APLink::EDGE_LINK;
                bestIndex = i;
            }
        }

        if (spec.m_usePortals && pCur->m_hasPortals) {
            const APortal* pPortal = pCur->GetPortals();
            int portalIdx = 0;
            for (;;) {
                Area* pAdj = pPortal->GetAdjArea(basePtr);
                if (pAdj) {
                    const APortal* pSibling = pAdj->GetPortal(static_cast<int>(pPortal->GetSiblingPortalIndex()));
                    if (pSibling->IsUsable()) {
                        const Vector3 portalSrc = pPortal->GetPortalSrcPos();
                        const Vector3 adjPos = pAdj->GetPos();
                        const Vector3 siblingSrc = pSibling->GetPortalSrcPos();
                        const float totalDist =
                            Dist3D(portalSrc, curPos) +
                            Dist3D(siblingSrc, portalSrc) +
                            Dist3D(adjPos, siblingSrc);
                        const uint16_t stepCost = static_cast<uint16_t>(static_cast<int>(totalDist)) >> 3;
                        const uint16_t totalCost = static_cast<uint16_t>(pAdj->m_searchCost + stepCost);
                        if (totalCost < bestCost) {
                            bestCost = totalCost;
                            pBestPrev = pAdj;
                            bestType = APLink::PORTAL_LINK;
                            bestIndex = portalIdx;
                        }
                    }
                }
                if (pPortal->m_lastPortal) {
                    break;
                }
                ++pPortal;
                ++portalIdx;
            }
        }

        if (!pBestPrev) {
            outPath.size = 0;
            return false;
        }

        outPath.push_back(APLink(pCur, bestType, static_cast<uint32_t>(bestIndex)));
        pCur->m_searchCost = 0x7fffu;
        pCur = pBestPrev;
    }

    outPath.push_back(APLink(pCur, APLink::END_LINK, 0xffu));
    return true;
}

// 0x005f5170 (PDB: 0x005f7fd0)
void CoreExpandNode(
    AreaRef adjRef,
    BasePtr basePtr,
    Area* pCurArea,
    const Vector3& curPos,
    const Vector3& endPos,
    List<AreaOpenNode>& openList)
{
    Area* pAdj = adjRef.GetArea(basePtr);
    if (!pAdj) {
        return;
    }

    if (pAdj->m_searchCost != 0x7fffu && !pAdj->m_inOpenList) {
        return;
    }

    const Vector3 adjPos = pAdj->GetPos();
    const uint16_t stepCost = static_cast<uint16_t>(static_cast<int>(Dist3D(adjPos, curPos))) >> 3;
    const uint16_t gCost = static_cast<uint16_t>(pCurArea->m_searchCost + stepCost);
    const uint16_t hCost = static_cast<uint16_t>(static_cast<int>(Dist3D(endPos, adjPos))) >> 3;
    const uint16_t fCost = static_cast<uint16_t>(gCost + hCost);

    if (pAdj->m_searchCost == 0x7fffu) {
        InsertOpenNode(openList, AreaOpenNode(adjRef, fCost));
        pAdj->m_searchCost = gCost & 0x7fffu;
        pAdj->m_inOpenList = 1u;
    } else if (gCost < pAdj->m_searchCost) {
        UpdateOpenNode(openList, AreaOpenNode(adjRef, fCost));
        pAdj->m_searchCost = gCost & 0x7fffu;
    }
}

// 0x005f52e0 (PDB: 0x005f8140)
void ExpandNode(
    const AreaOpenNode& curNode,
    List<AreaOpenNode>& openList,
    const Vector3& endPos,
    const PathGenSpec& spec,
    BasePtr basePtr)
{
    Area* pCur = curNode.m_areaRef.GetArea(basePtr);
    if (!pCur) {
        return;
    }

    const Vector3 curPos = pCur->GetPos();
    const int numEdges = pCur->GetNumEdges();
    const AEdge* edges = pCur->GetEdges();
    for (int i = 0; i < numEdges; ++i) {
        if (edges[i].m_adjAreaRef.IsValid()) {
            CoreExpandNode(edges[i].m_adjAreaRef, basePtr, pCur, curPos, endPos, openList);
        }
    }

    if (spec.m_usePortals && pCur->m_hasPortals) {
        const APortal* pPortal = pCur->GetPortals();
        for (;;) {
            if (pPortal->IsUsable()) {
                bool allowed = true;
                if (spec.m_portalCallback) {
                    allowed = spec.m_portalCallback(pPortal->m_userData, spec.m_portalCallbackUserData);
                }
                if (allowed) {
                    CoreExpandNode(pPortal->m_adjAreaRef, basePtr, pCur, curPos, endPos, openList);
                }
            }
            if (pPortal->m_lastPortal) {
                break;
            }
            ++pPortal;
        }
    }
}

// 0x005f5400 (PDB: 0x005f8260)
void ClearSearchData(
    List<AreaOpenNode>& openList,
    const Array<AreaRef>& closedList,
    BasePtr basePtr)
{
    for (auto it = openList.begin(); it != openList.end(); ++it) {
        Area* pArea = it->m_areaRef.GetArea(basePtr);
        if (pArea) {
            pArea->m_searchCost = 0x7fffu;
            pArea->m_inOpenList = 0u;
        }
    }

    for (uint32_t i = 0; i < closedList.size; ++i) {
        Area* pArea = closedList[i].GetArea(basePtr);
        if (pArea) {
            pArea->m_searchCost = 0x7fffu;
            pArea->m_inOpenList = 0u;
        }
    }
}

// 0x005f5470 (PDB: 0x005f82d0)
void FindAreaPath(
    Area* pStartArea,
    Area* pEndArea,
    const Vector3& startPos,
    const Vector3& endPos,
    const PathGenSpec& spec,
    BasePtr basePtr,
    Array<APLink>& outPath)
{
    const uint16_t startH = static_cast<uint16_t>(static_cast<int>(Dist3D(endPos, startPos))) >> 3;

    AreaRef startRef;
    if (pStartArea) {
        startRef = AreaRef(static_cast<uint16_t>(
            (reinterpret_cast<char*>(pStartArea) - basePtr.m_basePtr) >> 2));
    }

    AreaRef endRef;
    if (pEndArea) {
        endRef = AreaRef(static_cast<uint16_t>(
            (reinterpret_cast<char*>(pEndArea) - basePtr.m_basePtr) >> 2));
    }

    List<AreaOpenNode> openList;
    InsertOpenNode(openList, AreaOpenNode(startRef, startH));

    pStartArea->m_searchCost = 0u;
    pStartArea->m_inOpenList = 1u;

    const Vector3 origStartPos = pStartArea->GetPos();
    const Vector3 origEndPos = pEndArea->GetPos();
    pStartArea->SetPos(startPos);
    pEndArea->SetPos(endPos);

    Array<AreaRef> closedList;
    closedList.reserve(100u);

    while (!openList.empty()) {
        const AreaOpenNode curNode = *openList.begin();
        openList.erase(openList.begin());

        Area* pCur = curNode.m_areaRef.GetArea(basePtr);
        if (pCur) {
            pCur->m_inOpenList = 0u;
        }
        closedList.push_back(curNode.m_areaRef);

        if (curNode.m_areaRef == endRef) {
            ExtractAreaPath(pEndArea, spec, basePtr, outPath);
            break;
        }

        ExpandNode(curNode, openList, endPos, spec, basePtr);
    }

    ClearSearchData(openList, closedList, basePtr);
    pStartArea->SetPos(origStartPos);
    pEndArea->SetPos(origEndPos);
}

} // namespace cdc
