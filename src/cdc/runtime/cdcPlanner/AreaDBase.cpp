#include "cdc/runtime/cdcPlanner/AreaDBase.h"
#include "cdc/runtime/cdcPlanner/Obstacle.h"
#include "cdc/runtime/cdcPlanner/PlanMath.h"
#include "cdc/runtime/cdcPlanner/PlanRender.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cdc {

int DrawContext::s_depth = 0; // 0x0117a3e8

// 0x005e97d0 (PDB: 0x005ec5a0)
DrawContext::~DrawContext()
{
    if (--s_depth == 0) {
        SetDrawOrigin(Vector3::Make(0.0f, 0.0f, 0.0f));
    }
}

// 0x005e9830 (PDB: 0x005ec600)
void Gateway::ClearSearchData()
{
    m_searchCost = 1e10f;
    m_parentGateway = nullptr;
    m_inOpenList = 0;
}

// 0x005e9850 (PDB: 0x005ec620)
Area* Gateway::GetStaticArea() const
{
    if (!m_pAreaDBase) {
        return nullptr;
    }
    return m_staticAreaRef.GetArea(m_pAreaDBase->m_basePtr);
}

// 0x005f3070 (PDB: 0x005f5e50)
Vector3 Gateway::GetLocalPos() const
{
    return Vector3::Make(
        static_cast<float>(static_cast<int>(m_posX) << 3),
        static_cast<float>(static_cast<int>(m_posY) << 3),
        static_cast<float>(static_cast<int>(m_posZ) << 3));
}

// 0x005f3100 (PDB: 0x005f5ee0)
Vector3 Gateway::GetWorldPos() const
{
    return GetLocalPos() + m_pAreaDBase->m_curCenterPos;
}

// 0x005ea190 (PDB: 0x005ecf60)
void ActiveAreaCursor::operator++()
{
    Area* pStaticArea = reinterpret_cast<Area*>(m_pCur);
    if (pStaticArea->m_dynAreas.m_data != nullptr &&
        m_dynAreaIndex < pStaticArea->m_dynAreas.size() - 1) {
        ++m_dynAreaIndex;
        return;
    }
    m_dynAreaIndex = 0;
    m_pCur += pStaticArea->GetNumBytes();
}

// 0x005ea200 (PDB: 0x005ecfd0)
Area* ActiveAreaCursor::operator*() const
{
    Area* pStaticArea = reinterpret_cast<Area*>(m_pCur);
    if (pStaticArea->m_dynAreas.m_data == nullptr) {
        return pStaticArea;
    }
    return pStaticArea->m_dynAreas[m_dynAreaIndex].GetArea(m_basePtr);
}

// 0x005e9ec0 (PDB: 0x005ecc90)
template <typename PrimType>
void GetClosestPrimToPos(
    const KDNode<PrimType>* pNode,
    const Vector3& pos,
    PrimType& bestPrim,
    float& bestDist,
    const AreaQueryContext* pCtx)
{
    if (pNode->IsLeaf()) {
        PrimType prim = pNode->GetPrim();
        const float dist = prim.GetDistanceToPos(pos, pCtx);
        if (dist < bestDist) {
            bestDist = dist;
            bestPrim = prim;
        }
        return;
    }

    const int axis = static_cast<int>(pNode->m_axis);
    const float coord = (&pos.x)[axis];
    const float negPlane = pNode->GetNegPlane();
    const float posPlane = pNode->GetPosPlane();
    const float distToNeg = coord - negPlane;
    const float distToPos = posPlane - coord;

    const KDNode<PrimType>* pNegChild = pNode->GetNegChild();
    const KDNode<PrimType>* pPosChild = pNode->GetPosChild();

    if (distToNeg <= distToPos) {
        if (distToNeg < bestDist) {
            GetClosestPrimToPos(pNegChild, pos, bestPrim, bestDist, pCtx);
        }
        if (distToPos < bestDist) {
            GetClosestPrimToPos(pPosChild, pos, bestPrim, bestDist, pCtx);
        }
    } else {
        if (distToPos < bestDist) {
            GetClosestPrimToPos(pPosChild, pos, bestPrim, bestDist, pCtx);
        }
        if (distToNeg < bestDist) {
            GetClosestPrimToPos(pNegChild, pos, bestPrim, bestDist, pCtx);
        }
    }
}

