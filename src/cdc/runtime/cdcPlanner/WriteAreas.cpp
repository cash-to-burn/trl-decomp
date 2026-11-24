#include "cdc/runtime/cdcPlanner/WriteAreas.h"
#include "cdc/runtime/cdcPlanner/PlanMath.h"

namespace cdc {

namespace {

inline bool ExactPosEq(const Vector3& a, const Vector3& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

inline int GetNumBytesForBuildArea(const BuildArea* pBuildArea)
{
    if (pBuildArea->m_polyline.m_pts.empty()) {
        return 0;
    }
    const int numPts = static_cast<int>(pBuildArea->m_polyline.m_pts.size());
    const int numPortals = static_cast<int>(pBuildArea->m_portalLinks.size);
    return static_cast<int>(sizeof(Area)) + (numPts - 1) * static_cast<int>(sizeof(AEdge)) + numPortals * static_cast<int>(sizeof(APortal));
}

} // namespace

// 0x005f7910 (PDB: 0x005fa700)
void ConstructArea(const BuildArea* pBuildArea, Area* pArea, const Vector3& origin, int surfaceIndex)
{
    const Vector3 center = CalcCentroid(pBuildArea->m_polyline);
    const Vector3 rel = Vector3::Make(center.x - origin.x, center.y - origin.y, center.z - origin.z);

    const int qx = static_cast<int>(Round(rel.x * (1.0f / 128.0f)) * 128.0f) >> 7;
    const int qy = static_cast<int>(Round(rel.y * (1.0f / 128.0f)) * 128.0f) >> 7;
    const int qz = static_cast<int>(Round(rel.z * (1.0f / 32.0f)) * 32.0f) >> 5;

    pArea->m_posX = qx;
    pArea->m_posY = qy;
    pArea->m_posZ = qz;

    const int numPts = static_cast<int>(pBuildArea->m_polyline.m_pts.size());
    pArea->m_numEdges = static_cast<uint16_t>((numPts - 1) & 0x3f);
    pArea->m_hasPortals = (pBuildArea->m_portalLinks.size != 0) ? 1u : 0u;
    pArea->m_island = static_cast<uint16_t>(surfaceIndex & 0xff);
    pArea->m_searchCost = 0x7fffu;
    pArea->m_inOpenList = 1u;
}

// 0x005f7a70 (PDB: 0x005fa860)
void ConstructPortal(
    const PortalLink& link,
    const Area* /*pArea*/,
    APortal* pPortal,
    const Vector3& origin,
    BatchMap<BuildArea*, AreaRef>& areaMap)
{
    const Vector3 rel = Vector3::Make(
        link.m_srcPos.x - origin.x,
        link.m_srcPos.y - origin.y,
        link.m_srcPos.z - origin.z);

    pPortal->m_srcX = static_cast<int16_t>(static_cast<int>(rel.x) >> 3);
    pPortal->m_lastPortal = 0;
    pPortal->m_srcY = static_cast<int16_t>(static_cast<int>(rel.y) >> 3);
    pPortal->m_srcZ = static_cast<int16_t>(static_cast<int>(rel.z) >> 3);
    pPortal->m_usable = link.m_usable ? 1u : 0u;

    if (link.m_pDstArea != nullptr) {
        const int idx = areaMap.Find(link.m_pDstArea);
        pPortal->m_adjAreaRef = areaMap.m_array[idx].second;
    } else {
        pPortal->m_adjAreaRef.m_offset = AreaRef::kInvalidOffset;
    }

    pPortal->m_userData = link.m_userData;
    pPortal->m_portalID = link.m_portalID & 0x1ffu;
    pPortal->m_siblingPortalIndex = static_cast<uint16_t>(link.m_siblingPortalIndex) & 0x7fu;
}

// 0x005f7b50 (PDB: 0x005fa940)
BuildArea* GetAdjBuildAreaForEdge(const BuildArea* pArea, const Vector3& p0, const Vector3& p1)
{
    for (uint32_t i = 0; i < pArea->m_adjBuildAreas.size; ++i) {
        BuildArea* pAdj = pArea->m_adjBuildAreas[i];
        if (pAdj->m_polyline.m_pts.empty()) {
            continue;
        }

        List<PolySeg>::const_iterator it = pAdj->m_polyline.m_pts.begin();
        Vector3 prevPos = it->m_startPos;
        ++it;

        while (it != pAdj->m_polyline.m_pts.end()) {
            const Vector3 curPos = it->m_startPos;
            if ((ExactPosEq(prevPos, p0) && ExactPosEq(curPos, p1)) ||
                (ExactPosEq(curPos, p0) && ExactPosEq(prevPos, p1))) {
                return pAdj;
            }
            prevPos = curPos;
            ++it;
        }
    }

    return nullptr;
}

// 0x005f7ce0 (PDB: 0x005faad0)
void WriteBinaryArea(
    const BuildArea* pBuildArea,
    const Vector3& origin,
    int surfaceIndex,
    BatchMap<BuildArea*, AreaRef>& areaMap,
    Array<char>& outBuf)
{
    if (pBuildArea->m_polyline.m_pts.empty()) {
        return;
    }

    const int bytesNeeded = GetNumBytesForBuildArea(pBuildArea);
    const uint32_t oldSize = outBuf.size;
    const uint32_t newSize = oldSize + static_cast<uint32_t>(bytesNeeded);
    if (newSize > outBuf.capacity) {
        const uint32_t doubled = oldSize * 2u;
        outBuf.reserve((doubled > newSize) ? doubled : newSize);
    }
    outBuf.resize(newSize, 0);

    Area* pArea = reinterpret_cast<Area*>(outBuf.data + oldSize);
    ConstructArea(pBuildArea, pArea, origin, surfaceIndex);

    AEdge* pEdge = reinterpret_cast<AEdge*>(pArea + 1);
    List<PolySeg>::const_iterator cur = pBuildArea->m_polyline.m_pts.begin();
    List<PolySeg>::const_iterator next = cur;
    ++next;

    while (next != pBuildArea->m_polyline.m_pts.end()) {
        const Vector3 p0 = cur->m_startPos;
        const Vector3 p1 = next->m_startPos;

        AreaRef adjRef;
        adjRef.m_offset = AreaRef::kInvalidOffset;
        BuildArea* pAdj = GetAdjBuildAreaForEdge(pBuildArea, p0, p1);
        if (pAdj != nullptr) {
            const int idx = areaMap.Find(pAdj);
            adjRef = areaMap.m_array[idx].second;
        }

        const Vector3 areaCenter = pArea->GetPos();
        const Vector3 areaOrigin = Vector3::Make(
            origin.x + areaCenter.x,
            origin.y + areaCenter.y,
            origin.z + areaCenter.z);
        const Vector3 rel = Vector3::Make(
            p0.x - areaOrigin.x,
            p0.y - areaOrigin.y,
            p0.z - areaOrigin.z);

        pEdge->m_startX = static_cast<int16_t>(static_cast<int>(rel.x) >> 3);
        pEdge->m_startY = static_cast<int16_t>(static_cast<int>(rel.y) >> 3);
        pEdge->m_type = static_cast<uint16_t>(cur->m_typeData & 0x7u);
        pEdge->m_adjAreaRef = adjRef;

        ++pEdge;
        ++cur;
        ++next;
    }

    APortal* pPortal = reinterpret_cast<APortal*>(pEdge);
    const int numPortals = static_cast<int>(pBuildArea->m_portalLinks.size);
    for (int i = 0; i < numPortals; ++i) {
        ConstructPortal(pBuildArea->m_portalLinks[i], pArea, pPortal, origin, areaMap);
        if (i == numPortals - 1) {
            pPortal->m_lastPortal = 1u;
        }
        ++pPortal;
    }
}

// 0x005f7f00 (PDB: 0x005facf0)
int GetNumBytesForBinaryImage(const Array<AreaSet*>& areaSets)
{
    int totalBytes = 0;
    for (uint32_t i = 0; i < areaSets.size; ++i) {
        const AreaSet* pSet = areaSets[i];
        for (uint32_t j = 0; j < pSet->m_buildAreas.size; ++j) {
            totalBytes += GetNumBytesForBuildArea(pSet->m_buildAreas[j]);
        }
    }
    return totalBytes;
}

// 0x005f7f90 (PDB: 0x005fad80)
bool WriteBinaryAreaBlock(
    const Array<AreaSet*>& areaSets,
    const Vector3& origin,
    Array<char>& outBuf,
    int baseByteOffset,
    BatchMap<BuildArea*, AreaRef>& areaMap)
{
    int byteOffset = 0;
    for (uint32_t i = 0; i < areaSets.size; ++i) {
        const AreaSet* pSet = areaSets[i];
        for (uint32_t j = 0; j < pSet->m_buildAreas.size; ++j) {
            BuildArea* pArea = pSet->m_buildAreas[j];
            const int totalOffset = byteOffset + baseByteOffset;
            if (totalOffset >= 0x3fffc || (totalOffset & 3) != 0) {
                return false;
            }
            AreaRef ref(static_cast<uint16_t>(totalOffset >> 2));
            areaMap.Insert(pArea, ref);
            byteOffset += GetNumBytesForBuildArea(pArea);
        }
    }

    areaMap.Sort();
    outBuf.reserve(static_cast<uint32_t>(byteOffset));

    for (uint32_t i = 0; i < areaSets.size; ++i) {
        const AreaSet* pSet = areaSets[i];
        for (uint32_t j = 0; j < pSet->m_buildAreas.size; ++j) {
            WriteBinaryArea(pSet->m_buildAreas[j], origin, static_cast<int>(i), areaMap, outBuf);
        }
    }

    return true;
}

} // namespace cdc
