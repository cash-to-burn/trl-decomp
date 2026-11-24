#include "cdc/runtime/cdcPlanner/Boolean.h"
#include "cdc/runtime/cdcPlanner/SurfaceSplit.h"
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

inline float WrapAngleDiff(float angleDiff)
{
    static constexpr float kPi = 3.1415927410125732f;
    static constexpr float kTwoPi = 6.2831854820251465f;
    static constexpr float kInvTwoPi = 0.15915493667125702f;

    const float turns = angleDiff * kInvTwoPi;
    float wrapped = (turns - static_cast<float>(std::floor(static_cast<double>(turns)))) * kTwoPi;
    if (wrapped > kPi) {
        wrapped -= kTwoPi;
    }
    return wrapped;
}

} // namespace

// 0x005eba10 (PDB: 0x005ee770)
void MarkSharedVerts(Polyline& polyA, Polyline& polyB)
{
    for (List<PolySeg>::iterator it = polyA.m_pts.begin(); it != polyA.m_pts.end(); ++it) {
        it->m_xVert = 0;
    }
    for (List<PolySeg>::iterator it = polyB.m_pts.begin(); it != polyB.m_pts.end(); ++it) {
        it->m_xVert = 0;
    }

    for (List<PolySeg>::iterator itA = polyA.m_pts.begin(); itA != polyA.m_pts.end(); ++itA) {
        for (List<PolySeg>::iterator itB = polyB.m_pts.begin(); itB != polyB.m_pts.end(); ++itB) {
            if (ExactPosEq(itA->m_startPos, itB->m_startPos)) {
                itA->m_xVert = 1;
                itB->m_xVert = 1;
            }
        }
    }
}

