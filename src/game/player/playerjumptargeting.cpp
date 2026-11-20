#include "game/player/playerjumptargeting.h"

#include "game/Multibody/collision/CollideUtils.h"
#include "game/Multibody/src/SweepAndPrune.h"
#include "game/Physics/MultibodyClient.h"
#include "game/math3d.h"

#include <cfloat>
#include <cmath>
#include <cstdint>

// 0x00578520 (PDB: 0x0057aa20 / ?LimitMarkupExtents@@YAXPBVMarkUpBox@@HAAVVector3@cdc@@1PBUPlayerMarkupTuneData@@@Z)
extern void LimitMarkupExtents(
    const MarkUpBox* mbox,
    int lineId,
    cdc::Vector3& s0,
    cdc::Vector3& s1,
    const PlayerMarkupTuneData* tuneData);

namespace {

inline float MinFloat(float a, float b)
{
    return (a < b) ? a : b;
}

inline float MaxFloat(float a, float b)
{
    return (a > b) ? a : b;
}

inline float SignedCubeRoot(float x)
{
    constexpr double kOneThird = 1.0 / 3.0;
    if (x >= 0.0f) {
        return static_cast<float>(std::pow(static_cast<double>(x), kOneThird));
    }
    return static_cast<float>(-std::pow(static_cast<double>(-x), kOneThird));
}

// 0x005b4a20 (PDB: 0x005b7330 / ?SolveCubic@@YAHPAMMMMM@Z)
int SolveCubic(float* roots, float a, float b, float c, float d)
{
    if (a != 1.0f) {
        const float invA = 1.0f / a;
        b *= invA;
        c *= invA;
        d *= invA;
    }

    const float b2 = b * b;
    const float p = (3.0f * c - b2) * (1.0f / 3.0f);
    const float q = (2.0f * b2 * b - 9.0f * b * c + 27.0f * d) * (1.0f / 27.0f);
    const float halfQ = 0.5f * q;
    const float bOver3 = b * (1.0f / 3.0f);
    const float disc = (p * p * p) * (1.0f / 27.0f) + (q * q) * 0.25f;

    if (disc < 0.0f) {
        const float r = std::sqrt(p * (-1.0f / 3.0f));
        const float phi = std::atan2(std::sqrt(-disc), -halfQ) * (1.0f / 3.0f);
        const float cosPhi = std::cos(phi);
        const float sinPhi = std::sin(phi);
        constexpr float kSqrt3 = 1.7320508f; // 0x3fddb3d7
        const float sqrt3Sin = sinPhi * kSqrt3;

        roots[0] = 2.0f * (cosPhi * r) - bOver3;
        roots[1] = -(cosPhi + sqrt3Sin) * r - bOver3;
        roots[2] = -(cosPhi - sqrt3Sin) * r - bOver3;
        return 3;
    }

    if (disc > 0.0f) {
        const float sqrtDisc = std::sqrt(disc);
        const float u = SignedCubeRoot(sqrtDisc - halfQ);
        const float v = SignedCubeRoot(-halfQ - sqrtDisc);
        roots[0] = (u + v) - bOver3;
        return 1;
    }

    const float u = SignedCubeRoot(-halfQ);
    roots[0] = 2.0f * u - bOver3;
    roots[1] = -u - bOver3;
    roots[2] = roots[1];
    return 3;
}

// 0x005b4c60 (PDB: 0x005b7570 / ?HeightCheck@@YA_NPBVMarkUpBox@@ABVVector3@cdc@@ABUParabola@@@Z)
bool HeightCheck(
    const MarkUpBox* mbox,
    const cdc::Vector3& targetPoint,
    const Parabola& path)
{
    const PlayerMarkupTuneData* tuneData = GetPlayerMarkupTuneData(mbox->flags);
    float tApex = (-1.0f / path.az) * path.v0.z;
    if (tApex < 0.0f) {
        tApex = 0.0f;
    }
    const cdc::Vector3 apexPos = path.GetPos(tApex);
    return (apexPos.z + tuneData->jumpTargeting.maxTargetHeightOffset) >= targetPoint.z;
}

// 0x005b4cd0 (PDB: 0x005b75e0 / ?RotationLimitCheck@@YA_NPBVMarkUpBox@@ABVVector3@cdc@@MM@Z)
bool RotationLimitCheck(
    const MarkUpBox* mbox,
    const cdc::Vector3& approach,
    float desiredDir,
    float zRotLimit)
{
    constexpr uint32_t kNoRotLimitFlags =
        MUD_FLAG_ROPE | MUD_FLAG_HORIZPOLE | MUD_FLAG_VERTPOLE; // 0x06080000
    if ((mbox->flags & kNoRotLimitFlags) != 0) {
        return true;
    }

    cdc::Vector3 dir = approach;
    dir.z = 0.0f;
    const cdc::Vector3 desiredVec = cdc::RotZ(cdc::Vector3::Make(0.0f, -1.0f, 0.0f, 0.0f), desiredDir);
    return MATH3D_AngleBetweenVectorsf(&desiredVec, &dir) <= zRotLimit;
}

// 0x005b4d90 (PDB: 0x005b76a0 / ?PrimFacingCheck@@YA_NPBVMarkUpBox@@ABVVector3@cdc@@11@Z)
bool PrimFacingCheck(
    const MarkUpBox* mbox,
    const cdc::Vector3& approach,
    const cdc::Vector3& s0,
    const cdc::Vector3& s1)
{
    cdc::Vector3 dir = approach;
    dir.z = 0.0f;

    constexpr uint32_t kPrimTypeMask =
        MUD_FLAG_ROPE | MUD_FLAG_LADDER | MUD_FLAG_ZIPLINE |
        MUD_FLAG_HORIZPOLE | MUD_FLAG_VERTPOLE | MUD_FLAG_WALLVERTPOLE |
        MUD_FLAG_JUMPLANDING | MUD_FLAG_LEDGEGRAB; // 0x6f480000

    switch (mbox->flags & kPrimTypeMask) {
    case MUD_FLAG_ROPE:
    case MUD_FLAG_HORIZPOLE:
    case MUD_FLAG_VERTPOLE:
    case MUD_FLAG_JUMPLANDING:
        return true;

    case MUD_FLAG_LADDER:
    case MUD_FLAG_WALLVERTPOLE: {
        const cdc::Vector3 facingNormal = mbox->GetFacingNormal();
        return cdc::Dot2(facingNormal, dir) < 0.0f;
    }

    case MUD_FLAG_ZIPLINE: {
        const cdc::Vector3 segDir = (s1 - s0).UnitVec2();
        const cdc::Vector3 dirUnit = dir.UnitVec2();
        return cdc::Dot2(dirUnit, segDir) > 0.0f;
    }

    case MUD_FLAG_LEDGEGRAB: {
        constexpr float kHalfPi = 1.5707964f; // 0x3fc90fdb
        const cdc::Vector3 ledgeNorm = cdc::RotZ(s1 - s0, kHalfPi);
        return cdc::Dot2(dir, ledgeNorm) > 0.0f;
    }

    default:
        return false;
    }
}

// 0x005b4ef0 (PDB: 0x005b7800 / ?MultipleOutcomeSuccessCheck@@YA_NPBUPlayerMarkupTuneData@@M@Z)
bool MultipleOutcomeSuccessCheck(const PlayerMarkupTuneData* tuneData, float planeDist)
{
    if (static_cast<float>(tuneData->multipleOutcomes.maxOutcome) <= planeDist) {
        return false;
    }
    return static_cast<float>(tuneData->multipleOutcomes.minLowOutcome) <= planeDist;
}

// 0x005b4f30 (PDB: 0x005b7840 / ?NotTooClose@@YA_NABVVector3@cdc@@0HM@Z)
bool NotTooClose(
    const cdc::Vector3& jumpStart,
    const cdc::Vector3& p,
    int jumpMode,
    float minXYDist)
{
    if (jumpMode == 2 || jumpMode == 10) {
        return true;
    }
    return (jumpStart - p).Len2() > minXYDist;
}

// 0x005b4f90 (PDB: 0x005b78a0 / ?LedgeDynoJumpCheck@@YA_NHABUParabola@@M@Z)
bool LedgeDynoJumpCheck(int jumpMode, const Parabola& path, float t)
{
    if (jumpMode == 10) {
        return path.GetVel(t).z < 0.05f;
    }
    return true;
}

// 0x005b5010 (PDB: 0x005b7920 / ?TargetIsInIgnoreList@@YA_NPBVMarkUpBox@@HABV?$Array@U?$Pair@PBVMarkUpBox@@H@cdc@@@cdc@@@Z)
// Note: SecuROM-wrapped in retail; logic confirmed from callers and PDB locals.
bool TargetIsInIgnoreList(
    const MarkUpBox* mbox,
    int lineId,
    const cdc::Array<cdc::Pair<const MarkUpBox*, int>>& ignoreList)
{
    for (uint32_t i = 0; i < ignoreList.size; ++i) {
        if (ignoreList[i].first == mbox &&
            (ignoreList[i].second == lineId || ignoreList[i].second == -1)) {
            return true;
        }
    }
    return false;
}

// 0x005b5440 (PDB: 0x005b7d50 / ?ParabolaVsSegment@@YAHPAMPAVVector3@cdc@@PBUParabola@@ABV12@3@Z)
int ParabolaVsSegment(
    float* resultTime,
    cdc::Vector3* resultPoint,
    const Parabola* path,
    const cdc::Vector3& s0,
    const cdc::Vector3& s1)
{
    const cdc::Vector3 seg = s1 - s0;
    if (seg.IsZero3()) {
        return ParabolaVsPoint(resultTime, resultPoint, path, s0);
    }

    const cdc::Vector3 x0 = path->x0;
    const cdc::Vector3 v0 = path->v0;
    const cdc::Vector3 a = cdc::Vector3::Make(0.0f, 0.0f, path->az, 0.0f);

    cdc::Vector3 u = seg;
    u.Normalize3();

    const cdc::Vector3 x0Rel = x0 - s0;
    const cdc::Vector3 yb = x0Rel - u * cdc::Dot3(x0Rel, u);
    const cdc::Vector3 vb = v0 - u * cdc::Dot3(v0, u);
    const cdc::Vector3 ab = a - u * cdc::Dot3(a, u);
    const cdc::Vector3 halfAb = ab * 0.5f;
    const float c3 = cdc::Dot3(a, halfAb);

    if ((std::fabs(u.x) + std::fabs(u.y)) >= 0.001f && c3 > 0.0f) {
        const float c2 = cdc::Dot3(v0, halfAb) + cdc::Dot3(a, vb);
        const float c1 = cdc::Dot3(v0, vb) + cdc::Dot3(a, yb);
        const float c0 = cdc::Dot3(v0, yb);

        float roots[3];
        const int numRoots = SolveCubic(roots, c3, c2, c1, c0);

        float minTimes[2];
        int numMinima = 0;
        for (int i = 0; i < numRoots && numMinima < 2; ++i) {
            const float t = roots[i];
            if (t < 0.0f) {
                continue;
            }
            const cdc::Vector3 pt = x0 + v0 * t + a * (0.5f * t * t);
            const cdc::Vector3 proj = s0 + u * cdc::Dot3(pt - s0, u);
            const cdc::Vector3 vel = v0 + a * t;
            const float minor1 = cdc::Dot3(vel, vel) + cdc::Dot3(pt - proj, a);
            if (minor1 <= 0.0f) {
                continue;
            }
            const float velDotU = cdc::Dot3(vel, u);
            if ((minor1 - velDotU * velDotU) <= 0.0f) {
                continue;
            }
            minTimes[numMinima++] = MinFloat(t, path->tMax);
        }

        int outCount = 0;
        for (int i = 0; i < numMinima; ++i) {
            const float t = minTimes[i];
            const cdc::Vector3 pt = x0 + v0 * t + a * (0.5f * t * t);
            float lambda = 0.0f;
            cdc::Vector3 closest;
            PointToSegmentDistance(&lambda, &closest, pt, s0, s1);

            if (lambda == 0.0f) {
                outCount += ParabolaVsPoint(resultTime + outCount, resultPoint + outCount, path, s0);
            } else if (lambda == 1.0f) {
                outCount += ParabolaVsPoint(resultTime + outCount, resultPoint + outCount, path, s1);
            } else {
                resultTime[outCount] = t;
                resultPoint[outCount] = closest;
                ++outCount;
            }
        }
        return outCount;
    }

    // Vertical / degenerate segment case
    const float c1 = cdc::Dot3(v0, vb) + cdc::Dot3(a, yb);
    if (c1 != 0.0f &&
        (std::fabs(v0.x) + std::fabs(v0.y)) >= (std::fabs(v0.z) + 1.0f) * 0.001f) {
        float t = (-1.0f / c1) * cdc::Dot3(v0, yb);
        if (t < 0.0f) {
            return 0;
        }
        t = MinFloat(t, path->tMax);
        const cdc::Vector3 pt = x0 + v0 * t + a * (0.5f * t * t);
        float lambda = 0.0f;
        cdc::Vector3 closest;
        PointToSegmentDistance(&lambda, &closest, pt, s0, s1);
        resultTime[0] = t;
        resultPoint[0] = closest;
        return 1;
    }

    const float minZ = MinFloat(s0.z, s1.z);
    const float maxZ = MaxFloat(s0.z, s1.z);

    if (v0.z > 0.0f) {
        const float invAz = 1.0f / path->az;
        const float tApex = MinFloat(path->tMax, -v0.z * invAz);
        const float zApex = x0.z + (0.5f * path->az * tApex + v0.z) * tApex;

        if (maxZ <= x0.z) {
            return 0;
        }

        cdc::Vector3 outPt = s0;
        if (maxZ < zApex) {
            const float disc = v0.z * v0.z - 2.0f * path->az * (x0.z - maxZ);
            resultTime[0] = (std::sqrt(disc) - v0.z) * invAz;
            outPt.z = maxZ;
        } else {
            resultTime[0] = tApex;
            outPt.z = MaxFloat(zApex, minZ);
        }
        resultPoint[0] = outPt;
        return 1;
    }

    // v0.z <= 0.0f
    if (minZ <= x0.z && x0.z <= maxZ) {
        cdc::Vector3 outPt = s0;
        outPt.z = x0.z;
        resultTime[0] = 0.0f;
        resultPoint[0] = outPt;
        return 1;
    }

    if (x0.z < minZ) {
        return 0;
    }

    const float disc = v0.z * v0.z - 2.0f * path->az * (x0.z - maxZ);
    const float tHit = MinFloat((-v0.z - std::sqrt(disc)) / path->az, path->tMax);
    cdc::Vector3 outPt = s0;
    outPt.z = maxZ;
    resultTime[0] = tHit;
    resultPoint[0] = outPt;
    return 1;
}

// 0x005b6220 (PDB: 0x005b8b30 / ?HorizontalDistanceCheck@@YA_NPBVMarkUpBox@@ABVVector3@cdc@@11@Z)
bool HorizontalDistanceCheck(
    const MarkUpBox* mbox,
    const cdc::Vector3& futureStartPoint,
    const cdc::Vector3& targetPoint,
    const cdc::Vector3& parabolaPoint)
{
    const float errXY = (parabolaPoint - targetPoint).Len2();
    const float distXY = (futureStartPoint - targetPoint).Len2();

    const GlobalMarkupTuneData* gTune = GetGlobalMarkupTuneData(mbox->flags);
    const PlayerMarkupTuneData* pTune = GetPlayerMarkupTuneData(mbox->flags);

    if ((pTune->jumpTargeting.flags & 0x8000u) != 0) {
        return errXY < gTune->maxTargetXYRadius;
    }

    const float minDist =
        (pTune->jumpTargeting.minTargetXYRadius / gTune->maxTargetXYRadius) *
        pTune->jumpTargeting.maxTargetDist;
    const float clampedMax = MinFloat(distXY, pTune->jumpTargeting.maxTargetDist);
    const float clampedDist = MaxFloat(clampedMax, minDist);
    const float allowedErr =
        (clampedDist / pTune->jumpTargeting.maxTargetDist) * gTune->maxTargetXYRadius;

    return errXY < allowedErr;
}

// 0x005b6330 (PDB: 0x005b8c40 / ?VerticalDistanceCheck@@YA_NPBVMarkUpBox@@ABVVector3@cdc@@11@Z)
bool VerticalDistanceCheck(
    const MarkUpBox* mbox,
    const cdc::Vector3& parabolaPoint,
    const cdc::Vector3& s0,
    const cdc::Vector3& s1)
{
    float loZ = s0.z;
    float hiZ = s1.z;
    if (loZ > hiZ) {
        const float tmp = loZ;
        loZ = hiZ;
        hiZ = tmp;
    }

    const GlobalMarkupTuneData* gTune = GetGlobalMarkupTuneData(mbox->flags);
    if (parabolaPoint.z > hiZ + gTune->targetHiZRadius) {
        return false;
    }
    return parabolaPoint.z >= loZ - gTune->targetLoZRadius;
}

// 0x005b63a0 (PDB: 0x005b8cb0 / ?ComputeMultipleOutcomeDist@@YAMPBVMarkUpBox@@ABUParabola@@ABVVector3@cdc@@22M@Z)
float ComputeMultipleOutcomeDist(
    const MarkUpBox* mbox,
    const Parabola& path,
    const cdc::Vector3& s0,
    const cdc::Vector3& s1,
    const cdc::Vector3& p,
    float t)
{
    if ((mbox->flags & MUD_FLAG_LEDGEGRAB) == 0) {
        return 0.0f;
    }

    cdc::Vector3 horizVel = path.v0;
    horizVel.z = 0.0f;
    if (horizVel.IsZero3() || horizVel.Len3() < 10.0f) {
        return 0.0f;
    }

    cdc::Vector3 u = s1 - s0;
    u.Normalize3();
    const cdc::Vector3 normal = cdc::Vector3::Make(u.y, -u.x, 0.0f, 0.0f).UnitVec3();
    const cdc::Vector3 incoming = cdc::Vector3::Make(path.v0.x, path.v0.y, 0.0f, 0.0f).UnitVec3();

    constexpr double kMaxPlaneAngle = 1.309; // ~75 degrees (0x00f05fb0)
    const double cosThresh = std::cos(kMaxPlaneAngle);

    cdc::Vector3 samplePt;
    if (static_cast<double>(std::fabs(cdc::Dot3(incoming, normal))) < cosThresh) {
        samplePt = path.GetPos(t);
    } else {
        float tHit = 0.0f;
        if (!ParabolaVsPlane(&tHit, &samplePt, p, normal, path)) {
            return 0.0f;
        }
    }

    return samplePt.z - p.z;
}

// 0x005b6f00 (PDB: 0x005b9810 / ?MarkupBoxContainsPoint@@YA_NPBVMarkUpBox@@ABVVector3@cdc@@@Z)
bool MarkupBoxContainsPoint(const MarkUpBox* mbox, const cdc::Vector3& point)
{
    const MarkUp* markup = mbox->markup;
    const float loX = static_cast<float>(markup->bbox[0]) + markup->pos[0];
    const float loY = static_cast<float>(markup->bbox[1]) + markup->pos[1];
    const float loZ = static_cast<float>(markup->bbox[2]) + markup->pos[2];
    const float hiX = static_cast<float>(markup->bbox[3]) + markup->pos[0];
    const float hiY = static_cast<float>(markup->bbox[4]) + markup->pos[1];
    const float hiZ = static_cast<float>(markup->bbox[5]) + markup->pos[2];

    cdc::Quat q;
    cdc::Vector3 center;
    cdc::Vector3 halfExtents;

    if (mbox->instance != nullptr && markup != nullptr && markup->introID == 0) {
        cdc::Matrix modelXform;
        modelXform.Build_XYZOrder(mbox->instance->rotation);
        modelXform.SetTrans(mbox->instance->position);
        q.Build(modelXform);

        const cdc::Vector3 localCenter = cdc::Vector3::Make(
            (loX + hiX) * 0.5f,
            (loY + hiY) * 0.5f,
            (loZ + hiZ) * 0.5f,
            0.0f);
        center = modelXform * localCenter;
        halfExtents = cdc::Vector3::Make(
            (hiX - loX) * 0.5f,
            (hiY - loY) * 0.5f,
            (hiZ - loZ) * 0.5f,
            0.0f);
    } else {
        q = cdc::Quat::Identity();
        center = cdc::Vector3::Make(
            (loX + hiX) * 0.5f,
            (loY + hiY) * 0.5f,
            (loZ + hiZ) * 0.5f,
            0.0f);
        halfExtents = cdc::Vector3::Make(
            (hiX - loX) * 0.5f,
            (hiY - loY) * 0.5f,
            (hiZ - loZ) * 0.5f,
            0.0f);
    }

    return TestPointAndBox(point, center, q, halfExtents);
}

// 0x0058bf10 (ICF-merged; PDB: 0x005b9b90 / ?LineProbeSAPCallback@@YA_NPAMPAVVector3@cdc@@ABV12@2PAX3@Z)
bool LineProbeSAPCallback(
    float* /*t*/,
    cdc::Vector3* /*normal*/,
    const cdc::Vector3& /*start*/,
    const cdc::Vector3& /*dir*/,
    void* clientData,
    void* userData)
{
    const uintptr_t packed = reinterpret_cast<uintptr_t>(clientData);
    const int boxId = static_cast<int>(packed & 0xffffu);
    const int lineId = static_cast<int>(packed >> 16);

    PotentialTarget target;
    target.mbox = gMarkUpDetector->GetMarkUpBoxById(boxId);
    target.lineId = lineId;

    auto* targetArray = static_cast<cdc::Array<PotentialTarget>*>(userData);
    targetArray->push_back(target);
    return false;
}

} // namespace

