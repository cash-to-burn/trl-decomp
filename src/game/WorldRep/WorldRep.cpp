#include "game/WorldRep/WorldRep.h"

#include "game/Multibody/src/SweepAndPrune.h"
#include "game/math3d.h"
#include "game/player/player.h"
#include <cmath>

// External player/markup helpers (player.obj / playerlib.obj)
// 0x00578520 (PDB: 0x0057aa20 / ?LimitMarkupExtents@@YAXPBVMarkUpBox@@HAAVVector3@cdc@@1PBUPlayerMarkupTuneData@@@Z)
extern void LimitMarkupExtents(const MarkUpBox* box, int segIdx, cdc::Vector3& s0, cdc::Vector3& s1, const PlayerMarkupTuneData* tuneData);
// 0x00563e70 (PDB: 0x00566140 / ?PLAYER_GetNextPolylineSegment@@YAHPAVMarkUpBox@@HH@Z)
extern int PLAYER_GetNextPolylineSegment(MarkUpBox* box, int segIdx, int dir);

// 0x005d7c20 (PDB: 0x005da770 / ?ParseClientData@MarkupTargetNarrowPhaseData@@QAE_NPAXABUIgnoreMarkupSegments@@@Z)
bool MarkupTargetNarrowPhaseData::ParseClientData(void* clientData, const IgnoreMarkupSegments& ignore)
{
    const uintptr_t packed = reinterpret_cast<uintptr_t>(clientData);
    const int boxId = static_cast<int>(packed & 0xffffu);
    const uint32_t seg = static_cast<uint32_t>(packed >> 16);

    MarkUpBox* b = gMarkUpDetector->GetMarkUpBoxById(boxId);
    type = MT_INVALID;

    if (!b->markup || !b->IsEnabled()) {
        return false;
    }

    for (int i = 0; i < ignore.count; ++i) {
        if (b == ignore.entries[i].box) {
            if (b->nSegments == 0 || seg == 0xffffu || ignore.entries[i].segId == -1 ||
                ignore.entries[i].segId == static_cast<int>(seg)) {
                return false;
            }
        }
    }

    box = b;
    segId = seg;

    if (!b->GetSegmentExtents(static_cast<int>(seg), s0, s1)) {
        return false;
    }

    clamped_s0 = s0;
    clamped_s1 = s1;
    type = MT_LINE_SEGMENT;
    LimitMarkupExtents(b, static_cast<int>(seg), clamped_s0, clamped_s1, nullptr);
    return true;
}

// 0x005d7d20 (PDB: 0x005da870 / ?PLAYER_GetOrderedMarkupExtents@@YAXPAVMarkUpBox@@HMAAVVector3@cdc@@1@Z)
void PLAYER_GetOrderedMarkupExtents(MarkUpBox* box, int segIdx, float dirSign, cdc::Vector3& outStart, cdc::Vector3& outEnd)
{
    if (dirSign == 1.0f) {
        box->GetSegmentExtents(segIdx, outStart, outEnd);
    } else {
        box->GetSegmentExtents(segIdx, outEnd, outStart);
    }
}

// 0x005d7d70 (PDB: 0x005da8c0 / ?PLAYER_ForgetLastMarkup@@YAXXZ)
void PLAYER_ForgetLastMarkup()
{
    gPlayer->lastAttachedMarkupPState = -1;
    gPlayer->lastAttachedMarkup = nullptr;
}

// 0x005d7d90 (PDB: 0x005da8e0 / ??MPrimDetectResult@@QBE_NABU0@@Z)
bool PrimDetectResult::operator<(const PrimDetectResult& rhs) const
{
    const float diff = std::fabs(dist) - std::fabs(rhs.dist);
    if (std::fabs(diff) < 3.0f) {
        return detectType > rhs.detectType;
    }
    return diff < 0.0f;
}