template void GetClosestPrimToPos<AreaRef>(
    const KDNode<AreaRef>* pNode,
    const Vector3& pos,
    AreaRef& bestPrim,
    float& bestDist,
    const AreaQueryContext* pCtx);

// 0x005ea5c0 (PDB: 0x005ed390)
template <typename PrimType>
void GetPrimsNearBox(
    const KDNode<PrimType>* pNode,
    const Box& box,
    Array<PrimType>& outPrims)
{
    if (pNode->IsLeaf()) {
        outPrims.push_back(pNode->GetPrim());
        return;
    }

    const int axis = static_cast<int>(pNode->m_axis);
    const float minCoord = (&box.m_min.x)[axis];
    const float maxCoord = (&box.m_max.x)[axis];
    const float negPlane = pNode->GetNegPlane();
    const float posPlane = pNode->GetPosPlane();

    if (minCoord <= negPlane) {
        GetPrimsNearBox(pNode->GetNegChild(), box, outPrims);
    }
    if (maxCoord >= posPlane) {
        GetPrimsNearBox(pNode->GetPosChild(), box, outPrims);
    }
}

template void GetPrimsNearBox<AreaRef>(
    const KDNode<AreaRef>* pNode,
    const Box& box,
    Array<AreaRef>& outPrims);