// 0x005ebab0 (PDB: 0x005ee810)
bool SnapSegmentOnAToVertOnBOnce(Polyline& polyA, Polyline& polyB)
{
    if (polyA.m_pts.empty() || polyB.m_pts.empty()) {
        return false;
    }

    List<PolySeg>::iterator lastB = polyB.m_pts.end();
    --lastB;

    List<PolySeg>::iterator itA0 = polyA.m_pts.begin();
    List<PolySeg>::iterator itA1 = itA0;
    ++itA1;

    while (itA1 != polyA.m_pts.end()) {
        for (List<PolySeg>::iterator itB = polyB.m_pts.begin(); itB != lastB; ++itB) {
            const Vector3& pB = itB->m_startPos;
            const Vector3& p0 = itA0->m_startPos;
            const Vector3& p1 = itA1->m_startPos;

            if (ExactPosEq(p0, pB) || ExactPosEq(p1, pB)) {
                continue;
            }

            const Vector3 edge = Vector3::Make(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
            const float edgeLen2D = std::sqrt(edge.x * edge.x + edge.y * edge.y);
            if (edgeLen2D <= 0.0f) {
                continue;
            }

            const Vector3 edgeDir = Vector3::Make(edge.x / edgeLen2D, edge.y / edgeLen2D, edge.z / edgeLen2D);
            const Vector3 relB = Vector3::Make(pB.x - p0.x, pB.y - p0.y, pB.z - p0.z);
            const float proj = Dot3(edgeDir, relB);

            if (proj <= 4.0f || proj >= edgeLen2D - 4.0f) {
                continue;
            }

            const Vector3 closest = Vector3::Make(
                p0.x + edgeDir.x * proj,
                p0.y + edgeDir.y * proj,
                p0.z + edgeDir.z * proj);
            const float dist = Length3(Vector3::Make(pB.x - closest.x, pB.y - closest.y, pB.z - closest.z));
            if (dist <= 8.0f) {
                const PolySeg inserted(pB, itA0->m_typeData, 1, 0);
                polyA.m_pts.insert(itA1, inserted);
                return true;
            }
        }

        ++itA0;
        ++itA1;
    }

    return false;
}

// 0x005ebd00 (PDB: 0x005eea60)
void AddSegmentIntersectionVerts(Polyline& polyA, Polyline& polyB)
{
    if (polyA.m_pts.empty() || polyB.m_pts.empty()) {
        return;
    }

    const Vector3 up = Vector3::Make(0.0f, 0.0f, 1.0f);

    List<PolySeg>::iterator itA0 = polyA.m_pts.begin();
    List<PolySeg>::iterator itA1 = itA0;
    ++itA1;

    while (itA1 != polyA.m_pts.end()) {
        const Vector3 a0 = itA0->m_startPos;
        const Vector3 a1 = itA1->m_startPos;
        const Vector3 dirA = Vector3::Make(a1.x - a0.x, a1.y - a0.y, a1.z - a0.z);

        bool splitA = false;
        List<PolySeg>::iterator itB0 = polyB.m_pts.begin();
        List<PolySeg>::iterator itB1 = itB0;
        ++itB1;

        while (itB1 != polyB.m_pts.end()) {
            const Vector3 b0 = itB0->m_startPos;
            const Vector3 b1 = itB1->m_startPos;

            if (!ExactPosEq(b0, a0) && !ExactPosEq(b1, a0) && !ExactPosEq(b0, a1) && !ExactPosEq(b1, a1)) {
                const Vector3 dirB = Vector3::Make(b1.x - b0.x, b1.y - b0.y, b1.z - b0.z);
                const Vector3 planeNormal = SafeNormalize3(Cross3(up, dirB));
                const float denom = Dot3(dirA, planeNormal);

                if (denom != 0.0f) {
                    const float t = Dot3(Vector3::Make(b0.x - a0.x, b0.y - a0.y, b0.z - a0.z), planeNormal) / denom;
                    if (t >= 0.0f && t <= 1.0f) {
                        const Vector3 dirB2D = Vector3::Make(dirB.x, dirB.y, 0.0f);
                        const float lenB2D = Length3(dirB2D);
                        if (lenB2D > 0.0f) {
                            const Vector3 unitB2D = Vector3::Make(dirB2D.x / lenB2D, dirB2D.y / lenB2D, 0.0f);
                            const Vector3 hitPos = Vector3::Make(
                                a0.x + dirA.x * t,
                                a0.y + dirA.y * t,
                                a0.z + dirA.z * t);
                            const float s = Dot3(Vector3::Make(hitPos.x - b0.x, hitPos.y - b0.y, hitPos.z - b0.z), unitB2D) / lenB2D;
                            if (s >= 0.0f && s <= 1.0f) {
                                const PolySeg segA(hitPos, itA0->m_typeData, 1, 0);
                                itA1 = polyA.m_pts.insert(itA1, segA);

                                const PolySeg segB(hitPos, itB0->m_typeData, 1, 0);
                                polyB.m_pts.insert(itB1, segB);

                                splitA = true;
                                break;
                            }
                        }
                    }
                }
            }

            ++itB0;
            ++itB1;
        }

        if (!splitA) {
            ++itA0;
            ++itA1;
        }
    }
}

// 0x005ec1e0 (PDB: 0x005eef40)
List<PolySeg>::iterator GetNonExtractedIterOnAOutsideB(Polyline& polyA, Polyline& polyB)
{
    if (polyA.m_pts.empty()) {
        return polyA.m_pts.end();
    }

    List<PolySeg>::iterator lastIter = polyA.m_pts.end();
    --lastIter;

    for (List<PolySeg>::iterator it = polyA.m_pts.begin(); it != lastIter; ++it) {
        if (it->m_extracted != 0) {
            continue;
        }
        List<PolySeg>::iterator next = it;
        ++next;
        const Vector3 mid = Vector3::Make(
            (it->m_startPos.x + next->m_startPos.x) * 0.5f,
            (it->m_startPos.y + next->m_startPos.y) * 0.5f,
            (it->m_startPos.z + next->m_startPos.z) * 0.5f);
        if (!IsPosInsideNonConvexPolyline2D(polyB, mid)) {
            return it;
        }
    }

    return polyA.m_pts.end();
}

// 0x005ec270 (PDB: 0x005eefd0)
List<PolySeg>::iterator GetNextXIter(Polyline& poly, const List<PolySeg>::iterator& startIter)
{
    if (poly.m_pts.empty()) {
        return poly.m_pts.end();
    }

    List<PolySeg>::iterator lastIter = poly.m_pts.end();
    --lastIter;

    List<PolySeg>::iterator cur = startIter;
    do {
        ++cur;
        if (cur == lastIter) {
            cur = poly.m_pts.begin();
        }
        if (cur->m_xVert != 0) {
            return cur;
        }
    } while (cur != startIter);

    return poly.m_pts.end();
}

// 0x005ec2c0 (PDB: 0x005ef020)
void CopyIntervalExceptEnd(
    const Polyline& src,
    List<PolySeg>::const_iterator startIter,
    List<PolySeg>::const_iterator endIter,
    Polyline& dst)
{
    if (src.m_pts.empty() || startIter == src.m_pts.end() || endIter == src.m_pts.end()) {
        return;
    }

    List<PolySeg>::const_iterator lastIter = src.m_pts.end();
    --lastIter;
    if (startIter == lastIter || endIter == lastIter) {
        return;
    }

    List<PolySeg>::const_iterator cur = startIter;
    do {
        dst.m_pts.push_back(*cur);
        dst.m_pts.back().m_xVert = 0;
        dst.m_pts.back().m_extracted = 0;

        ++cur;
        if (cur == lastIter) {
            cur = src.m_pts.begin();
        }
    } while (cur != endIter);
}

// 0x005ec340 (PDB: 0x005ef0a0)
void MarkIntervalAsExtracted(
    Polyline& poly,
    List<PolySeg>::iterator startIter,
    List<PolySeg>::iterator endIter)
{
    if (poly.m_pts.empty() || startIter == poly.m_pts.end() || endIter == poly.m_pts.end()) {
        return;
    }

    List<PolySeg>::iterator cur = startIter;
    while (cur != endIter) {
        cur->m_extracted = 1;
        ++cur;
        if (cur == poly.m_pts.end()) {
            cur = poly.m_pts.begin();
        }
    }
    cur->m_extracted = 1;

    if (poly.m_pts.back().m_extracted != 0) {
        poly.m_pts.front().m_extracted = 1;
    } else if (poly.m_pts.front().m_extracted != 0) {
        poly.m_pts.back().m_extracted = 1;
    }
}

// 0x005ec3a0 (PDB: 0x005ef100)
List<PolySeg>::iterator GetBestIter(Polyline& poly, const Vector3& pos, float inAngle)
{
    List<PolySeg>::iterator bestIter = poly.m_pts.end();
    float bestAngleDiff = -FLT_MAX;

    for (List<PolySeg>::iterator it = poly.m_pts.begin(); it != poly.m_pts.end(); ++it) {
        if (it->m_xVert == 0 || !ExactPosEq(it->m_startPos, pos)) {
            continue;
        }

        List<PolySeg>::iterator next = it;
        ++next;
        if (next == poly.m_pts.end()) {
            next = poly.m_pts.begin();
            ++next;
        }

        const Vector3 dir = Vector3::Make(
            next->m_startPos.x - it->m_startPos.x,
            next->m_startPos.y - it->m_startPos.y,
            next->m_startPos.z - it->m_startPos.z);
        const float outAngle = std::atan2(dir.y, dir.x);
        const float diff = WrapAngleDiff(outAngle - inAngle);

        if (diff > bestAngleDiff) {
            bestAngleDiff = diff;
            bestIter = it;
        }
    }

    return bestIter;
}

// 0x005ec4b0 (PDB: 0x005ef210)
bool GetStartIterForNextInterval(
    const ABIter& curIter,
    Polyline& polyA,
    Polyline& polyB,
    ABIter& outNext)
{
    Polyline* pCurPoly = curIter.m_polyline;
    Polyline* pOtherPoly = (pCurPoly == &polyA) ? &polyB : &polyA;

    List<PolySeg>::iterator prevIter = curIter.m_iter;
    if (prevIter == pCurPoly->m_pts.begin()) {
        prevIter = pCurPoly->m_pts.end();
        --prevIter;
    }
    --prevIter;

    const Vector3 inDir = Vector3::Make(
        curIter.m_iter->m_startPos.x - prevIter->m_startPos.x,
        curIter.m_iter->m_startPos.y - prevIter->m_startPos.y,
        curIter.m_iter->m_startPos.z - prevIter->m_startPos.z);
    const float inAngle = std::atan2(inDir.y, inDir.x);

    List<PolySeg>::iterator otherIter = GetBestIter(*pOtherPoly, curIter.m_iter->m_startPos, inAngle);
    if (otherIter == pOtherPoly->m_pts.end()) {
        return false;
    }

    const IterSpec otherSpec = (curIter.m_spec == POLYLINE_A) ? POLYLINE_B : POLYLINE_A;

    List<PolySeg>::iterator curNext = curIter.m_iter;
    ++curNext;
    if (curNext == pCurPoly->m_pts.end()) {
        curNext = pCurPoly->m_pts.begin();
        ++curNext;
    }

    List<PolySeg>::iterator otherNext = otherIter;
    ++otherNext;
    if (otherNext == pOtherPoly->m_pts.end()) {
        otherNext = pOtherPoly->m_pts.begin();
        ++otherNext;
    }

    const Vector3 curOutDir = Vector3::Make(
        curNext->m_startPos.x - curIter.m_iter->m_startPos.x,
        curNext->m_startPos.y - curIter.m_iter->m_startPos.y,
        curNext->m_startPos.z - curIter.m_iter->m_startPos.z);
    const Vector3 otherOutDir = Vector3::Make(
        otherNext->m_startPos.x - otherIter->m_startPos.x,
        otherNext->m_startPos.y - otherIter->m_startPos.y,
        otherNext->m_startPos.z - otherIter->m_startPos.z);

    const float curDiff = WrapAngleDiff(std::atan2(curOutDir.y, curOutDir.x) - inAngle);
    const float otherDiff = WrapAngleDiff(std::atan2(otherOutDir.y, otherOutDir.x) - inAngle);

    if (curDiff > otherDiff || (curDiff == otherDiff && curIter.m_iter->m_typeData != 0)) {
        outNext = curIter;
    } else {
        outNext.m_iter = otherIter;
        outNext.m_spec = otherSpec;
        outNext.m_polyline = pOtherPoly;
    }

    return true;
}

// 0x005ec680 (PDB: 0x005ef3e0)
bool FindAndCopyNextInterval(
    ABIter& curIter,
    Polyline& polyA,
    Polyline& polyB,
    Polyline& outPoly)
{
    ABIter nextStart;
    if (!GetStartIterForNextInterval(curIter, polyA, polyB, nextStart)) {
        return false;
    }

    List<PolySeg>::iterator nextEnd = GetNextXIter(*nextStart.m_polyline, nextStart.m_iter);
    if (nextEnd == nextStart.m_polyline->m_pts.end()) {
        return false;
    }

    CopyIntervalExceptEnd(*nextStart.m_polyline, nextStart.m_iter, nextEnd, outPoly);
    MarkIntervalAsExtracted(*nextStart.m_polyline, nextStart.m_iter, nextEnd);

    curIter.m_iter = nextEnd;
    curIter.m_spec = nextStart.m_spec;
    curIter.m_polyline = nextStart.m_polyline;
    return true;
}

// 0x005ec730 (PDB: 0x005ef490)
bool ExtractOneBooleanPolyline(Polyline& polyA, Polyline& polyB, Polyline& outPoly)
{
    List<PolySeg>::iterator outsideIter = GetNonExtractedIterOnAOutsideB(polyA, polyB);
    if (outsideIter == polyA.m_pts.end()) {
        return false;
    }

    List<PolySeg>::iterator startIter = GetNextXIter(polyA, outsideIter);
    if (startIter == polyA.m_pts.end()) {
        return false;
    }

    ABIter curIter(startIter, POLYLINE_A, &polyA);
    for (int step = 0; step < 40; ++step) {
        if (!FindAndCopyNextInterval(curIter, polyA, polyB, outPoly)) {
            return false;
        }
        if (curIter.m_spec == POLYLINE_A && curIter.m_iter == startIter) {
            outPoly.m_pts.push_back(outPoly.m_pts.front());
            return true;
        }
    }

    return false;
}

// 0x005ec7d0 (PDB: 0x005ef530)
void RemoveZeroAreaEars(Polyline& poly)
{
    if (poly.m_pts.size() < 3) {
        return;
    }

    List<PolySeg>::iterator it0 = poly.m_pts.begin();
    List<PolySeg>::iterator it1 = it0;
    ++it1;
    List<PolySeg>::iterator it2 = it1;
    ++it2;

    while (it2 != poly.m_pts.end()) {
        if (ExactPosEq(it0->m_startPos, it2->m_startPos)) {
            it1 = poly.m_pts.erase(it1);
            it1 = poly.m_pts.erase(it1);
            if (it1 == poly.m_pts.end()) {
                break;
            }
            it2 = it1;
            ++it2;
            if (it2 == poly.m_pts.end()) {
                break;
            }
        }
        ++it0;
        ++it1;
        ++it2;
    }

    if (poly.m_pts.size() >= 3) {
        List<PolySeg>::iterator prevLast = poly.m_pts.end();
        --prevLast;
        --prevLast;
        List<PolySeg>::iterator second = poly.m_pts.begin();
        ++second;
        if (ExactPosEq(prevLast->m_startPos, second->m_startPos)) {
            poly.m_pts.pop_front();
            poly.m_pts.pop_back();
        }
    }
}

// 0x005ecb10 (PDB: 0x005ef870)
bool BooleanSubtractOverlappingPolylines(Polyline& polyA, Polyline& polyB, List<Polyline>& outPolys)
{
    if (polyA.m_pts.empty() || polyB.m_pts.empty()) {
        return false;
    }

    const float planeZ = polyA.m_pts.front().m_startPos.z;
    for (List<PolySeg>::iterator it = polyA.m_pts.begin(); it != polyA.m_pts.end(); ++it) {
        it->m_startPos.z = planeZ;
    }
    for (List<PolySeg>::iterator it = polyB.m_pts.begin(); it != polyB.m_pts.end(); ++it) {
        it->m_startPos.z = planeZ;
    }

    GridSnapPolyline(polyA);
    GridSnapPolyline(polyB);

    for (int iter = 0; iter < 20; ++iter) {
        const bool snappedA = SnapSegmentOnAToVertOnBOnce(polyA, polyB);
        const bool snappedB = SnapSegmentOnAToVertOnBOnce(polyB, polyA);
        if (!snappedA && !snappedB) {
            break;
        }
    }

    AddSegmentIntersectionVerts(polyA, polyB);
    RemoveZeroAreaEars(polyA);
    RemoveZeroAreaEars(polyB);
    MarkSharedVerts(polyA, polyB);

    bool anyExtracted = false;
    for (int count = 0; count < 10; ++count) {
        Polyline emptyPoly;
        outPolys.push_back(emptyPoly);
        if (ExtractOneBooleanPolyline(polyA, polyB, outPolys.back())) {
            anyExtracted = true;
        } else {
            outPolys.pop_back();
            break;
        }
    }

    return anyExtracted;
}

// 0x005ecc60 (PDB: 0x005ef9c0)
bool ExtractExteriorPolyline(Polyline& outExt, List<Polyline>& polys)
{
    List<Polyline>::iterator extIt = polys.end();
    for (List<Polyline>::iterator itA = polys.begin(); itA != polys.end(); ++itA) {
        for (List<Polyline>::iterator itB = polys.begin(); itB != polys.end(); ++itB) {
            if (itA != itB && !itB->m_pts.empty()) {
                if (IsPosInsideNonConvexPolyline2D(*itA, itB->m_pts.front().m_startPos)) {
                    extIt = itA;
                    break;
                }
            }
        }
        if (extIt != polys.end()) {
            break;
        }
    }

    if (extIt == polys.end()) {
        return false;
    }

    outExt = *extIt;
    polys.erase(extIt);
    return true;
}

// 0x005ecd90 (PDB: 0x005efaf0)
void RemoveHoles(List<Polyline>& polys)
{
    List<Polyline>::iterator extIt = polys.end();
    for (List<Polyline>::iterator itA = polys.begin(); itA != polys.end(); ++itA) {
        for (List<Polyline>::iterator itB = polys.begin(); itB != polys.end(); ++itB) {
            if (itA != itB && !itB->m_pts.empty()) {
                if (IsPosInsideNonConvexPolyline2D(*itA, itB->m_pts.front().m_startPos)) {
                    extIt = itA;
                    break;
                }
            }
        }
        if (extIt != polys.end()) {
            break;
        }
    }

    if (extIt == polys.end()) {
        return;
    }

    for (List<Polyline>::iterator it = polys.begin(); it != polys.end();) {
        if (it == extIt) {
            ++it;
        } else {
            it = polys.erase(it);
        }
    }
}

// 0x005ece90 (PDB: 0x005efbf0)
bool BooleanSubtract(Polyline& polyA, List<Polyline>& subtractList, List<Polyline>& outPolys)
{
    bool anyModified = false;
    outPolys.push_back(polyA);

    for (List<Polyline>::iterator subIt = subtractList.begin(); subIt != subtractList.end();) {
        List<Polyline> nextOut;
        bool subConsumed = false;

        for (List<Polyline>::iterator curIt = outPolys.begin(); curIt != outPolys.end(); ++curIt) {
            if (BooleanSubtractOverlappingPolylines(*curIt, *subIt, nextOut)) {
                subConsumed = true;
            } else {
                Polyline kept;
                nextOut.push_back(kept);
                nextOut.back().Swap(*curIt);
            }
        }

        outPolys.clear();
        outPolys.splice(outPolys.end(), nextOut, nextOut.begin(), nextOut.end());

        if (subConsumed) {
            subIt = subtractList.erase(subIt);
            anyModified = true;
        } else {
            ++subIt;
        }
    }

    for (List<Polyline>::iterator outIt = outPolys.begin(); outIt != outPolys.end(); ++outIt) {
        List<Polyline> holes;
        for (List<Polyline>::iterator subIt = subtractList.begin(); subIt != subtractList.end();) {
            if (!subIt->m_pts.empty() && IsPosInsideNonConvexPolyline2D(*outIt, subIt->m_pts.front().m_startPos)) {
                Polyline hole;
                holes.push_back(hole);
                holes.back().Swap(*subIt);
                subIt = subtractList.erase(subIt);
                anyModified = true;
            } else {
                ++subIt;
            }
        }
        SpliceHolesIntoExteriorPolyline(*outIt, holes);
    }

    return anyModified;
}

// 0x005ed260 (PDB: 0x005effc0)
void BooleanAdd(List<Polyline>& polys, bool keepHoles, bool reverseForSplice)
{
    for (List<Polyline>::iterator it1 = polys.begin(); it1 != polys.end();) {
        bool mergedAny = false;
        for (List<Polyline>::iterator it2 = it1;;) {
            ++it2;
            if (it2 == polys.end()) {
                break;
            }

            List<Polyline> merged;
            if (!BooleanSubtractOverlappingPolylines(*it1, *it2, merged)) {
                continue;
            }

            polys.erase(it2);
            it1 = polys.erase(it1);
            const bool listEmpty = polys.empty();

            if (!keepHoles && merged.size() > 1) {
                RemoveHoles(merged);
            } else if (merged.size() == 2) {
                Polyline extPoly;
                if (ExtractExteriorPolyline(extPoly, merged)) {
                    if (reverseForSplice) {
                        extPoly.Reverse();
                        merged.front().Reverse();
                    }
                    SpliceHolesIntoExteriorPolyline(extPoly, merged);
                    if (reverseForSplice) {
                        extPoly.Reverse();
                    }
                    merged.clear();
                    merged.push_back(extPoly);
                }
            }

            polys.splice(polys.end(), merged, merged.begin(), merged.end());
            if (listEmpty) {
                it1 = polys.begin();
            }
            mergedAny = true;
            break;
        }

        if (!mergedAny) {
            ++it1;
        }
    }
}

} // namespace cdc