// 0x005b47a0 (PDB: 0x005b70b0 / ?GetPos@Parabola@@QBE?AVVector3@cdc@@M@Z)
cdc::Vector3 Parabola::GetPos(float t) const
{
    const cdc::Vector3 accTerm = cdc::Vector3::Make(0.0f, 0.0f, 0.5f * az * t * t, 0.0f);
    return x0 + v0 * t + accTerm;
}

// 0x005b4830 (PDB: 0x005b7140 / ?GetVel@Parabola@@QBE?AVVector3@cdc@@M@Z)
cdc::Vector3 Parabola::GetVel(float t) const
{
    const cdc::Vector3 accTerm = cdc::Vector3::Make(0.0f, 0.0f, az * t, 0.0f);
    return v0 + accTerm;
}

// 0x005b48a0 (PDB: 0x005b71b0 / ??0ValidTarget@@QAE@PBVMarkUpBox@@HMABVVector3@cdc@@1ABUParabola@@MMM_N@Z)
// Note: SecuROM-wrapped in retail; trivial field initialization confirmed by callers and copy ctor.
ValidTarget::ValidTarget(
    const MarkUpBox* inMbox,
    int inLineId,
    float inT,
    const cdc::Vector3& inP,
    const cdc::Vector3& inPVel,
    const Parabola& inPath,
    float inPlaneDist,
    float inFacing,
    float inSplineT,
    bool inAttachUpHint)
    : mbox(inMbox)
    , lineId(inLineId)
    , t(inT)
    , pad0c(0)
    , p(inP)
    , pVel(inPVel)
    , path(inPath)
    , planeDist(inPlaneDist)
    , facing(inFacing)
    , splineT(inSplineT)
    , attachUpHint(inAttachUpHint)
    , pad6d{0, 0, 0}
{
}

