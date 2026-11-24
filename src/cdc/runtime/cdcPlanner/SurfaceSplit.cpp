#include "cdc/runtime/cdcPlanner/SurfaceSplit.h"
#include <cfloat>
#include <cmath>

namespace cdc {

namespace {

inline float Dot3(const Vector3& a, const Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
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

inline Vector3 RotateZ(const Vector3& v, float angle)
{
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return Vector3::Make(v.x * c - v.y * s, v.x * s + v.y * c, v.z);
}

} // namespace

// 0x005f7050 (PDB: 0x005f9ef0)
Vector3 CalcUnitVecForCorner(int idx, const Array<PPos>& pts)
{
    static constexpr float kPi = 3.1415927410125732f;
    static constexpr float kTwoPi = 6.2831854820251465f;
    static constexpr float kInvTwoPi = 0.15915493667125702f;

    const int count = static_cast<int>(pts.size);
    const int prevIdx = (idx + count - 1) % count;
    const int nextIdx = (idx + 1) % count;

    const Vector3 vPrev = SafeNormalize3(Vector3::Make(
        pts[idx].m_pos.x - pts[prevIdx].m_pos.x,
        pts[idx].m_pos.y - pts[prevIdx].m_pos.y,
        pts[idx].m_pos.z - pts[prevIdx].m_pos.z));
    const Vector3 vNext = SafeNormalize3(Vector3::Make(
        pts[nextIdx].m_pos.x - pts[idx].m_pos.x,
        pts[nextIdx].m_pos.y - pts[idx].m_pos.y,
        pts[nextIdx].m_pos.z - pts[idx].m_pos.z));

    const float angleNext = std::atan2(vNext.y, vNext.x);
    const float anglePrev = std::atan2(vPrev.y, vPrev.x);
    const float turns = (angleNext - anglePrev) * kInvTwoPi;
    float diff = (turns - static_cast<float>(std::floor(static_cast<double>(turns)))) * kTwoPi;
    if (diff > kPi) {
        diff -= kTwoPi;
    }

    const float halfAngle = (kPi - diff) * -0.5f;
    const Vector3 negPrev2D = Vector3::Make(-vPrev.x, -vPrev.y, 0.0f);
    return SafeNormalize3(RotateZ(negPrev2D, halfAngle));
}

// 0x005f7260 (PDB: 0x005fa050)
void CreatePPosArrayFromPolyline(Polyline& poly, Array<PPos>& outArr)
{
    const int numPts = static_cast<int>(poly.m_pts.size()) - 1;
    if (numPts <= 0) {
        outArr.resize(0);
        return;
    }

    outArr.resize(static_cast<uint32_t>(numPts));
    List<PolySeg>::iterator it = poly.m_pts.begin();
    for (int i = 0; i < numPts; ++i, ++it) {
        outArr[i].m_pos = it->m_startPos;
        outArr[i].m_iter = it;
    }

    for (int i = 0; i < numPts; ++i) {
        const int nextIdx = (i + 1) % numPts;
        const Vector3 edge = Vector3::Make(
            outArr[nextIdx].m_pos.x - outArr[i].m_pos.x,
            outArr[nextIdx].m_pos.y - outArr[i].m_pos.y,
            outArr[nextIdx].m_pos.z - outArr[i].m_pos.z);

        outArr[i].m_dist = Length3(edge);
        outArr[i].m_pathDist = 0.0f;
        outArr[i].m_cornerUnitVec = CalcUnitVecForCorner(i, outArr);

        const Vector3 edge2D = SafeNormalize3(Vector3::Make(edge.x, edge.y, 0.0f));
        outArr[i].m_cosAngleThreshold = Dot3(edge2D, outArr[i].m_cornerUnitVec);
    }
}

// 0x005f7440 (PDB: 0x005fa230)
void CombineExteriorPolylineAndOneInteriorPolyline(
    Polyline& extPoly,
    Polyline& intPoly,
    const List<Polyline>& otherHoles)
{
    Array<PPos> extPts;
    Array<PPos> intPts;
    CreatePPosArrayFromPolyline(extPoly, extPts);
    CreatePPosArrayFromPolyline(intPoly, intPts);

    float bestDist = FLT_MAX;
    int bestExt = -1;
    int bestInt = -1;

    for (int i = 0; i < static_cast<int>(extPts.size); ++i) {
        for (int j = 0; j < static_cast<int>(intPts.size); ++j) {
            const Vector3 delta = Vector3::Make(
                intPts[j].m_pos.x - extPts[i].m_pos.x,
                intPts[j].m_pos.y - extPts[i].m_pos.y,
                intPts[j].m_pos.z - extPts[i].m_pos.z);

            const float dist3D = Length3(delta);
            if (dist3D >= bestDist) {
                continue;
            }

            const float dist2D = std::sqrt(delta.x * delta.x + delta.y * delta.y);
            if (dist2D <= 0.0f) {
                continue;
            }

            if (Dot3(delta, extPts[i].m_cornerUnitVec) / dist2D <= extPts[i].m_cosAngleThreshold) {
                continue;
            }
            if ((Dot3(delta, intPts[j].m_cornerUnitVec) * (-1.0f / dist2D)) <= intPts[j].m_cosAngleThreshold) {
                continue;
            }

            bool intersectsHole = false;
            for (List<Polyline>::const_iterator hit = otherHoles.begin(); hit != otherHoles.end(); ++hit) {
                if (DoesLineSegementIntersectPolyline(extPts[i].m_pos, intPts[j].m_pos, *hit, CHECK_3D_OVERLAP)) {
                    intersectsHole = true;
                    break;
                }
            }
            if (intersectsHole) {
                continue;
            }

            if (DoesLineSegementIntersectPolyline(extPts[i].m_pos, intPts[j].m_pos, extPoly, extPts[i].m_iter, CHECK_3D_OVERLAP)) {
                continue;
            }

            bestDist = dist3D;
            bestExt = i;
            bestInt = j;
        }
    }

    if (bestExt >= 0 && bestInt >= 0) {
        List<PolySeg>::iterator extIter = extPts[bestExt].m_iter;
        List<PolySeg>::iterator intIter = intPts[bestInt].m_iter;

        intPoly.m_pts.pop_back();

        const PolySeg bridgeStart(extIter->m_startPos, CONNECTED_EDGE, 0, 0);
        extPoly.m_pts.insert(extIter, bridgeStart);

        extPoly.m_pts.splice(extIter, intPoly.m_pts, intIter, intPoly.m_pts.end());
        if (!intPoly.m_pts.empty()) {
            extPoly.m_pts.splice(extIter, intPoly.m_pts, intPoly.m_pts.begin(), intPoly.m_pts.end());
        }

        const PolySeg bridgeEnd(intIter->m_startPos, CONNECTED_EDGE, 0, 0);
        extPoly.m_pts.insert(extIter, bridgeEnd);
    }
}

// 0x005f77e0 (PDB: 0x005fa5d0)
void SpliceHolesIntoExteriorPolyline(Polyline& extPoly, List<Polyline>& holes)
{
    while (!holes.empty()) {
        Polyline hole;
        hole.Swap(holes.front());
        holes.pop_front();
        CombineExteriorPolylineAndOneInteriorPolyline(extPoly, hole, holes);
    }
}

} // namespace cdc