// 0x005d7e10 (PDB: 0x005da960 / FindTurn)
static PrimDetectType FindTurn(const cdc::Vector3& curDir, const cdc::Vector3& nextDir, const PrimDetectParams* params)
{
    const float cross = curDir.x * nextDir.y - curDir.y * nextDir.x;
    if ((params->searchMUDTypes & MUD_FLAG_LEDGEGRAB) != 0) {
        if (std::fabs(cross) > 0.5f) {
            return (cross > 0.5f) ? PDT_CONVEX_TURN : PDT_CONCAVE_TURN;
        }
    }
    return PDT_NONE;
}

// 0x005d7e70 (PDB: 0x005da9c0 / ?PLAYER_PolyLineGetSegmentDirection@@YA?AVVector3@cdc@@PBVMarkUpBox@@HM@Z)
cdc::Vector3 PLAYER_PolyLineGetSegmentDirection(const MarkUpBox* markup, int seg, float zRot)
{
    const MarkUp* m = markup->markup;
    const PolyLine* polyLine = m->polyLine;
    const int maxSeg = markup->nSegments - 1;
    if (seg > maxSeg) {
        seg = maxSeg;
    }

    const cdc::Vector3* pts = polyLine->Points();
    cdc::Vector3 dir = pts[seg + 1] - pts[seg];

    if (markup->instance && m && m->introID == 0) {
        dir = cdc::Mul3x3(*markup->instance->matrix, dir);
    }

    if (zRot != 0.0f) {
        dir = cdc::RotZ(dir, zRot);
    }

    dir.Normalize3();
    return dir;
}

// 0x005d7f80 (PDB: 0x005daad0 / ?playerCalcPolyLinePoint@@YA_NPAVMarkUpBox@@MPAVVector3@cdc@@@Z)
bool playerCalcPolyLinePoint(MarkUpBox* box, float t, cdc::Vector3* outPoint)
{
    const int segIdx = static_cast<int>(t);
    const int nSegments = box->nSegments;
    const MarkUp* m = box->markup;
    const PolyLine* polyLine = m->polyLine;
    const cdc::Vector3* pts = polyLine->Points();
    const float frac = t - static_cast<float>(segIdx);

    cdc::Vector3 pt;
    if (segIdx == nSegments && frac == 0.0f) {
        pt = pts[segIdx];
    } else if (segIdx < nSegments) {
        pt = pts[segIdx] + (pts[segIdx + 1] - pts[segIdx]) * frac;
    } else {
        return false;
    }

    if (box->instance && m && m->introID == 0) {
        pt = (*box->instance->matrix) * pt;
    }

    *outPoint = pt;
    return true;
}

// 0x005d80c0 (PDB: 0x005dac10 / ?PLAYER_NearestPointOnLine@@YAMPAVVector3@cdc@@ABV12@11@Z)
float PLAYER_NearestPointOnLine(cdc::Vector3* outPoint, const cdc::Vector3& lineA, const cdc::Vector3& lineB, const cdc::Vector3& point)
{
    const cdc::Vector3 delta = lineB - lineA;

    cdc::Matrix mat;
    mat.Build(
        cdc::Vector3::Make(delta.x, lineA.x, point.x, 0.0f),
        cdc::Vector3::Make(delta.y, lineA.y, point.y, 0.0f),
        cdc::Vector3::Make(delta.z, lineA.z, point.z, 0.0f));

    const cdc::Vector3 dots = cdc::Mul3x3(mat, delta);
    float t = dots.y - dots.z;
    if (dots.x != 0.0f) {
        t = -t / dots.x;
    }

    *outPoint = lineA + delta * t;
    return t;
}