// 0x005b4960 (PDB: 0x005b7270 / ??0ValidTarget@@QAE@ABU0@@Z)
ValidTarget::ValidTarget(const ValidTarget& other)
    : mbox(other.mbox)
    , lineId(other.lineId)
    , t(other.t)
    , pad0c(0)
    , p(other.p)
    , pVel(other.pVel)
    , path(other.path)
    , planeDist(other.planeDist)
    , facing(other.facing)
    , splineT(other.splineT)
    , attachUpHint(other.attachUpHint)
    , pad6d{0, 0, 0}
{
}

// 0x005b5060 (PDB: 0x005b7970 / ?ParabolaVsPoint@@YAHPAMPAVVector3@cdc@@PBUParabola@@ABV12@@Z)
int ParabolaVsPoint(
    float* resultTime,
    cdc::Vector3* resultPoint,
    const Parabola* path,
    const cdc::Vector3& s)
{
    const cdc::Vector3 x0Rel = path->x0 - s;
    const cdc::Vector3 a = cdc::Vector3::Make(0.0f, 0.0f, path->az, 0.0f);
    const cdc::Vector3 v0 = path->v0;

    const float aa = cdc::Dot3(a, a);
    const float av = cdc::Dot3(a, v0);
    const float vv = cdc::Dot3(v0, v0);
    const float c1 = vv + cdc::Dot3(a, x0Rel);
    const float c0 = cdc::Dot3(v0, x0Rel);

    float roots[3];
    const int numRoots = SolveCubic(roots, 0.5f * aa, 1.5f * av, c1, c0);

    float minTimes[2];
    int count = 0;
    for (int i = 0; i < numRoots && count < 2; ++i) {
        const float t = roots[i];
        if (t < 0.0f) {
            continue;
        }
        const float secondDeriv = (1.5f * aa * t + 3.0f * av) * t + c1;
        if (secondDeriv <= 0.0f) {
            continue;
        }
        minTimes[count++] = MinFloat(t, path->tMax);
    }

    for (int i = 0; i < count; ++i) {
        resultTime[i] = minTimes[i];
        resultPoint[i] = s;
    }
    return count;
}