// 0x005ea910 (PDB: 0x005ed6e0)
AreaDBase::AreaDBase()
    : m_pData(nullptr)
    , m_freeDataOnExit(false)
    , m_pHeader(nullptr)
    , m_curCenterPos(Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_bbox()
    , m_baseAreaBlockPtr(nullptr)
    , m_baseTreePtr(nullptr)
    , m_baseHeapPtr(nullptr)
    , m_baseGatewayPtr(nullptr)
    , m_basePtr(nullptr)
    , m_pDynAreaHeapAllocator(nullptr)
    , m_obstacles()
    , m_gateways()
    , m_islandMap()
    , m_buildIslandMap()
    , m_debugLines()
{
    std::memset(m_pad004, 0, sizeof(m_pad004));
}

// 0x005eb150 (PDB: 0x005edf20)
AreaDBase::~AreaDBase()
{
    // Remove all remaining obstacles
    while (!m_obstacles.empty()) {
        Obstacle* pOb = *m_obstacles.begin();
        m_obstacles.erase(m_obstacles.begin());
        if (pOb) {
            pOb->~Obstacle();
            Alloc::Default()->Free(pOb);
        }
    }

    // Free any dynamic area arrays still attached to static areas
    if (m_baseAreaBlockPtr && m_pHeader) {
        char* pCur = m_baseAreaBlockPtr;
        char* pEnd = m_baseAreaBlockPtr + m_pHeader->m_areaBlockBytes;
        while (pCur < pEnd) {
            Area* pArea = reinterpret_cast<Area*>(pCur);
            if (pArea->m_dynAreas.m_data != nullptr) {
                const int numDyn = pArea->m_dynAreas.size();
                for (int i = 0; i < numDyn; ++i) {
                    Area* pDynArea = pArea->m_dynAreas[i].GetArea(m_basePtr);
                    if (pDynArea && pDynArea->m_dynAreas.m_data != nullptr) {
                        pDynArea->m_dynAreas.clear();
                    }
                }
                pArea->m_dynAreas.clear();
            }
            pCur += pArea->GetNumBytes();
        }
    }

    if (m_pDynAreaHeapAllocator) {
        m_pDynAreaHeapAllocator->~MemHeapAllocator();
        Alloc::Default()->Free(m_pDynAreaHeapAllocator);
        m_pDynAreaHeapAllocator = nullptr;
    }

    if (m_freeDataOnExit && m_pData) {
        Alloc::Default()->Free(m_pData);
        m_pData = nullptr;
    }
}

// 0x005eb0d0 (PDB: 0x005edea0)
AreaDBase* AreaDBase::CreateFromBinaryImage(char* pData, bool freeDataOnExit)
{
    void* mem = Alloc::Default()->Alloc(sizeof(AreaDBase), kMemTagDefault);
    if (!mem) {
        return nullptr;
    }
    AreaDBase* pDBase = new (mem) AreaDBase();
    if (!pDBase->ReadFromBinaryImage(pData, freeDataOnExit)) {
        pDBase->~AreaDBase();
        Alloc::Default()->Free(pDBase);
        return nullptr;
    }
    return pDBase;
}

// 0x005eaa80 (PDB: 0x005ed850)
bool AreaDBase::ReadFromBinaryImage(char* pData, bool freeDataOnExit)
{
    if (!pData) {
        return false;
    }

    AreaDBaseHeader* pHdr = reinterpret_cast<AreaDBaseHeader*>(pData);
    if (pHdr->m_version != 5) {
        return false;
    }

    m_pData = pData;
    m_freeDataOnExit = freeDataOnExit;
    m_pHeader = pHdr;

    m_curCenterPos = Vector3::Make(
        static_cast<float>(pHdr->m_centerPosX),
        static_cast<float>(pHdr->m_centerPosY),
        static_cast<float>(pHdr->m_centerPosZ));

    m_bbox.m_min = Vector3::Make(
        static_cast<float>(pHdr->m_boxMinX),
        static_cast<float>(pHdr->m_boxMinY),
        static_cast<float>(pHdr->m_boxMinZ));
    m_bbox.m_max = Vector3::Make(
        static_cast<float>(pHdr->m_boxMaxX),
        static_cast<float>(pHdr->m_boxMaxY),
        static_cast<float>(pHdr->m_boxMaxZ));

    m_baseAreaBlockPtr = pData + pHdr->m_areaBlockOffset;
    m_baseTreePtr = pData + pHdr->m_treeOffset;
    m_baseHeapPtr = pData + pHdr->m_dynObHeapOffset;
    m_baseGatewayPtr = pData + pHdr->m_gatewayOffset;
    m_basePtr = BasePtr(m_baseAreaBlockPtr);

    void* heapAllocMem = Alloc::Default()->Alloc(sizeof(MemHeapAllocator), kMemTagDefault);
    if (heapAllocMem) {
        m_pDynAreaHeapAllocator = new (heapAllocMem) MemHeapAllocator(
            m_baseHeapPtr,
            static_cast<unsigned int>(pHdr->m_dynObHeapBytes),
            8u);
    } else {
        m_pDynAreaHeapAllocator = nullptr;
    }

    // Initialize runtime fields of all static areas
    char* pCur = m_baseAreaBlockPtr;
    char* pEnd = m_baseAreaBlockPtr + pHdr->m_areaBlockBytes;
    while (pCur < pEnd) {
        Area* pArea = reinterpret_cast<Area*>(pCur);
        pArea->m_dynAreas.m_data = nullptr;
        pCur += pArea->GetNumBytes();
    }

    // Initialize gateways
    m_gateways.reserve(static_cast<uint32_t>(pHdr->m_numGateways));
    Gateway* pGateways = reinterpret_cast<Gateway*>(m_baseGatewayPtr);
    for (int i = 0; i < pHdr->m_numGateways; ++i) {
        Gateway* pGw = &pGateways[i];
        pGw->m_pAreaDBase = this;
        pGw->ClearSearchData();
        for (int l = 0; l < static_cast<int>(pGw->m_numLinks); ++l) {
            const int dstIdx = static_cast<int>(pGw->m_links[l].m_dstGatewayIndex);
            pGw->m_links[l].m_pDestGateway = &pGateways[dstIdx];
        }
        m_gateways.push_back(pGw);
    }

    InitializeIslandMap();
    return true;
}

// 0x005e9760 (PDB: 0x005ec530)
Vector3 AreaDBase::GetOrigCenterPos() const
{
    return Vector3::Make(
        static_cast<float>(m_pHeader->m_centerPosX),
        static_cast<float>(m_pHeader->m_centerPosY),
        static_cast<float>(m_pHeader->m_centerPosZ));
}

// 0x005e9e90 (PDB: 0x005ecc60)
void AreaDBase::RelocateCenterPos(const Vector3& newCenterPos)
{
    m_curCenterPos = newCenterPos;
}

// 0x005e9870 (PDB: 0x005ec640)
float AreaDBase::GetDistToBBox(const Vector3& pos) const
{
    const Vector3 localPos = pos - m_curCenterPos;
    return GetDistToBox(localPos, m_bbox);
}

// 0x005e98b0 (PDB: 0x005ec680)
bool AreaDBase::RayCastThroughAreas(
    const Vector3& startPos,
    const Vector3& endPos,
    Area* pStartArea,
    Vector3* pOutHitPos,
    Area** pOutLastArea) const
{
    Vector3 curStart = startPos - m_curCenterPos;
    const Vector3 localEnd = endPos - m_curCenterPos;

    Area* pCurArea = pStartArea;
    if (!pCurArea) {
        pCurArea = GetClosestAreaToPos(startPos, nullptr);
        if (!pCurArea) {
            return false;
        }
    }

    if (!IsPosInArea2D(pCurArea, curStart)) {
        curStart = GetClosest2DPosInArea(curStart, pCurArea);
    }

    const float rayDx = localEnd.x - curStart.x;
    const float rayDy = localEnd.y - curStart.y;
    const float rayLenSq = rayDx * rayDx + rayDy * rayDy;

    Area* pPrevArea = nullptr;
    int iterCount = 0;

    while (iterCount < 256) {
        ++iterCount;
        if (IsPosInArea2D(pCurArea, localEnd)) {
            if (pOutHitPos) {
                *pOutHitPos = endPos;
            }
            if (pOutLastArea) {
                *pOutLastArea = pCurArea;
            }
            return true;
        }

        if (rayLenSq <= 1e-6f) {
            if (pOutHitPos) {
                *pOutHitPos = curStart + m_curCenterPos;
            }
            if (pOutLastArea) {
                *pOutLastArea = pCurArea;
            }
            return false;
        }

        const int numEdges = pCurArea->GetNumEdges();
        const AEdge* edges = pCurArea->GetEdges();
        const Vector3 areaOrigin = pCurArea->GetPos();

        int hitEdgeIdx = -1;
        float bestT = 1e10f;
        Vector3 bestHit = curStart;

        for (int i = 0; i < numEdges; ++i) {
            const int nextIdx = (i + 1 < numEdges) ? (i + 1) : 0;
            const Vector3 v0 = areaOrigin + edges[i].GetLocalStartPos();
            const Vector3 v1 = areaOrigin + edges[nextIdx].GetLocalStartPos();

            const float ex = v1.x - v0.x;
            const float ey = v1.y - v0.y;

            // Outward normal of CCW edge (v0->v1) is (ey, -ex); require ray to exit through edge
            const float denom = rayDx * ey - rayDy * ex;
            if (denom <= 0.0f) {
                continue;
            }

            const float relX = v0.x - curStart.x;
            const float relY = v0.y - curStart.y;
            const float t = (relX * ey - relY * ex) / denom;
            const float u = (relX * rayDy - relY * rayDx) / denom;

            if (u >= -0.001f && u <= 1.001f && t >= -0.001f && t < bestT) {
                Area* pAdj = (edges[i].m_type == 0) ? edges[i].GetAdjArea(m_basePtr) : nullptr;
                if (pAdj != pPrevArea || hitEdgeIdx < 0) {
                    bestT = t;
                    hitEdgeIdx = i;
                    bestHit = Vector3::Make(
                        curStart.x + rayDx * t,
                        curStart.y + rayDy * t,
                        areaOrigin.z);
                }
            }
        }

        if (hitEdgeIdx < 0) {
            if (pOutHitPos) {
                *pOutHitPos = curStart + m_curCenterPos;
            }
            if (pOutLastArea) {
                *pOutLastArea = pCurArea;
            }
            return false;
        }

        Area* pNextArea = (edges[hitEdgeIdx].m_type == 0)
            ? edges[hitEdgeIdx].GetAdjArea(m_basePtr)
            : nullptr;

        if (!pNextArea || pNextArea == pPrevArea) {
            if (pOutHitPos) {
                *pOutHitPos = bestHit + m_curCenterPos;
            }
            if (pOutLastArea) {
                *pOutLastArea = pCurArea;
            }
            return false;
        }

        pPrevArea = pCurArea;
        pCurArea = pNextArea;
    }

    if (pOutHitPos) {
        *pOutHitPos = curStart + m_curCenterPos;
    }
    if (pOutLastArea) {
        *pOutLastArea = pCurArea;
    }
    return false;
}

// 0x005e9cd0 (PDB: 0x005ecaa0)
IRT AreaDBase::GetIRT(uint8_t island) const
{
    return m_islandMap.GetIRT(island);
}

// 0x005e9ce0 (PDB: 0x005ecab0)
bool AreaDBase::CheckReachabilityBetweenAreas(const Area* pAreaA, const Area* pAreaB) const
{
    if (!pAreaA || !pAreaB) {
        return false;
    }
    const IRT irt = m_islandMap.GetIRT(pAreaA->GetIsland());
    return irt.IsIslandReachable(pAreaB->GetIsland());
}

// 0x005e9d40 (PDB: 0x005ecb10)
Vector3 AreaDBase::SnapPosIntoAreaGCoord(const Vector3& worldPos, const Area* pArea) const
{
    const Vector3 localPos = worldPos - m_curCenterPos;
    const Vector3 snapped = SnapPosIntoArea(localPos, pArea);
    return snapped + m_curCenterPos;
}

// 0x005e9dc0 (PDB: 0x005ecb90)
float AreaDBase::GetDistInside(const Vector3& worldPos, const Area* pArea) const
{
    if (!pArea) {
        return -1e10f;
    }

    const Vector3 localPos = worldPos - m_curCenterPos;
    const Vector3 areaPos = pArea->GetPos();
    const int numEdges = pArea->GetNumEdges();
    const AEdge* edges = pArea->GetEdges();

    float minDist = 1e10f;
    for (int i = 0; i < numEdges; ++i) {
        const int nextIdx = (i + 1 < numEdges) ? (i + 1) : 0;
        const Vector3 v0 = areaPos + edges[i].GetLocalStartPos();
        const Vector3 v1 = areaPos + edges[nextIdx].GetLocalStartPos();

        const float ex = v1.x - v0.x;
        const float ey = v1.y - v0.y;
        const float len = std::sqrt(ex * ex + ey * ey);
        if (len > 1e-6f) {
            // Signed distance to inward side of CCW edge (v0->v1)
            const float signedDist = ((localPos.y - v0.y) * ex - (localPos.x - v0.x) * ey) / len;
            if (signedDist < minDist) {
                minDist = signedDist;
            }
        }
    }
    return minDist;
}

// 0x005e9e60 (PDB: 0x005ecc30)
uint8_t AreaDBase::GetBuildIsland(uint8_t island) const
{
    return m_buildIslandMap.GetBuildIsland(island);
}

// 0x005e9e70 (PDB: 0x005ecc40)
void AreaDBase::SetBuildIsland(uint8_t island, uint8_t buildIsland)
{
    m_buildIslandMap.SetBuildIsland(island, buildIsland);
}

// 0x005ea230 (PDB: 0x005ed000)
void AreaDBase::ClearDebugDrawCache()
{
    m_debugLines.size = 0;
}

// 0x005ea240 (PDB: 0x005ed010)
Area* AreaDBase::GetClosestReachableDynAreaInStaticArea(
    const Vector3& localPos,
    Area* pStaticArea,
    const IRT* pIRT,
    float* pOutDist) const
{
    if (!pStaticArea) {
        return nullptr;
    }

    if (pStaticArea->m_dynAreas.m_data == nullptr) {
        if (pIRT && !pIRT->IsIslandReachable(pStaticArea->GetIsland())) {
            return nullptr;
        }
        if (pOutDist) {
            const Vector3 closest = GetClosest2DPosInArea(localPos, pStaticArea);
            const Vector3 diff = localPos - closest;
            *pOutDist = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
        }
        return pStaticArea;
    }

    AreaQueryContext ctx;
    ctx.m_basePtr = m_basePtr;
    ctx.m_pIRT = pIRT;

    Area* pBestArea = nullptr;
    float bestDist = 1e10f;
    const int numDyn = pStaticArea->m_dynAreas.size();
    for (int i = 0; i < numDyn; ++i) {
        const AreaRef ref = pStaticArea->m_dynAreas[i];
        const float dist = ref.GetDistanceToPos(localPos, &ctx);
        if (dist < bestDist) {
            bestDist = dist;
            pBestArea = ref.GetArea(m_basePtr);
        }
    }

    if (pOutDist) {
        *pOutDist = bestDist;
    }
    return pBestArea;
}

// 0x005ea380 (PDB: 0x005ed150)
Area* AreaDBase::GetClosestReachableAreaToPos(
    const Vector3& worldPos,
    const Area* pReachableFromArea,
    float* pOutDist) const
{
    if (!m_baseTreePtr) {
        return nullptr;
    }

    const Vector3 localPos = worldPos - m_curCenterPos;
    IRT irt;
    AreaQueryContext ctx;
    ctx.m_basePtr = m_basePtr;
    if (pReachableFromArea) {
        irt = m_islandMap.GetIRT(pReachableFromArea->GetIsland());
        ctx.m_pIRT = &irt;
    } else {
        ctx.m_pIRT = nullptr;
    }

    AreaRef bestRef;
    float bestDist = 1e10f;
    GetClosestPrimToPos(
        reinterpret_cast<const AreaKDNode*>(m_baseTreePtr),
        localPos,
        bestRef,
        bestDist,
        &ctx);

    Area* pStaticArea = bestRef.GetArea(m_basePtr);
    if (!pStaticArea) {
        if (pOutDist) {
            *pOutDist = bestDist;
        }
        return nullptr;
    }

    if (pStaticArea->m_dynAreas.m_data == nullptr) {
        if (pOutDist) {
            *pOutDist = bestDist;
        }
        return pStaticArea;
    }

    return GetClosestReachableDynAreaInStaticArea(localPos, pStaticArea, ctx.m_pIRT, pOutDist);
}

// 0x005ea440 (PDB: 0x005ed210)
Area* AreaDBase::GetClosestStaticAreaToPos(const Vector3& worldPos, float* pOutDist) const
{
    if (!m_baseTreePtr) {
        return nullptr;
    }

    const Vector3 localPos = worldPos - m_curCenterPos;
    AreaQueryContext ctx;
    ctx.m_basePtr = m_basePtr;
    ctx.m_pIRT = nullptr;

    AreaRef bestRef;
    float bestDist = 1e10f;
    GetClosestPrimToPos(
        reinterpret_cast<const AreaKDNode*>(m_baseTreePtr),
        localPos,
        bestRef,
        bestDist,
        &ctx);

    if (pOutDist) {
        *pOutDist = bestDist;
    }
    return bestRef.GetArea(m_basePtr);
}

// 0x005ea4e0 (PDB: 0x005ed2b0)
Area* AreaDBase::GetClosestAreaToPos(const Vector3& worldPos, float* pOutDist) const
{
    Area* pStaticArea = GetClosestStaticAreaToPos(worldPos, pOutDist);
    if (!pStaticArea || pStaticArea->m_dynAreas.m_data == nullptr) {
        return pStaticArea;
    }
    const Vector3 localPos = worldPos - m_curCenterPos;
    return GetClosestDynAreaInStaticArea(localPos, pStaticArea, pOutDist);
}

// 0x005ea540 (PDB: 0x005ed310)
void AreaDBase::GetIslandsInUse(IDSet& outSet) const
{
    ActiveAreaCursor cursor(
        m_baseAreaBlockPtr,
        m_baseAreaBlockPtr + m_pHeader->m_areaBlockBytes,
        m_basePtr);
    while (cursor.IsValid()) {
        Area* pArea = *cursor;
        if (pArea) {
            outSet.MarkIDAsUsed(static_cast<int>(pArea->GetIsland()));
        }
        ++cursor;
    }
}

// 0x005ea690 (PDB: 0x005ed460)
Area* AreaDBase::GetClosestDynAreaInStaticArea(
    const Vector3& localPos,
    Area* pStaticArea,
    float* pOutDist) const
{
    return GetClosestReachableDynAreaInStaticArea(localPos, pStaticArea, nullptr, pOutDist);
}

// 0x005ea750 (PDB: 0x005ed520)
Path* AreaDBase::GetNewPath(
    const Vector3& startPos,
    Area* pStartArea,
    const Vector3& endPos,
    Area* pEndArea,
    const PathGenSpec& spec) const
{
    if (!pStartArea || !pEndArea) {
        return nullptr;
    }

    if (!CheckReachabilityBetweenAreas(pStartArea, pEndArea)) {
        return nullptr;
    }

    const Vector3 localStart = SnapPosIntoArea(startPos - m_curCenterPos, pStartArea);
    const Vector3 localEnd = SnapPosIntoArea(endPos - m_curCenterPos, pEndArea);

    Array<APLink> areaPath;
    FindAreaPath(pStartArea, pEndArea, localStart, localEnd, spec, m_basePtr, areaPath);
    if (areaPath.size == 0) {
        return nullptr;
    }

    static constexpr float kDefaultAgentRadius = 160.0f; // 0x00f18778
    Path* pPath = GeneratePolylinePathWithinAreaPath(
        localStart,
        localEnd,
        areaPath,
        kDefaultAgentRadius,
        m_basePtr);
    if (!pPath) {
        return nullptr;
    }

    // Offset all segments from DB-local coordinates to world coordinates
    for (uint32_t i = 0; i < pPath->m_segments.size; ++i) {
        pPath->m_segments[i].m_startPos = pPath->m_segments[i].m_startPos + m_curCenterPos;
        pPath->m_segments[i].m_endPos = pPath->m_segments[i].m_endPos + m_curCenterPos;
    }
    return pPath;
}

// 0x005ea9a0 (PDB: 0x005ed770)
Gateway* AreaDBase::GetGatewayWithName(const char* name) const
{
    if (!name) {
        return nullptr;
    }
    for (uint32_t i = 0; i < m_gateways.size; ++i) {
        Gateway* pGw = m_gateways[i];
        if (pGw && std::strcmp(pGw->m_name, name) == 0) {
            return pGw;
        }
    }
    return nullptr;
}

// 0x005ead60 (PDB: 0x005edb30)
void AreaDBase::GetAreasIntersectingSphere(
    const Vector3& worldPos,
    float radius,
    Array<Area*>& outAreas) const
{
    if (!m_baseTreePtr) {
        return;
    }

    static constexpr float kLowerZMargin = 288.0f;
    static constexpr float kUpperZMargin = 576.0f; // 0x00f18770

    const Vector3 localPos = worldPos - m_curCenterPos;
    Box queryBox;
    queryBox.m_min = Vector3::Make(localPos.x - radius, localPos.y - radius, localPos.z - kLowerZMargin);
    queryBox.m_max = Vector3::Make(localPos.x + radius, localPos.y + radius, localPos.z + kUpperZMargin);

    Array<AreaRef> candidates;
    GetPrimsNearBox(reinterpret_cast<const AreaKDNode*>(m_baseTreePtr), queryBox, candidates);

    const float radiusSq = radius * radius;
    for (uint32_t i = 0; i < candidates.size; ++i) {
        Area* pArea = candidates[i].GetArea(m_basePtr);
        if (!pArea) {
            continue;
        }

        // Deduplicate
        bool alreadyPresent = false;
        for (uint32_t j = 0; j < outAreas.size; ++j) {
            if (outAreas[j] == pArea) {
                alreadyPresent = true;
                break;
            }
        }
        if (alreadyPresent) {
            continue;
        }

        const Vector3 areaPos = pArea->GetPos();
        if (areaPos.z < queryBox.m_min.z || areaPos.z > queryBox.m_max.z) {
            continue;
        }

        const Vector3 closest = GetClosest2DPosInArea(localPos, pArea);
        const float dx = localPos.x - closest.x;
        const float dy = localPos.y - closest.y;
        if (dx * dx + dy * dy <= radiusSq) {
            outAreas.push_back(pArea);
        }
    }
}

// 0x005eafd0 (PDB: 0x005edda0)
Obstacle* AreaDBase::CreateObstacle(const Vector3& pos, const Euler& rot, const Box& bbox)
{
    void* mem = Alloc::Default()->Alloc(sizeof(Obstacle), kMemTagDefault);
    if (!mem) {
        return nullptr;
    }

    const Vector3 localPos = pos - m_curCenterPos;
    Obstacle* pObstacle = new (mem) Obstacle(localPos, rot, bbox, this);

    Array<Area*> affectedAreas;
    GetAreasIntersectingSphere(pos, pObstacle->m_radius2d, affectedAreas);

    if (affectedAreas.size == 0) {
        pObstacle->~Obstacle();
        Alloc::Default()->Free(pObstacle);
        return nullptr;
    }

    UpdateGraphForObstacleAddition(pObstacle, affectedAreas);
    m_obstacles.push_back(pObstacle);
    return pObstacle;
}

// 0x005eb6b0 (PDB: 0x005ee480)
void AreaDBase::RemoveObstacle(Obstacle* pObstacle)
{
    if (!pObstacle) {
        return;
    }

    pObstacle->RemoveObstacleFromGraph();

    for (auto it = m_obstacles.begin(); it != m_obstacles.end(); ++it) {
        if (*it == pObstacle) {
            m_obstacles.erase(it);
            break;
        }
    }

    pObstacle->~Obstacle();
    Alloc::Default()->Free(pObstacle);
}

// 0x005eb2f0 (PDB: 0x005ee0c0)
Vector3 AreaDBase::SnapPosInsideAreaByRadius(
    const Vector3& worldPos,
    const Area* pArea,
    float radius) const
{
    if (!pArea) {
        return worldPos;
    }

    Vector3 localPos = worldPos - m_curCenterPos;
    if (!IsPosInArea2D(pArea, localPos)) {
        localPos = GetClosest2DPosInArea(localPos, pArea);
    }

    List<Area*> visitedAreas;
    Array<LineSegment> obstacleEdges;
    FloodFillToFindObstacleEdgesWithinDist2D(
        localPos,
        const_cast<Area*>(pArea),
        radius,
        m_basePtr,
        visitedAreas,
        obstacleEdges);

    // Push localPos away from nearby obstacle edges up to 4 relaxation passes
    const float radiusSq = radius * radius;
    for (int iter = 0; iter < 4; ++iter) {
        bool moved = false;
        for (uint32_t i = 0; i < obstacleEdges.size; ++i) {
            const Vector3 closest = GetClosestPointToLineSegment(
                localPos,
                obstacleEdges[i].m_v0,
                obstacleEdges[i].m_v1);
            const float dx = localPos.x - closest.x;
            const float dy = localPos.y - closest.y;
            const float distSq = dx * dx + dy * dy;
            if (distSq < radiusSq) {
                const float dist = std::sqrt(distSq);
                float nx = 0.0f;
                float ny = 0.0f;
                if (dist > 0.001f) {
                    nx = dx / dist;
                    ny = dy / dist;
                } else {
                    const float ex = obstacleEdges[i].m_v1.x - obstacleEdges[i].m_v0.x;
                    const float ey = obstacleEdges[i].m_v1.y - obstacleEdges[i].m_v0.y;
                    const float elen = std::sqrt(ex * ex + ey * ey);
                    if (elen > 0.001f) {
                        nx = -ey / elen;
                        ny = ex / elen;
                    }
                }
                const float push = (radius - dist) + 0.001f;
                localPos.x += nx * push;
                localPos.y += ny * push;
                moved = true;
            }
        }
        if (!moved) {
            break;
        }
    }

    if (!IsPosInArea2D(pArea, localPos)) {
        localPos = GetClosest2DPosInArea(localPos, pArea);
    }

    return localPos + m_curCenterPos;
}

} // namespace cdc