// 0x005d8230 (PDB: 0x005dad80 / ?PLAYER_PolyLineGetNearestPointTarget@@YA?AVVector3@cdc@@PBUPolyLine@@ABV12@PAM2PBVMatrix@2@@Z)
cdc::Vector3 PLAYER_PolyLineGetNearestPointTarget(
    const PolyLine* polyLine,
    const cdc::Vector3& pos,
    float* outT,
    float* outRot,
    const cdc::Matrix* mat)
{
    constexpr float kHalfPi = 1.57079637f;
    const cdc::Vector3* pts = polyLine->Points();

    cdc::Vector3 prevPt = pts[0];
    if (mat) {
        prevPt = cdc::Mul3x4(*mat, prevPt);
    }

    float bestDistSq = 99999.0f * 99999.0f; // 0x50150236
    int bestSeg = 1;
    float bestFrac = 0.0f;
    cdc::Vector3 bestPoint = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 1; i < polyLine->numPoints; ++i) {
        cdc::Vector3 curPt = pts[i];
        if (mat) {
            curPt = cdc::Mul3x4(*mat, curPt);
        }

        cdc::Vector3 candidate;
        float frac = PLAYER_NearestPointOnLine(&candidate, prevPt, curPt, pos);
        if (frac < 0.0f) {
            candidate = prevPt;
            frac = 0.0f;
        } else if (frac > 1.0f) {
            candidate = curPt;
            frac = 1.0f;
        }

        const float distSq = (candidate - pos).Len3Squared();
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestFrac = frac;
            bestSeg = i;
            bestPoint = candidate;
        }

        prevPt = curPt;
    }

    const int segIdx = bestSeg - 1;
    cdc::Vector3 segDir = pts[segIdx + 1] - pts[segIdx];
    if (mat) {
        segDir = cdc::Mul3x3(*mat, segDir);
    }

    *outRot = cdc::Limit360(MATH3D_AngleFromVector(&segDir) - kHalfPi);

    float t = static_cast<float>(segIdx) + bestFrac;
    const float maxT = static_cast<float>(polyLine->numPoints) - 1.001f;
    if (t > maxT) {
        t = maxT;
    }
    if (t < 0.0f) {
        t = 0.0f;
    }
    *outT = t;

    return bestPoint;
}

// 0x005d8590 (PDB: 0x005db0e0 / ?PLAYER_PolyLineGet2NearestPointTargets@@YA?AVVector3@cdc@@PBUPolyLine@@ABV12@PAM222PAV12@PBVMatrix@2@@Z)
cdc::Vector3 PLAYER_PolyLineGet2NearestPointTargets(
    const PolyLine* polyLine,
    const cdc::Vector3& pos,
    float* outT1,
    float* outRot1,
    float* outT2,
    float* outRot2,
    cdc::Vector3* outPt2,
    const cdc::Matrix* mat)
{
    constexpr float kHalfPi = 1.57079637f;
    const cdc::Vector3* pts = polyLine->Points();

    cdc::Vector3 prevPt = pts[0];
    if (mat) {
        prevPt = cdc::Mul3x4(*mat, prevPt);
    }

    float bestDistSq1 = 99999.0f * 99999.0f; // 0x50150236
    float bestDistSq2 = 99999.0f * 99999.0f;
    int bestSeg1 = 1;
    int bestSeg2 = 1;
    float bestFrac1 = 0.0f;
    float bestFrac2 = 0.0f;
    cdc::Vector3 bestPt1 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Vector3 bestPt2 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 1; i < polyLine->numPoints; ++i) {
        cdc::Vector3 curPt = pts[i];
        if (mat) {
            curPt = cdc::Mul3x4(*mat, curPt);
        }

        cdc::Vector3 candidate;
        float frac = PLAYER_NearestPointOnLine(&candidate, prevPt, curPt, pos);
        if (frac < 0.0f) {
            candidate = prevPt;
            frac = 0.0f;
        } else if (frac > 1.0f) {
            candidate = curPt;
            frac = 1.0f;
        }

        const float distSq = (candidate - pos).Len3Squared();
        if (distSq < bestDistSq1) {
            bestDistSq2 = bestDistSq1;
            bestSeg2 = bestSeg1;
            bestFrac2 = bestFrac1;
            bestPt2 = bestPt1;

            bestDistSq1 = distSq;
            bestSeg1 = i;
            bestFrac1 = frac;
            bestPt1 = candidate;
        } else if (distSq < bestDistSq2) {
            bestDistSq2 = distSq;
            bestSeg2 = i;
            bestFrac2 = frac;
            bestPt2 = candidate;
        }

        prevPt = curPt;
    }

    const int segIdx1 = bestSeg1 - 1;
    cdc::Vector3 segDir1 = pts[segIdx1 + 1] - pts[segIdx1];
    if (mat) {
        segDir1 = cdc::Mul3x3(*mat, segDir1);
    }
    *outRot1 = cdc::Limit360(MATH3D_AngleFromVector(&segDir1) - kHalfPi);
    *outT1 = static_cast<float>(segIdx1) + bestFrac1;

    const int segIdx2 = bestSeg2 - 1;
    cdc::Vector3 segDir2 = pts[segIdx2 + 1] - pts[segIdx2];
    if (mat) {
        segDir2 = cdc::Mul3x3(*mat, segDir2);
    }
    *outRot2 = cdc::Limit360(MATH3D_AngleFromVector(&segDir2) - kHalfPi);
    *outT2 = static_cast<float>(segIdx2) + bestFrac2;
    *outPt2 = bestPt2;

    const float maxT = static_cast<float>(polyLine->numPoints) - 1.001f;
    if (*outT1 > maxT) {
        *outT1 = maxT;
    }
    if (*outT1 < 0.0f) {
        *outT1 = 0.0f;
    }

    if (*outT2 > maxT) {
        *outT2 = maxT;
    }
    if (*outT2 < 0.0f) {
        *outT2 = 0.0f;
    }

    return bestPt1;
}