// 0x005b5ea0 (PDB: 0x005b87b0 / ?ParabolaVsPlane@@YA_NPAMPAVVector3@cdc@@ABV12@2ABUParabola@@@Z)
bool ParabolaVsPlane(
    float* resultTime,
    cdc::Vector3* resultPoint,
    const cdc::Vector3& p0,
    const cdc::Vector3& n,
    const Parabola& path)
{
    const float nDotP0 = cdc::Dot3(n, p0);
    const float denom = cdc::Dot3(n, path.v0);
    if (std::fabs(denom) < FLT_EPSILON) {
        return false;
    }

    const float t = (nDotP0 - cdc::Dot3(n, path.x0)) / denom;
    const cdc::Vector3 a = cdc::Vector3::Make(0.0f, 0.0f, path.az, 0.0f);
    *resultPoint = path.x0 + path.v0 * t + a * (0.5f * t * t);
    *resultTime = t;
    return true;
}

// 0x005b5fe0 (PDB: 0x005b88f0 / ?ParabolaCollisionProbe@@YA_NABUParabola@@@Z)
bool ParabolaCollisionProbe(const Parabola& path)
{
    float t = 0.0f;
    cdc::Vector3 prevPos = path.x0;

    while (t < path.tMax) {
        t = MinFloat(t + 3.0f, path.tMax);
        const cdc::Vector3 nextPos = path.GetPos(t);

        LineProbeResult result;
        if (MULTIBODY_LineProbe(0x83c11e7u, &prevPos, &nextPos, &result, nullptr)) {
            if (t < path.tMax) {
                return true;
            }
            const cdc::Vector3 endPos = path.GetPos(path.tMax);
            if ((result.point - endPos).Len3() > 10.0f) {
                return true;
            }
        }
        prevPos = nextPos;
    }

    return false;
}

