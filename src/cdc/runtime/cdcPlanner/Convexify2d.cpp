#include "cdc/runtime/cdcPlanner/Convexify2d.h"

namespace cdc {

namespace {

inline float Cross2D(const CPos& a, const CPos& b, const CPos& c)
{
    return (b.m_x - a.m_x) * (c.m_y - a.m_y) - (b.m_y - a.m_y) * (c.m_x - a.m_x);
}

inline bool SamePos2D(const CVert* a, const CVert* b)
{
    return a->m_pos.m_x == b->m_pos.m_x && a->m_pos.m_y == b->m_pos.m_y;
}

inline void AddUniqueAdj(BuildArea* pArea, BuildArea* pOther)
{
    for (uint32_t i = 0; i < pArea->m_adjBuildAreas.size; ++i) {
        if (pArea->m_adjBuildAreas[i] == pOther) {
            return;
        }
    }
    pArea->m_adjBuildAreas.push_back(pOther);
}

} // namespace

// 0x005ed530 (PDB: 0x005f0290)
bool LeftOfSeg(const CVert* a, const CVert* b, const CVert* c)
{
    return Cross2D(a->m_pos, b->m_pos, c->m_pos) > 0.0f;
}

// 0x005ed570 (PDB: 0x005f02d0)
bool DoSegsIntersect(const CVert* a, const CVert* b, const CVert* c, const CVert* d)
{
    const float abx = b->m_pos.m_x - a->m_pos.m_x;
    const float aby = b->m_pos.m_y - a->m_pos.m_y;
    const float c1 = abx * (c->m_pos.m_y - a->m_pos.m_y) - aby * (c->m_pos.m_x - a->m_pos.m_x);
    const float c2 = abx * (d->m_pos.m_y - a->m_pos.m_y) - aby * (d->m_pos.m_x - a->m_pos.m_x);
    if (c1 * c2 > 0.0f) {
        return false;
    }

    const float cdx = d->m_pos.m_x - c->m_pos.m_x;
    const float cdy = d->m_pos.m_y - c->m_pos.m_y;
    const float c3 = cdx * (b->m_pos.m_y - c->m_pos.m_y) - cdy * (b->m_pos.m_x - c->m_pos.m_x);
    const float c4 = cdx * (a->m_pos.m_y - c->m_pos.m_y) - cdy * (a->m_pos.m_x - c->m_pos.m_x);
    return (c3 * c4) <= 0.0f;
}

// 0x005ed610 (PDB: 0x005f0370)
bool WouldDiagonalIntersectOtherEdges(const CVert* a, const CVert* b)
{
    const CVert* cur = a->m_next;
    while (cur != a->m_prev) {
        const CVert* next = cur->m_next;
        if (!SamePos2D(b, cur) && !SamePos2D(b, next) && !SamePos2D(a, cur) && !SamePos2D(a, next)) {
            if (DoSegsIntersect(cur, next, a, b)) {
                return true;
            }
        }
        cur = next;
    }
    return false;
}

// 0x005ed6b0 (PDB: 0x005f0410)
bool InCone(const CVert* a, const CVert* b)
{
    const CVert* aNext = a->m_next;
    const CVert* aPrev = a->m_prev;

    const bool isConvex = LeftOfSeg(a, aNext, aPrev);
    const bool leftOfNext = LeftOfSeg(a, aNext, b);
    if (isConvex) {
        return leftOfNext && !LeftOfSeg(a, aPrev, b);
    }
    return leftOfNext || !LeftOfSeg(a, aPrev, b);
}

// 0x005ed730 (PDB: 0x005f0490)
void InitEars(CVert* pHead)
{
    CVert* cur = pHead;
    do {
        CVert* prev = cur->m_prev;
        CVert* next = cur->m_next;
        const bool isEar = InCone(prev, next) && InCone(next, prev) && !WouldDiagonalIntersectOtherEdges(prev, next);
        cur->m_isEar = isEar ? 1 : 0;
        cur = next;
    } while (cur != pHead);
}

// 0x005ed780 (PDB: 0x005f04e0)
int Triangulate(CVert* pHead, int numVerts, CTri* pOutTris)
{
    InitEars(pHead);

    int numTris = 0;
    CVert* curHead = pHead;

    while (numVerts >= 3) {
        const bool isFinalTri = (numVerts <= 3);
        CVert* pEar = nullptr;

        if (isFinalTri) {
            pEar = curHead;
        } else {
            CVert* scan = curHead;
            do {
                if (scan->m_isEar != 0) {
                    pEar = scan;
                    break;
                }
                scan = scan->m_next;
            } while (scan != curHead);

            if (pEar == nullptr) {
                return numTris;
            }
        }

        CVert* vPrev = pEar->m_prev;
        CVert* vNext = pEar->m_next;
        CVert* vPrevPrev = vPrev->m_prev;
        CVert* vNextNext = vNext->m_next;

        CTri& tri = pOutTris[numTris];
        tri.m_index = static_cast<int16_t>(numTris);
        tri.m_pVerts[0] = vPrev;
        tri.m_pVerts[1] = pEar;
        tri.m_pVerts[2] = vNext;
        tri.m_extracted = 0;
        tri.m_pBuildArea = nullptr;
        tri.m_pAdjTris[0] = vPrev->m_pEdgeTri;
        tri.m_pAdjTris[1] = pEar->m_pEdgeTri;
        tri.m_pAdjTris[2] = isFinalTri ? vNext->m_pEdgeTri : nullptr;

        if (vPrev->m_pEdgeTri != nullptr) {
            vPrev->m_pEdgeTri->m_pAdjTris[2] = &tri;
        }
        if (pEar->m_pEdgeTri != nullptr) {
            pEar->m_pEdgeTri->m_pAdjTris[2] = &tri;
        }

        if (isFinalTri) {
            if (vNext->m_pEdgeTri != nullptr) {
                vNext->m_pEdgeTri->m_pAdjTris[2] = &tri;
            }
            return numTris + 1;
        }

        vPrev->m_pEdgeTri = &tri;
        pEar->m_pEdgeTri = nullptr;

        vPrev->m_isEar = (InCone(vPrevPrev, vNext) && InCone(vNext, vPrevPrev) && !WouldDiagonalIntersectOtherEdges(vPrevPrev, vNext)) ? 1 : 0;
        vNext->m_isEar = (InCone(vPrev, vNextNext) && InCone(vNextNext, vPrev) && !WouldDiagonalIntersectOtherEdges(vPrev, vNextNext)) ? 1 : 0;

        vPrev->m_next = vNext;
        vNext->m_prev = vPrev;
        curHead = vNext;
        ++numTris;
        --numVerts;
    }

    return numTris;
}

// 0x005ed920 (PDB: 0x005f0680)
bool CanAdjTriBeAdded(CTri* pBaseTri, CTri* pAdjTri, CVert* pLeftVert, CVert* pRightVert)
{
    int oppIdx = -1;
    for (int i = 0; i < 3; ++i) {
        if (pAdjTri->m_pAdjTris[i] == pBaseTri) {
            oppIdx = (i + 2) % 3;
            break;
        }
    }

    CVert* vOpp = pAdjTri->m_pVerts[oppIdx];
    CVert* vNext = pAdjTri->m_pVerts[(oppIdx + 1) % 3];
    CVert* vPrev = pAdjTri->m_pVerts[(oppIdx + 2) % 3];

    const bool leftFails = LeftOfSeg(pLeftVert, vNext, vOpp);
    const bool rightOk = LeftOfSeg(pRightVert, vPrev, vOpp);
    return !leftFails && rightOk;
}

// 0x005ed9f0 (PDB: 0x005f0750)
EdgeType GetTypeOfEdgeAfterVert(CTri* pTri, CVert* pVert)
{
    for (int i = 0; i < 3; ++i) {
        if (pTri->m_pVerts[i] == pVert) {
            if (pTri->m_pAdjTris[i] == nullptr) {
                return pVert->m_edgeType;
            }
            return CONNECTED_EDGE;
        }
    }
    return CONNECTED_EDGE;
}

// 0x005edc20 (PDB: 0x005f08a0)
BuildArea* ExtractConvexArea(CVert* /*pVerts*/, CTri* pStartTri, int numTris, float zVal)
{
    Array<CSide> rightSides;
    Array<CSide> leftSides;
    Array<CTri*> usedTris;

    rightSides.reserve(static_cast<uint32_t>(numTris * 3));
    leftSides.reserve(static_cast<uint32_t>(numTris * 3));
    usedTris.reserve(static_cast<uint32_t>(numTris));

    pStartTri->m_extracted = 1;
    usedTris.push_back(pStartTri);

    int adjIdx = -1;
    for (int i = 0; i < 3; ++i) {
        if (pStartTri->m_pAdjTris[i] != nullptr && pStartTri->m_pAdjTris[i]->m_extracted == 0) {
            adjIdx = i;
            break;
        }
    }

    if (adjIdx < 0) {
        leftSides.push_back(CSide(pStartTri->m_pVerts[0], GetTypeOfEdgeAfterVert(pStartTri, pStartTri->m_pVerts[0])));
        leftSides.push_back(CSide(pStartTri->m_pVerts[1], GetTypeOfEdgeAfterVert(pStartTri, pStartTri->m_pVerts[1])));
        leftSides.push_back(CSide(pStartTri->m_pVerts[2], GetTypeOfEdgeAfterVert(pStartTri, pStartTri->m_pVerts[2])));
    } else {
        CTri* curTri = pStartTri;
        CTri* nextTri = pStartTri->m_pAdjTris[adjIdx];

        CVert* vOpp = pStartTri->m_pVerts[(adjIdx + 2) % 3];
        CVert* vRight = pStartTri->m_pVerts[(adjIdx + 1) % 3];
        CVert* vLeft = pStartTri->m_pVerts[adjIdx];

        rightSides.push_back(CSide(vRight, GetTypeOfEdgeAfterVert(pStartTri, vRight)));
        leftSides.push_back(CSide(vOpp, GetTypeOfEdgeAfterVert(pStartTri, vOpp)));
        leftSides.push_back(CSide(vLeft, UNSPECIFIED_EDGE));

        CVert* leftAnchor = vOpp;
        CVert* rightAnchor = vOpp;

        if (CanAdjTriBeAdded(pStartTri, nextTri, leftAnchor, rightAnchor)) {
            for (;;) {
                nextTri->m_extracted = 1;
                usedTris.push_back(nextTri);

                int oppIdx = -1;
                for (int i = 0; i < 3; ++i) {
                    if (nextTri->m_pAdjTris[i] == curTri) {
                        oppIdx = (i + 2) % 3;
                        break;
                    }
                }

                CVert* vNewOpp = nextTri->m_pVerts[oppIdx];
                CVert* vNewLeft = nextTri->m_pVerts[(oppIdx + 1) % 3];
                CVert* vNewRight = nextTri->m_pVerts[(oppIdx + 2) % 3];
                CTri* adjLeft = nextTri->m_pAdjTris[oppIdx];
                CTri* adjRight = nextTri->m_pAdjTris[(oppIdx + 2) % 3];

                if (adjLeft != nullptr && adjLeft->m_extracted == 0 && CanAdjTriBeAdded(nextTri, adjLeft, leftAnchor, vNewRight)) {
                    leftSides[leftSides.size - 1].m_type = GetTypeOfEdgeAfterVert(nextTri, vNewRight);
                    leftSides.push_back(CSide(vNewOpp, UNSPECIFIED_EDGE));
                    rightAnchor = vNewRight;
                    curTri = nextTri;
                    nextTri = adjLeft;
                    continue;
                }

                if (adjRight != nullptr && adjRight->m_extracted == 0 && CanAdjTriBeAdded(nextTri, adjRight, vNewLeft, rightAnchor)) {
                    rightSides.push_back(CSide(vNewOpp, GetTypeOfEdgeAfterVert(nextTri, vNewOpp)));
                    leftAnchor = vNewLeft;
                    curTri = nextTri;
                    nextTri = adjRight;
                    continue;
                }

                leftSides[leftSides.size - 1].m_type = GetTypeOfEdgeAfterVert(nextTri, vNewRight);
                leftSides.push_back(CSide(vNewOpp, GetTypeOfEdgeAfterVert(nextTri, vNewOpp)));
                break;
            }
        } else {
            leftSides[leftSides.size - 1].m_type = GetTypeOfEdgeAfterVert(pStartTri, vLeft);
        }
    }

    for (int i = static_cast<int>(rightSides.size) - 1; i >= 0; --i) {
        leftSides.push_back(rightSides[i]);
    }

    BuildArea* pArea = new BuildArea();
    for (uint32_t i = 0; i < leftSides.size; ++i) {
        const CVert* v = leftSides[i].m_pVert;
        const PolySeg seg(Vector3::Make(v->m_pos.m_x, v->m_pos.m_y, zVal), static_cast<uint32_t>(leftSides[i].m_type), 0, 0);
        pArea->m_polyline.m_pts.push_back(seg);
    }

    const CVert* firstVert = leftSides[0].m_pVert;
    const PolySeg closeSeg(Vector3::Make(firstVert->m_pos.m_x, firstVert->m_pos.m_y, zVal), FINAL_PT_EDGE, 0, 0);
    pArea->m_polyline.m_pts.push_back(closeSeg);

    for (uint32_t i = 0; i < usedTris.size; ++i) {
        CTri* pTri = usedTris[i];
        for (int j = 0; j < 3; ++j) {
            CTri* pAdj = pTri->m_pAdjTris[j];
            if (pAdj != nullptr && pAdj->m_pBuildArea != nullptr) {
                BuildArea* pAdjArea = pAdj->m_pBuildArea;
                AddUniqueAdj(pArea, pAdjArea);
                AddUniqueAdj(pAdjArea, pArea);
            }
        }
    }

    for (uint32_t i = 0; i < usedTris.size; ++i) {
        usedTris[i]->m_pBuildArea = pArea;
    }

    return pArea;
}

// 0x005ee4a0 (PDB: 0x005f1120)
void ExtractConvexAreas(CVert* pVerts, CTri* pTris, int numTris, float zVal, AreaSet*& pOutAreaSet)
{
    pOutAreaSet->m_buildAreas.reserve(static_cast<uint32_t>(numTris));

    int idx = 0;
    int lastExtractedIdx = 0;
    do {
        CTri* pTri = &pTris[idx];
        if (pTri->m_extracted == 0) {
            const bool b0 = (pTri->m_pAdjTris[0] == nullptr || pTri->m_pAdjTris[0]->m_extracted != 0);
            const bool b1 = (pTri->m_pAdjTris[1] == nullptr || pTri->m_pAdjTris[1]->m_extracted != 0);
            const bool b2 = (pTri->m_pAdjTris[2] == nullptr || pTri->m_pAdjTris[2]->m_extracted != 0);
            const int blockedCount = (b0 ? 1 : 0) + (b1 ? 1 : 0) + (b2 ? 1 : 0);

            if (blockedCount >= 2) {
                BuildArea* pArea = ExtractConvexArea(pVerts, pTri, numTris, zVal);
                pOutAreaSet->m_buildAreas.push_back(pArea);
                lastExtractedIdx = idx;
            }
        }

        idx = (idx + 1) % numTris;
    } while (idx != lastExtractedIdx);
}

// 0x005ee590 (PDB: 0x005f1210)
void Convexify2d(Polyline& poly, unsigned int /*flags*/, AreaSet* pOutAreaSet)
{
    const int numVerts = static_cast<int>(poly.m_pts.size()) - 1;
    if (numVerts < 3) {
        return;
    }

    const float zVal = poly.m_pts.front().m_startPos.z;

    Array<CVert> verts;
    verts.resize(static_cast<uint32_t>(numVerts));

    List<PolySeg>::const_iterator it = poly.m_pts.begin();
    for (int i = 0; i < numVerts; ++i, ++it) {
        CVert& v = verts[i];
        v.m_pos.m_x = it->m_startPos.x;
        v.m_pos.m_y = it->m_startPos.y;
        v.m_index = static_cast<int16_t>(i);
        v.m_isEar = 0;
        v.m_next = &verts[(i + 1) % numVerts];
        v.m_prev = &verts[(i + numVerts - 1) % numVerts];
        v.m_edgeType = static_cast<EdgeType>(it->m_typeData);
        v.m_pEdgeTri = nullptr;
    }

    Array<CTri> tris;
    tris.resize(static_cast<uint32_t>(numVerts - 2));

    const int numTris = Triangulate(&verts[0], numVerts, &tris[0]);
    ExtractConvexAreas(&verts[0], &tris[0], numTris, zVal, pOutAreaSet);
    CombinePolylinesMaintainingConvexity(*pOutAreaSet);
}

// 0x005ee7c0 (PDB: 0x005f1440)
void Convexify2d(List<Polyline>& polys, unsigned int flags, Array<AreaSet*>& outAreaSets)
{
    for (List<Polyline>::iterator it = polys.begin(); it != polys.end(); ++it) {
        AreaSet* pSet = new AreaSet();
        Convexify2d(*it, flags, pSet);
        outAreaSets.push_back(pSet);
    }
}

} // namespace cdc