// 0x005d8af0 (PDB: 0x005db640 / PLAYER_MarkupTargetNarrowPhase)
static bool PLAYER_MarkupTargetNarrowPhase(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    void* clientData,
    void* userData)
{
    (void)t;
    (void)normal;

    IgnoreMarkupSegments ignore;
    ignore.count = 0;
    if (gPlayer->attachedMarkup != nullptr) {
        ignore.entries[0].box = gPlayer->attachedMarkup;
        ignore.entries[0].segId = -1;
        ignore.count = 1;
    }

    MarkupTargetNarrowPhaseData data;
    if (!data.ParseClientData(clientData, ignore)) {
        return false;
    }

    if (data.type != MT_LINE_SEGMENT) {
        return false;
    }

    PrimDetectParams* params = static_cast<PrimDetectParams*>(userData);
    PrimDetectResult result;
    result.info.box = nullptr;
    result.detectType = PDT_NONE;

    if ((params->searchMUDTypes & data.box->flags) == 0) {
        return false;
    }
    if (!MARKUP_IsOrientationValid(data.box, static_cast<int>(data.segId))) {
        return false;
    }
    if ((data.box->flags & MUD_FLAG_LEDGEGRAB) == 0) {
        return false;
    }

    const float dirSign = cdc::Sign(params->searchDist);
    const cdc::Vector3 probeEnd = start + dir;
    const cdc::Vector3 segVec = data.s1 - data.s0;
    const cdc::Vector3 segDir = segVec.UnitVec3();

    cdc::Vector3 norm;
    cdc::Cross3(&norm, segDir, cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f));

    cdc::Vector3 sA;
    cdc::Vector3 sB;
    if (dirSign > 0.0f) {
        sA = data.s0;
        sB = data.s1;
    } else {
        sA = data.s1;
        sB = data.s0;
    }

    const float probeMinZ = cdc::Min(start.z, probeEnd.z) - 20.0f;
    const float probeMaxZ = cdc::Max(start.z, probeEnd.z) + 20.0f;
    if (sA.z < probeMinZ || sA.z > probeMaxZ) {
        const float segMinZ = cdc::Min(sA.z, sB.z) - 20.0f;
        const float segMaxZ = cdc::Max(sA.z, sB.z) + 20.0f;
        if (probeEnd.z <= segMinZ || probeEnd.z > segMaxZ) {
            return false;
        }
    }

    if (dir.Len2() < 0.001f || segVec.Len2() < 0.001f) {
        return false;
    }

    PrimDetectType turn = FindTurn(dir.UnitVec2(), segVec.UnitVec2(), params);
    if (turn == PDT_NONE) {
        if (cdc::Dist3(probeEnd, sA) >= 20.0f) {
            return false;
        }
        result.detectType = PDT_CONNECT_STANDARD;
        result.dist = dir.Len3() * dirSign;
        result.info.box = data.box;
        result.info.t = static_cast<float>(data.segId);
        result.info.pos = probeEnd;
        result.info.norm = norm;
        result.info.MUDType = data.box->flags;
    } else {
        if (turn == PDT_CONCAVE_TURN) {
            if (cdc::Dot2(dir, norm) > 0.0f) {
                return false;
            }
            turn = PDT_CONNECT_CONCAVE;
        } else if (turn == PDT_CONVEX_TURN) {
            if (cdc::Dot2(dir, norm) < 0.0f) {
                return false;
            }
            turn = PDT_CONNECT_CONVEX;
        }

        cdc::Vector3 nearest;
        PLAYER_NearestPointOnLine(&nearest, start, probeEnd, sA);
        if (cdc::Dot3(nearest - start, dir) > 0.0f && cdc::Dist3(nearest, sA) < 20.0f) {
            result.detectType = turn;
            result.dist = (nearest - start).Len3() * dirSign;
            result.info.box = data.box;
            result.info.t = static_cast<float>(data.segId);
            result.info.pos = nearest;
            result.info.norm = norm;
            result.info.MUDType = data.box->flags;
        } else {
            PLAYER_NearestPointOnLine(&nearest, sA, sB, probeEnd);
            if (cdc::Dot3(nearest - start, dir) <= 0.0f ||
                cdc::Dist3(nearest, probeEnd) >= 20.0f ||
                cdc::Dist3(nearest, sB) < 96.0f) {
                return false;
            }
            result.detectType = turn;
            result.dist = dir.Len3() * dirSign;
            result.info.box = data.box;
            result.info.t = static_cast<float>(data.segId);
            result.info.pos = probeEnd;
            result.info.norm = norm;
            result.info.MUDType = data.box->flags;
        }
    }

    if (params->results.nResults < 10) {
        params->results.result[params->results.nResults++] = result;
        return true;
    }

    return false;
}

