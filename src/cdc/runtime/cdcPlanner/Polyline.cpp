#include "cdc/runtime/cdcPlanner/Polyline.h"
#include "cdc/runtime/cdcPlanner/PlanMath.h"
#include <cfloat>
#include <cmath>

namespace cdc {

namespace {

inline float Dot3(const Vector3& a, const Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vector3 Cross3(const Vector3& a, const Vector3& b)
{
    return Vector3::Make(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x);
}

inline float Length3(const Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline Vector3 SafeNormalize3(const Vector3& v)
{
    const float len = Length3(v);
    if (len > 0.0f) {
        const float inv = 1.0f / len;
        return Vector3::Make(v.x * inv, v.y * inv, v.z * inv);
    }
    return Vector3::Make(0.0f, 0.0f, 0.0f);
}

inline bool ExactPosEq(const Vector3& a, const Vector3& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

} // namespace

// 0x005f66e0
Polyline::Polyline()
    : m_pts()
{
}

// 0x005f66f0 (PDB: 0x005f9540)
Polyline::Polyline(const Polyline& other)
    : m_pts(other.m_pts)
{
}

// 0x005f65d0 (PDB: 0x005f9430)
void Polyline::Swap(Polyline& other)
{
    List<PolySeg> tmp;
    tmp.splice(tmp.begin(), other.m_pts, other.m_pts.begin(), other.m_pts.end());
    other.m_pts.splice(other.m_pts.begin(), m_pts, m_pts.begin(), m_pts.end());
    m_pts.splice(m_pts.begin(), tmp, tmp.begin(), tmp.end());
}

// 0x005f6900 (PDB: 0x005f9750)
void Polyline::Reverse()
{
    List<PolySeg> rev;
    List<PolySeg>::iterator it = m_pts.end();
    while (it != m_pts.begin()) {
        --it;
        rev.push_back(*it);
    }
    m_pts.clear();
    for (List<PolySeg>::const_iterator rit = rev.begin(); rit != rev.end(); ++rit) {
        m_pts.push_back(*rit);
    }
}

// 0x005f69c0 (PDB: 0x005f9860)
BuildArea::BuildArea()
    : m_polyline()
    , m_adjBuildAreas()
    , m_portalLinks()
{
}

// 0x005f6660 (PDB: 0x005f94c0)
void BuildArea::AddIfAdj(BuildArea* pOther)
{
    List<PolySeg>::iterator iterA;
    List<PolySeg>::iterator iterB;
    if (GetSharedEdgeIters(m_polyline, pOther->m_polyline, iterA, iterB)) {
        m_adjBuildAreas.push_back(pOther);
    }
}

// 0x005e56e0 (PDB: 0x005f9810)
void BuildArea::RemoveAdj(BuildArea* pOther)
{
    for (uint32_t i = 0; i < m_adjBuildAreas.size; ++i) {
        if (m_adjBuildAreas[i] == pOther) {
            m_adjBuildAreas.erase(m_adjBuildAreas.begin() + i, m_adjBuildAreas.begin() + i + 1);
            return;
        }
    }
}

// 0x005e4d90
AreaSet::AreaSet()
    : m_buildAreas()
{
}

// 0x005f6f30 (PDB: 0x005f9dd0)
AreaSet::~AreaSet()
{
    for (uint32_t i = 0; i < m_buildAreas.size; ++i) {
        delete m_buildAreas[i];
    }
}

// 0x005f5700 (PDB: 0x005f8560)
bool DoesLineSegementIntersectPolylineSection(
    const Vector3& p0,
    const Vector3& p1,
    const List<PolySeg>::const_iterator& startIter,
    const List<PolySeg>::const_iterator& endIter,
    OverlapSpec overlapSpec)
{
    static constexpr float kMaxZOverlap = 576.0f;

    const float minZ = ((p0.z < p1.z) ? p0.z : p1.z) - kMaxZOverlap;
    const float maxZ = ((p0.z > p1.z) ? p0.z : p1.z) + kMaxZOverlap;
    const Vector3 up = Vector3::Make(0.0f, 0.0f, 1.0f);
    const Vector3 segDir = Vector3::Make(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);

    List<PolySeg>::const_iterator cur = startIter;
    while (cur != endIter) {
        List<PolySeg>::const_iterator prev = cur;
        ++cur;

        const Vector3 e0 = prev->m_startPos;
        const Vector3 e1 = cur->m_startPos;

        if (overlapSpec == CHECK_3D_OVERLAP) {
            if (e0.z < minZ && e1.z < minZ) {
                continue;
            }
            if (e0.z > maxZ && e1.z > maxZ) {
                continue;
            }
        }

        const Vector3 edgeDir = Vector3::Make(e1.x - e0.x, e1.y - e0.y, e1.z - e0.z);
        const Vector3 planeNormal = SafeNormalize3(Cross3(up, edgeDir));
        const float denom = Dot3(segDir, planeNormal);
        if (denom == 0.0f) {
            continue;
        }

        const Vector3 relStart = Vector3::Make(e0.x - p0.x, e0.y - p0.y, e0.z - p0.z);
        const float t = Dot3(relStart, planeNormal) / denom;
        if (t < 0.0f || t > 1.0f) {
            continue;
        }

        const Vector3 hitPos = Vector3::Make(
            p0.x + segDir.x * t,
            p0.y + segDir.y * t,
            p0.z + segDir.z * t);

        const Vector3 edge2D = Vector3::Make(edgeDir.x, edgeDir.y, 0.0f);
        const float edgeLen2D = Length3(edge2D);
        if (edgeLen2D <= 0.0f) {
            continue;
        }

        const Vector3 edgeDir2D = Vector3::Make(edge2D.x / edgeLen2D, edge2D.y / edgeLen2D, 0.0f);
        const Vector3 hitRel = Vector3::Make(hitPos.x - e0.x, hitPos.y - e0.y, hitPos.z - e0.z);
        const float s = Dot3(hitRel, edgeDir2D) / edgeLen2D;

        if (prev == startIter) {
            if (s <= 0.01f) {
                continue;
            }
        } else if (s < 0.0f) {
            continue;
        }

        if (cur == endIter) {
            if (s >= 0.99f) {
                continue;
            }
        } else if (s > 1.0f) {
            continue;
        }

        if (overlapSpec == CHECK_3D_OVERLAP) {
            const float edgeHitZ = e0.z + edgeDir.z * s;
            if (std::fabs(edgeHitZ - hitPos.z) >= kMaxZOverlap) {
                continue;
            }
        }

        return true;
    }

    return false;
}

// 0x005f5b20 (PDB: 0x005f8980)
bool DoesLineSegementIntersectPolyline(
    const Vector3& p0,
    const Vector3& p1,
    const Polyline& polyline,
    const List<PolySeg>::const_iterator& splitIter,
    OverlapSpec overlapSpec)
{
    if (polyline.m_pts.empty()) {
        return false;
    }

    List<PolySeg>::const_iterator lastIter = polyline.m_pts.end();
    --lastIter;

    if (DoesLineSegementIntersectPolylineSection(p0, p1, polyline.m_pts.begin(), splitIter, overlapSpec)) {
        return true;
    }
    if (DoesLineSegementIntersectPolylineSection(p0, p1, splitIter, lastIter, overlapSpec)) {
        return true;
    }
    return false;
}

// 0x005f5b90 (PDB: 0x005f89f0)
bool DoesLineSegementIntersectPolyline(
    const Vector3& p0,
    const Vector3& p1,
    const Polyline& polyline,
    OverlapSpec overlapSpec)
{
    if (polyline.m_pts.empty()) {
        return false;
    }

    List<PolySeg>::const_iterator lastIter = polyline.m_pts.end();
    --lastIter;

    return DoesLineSegementIntersectPolylineSection(p0, p1, polyline.m_pts.begin(), lastIter, overlapSpec);
}

// 0x005f5bd0 (PDB: 0x005f8a30)
bool GetSharedEdgeIters(
    Polyline& polyA,
    Polyline& polyB,
    List<PolySeg>::iterator& iterA,
    List<PolySeg>::iterator& iterB)
{
    for (iterA = polyA.m_pts.begin(); iterA != polyA.m_pts.end(); ++iterA) {
        for (iterB = polyB.m_pts.begin(); iterB != polyB.m_pts.end(); ++iterB) {
            if (ExactPosEq(iterA->m_startPos, iterB->m_startPos)) {
                List<PolySeg>::iterator nextA = iterA;
                ++nextA;
                if (nextA != polyA.m_pts.end() && iterB != polyB.m_pts.begin()) {
                    List<PolySeg>::iterator prevB = iterB;
                    --prevB;
                    if (ExactPosEq(nextA->m_startPos, prevB->m_startPos)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// 0x005f5cc0 (PDB: 0x005f8b20)
void ComputeAreas(const Polyline& poly, float& outArea, Vector3& outWeightedCentroid)
{
    outArea = 0.0f;
    outWeightedCentroid = Vector3::Make(0.0f, 0.0f, 0.0f);

    if (poly.m_pts.size() < 4) {
        return;
    }

    List<PolySeg>::const_iterator lastIter = poly.m_pts.end();
    --lastIter;

    List<PolySeg>::const_iterator it0 = poly.m_pts.begin();
    const Vector3 v0 = it0->m_startPos;

    List<PolySeg>::const_iterator it1 = it0;
    ++it1;
    List<PolySeg>::const_iterator it2 = it1;
    ++it2;

    while (it2 != lastIter) {
        const Vector3 v1 = it1->m_startPos;
        const Vector3 v2 = it2->m_startPos;

        const Vector3 e1 = Vector3::Make(v1.x - v0.x, v1.y - v0.y, v1.z - v0.z);
        const Vector3 e2 = Vector3::Make(v2.x - v0.x, v2.y - v0.y, v2.z - v0.z);
        const float triArea = Length3(Cross3(e1, e2)) * 0.5f;

        const Vector3 triCenter = Vector3::Make(
            (v0.x + v1.x + v2.x) / 3.0f,
            (v0.y + v1.y + v2.y) / 3.0f,
            (v0.z + v1.z + v2.z) / 3.0f);

        outArea += triArea;
        outWeightedCentroid.x += triCenter.x * triArea;
        outWeightedCentroid.y += triCenter.y * triArea;
        outWeightedCentroid.z += triCenter.z * triArea;

        ++it1;
        ++it2;
    }
}

// 0x005f5e00 (PDB: 0x005f8c60)
Vector3 CalcCentroid(const Polyline& poly)
{
    if (poly.m_pts.size() < 4) {
        return Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    float area = 0.0f;
    Vector3 weightedSum = Vector3::Make(0.0f, 0.0f, 0.0f);
    ComputeAreas(poly, area, weightedSum);

    if (area > 0.0f) {
        return Vector3::Make(weightedSum.x / area, weightedSum.y / area, weightedSum.z / area);
    }
    return poly.m_pts.front().m_startPos;
}

// 0x005f5f30 (PDB: 0x005f8d90)
bool IsPosInsideNonConvexPolyline2D(const Polyline& poly, const Vector3& pos)
{
    bool inside = false;
    if (poly.m_pts.empty()) {
        return false;
    }

    List<PolySeg>::const_iterator cur = poly.m_pts.begin();
    List<PolySeg>::const_iterator next = cur;
    ++next;

    while (next != poly.m_pts.end()) {
        const Vector3& p0 = cur->m_startPos;
        const Vector3& p1 = next->m_startPos;

        if ((p0.y <= pos.y && p1.y > pos.y) || (p1.y <= pos.y && p0.y > pos.y)) {
            const float xIntersect = ((pos.y - p0.y) / (p1.y - p0.y)) * (p1.x - p0.x) + p0.x;
            if (xIntersect > pos.x) {
                inside = !inside;
            }
        }

        ++cur;
        ++next;
    }

    return inside;
}

// 0x005f6040 (PDB: 0x005f8ea0)
float GetDistFromPosToBuildArea(const Vector3& pos, const BuildArea& area)
{
    if (area.m_polyline.m_pts.empty()) {
        return FLT_MAX;
    }

    List<PolySeg>::const_iterator it = area.m_polyline.m_pts.begin();
    float minZ = it->m_startPos.z;
    float maxZ = minZ;

    for (List<PolySeg>::const_iterator zit = it; zit != area.m_polyline.m_pts.end(); ++zit) {
        const float z = zit->m_startPos.z;
        if (z < minZ) {
            minZ = z;
        }
        if (z > maxZ) {
            maxZ = z;
        }
    }

    float bestDist = 0.0f;
    if (pos.z > maxZ) {
        bestDist = pos.z - maxZ;
    }
    if (pos.z < minZ) {
        bestDist = minZ - pos.z;
    }

    const Vector3 up = Vector3::Make(0.0f, 0.0f, 1.0f);
    Vector3 prevPos = it->m_startPos;
    ++it;

    while (it != area.m_polyline.m_pts.end()) {
        const Vector3 curPos = it->m_startPos;
        const Vector3 edge = Vector3::Make(curPos.x - prevPos.x, curPos.y - prevPos.y, curPos.z - prevPos.z);
        const Vector3 outNormal = SafeNormalize3(Cross3(edge, up));
        const Vector3 relPos = Vector3::Make(pos.x - prevPos.x, pos.y - prevPos.y, pos.z - prevPos.z);
        const float planeDist = Dot3(relPos, outNormal);

        if (planeDist > bestDist) {
            const float edgeLenSq = Dot3(edge, edge);
            const float t = Dot3(relPos, edge) / edgeLenSq;
            float d = planeDist;
            if (t <= 0.0f) {
                d = std::sqrt(edgeLenSq);
            } else if (t >= 1.0f) {
                d = Length3(relPos);
            }
            if (d > bestDist) {
                bestDist = d;
            }
        }

        prevPos = curPos;
        ++it;
    }

    return bestDist;
}

// 0x005f6340 (PDB: 0x005f91a0)
bool DoesPolylineContainPoint(const Polyline& poly, const Vector3& pos)
{
    for (List<PolySeg>::const_iterator it = poly.m_pts.begin(); it != poly.m_pts.end(); ++it) {
        if (ExactPosEq(it->m_startPos, pos)) {
            return true;
        }
    }
    return false;
}

// 0x005f63a0 (PDB: 0x005f9200)
void RemoveNearlyCoincidentVerticies2D(Polyline& poly, float minDist)
{
    if (poly.m_pts.empty()) {
        return;
    }

    List<PolySeg>::iterator it1 = poly.m_pts.begin();
    List<PolySeg>::iterator it2 = it1;
    ++it2;

    while (it2 != poly.m_pts.end()) {
        const float dx = it2->m_startPos.x - it1->m_startPos.x;
        const float dy = it2->m_startPos.y - it1->m_startPos.y;
        const float dist2D = std::sqrt(dx * dx + dy * dy);
        if (dist2D <= minDist) {
            if (it1 == poly.m_pts.begin()) {
                it2 = poly.m_pts.erase(it2);
            } else {
                it1 = poly.m_pts.erase(it1);
                ++it2;
            }
        } else {
            ++it1;
            ++it2;
        }
    }
}

// 0x005f64c0 (PDB: 0x005f9320)
void GridSnapPolyline(Polyline& poly)
{
    for (List<PolySeg>::iterator it = poly.m_pts.begin(); it != poly.m_pts.end(); ++it) {
        it->m_startPos.x = Round(it->m_startPos.x * 0.125f) * 8.0f;
        it->m_startPos.y = Round(it->m_startPos.y * 0.125f) * 8.0f;
        it->m_startPos.z = Round(it->m_startPos.z * 0.125f) * 8.0f;
    }
}

// 0x005f6540 (PDB: 0x005f93a0)
BuildArea* GetClosestBuildAreaToPos(const Array<AreaSet*>& areaSets, const Vector3& pos, float maxDist)
{
    BuildArea* pBest = nullptr;
    float bestDist = maxDist;

    for (uint32_t i = 0; i < areaSets.size; ++i) {
        const AreaSet* pSet = areaSets[i];
        for (uint32_t j = 0; j < pSet->m_buildAreas.size; ++j) {
            BuildArea* pArea = pSet->m_buildAreas[j];
            const float dist = GetDistFromPosToBuildArea(pos, *pArea);
            if (dist < bestDist) {
                bestDist = dist;
                pBest = pArea;
            }
        }
    }

    return pBest;
}

// 0x005f6730 (PDB: 0x005f9580)
void RemoveColinearSegmentsOfTheSameTypeWhichAreNotShared(BuildArea& area)
{
    if (area.m_polyline.m_pts.size() < 3) {
        return;
    }

    List<PolySeg>::iterator it0 = area.m_polyline.m_pts.begin();
    List<PolySeg>::iterator it1 = it0;
    ++it1;
    List<PolySeg>::iterator it2 = it1;
    ++it2;

    while (it2 != area.m_polyline.m_pts.end()) {
        const Vector3 p0 = it0->m_startPos;
        const Vector3 p1 = it1->m_startPos;
        const Vector3 p2 = it2->m_startPos;

        const Vector3 v01 = Vector3::Make(p1.x - p0.x, p1.y - p0.y, 0.0f);
        const Vector3 v12 = Vector3::Make(p2.x - p1.x, p2.y - p1.y, 0.0f);
        const float crossZ = Cross3(v01, v12).z;

        if (std::fabs(crossZ) <= 0.01f && it1->m_typeData == it0->m_typeData) {
            bool isShared = false;
            for (uint32_t i = 0; i < area.m_adjBuildAreas.size; ++i) {
                if (DoesPolylineContainPoint(area.m_adjBuildAreas[i]->m_polyline, p1)) {
                    isShared = true;
                    break;
                }
            }
            if (!isShared) {
                it1 = area.m_polyline.m_pts.erase(it1);
                it2 = it1;
                ++it2;
                continue;
            }
        }

        ++it0;
        ++it1;
        ++it2;
    }
}

// 0x005f69e0 (PDB: 0x005f9880)
BuildArea* CombineIfStillConvex(BuildArea& areaA, BuildArea& areaB)
{
    static constexpr float kMinCrossZ = -0.03490658476948738f; // -sin(2 deg)

    List<PolySeg>::iterator iterA;
    List<PolySeg>::iterator iterB;
    if (!GetSharedEdgeIters(areaA.m_polyline, areaB.m_polyline, iterA, iterB)) {
        return nullptr;
    }

    const Vector3 pA = iterA->m_startPos;
    List<PolySeg>::iterator prevA = iterA;
    if (prevA == areaA.m_polyline.m_pts.begin()) {
        prevA = areaA.m_polyline.m_pts.end();
        --prevA;
    }
    --prevA;

    List<PolySeg>::iterator nextB = iterB;
    ++nextB;
    if (nextB == areaB.m_polyline.m_pts.end()) {
        nextB = areaB.m_polyline.m_pts.begin();
        ++nextB;
    }

    const Vector3 d1 = SafeNormalize3(Vector3::Make(
        pA.x - prevA->m_startPos.x,
        pA.y - prevA->m_startPos.y,
        pA.z - prevA->m_startPos.z));
    const Vector3 d2 = SafeNormalize3(Vector3::Make(
        nextB->m_startPos.x - pA.x,
        nextB->m_startPos.y - pA.y,
        nextB->m_startPos.z - pA.z));

    List<PolySeg>::iterator nextA = iterA;
    ++nextA;
    List<PolySeg>::iterator prevB = iterB;
    --prevB;

    const Vector3 pA2 = nextA->m_startPos;
    List<PolySeg>::iterator nextA2 = nextA;
    ++nextA2;
    if (nextA2 == areaA.m_polyline.m_pts.end()) {
        nextA2 = areaA.m_polyline.m_pts.begin();
        ++nextA2;
    }

    List<PolySeg>::iterator prevB2 = prevB;
    if (prevB2 == areaB.m_polyline.m_pts.begin()) {
        prevB2 = areaB.m_polyline.m_pts.end();
        --prevB2;
    }
    --prevB2;

    const Vector3 d3 = SafeNormalize3(Vector3::Make(
        nextA2->m_startPos.x - pA2.x,
        nextA2->m_startPos.y - pA2.y,
        nextA2->m_startPos.z - pA2.z));
    const Vector3 d4 = SafeNormalize3(Vector3::Make(
        pA2.x - prevB2->m_startPos.x,
        pA2.y - prevB2->m_startPos.y,
        pA2.z - prevB2->m_startPos.z));

    if (Cross3(d1, d2).z <= kMinCrossZ || Cross3(d4, d3).z <= kMinCrossZ) {
        return nullptr;
    }

    BuildArea* pMerged = new BuildArea();
    pMerged->m_polyline.m_pts.splice(pMerged->m_polyline.m_pts.end(), areaA.m_polyline.m_pts, areaA.m_polyline.m_pts.begin(), iterA);
    pMerged->m_polyline.m_pts.splice(pMerged->m_polyline.m_pts.end(), areaB.m_polyline.m_pts, iterB, areaB.m_polyline.m_pts.end());
    pMerged->m_polyline.m_pts.pop_back();
    pMerged->m_polyline.m_pts.splice(pMerged->m_polyline.m_pts.end(), areaB.m_polyline.m_pts, areaB.m_polyline.m_pts.begin(), prevB);
    pMerged->m_polyline.m_pts.splice(pMerged->m_polyline.m_pts.end(), areaA.m_polyline.m_pts, nextA, areaA.m_polyline.m_pts.end());

    for (uint32_t i = 0; i < areaA.m_adjBuildAreas.size; ++i) {
        BuildArea* pAdj = areaA.m_adjBuildAreas[i];
        if (pAdj != &areaB) {
            pAdj->RemoveAdj(&areaA);
            pAdj->AddIfAdj(pMerged);
            pMerged->AddIfAdj(pAdj);
        }
    }

    for (uint32_t i = 0; i < areaB.m_adjBuildAreas.size; ++i) {
        BuildArea* pAdj = areaB.m_adjBuildAreas[i];
        if (pAdj != &areaA) {
            pAdj->RemoveAdj(&areaB);
            pAdj->AddIfAdj(pMerged);
            pMerged->AddIfAdj(pAdj);
        }
    }

    RemoveColinearSegmentsOfTheSameTypeWhichAreNotShared(*pMerged);
    return pMerged;
}

// 0x005f6d80 (PDB: 0x005f9c20)
void CombinePolylinesMaintainingConvexity(AreaSet& areaSet)
{
    for (;;) {
        BuildArea* pAreaA = nullptr;
        BuildArea* pAreaB = nullptr;
        BuildArea* pMerged = nullptr;

        for (uint32_t i = 0; i < areaSet.m_buildAreas.size && pMerged == nullptr; ++i) {
            pAreaA = areaSet.m_buildAreas[i];
            for (uint32_t j = 0; j < pAreaA->m_adjBuildAreas.size; ++j) {
                pAreaB = pAreaA->m_adjBuildAreas[j];
                pMerged = CombineIfStillConvex(*pAreaA, *pAreaB);
                if (pMerged != nullptr) {
                    break;
                }
            }
        }

        if (pMerged == nullptr) {
            return;
        }

        for (uint32_t i = 0; i < areaSet.m_buildAreas.size;) {
            BuildArea* pCur = areaSet.m_buildAreas[i];
            if (pCur == pAreaA || pCur == pAreaB) {
                delete pCur;
                areaSet.m_buildAreas.erase(areaSet.m_buildAreas.begin() + i, areaSet.m_buildAreas.begin() + i + 1);
            } else {
                ++i;
            }
        }

        areaSet.m_buildAreas.push_back(pMerged);
    }
}

} // namespace cdc