// 0x005b6160 (PDB: 0x005b8a70 / ?ComputeSplineT@@YAMABVVector3@cdc@@00@Z)
float ComputeSplineT(
    const cdc::Vector3& point,
    const cdc::Vector3& s0,
    const cdc::Vector3& s1)
{
    const cdc::Vector3 seg = s1 - s0;
    const float t = cdc::Dot3(point - s0, seg) / cdc::Dot3(seg, seg);
    if (t >= 0.995f) {
        return 0.995f;
    }
    if (t < 0.0f) {
        return 0.0f;
    }
    return t;
}

// 0x005b65e0 (PDB: 0x005b8ef0 / ?ComputeMarkupExtents@@YAXAAVVector3@cdc@@000PBVMarkUpBox@@H@Z)
void ComputeMarkupExtents(
    cdc::Vector3& s0,
    cdc::Vector3& s1,
    cdc::Vector3& clamped_s0,
    cdc::Vector3& clamped_s1,
    const MarkUpBox* mbox,
    int lineId)
{
    if (mbox->GetSegmentExtents(lineId, s0, s1)) {
        clamped_s0 = s0;
        clamped_s1 = s1;
        LimitMarkupExtents(mbox, lineId, clamped_s0, clamped_s1, nullptr);
        return;
    }

    if ((mbox->flags & MUD_FLAG_WATER) != 0) {
        const MarkUp* markup = mbox->markup;
        s0 = cdc::Vector3::Make(
            static_cast<float>(markup->bbox[0]) + markup->pos[0],
            static_cast<float>(markup->bbox[1]) + markup->pos[1],
            static_cast<float>(markup->bbox[2]) + markup->pos[2],
            0.0f);
        s1 = cdc::Vector3::Make(
            static_cast<float>(markup->bbox[3]) + markup->pos[0],
            static_cast<float>(markup->bbox[4]) + markup->pos[1],
            static_cast<float>(markup->bbox[5]) + markup->pos[2],
            0.0f);
        clamped_s0 = s0;
        clamped_s1 = s1;
        clamped_s1.z = s0.z;
        return;
    }

    if ((mbox->flags & MUD_FLAG_JUMPLANDING) != 0) {
        const MarkUp* markup = mbox->markup;
        if (mbox->instance != nullptr && markup != nullptr && markup->introID == 0) {
            s0 = cdc::Vector3::Make(FLT_MAX, FLT_MAX, FLT_MAX, 0.0f);
            s1 = cdc::Vector3::Make(-FLT_MAX, -FLT_MAX, -FLT_MAX, 0.0f);

            cdc::Matrix modelXform;
            modelXform.Build_XYZOrder(mbox->instance->rotation);
            modelXform.SetTrans(mbox->instance->position);

            const float loX = static_cast<float>(markup->bbox[0]) + markup->pos[0];
            const float loY = static_cast<float>(markup->bbox[1]) + markup->pos[1];
            const float loZ = static_cast<float>(markup->bbox[2]) + markup->pos[2];
            const float hiX = static_cast<float>(markup->bbox[3]) + markup->pos[0];
            const float hiY = static_cast<float>(markup->bbox[4]) + markup->pos[1];
            const float hiZ = static_cast<float>(markup->bbox[5]) + markup->pos[2];

            const cdc::Vector3 corners[8] = {
                cdc::Vector3::Make(loX, loY, loZ, 0.0f),
                cdc::Vector3::Make(hiX, loY, loZ, 0.0f),
                cdc::Vector3::Make(loX, hiY, loZ, 0.0f),
                cdc::Vector3::Make(hiX, hiY, loZ, 0.0f),
                cdc::Vector3::Make(loX, loY, hiZ, 0.0f),
                cdc::Vector3::Make(hiX, loY, hiZ, 0.0f),
                cdc::Vector3::Make(loX, hiY, hiZ, 0.0f),
                cdc::Vector3::Make(hiX, hiY, hiZ, 0.0f),
            };

            for (int i = 0; i < 8; ++i) {
                const cdc::Vector3 w = modelXform * corners[i];
                s0 = cdc::CompMin(s0, w);
                s1 = cdc::CompMax(s1, w);
            }
        } else {
            s0 = cdc::Vector3::Make(
                static_cast<float>(markup->bbox[0]) + markup->pos[0],
                static_cast<float>(markup->bbox[1]) + markup->pos[1],
                static_cast<float>(markup->bbox[2]) + markup->pos[2],
                0.0f);
            s1 = cdc::Vector3::Make(
                static_cast<float>(markup->bbox[3]) + markup->pos[0],
                static_cast<float>(markup->bbox[4]) + markup->pos[1],
                static_cast<float>(markup->bbox[5]) + markup->pos[2],
                0.0f);
        }
        clamped_s0 = s0;
        clamped_s1 = s1;
    }
}