// 0x005d9200 (PDB: 0x005dbd50 / ?PLAYER_MarkupFindIntersections@@YAPAVMarkUpBox@@ABVVector3@cdc@@0PAVSweepAndPrune@@PAUPrimDetectParams@@@Z)
MarkUpBox* PLAYER_MarkupFindIntersections(const cdc::Vector3& start, const cdc::Vector3& end, SweepAndPrune* sap, PrimDetectParams* params)
{
    cdc::Vector3 dir = end - start;
    const float maxDistSq = params->searchDist * params->searchDist;
    const float dirLenSq = dir.Len3Squared();
    if (dirLenSq > maxDistSq) {
        const float scale = std::fabs(params->searchDist) / std::sqrt(dirLenSq);
        dir *= scale;
    }

    float t = 1.0f;
    cdc::Vector3 normal;
    void* hit = sap->LineProbe(&t, &normal, start, dir, SweepAndPrune::TEST_XY, &PLAYER_MarkupTargetNarrowPhase, params);
    const int boxId = static_cast<int>(reinterpret_cast<uintptr_t>(hit) & 0xffffu);
    return gMarkUpDetector->GetMarkUpBoxById(boxId);
}

// 0x005d9320 (PDB: 0x005dbe70 / FindConnected)
static void FindConnected(const cdc::Vector3& start, const cdc::Vector3& end, float distOffset, PrimDetectParams* params)
{
    const int prevCount = params->results.nResults;
    PLAYER_MarkupFindIntersections(start, end, gMarkUpDetector->GetSAP(), params);
    for (int i = prevCount; i < params->results.nResults; ++i) {
        params->results.result[i].dist += distOffset;
    }
}