// 0x005b7280 (PDB: 0x005b9bf0 / ?FindValidJumpTarget@@YA_NABUJumpTargetingInput@@AAUValidTarget@@@Z)
bool FindValidJumpTarget(const JumpTargetingInput& input, ValidTarget& output)
{
    constexpr float kMaxJumpTime = 30.0f;
    constexpr float kHalfMaxJumpTimeSq = 450.0f; // 0.5f * 30.0f * 30.0f

    const cdc::Vector3 worldJumpVel =
        cdc::RotZ(input.localJumpVel, input.desiredDir) + input.platVel;
    const cdc::Vector3 gravityVec = cdc::Vector3::Make(0.0f, 0.0f, input.gravity, 0.0f);

    cdc::Array<PotentialTarget> potentialTargetArray;
    float probeLambda = 1.0f;
    cdc::Vector3 probeNormal;
    const cdc::Vector3 probeDir =
        worldJumpVel * kMaxJumpTime + gravityVec * kHalfMaxJumpTimeSq;

    gMarkUpDetector->GetSAP()->LineProbe(
        &probeLambda,
        &probeNormal,
        input.jumpStart,
        probeDir,
        SweepAndPrune::TEST_XY,
        LineProbeSAPCallback,
        &potentialTargetArray);

    Parabola worldFramePath;
    worldFramePath.x0 = input.jumpStart;
    worldFramePath.v0 = worldJumpVel;
    worldFramePath.az = input.gravity;
    worldFramePath.tMax = kMaxJumpTime;

    cdc::Array<ValidTarget> validTargetArray;

    for (uint32_t i = 0; i < potentialTargetArray.size; ++i) {
        const PotentialTarget& potential = potentialTargetArray[i];
        const MarkUpBox* mbox = potential.mbox;
        if (mbox->markup == nullptr || !mbox->IsEnabled()) {
            continue;
        }

        const int lineId = potential.lineId;
        if (TargetIsInIgnoreList(mbox, lineId, input.ignoreList)) {
            continue;
        }

        cdc::Vector3 s0;
        cdc::Vector3 s1;
        cdc::Vector3 clamped_s0;
        cdc::Vector3 clamped_s1;
        ComputeMarkupExtents(s0, s1, clamped_s0, clamped_s1, mbox, lineId);

        Parabola markupFramePath;
        markupFramePath.x0 = input.jumpStart;
        markupFramePath.v0 = worldJumpVel - mbox->velocity;
        markupFramePath.az = input.gravity;
        markupFramePath.tMax = kMaxJumpTime;

        if ((mbox->flags & MUD_FLAG_JUMPLANDING) != 0) {
            if (MarkupBoxContainsPoint(mbox, input.jumpStart)) {
                continue;
            }

            cdc::Vector3 targetCenter = (s0 + s1) * 0.5f;
            targetCenter.z = s0.z;

            float resultTime[2];
            cdc::Vector3 resultPoint[2];
            const int count = ParabolaVsPoint(resultTime, resultPoint, &markupFramePath, targetCenter);
            if (count == 0) {
                continue;
            }

            float t = resultTime[0];
            cdc::Vector3 p = resultPoint[0];
            if (count == 2 && resultTime[1] < resultTime[0]) {
                t = resultTime[1];
                p = resultPoint[1];
            }

            const cdc::Vector3 mboxDisp = mbox->velocity * t;
            const cdc::Vector3 pWorld = p + mboxDisp;
            const cdc::Vector3 s0World = s0 + mboxDisp;
            const cdc::Vector3 s1World = s1 + mboxDisp;

            (void)GetPlayerMarkupTuneData(mbox->flags);

            if (!VerticalDistanceCheck(mbox, worldFramePath.GetPos(t), s0World, s1World)) {
                continue;
            }
            if (!HeightCheck(mbox, pWorld, worldFramePath)) {
                continue;
            }

            cdc::Vector3 approach = pWorld - (input.jumpStart + input.platVel * t);
            if (approach.IsZero3()) {
                approach = MATH3D_ConvertAngleToVector(input.desiredDir);
            }
            if (!RotationLimitCheck(mbox, approach, input.desiredDir, input.zRotLimit)) {
                continue;
            }

            const cdc::Vector3 flatApproach = cdc::Vector3::Make(approach.x, approach.y, 0.0f, 0.0f);
            const float facing = MATH3D_AngleFromVector(&flatApproach);
            const bool attachUpHint = markupFramePath.GetVel(t).z > 0.0f;

            validTargetArray.push_back(ValidTarget(
                mbox,
                lineId,
                t,
                p,
                mbox->velocity,
                worldFramePath,
                0.0f,
                facing,
                0.0f,
                attachUpHint));
        } else {
            float resultTime[4];
            cdc::Vector3 resultPoint[4];
            const int count = ParabolaVsSegment(
                resultTime, resultPoint, &markupFramePath, clamped_s0, clamped_s1);
            if (count <= 0) {
                continue;
            }

            for (int k = 0; k < count; ++k) {
                const float t = resultTime[k];
                const cdc::Vector3 p = resultPoint[k];
                const float splineT = ComputeSplineT(p, s0, s1) + static_cast<float>(lineId);

                const cdc::Vector3 mboxDisp = mbox->velocity * t;
                const cdc::Vector3 pWorld = p + mboxDisp;
                const cdc::Vector3 s0World = s0 + mboxDisp;
                const cdc::Vector3 s1World = s1 + mboxDisp;

                const PlayerMarkupTuneData* tuneData = GetPlayerMarkupTuneData(mbox->flags);
                if (t >= kMaxJumpTime) {
                    continue;
                }

                const cdc::Vector3 futureStart = input.jumpStart + input.platVel * t;
                if (!HorizontalDistanceCheck(mbox, futureStart, pWorld, worldFramePath.GetPos(t))) {
                    continue;
                }
                if (!VerticalDistanceCheck(mbox, worldFramePath.GetPos(t), s0World, s1World)) {
                    continue;
                }
                if (!HeightCheck(mbox, pWorld, worldFramePath)) {
                    continue;
                }

                cdc::Vector3 approach = pWorld - futureStart;
                if (approach.IsZero2()) {
                    approach = MATH3D_ConvertAngleToVector(input.desiredDir);
                }
                if (!RotationLimitCheck(mbox, approach, input.desiredDir, input.zRotLimit)) {
                    continue;
                }
                if (!PrimFacingCheck(mbox, approach, s0World, s1World)) {
                    continue;
                }

                float planeDist = 0.0f;
                if (input.jumpMode != 10) {
                    planeDist = ComputeMultipleOutcomeDist(
                        mbox, worldFramePath, s0World, s1World, pWorld, t);
                }
                if ((mbox->flags & MUD_FLAG_LEDGEGRAB) != 0 &&
                    !MultipleOutcomeSuccessCheck(tuneData, planeDist)) {
                    continue;
                }

                if (t < input.minTime) {
                    continue;
                }
                if (!NotTooClose(input.jumpStart, pWorld, input.jumpMode, input.minXYDist)) {
                    continue;
                }
                if (!LedgeDynoJumpCheck(input.jumpMode, worldFramePath, t)) {
                    continue;
                }

                const cdc::Vector3 flatApproach = cdc::Vector3::Make(approach.x, approach.y, 0.0f, 0.0f);
                const float facing = MATH3D_AngleFromVector(&flatApproach);
                const bool attachUpHint = markupFramePath.GetVel(t).z > 0.0f;

                validTargetArray.push_back(ValidTarget(
                    mbox,
                    lineId,
                    t,
                    p,
                    mbox->velocity,
                    worldFramePath,
                    planeDist,
                    facing,
                    splineT,
                    attachUpHint));
            }
        }
    }

    ValidTarget bestTarget;
    bestTarget.mbox = nullptr;
    bestTarget.t = FLT_MAX;
    bestTarget.p = cdc::Vector3::Make(0.0f, 0.0f, -FLT_MAX, 0.0f);
    bestTarget.planeDist = 0.0f;

    bool found = false;
    if (input.jumpMode == 2 || input.jumpMode == 10) {
        for (uint32_t i = 0; i < validTargetArray.size; ++i) {
            if (validTargetArray[i].p.z > bestTarget.p.z) {
                bestTarget = validTargetArray[i];
                found = true;
            }
        }
    } else {
        float bestTime = FLT_MAX;
        for (uint32_t i = 0; i < validTargetArray.size; ++i) {
            if (validTargetArray[i].t < bestTime) {
                bestTime = validTargetArray[i].t;
                bestTarget = validTargetArray[i];
                found = true;
            }
        }
    }

    if (!found) {
        return false;
    }

    output = bestTarget;
    return true;
}