// 0x005d9370 (PDB: 0x005dbec0 / ?PLAYER_MarkupDetectForward@@YAHAAUPrimDetectParams@@@Z)
int PLAYER_MarkupDetectForward(PrimDetectParams& params)
{
    params.results.nResults = 0;

    if (!params.info || params.searchMUDTypes == 0 || params.searchDist == 0.0f) {
        return 0;
    }

    MarkUpBox* box = params.info->box;
    if (box->nSegments == 0) {
        return 0;
    }

    const float dirSign = cdc::Sign(params.searchDist);
    int segIdx = static_cast<int>(params.info->t);
    if (segIdx >= box->nSegments) {
        return 0;
    }

    cdc::Vector3 s0;
    cdc::Vector3 s1;
    PLAYER_GetOrderedMarkupExtents(box, segIdx, dirSign, s0, s1);

    cdc::Vector3 segVec = s1 - s0;
    float segLen = segVec.Len3();
    float frac = params.info->t - static_cast<float>(segIdx);
    cdc::Vector3 curPos = params.info->pos;
    float remDist = params.searchDist;
    float accumDist = 0.0f;

    for (;;) {
        const float remainFrac = (dirSign == -1.0f) ? -frac : (1.0f - frac);
        const float distToSegEnd = remainFrac * segLen;

        if (std::fabs(remDist) <= std::fabs(distToSegEnd)) {
            const float ratio = std::fabs(remDist / std::fabs(distToSegEnd));
            const cdc::Vector3 endPos = curPos + segVec * ratio;
            FindConnected(curPos, endPos, accumDist, &params);
            break;
        }

        const int nextSeg = PLAYER_GetNextPolylineSegment(box, segIdx, static_cast<int>(dirSign));
        if (nextSeg == -1) {
            FindConnected(curPos, s1, accumDist, &params);
            if (params.results.nResults < 10) {
                PrimDetectResult& res = params.results.result[params.results.nResults++];
                res.detectType = PDT_END;
                res.dist = distToSegEnd + accumDist;
                res.info.box = box;
                res.info.t = static_cast<float>(segIdx);
                res.info.pos = s1;
                res.info.MUDType = box->flags;
            }
            break;
        }

        cdc::Vector3 nextS0;
        cdc::Vector3 nextS1;
        PLAYER_GetOrderedMarkupExtents(box, nextSeg, dirSign, nextS0, nextS1);
        const cdc::Vector3 nextSegVec = nextS1 - nextS0;
        const float nextSegLen = nextSegVec.Len3();

        const cdc::Vector3 nextDir2D = nextSegVec.UnitVec2();
        const cdc::Vector3 curDir2D = segVec.UnitVec2();
        const cdc::Vector3 signedNextDir = nextDir2D * dirSign;

        const PrimDetectType turn = FindTurn(curDir2D, signedNextDir, &params);
        if (turn != PDT_NONE) {
            FindConnected(curPos, s1, accumDist, &params);
            if (params.results.nResults < 10) {
                PrimDetectResult& res = params.results.result[params.results.nResults++];
                res.detectType = turn;
                res.dist = distToSegEnd + accumDist;
                res.info.box = box;
                res.info.t = static_cast<float>(nextSeg);
                res.info.pos = s1;
                res.info.norm = cdc::Vector3::Make(-nextDir2D.y, nextDir2D.x, 0.0f, 0.0f);
                res.info.MUDType = box->flags;
            }
            break;
        }

        FindConnected(curPos, s1, accumDist, &params);
        accumDist += distToSegEnd;
        remDist -= distToSegEnd;
        frac = 1.0f - (remainFrac + frac);
        curPos = nextS0;
        s1 = nextS1;
        segVec = nextSegVec;
        segLen = nextSegLen;
        segIdx = nextSeg;
    }

    if (params.results.nResults > 1) {
        cdc::Sort(&params.results.result[0], &params.results.result[params.results.nResults]);
    }

    return params.results.nResults;
}
