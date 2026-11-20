#include "game/forwarddynamics.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/anim/anim.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/g2/instncg2.h"
#include "game/g2/quatg2.h"
#include "game/gameloop.h"
#include "game/math3d.h"
#include "game/obtable.h"

#include <cfloat>
#include <cmath>
#include <cstring>

// External globals & cross-subsystem functions
extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0)
extern void MULTIBODY_LegacyLineProbe(
    unsigned int flags,
    PCollideInfo* info,
    BaseInstance* player); // 0x00556060 (PDB: 0x00558150)

// 0x004dee60: Stripped debug line drawer (ret in retail)
extern void G2Debug_DrawLine(
    int r,
    int g,
    int b,
    float x0,
    float y0,
    float z0,
    float x1,
    float y1,
    float z1);

// 0x0107f5e4 (PDB: 0x01082320 / ?gClothMarkerCache@@3V?$ArrayMap@HUClothMarkerPlaneData@@@cdc@@A)
cdc::ArrayMap<int, ClothMarkerPlaneData> gClothMarkerCache;

namespace {

constexpr float kInvRandMax = 3.0518509e-5f;  // 1.0f / 32767.0f (0x38000100)
constexpr float kInvRand65536 = 1.5258789e-5f; // 1.0f / 65536.0f (0x37800000)
constexpr float kWindFreq1 = 0.00018311664f;   // 3.0f / 16383.0f (0x39400300)
constexpr float kWindFreq2 = 0.00042727217f;   // 7.0f / 16383.0f (0x39e00380)
constexpr float kSphereMoveEps = 1.0e-5f;      // 0x3727c5ac
constexpr float kCollisionDragScale = 0.95f;   // 0x3f733333

inline cdc::Vector3 ToVec3(const cdc::Vector& v)
{
    return cdc::Vector3::Make(v.x, v.y, v.z, v.w);
}

} // namespace

// 0x00432580 (PDB: 0x004338c0 / ?CLOTH_ForwardDynamicsAllocatePoints@@YAHPAUForwardDynamics@@@Z)
int CLOTH_ForwardDynamicsAllocatePoints(ForwardDynamics* fd)
{
    const int numPoints = static_cast<int>(fd->numPoints);
    const int flagWords = (numPoints >> 5) + 1;
    const int totalVecs = numPoints * 4;
    const uint32_t totalBytes = static_cast<uint32_t>((flagWords + totalVecs * 2) * 8);

    void* mem = cdc::Alloc::Default()->Alloc(totalBytes, static_cast<cdc::MemTag>(0));
    fd->ptList = static_cast<cdc::Vector3*>(mem);
    if (mem == nullptr) {
        return 0;
    }

    cdc::Vector3* base = fd->ptList;
    fd->points = base;
    fd->lastPoints = base + numPoints;
    fd->colPoints = base + numPoints * 2;
    fd->colNormals = base + numPoints * 3;

    uint32_t* flagsBase = reinterpret_cast<uint32_t*>(base + totalVecs);
    fd->colUpdateFlagsBuffer = flagsBase;
    fd->colUpdateFlags = flagsBase;
    fd->lastColUpdateFlags = flagsBase + flagWords;

    std::memset(base, 0, totalBytes);

    for (int i = 0; i < totalVecs; ++i) {
        fd->ptList[i].w = 1.0f;
    }

    return 1;
}

// 0x00432660 (PDB: 0x004339a0 / ?CLOTH_ForwardDynamicsDeallocatePoints@@YAXPAUForwardDynamics@@@Z)
void CLOTH_ForwardDynamicsDeallocatePoints(ForwardDynamics* fd)
{
    if (fd->ptList != nullptr) {
        cdc::Alloc::Default()->Free(fd->ptList);
        fd->ptList = nullptr;
        fd->points = nullptr;
        fd->lastPoints = nullptr;
        fd->colPoints = nullptr;
        fd->colNormals = nullptr;
        fd->colUpdateFlagsBuffer = nullptr;
        fd->colUpdateFlags = nullptr;
        fd->lastColUpdateFlags = nullptr;
    }
}

// 0x004326c0 (PDB: 0x00433a00 / ?CLOTH_SetUpForwardDynamics@@YAXPAUForwardDynamics@@IIIIIIIIIPAUFDDistanceRule@@PAUFDCapsuleRule@@PAUFDPlaneRule@@PAUFDHandednessRule@@PAUFDCollideRule@@PAUFDSphereCollideRule@@PAUFDSideCollideRule@@PAUFDPointMoveRule@@IPAVVector3@cdc@@M@Z)
void CLOTH_SetUpForwardDynamics(
    ForwardDynamics* fd,
    unsigned int numPoints,
    unsigned int numDistRules,
    unsigned int numCapsuleRules,
    unsigned int numPlaneRules,
    unsigned int numHandRules,
    unsigned int numCollideRules,
    unsigned int numSphereCollideRules,
    unsigned int numSideCollideRules,
    unsigned int numPointMoveRules,
    FDDistanceRule* distRules,
    FDCapsuleRule* capsuleRules,
    FDPlaneRule* planeRules,
    FDHandednessRule* handRules,
    FDCollideRule* collideRules,
    FDSphereCollideRule* sphereCollideRules,
    FDSideCollideRule* sideCollideRules,
    FDPointMoveRule* pointMoveRules,
    unsigned int numPasses,
    cdc::Vector3* additionalAccel,
    float drag)
{
    fd->numPoints = numPoints;
    fd->numPasses = numPasses;
    fd->numDistRules = numDistRules;
    fd->numCapsuleRules = numCapsuleRules;
    fd->numPlaneRules = numPlaneRules;
    fd->numHandRules = numHandRules;
    fd->numCollideRules = numCollideRules;
    fd->numSphereCollideRules = numSphereCollideRules;
    fd->numSideCollideRules = numSideCollideRules;
    fd->numPointMoveRules = numPointMoveRules;
    fd->distRules = distRules;
    fd->capsuleRules = capsuleRules;
    fd->planeRules = planeRules;
    fd->handRules = handRules;
    fd->sphereCollideRules = sphereCollideRules;
    fd->sideCollideRules = sideCollideRules;
    fd->collideRules = collideRules;
    fd->pointMoveRules = pointMoveRules;

    fd->ptList = nullptr;
    fd->colUpdateFlagsBuffer = nullptr;
    fd->lastTimeMult = 1.0f;
    fd->numCollisions = 0;
    fd->lastAdditionalAccel.x = 0.0f;
    fd->lastAdditionalAccel.y = 0.0f;
    fd->lastAdditionalAccel.z = 0.0f;

    if (additionalAccel != nullptr) {
        fd->additionalAccel = *additionalAccel;
    }

    if (drag > 1.0f) {
        fd->dragFactor = 0.0f;
    } else if (drag < 0.0f) {
        fd->dragFactor = 1.0f;
    } else {
        fd->dragFactor = 1.0f - drag;
    }
}

// 0x004327d0 (PDB: 0x00433b10 / ?CLOTH_ForwardDynamicsExecuteHandednessRules@@YAIPAVVector3@cdc@@0PAUFDHandednessRule@@H@Z)
unsigned int CLOTH_ForwardDynamicsExecuteHandednessRules(
    cdc::Vector3* points,
    cdc::Vector3* lastPoints,
    FDHandednessRule* rules,
    int numRules)
{
    unsigned int modified = 0;
    for (int i = 0; i < numRules; ++i) {
        const FDHandednessRule& rule = rules[i];
        const cdc::Vector3& p0 = points[rule.point[0]];
        const cdc::Vector3& p1 = points[rule.point[1]];
        const cdc::Vector3& p2 = points[rule.point[2]];
        const uint16_t moveIdx = rule.movePt;

        const cdc::Vector3 e1 = p1 - p0;
        const cdc::Vector3 e2 = p2 - p0;
        const cdc::Vector3 v = points[moveIdx] - p0;

        cdc::Vector3 n;
        cdc::Cross3(&n, e1, e2);

        if (cdc::Dot3(n, v) < 0.0f) {
            n.Normalize3();
            const float proj = cdc::Dot3(n, v);
            const cdc::Vector3 corr = n * (proj + proj);
            points[moveIdx] = points[moveIdx] - corr;
            lastPoints[moveIdx] = lastPoints[moveIdx] - corr;
            modified = 1;
        }
    }
    return modified;
}

// 0x00432930 (PDB: 0x00433c70 / ?CLOTH_ForwardDynamicsExecuteCapsuleRules@@YAXPAUForwardDynamics@@@Z)
void CLOTH_ForwardDynamicsExecuteCapsuleRules(ForwardDynamics* fd)
{
    for (uint32_t i = 0; i < fd->numCapsuleRules; ++i) {
        const FDCapsuleRule& rule = fd->capsuleRules[i];
        const cdc::Vector3 p0 = fd->points[rule.point[0]];
        const cdc::Vector3 p1 = fd->points[rule.point[1]];
        const float radius = rule.radius;
        const float radiusSq = radius * radius;
        const cdc::Vector3 seg = p1 - p0;

        for (uint32_t j = 0; j < fd->numPointMoveRules; ++j) {
            cdc::Vector3* ptPtr = &fd->points[fd->pointMoveRules[j].point];
            const cdc::Vector3 pt = *ptPtr;
            const float d0 = cdc::Dot3(seg, pt - p0);

            cdc::Vector3 closest;
            if (d0 <= 0.0f) {
                closest = p0;
            } else {
                const float d1 = cdc::Dot3(p0 - p1, pt - p1);
                if (d1 <= 0.0f) {
                    closest = p1;
                } else {
                    const float denom = d1 + d0;
                    closest = (p1 * d0 + p0 * d1) * (1.0f / denom);
                }
            }

            const cdc::Vector3 diff = pt - closest;
            const float distSq = cdc::Dot3(diff, diff);
            if (distSq < radiusSq) {
                const float scale = radius / std::sqrt(distSq);
                *ptPtr = closest + diff * scale;
            }
        }
    }
}

// 0x00432be0 (PDB: 0x00433f20 / ?CLOTH_ForwardDynamicsHandleSphereCollision@@YAXPAUForwardDynamics@@PAUSCollideInfo@@HM@Z)
void CLOTH_ForwardDynamicsHandleSphereCollision(
    ForwardDynamics* fd,
    SCollideInfo* scollideInfo,
    int ptIndex,
    float radius)
{
    if (radius < 1.0f) {
        radius = 1.0f;
    }

    cdc::Vector3* pt = &fd->points[ptIndex];
    cdc::Vector3* oldPt = ((fd->lastColUpdateFlags[ptIndex >> 5] & (1u << (ptIndex & 31))) != 0)
        ? &fd->colPoints[ptIndex]
        : &fd->lastPoints[ptIndex];

    const cdc::Vector3 delta = *pt - *oldPt;
    if (delta.Len3() > kSphereMoveEps) {
        scollideInfo->oldPos = oldPt;
        Sphere* sphere = scollideInfo->sphere;
        sphere->radius = radius;
        sphere->radiusSquared = radius * radius;
        sphere->position = *pt;
    }
}

// 0x00432cd0 (PDB: 0x00434010 / ?CLOTH_SetupCloth@@YAIPAUInstance@@PAUClothSetup@@IPAUCloth@@@Z)
unsigned int CLOTH_SetupCloth(
    Instance* instance,
    ClothSetup* setup,
    unsigned int numPasses,
    Cloth* cloth)
{
    cloth->instance = nullptr;
    cloth->flags = 0;

    if (instance->object == nullptr ||
        instance->object->modelList == nullptr ||
        instance->object->modelList[0] == nullptr ||
        instance->object->modelList[0]->segmentList == nullptr) {
        return 0;
    }

    cdc::Vector3 accel = cdc::Vector3::Make(0.0f, 0.0f, setup->gravity * -0.5f, 0.0f);
    CLOTH_SetUpForwardDynamics(
        &cloth->fd,
        setup->numPoints,
        setup->numDistRules,
        setup->numCapsuleRules,
        setup->numPlaneRules,
        setup->numHandRules,
        setup->numCollides,
        setup->numSphereCollides,
        setup->numSideCollides,
        setup->numPointMoveRules,
        setup->distRules,
        setup->capsuleRules,
        setup->planeRules,
        setup->handRules,
        setup->collideRules,
        setup->sphereCollideRules,
        setup->sideCollideRules,
        setup->pointMoveRules,
        numPasses,
        &accel,
        setup->drag);

    cloth->windResponse = setup->windResponse;
    cloth->time = 0;
    cloth->timeMult = 0.0f;
    cloth->flags = 0;
    cloth->impulseTimer = 0;
    cloth->impulseMin = -1.0f;
    cloth->impulseMax = -1.0f;
    cloth->impulseTimeBetween = 1000000;
    cloth->positionPoint = setup->positionPoint;
    cloth->dataFlags = setup->flags;
    cloth->numPoints = setup->numPoints;
    cloth->points = setup->points;
    cloth->numJointMaps = setup->numMaps;
    cloth->jointMaps = setup->maps;
    cloth->instance = instance;
    return 1;
}

// 0x00432e10 (PDB: 0x00434150 / ?CLOTH_CleanUpCloth@@YAXPAUCloth@@@Z)
void CLOTH_CleanUpCloth(Cloth* cloth)
{
    if (cloth != nullptr && cloth->instance != nullptr) {
        CLOTH_ForwardDynamicsDeallocatePoints(&cloth->fd);
    }
}

// 0x00432e30 (PDB: 0x00434170 / ?CLOTH_ClothGetEulerAnglesFromMatrix@@YAXPAVMatrix@cdc@@IPAU_G2EulerAngles_Type@@@Z)
void CLOTH_ClothGetEulerAnglesFromMatrix(
    cdc::Matrix* matrix,
    unsigned int jointOrder,
    _G2EulerAngles_Type* euler)
{
    switch (jointOrder) {
    case 1:
        G2EulerAngles_FromMatrixf(euler, matrix, 0x09);
        break;
    case 2:
        G2EulerAngles_FromMatrixf(euler, matrix, 0x11);
        break;
    case 3:
        G2EulerAngles_FromMatrixf(euler, matrix, 0x05);
        break;
    case 4:
        G2EulerAngles_FromMatrixf(euler, matrix, 0x0d);
        break;
    case 5:
        G2EulerAngles_FromMatrixf(euler, matrix, 0x01);
        break;
    default:
        G2EulerAngles_FromMatrixf(euler, matrix, 0x15);
        break;
    }
}

// 0x00432ef0 (PDB: 0x00434230 / ?CLOTH_ClothApplyMatrixFromEulerAngles@@YAXPAU_G2EulerAngles_Type@@IHPAVMatrix@cdc@@@Z)
void CLOTH_ClothApplyMatrixFromEulerAngles(
    _G2EulerAngles_Type* euler,
    unsigned int jointOrder,
    int upTo,
    cdc::Matrix* matrix)
{
    int order[3];
    switch (jointOrder) {
    case 1:
        order[0] = 0;
        order[1] = 2;
        order[2] = 1;
        break;
    case 2:
        order[0] = 1;
        order[1] = 0;
        order[2] = 2;
        break;
    case 3:
        order[0] = 1;
        order[1] = 2;
        order[2] = 0;
        break;
    case 4:
        order[0] = 2;
        order[1] = 0;
        order[2] = 1;
        break;
    case 5:
        order[0] = 2;
        order[1] = 1;
        order[2] = 0;
        break;
    default:
        order[0] = 0;
        order[1] = 1;
        order[2] = 2;
        break;
    }

    const int* axisPtr = &order[3 - upTo];
    for (int i = 0; i < upTo; ++i) {
        switch (axisPtr[i]) {
        case 0:
            matrix->RotX(std::sin(euler->x), std::cos(euler->x));
            break;
        case 1:
            matrix->RotY(std::sin(euler->y), std::cos(euler->y));
            break;
        case 2:
            matrix->RotZ(std::sin(euler->z), std::cos(euler->z));
            break;
        default:
            break;
        }
    }
}

// 0x00433040 (PDB: 0x00434380 / ?CLOTH_ClothAddImpulses@@YAXPAUCloth@@@Z)
void CLOTH_ClothAddImpulses(Cloth* cloth)
{
    const float impulseMin = cloth->impulseMin;
    const float impulseRange = cloth->impulseMax - impulseMin;
    if (impulseMin < 0.0f || impulseRange <= 0.0f) {
        return;
    }

    const uint32_t currentTime = gameTrackerX.currentTime;
    if (currentTime <= cloth->impulseTimer) {
        return;
    }

    const uint32_t numPoints = cloth->fd.numPoints;
    ClothPoint* points = cloth->points;
    cdc::Vector3* lastPoints = cloth->fd.lastPoints;

    for (uint32_t i = 0; i < cloth->numImpulses; ++i) {
        gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
        const uint32_t ptIdx = ((gRndSeed >> 16) & 0x7fffu) % numPoints;
        if ((points[ptIdx].flags & 1u) == 0) {
            gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
            const int r = static_cast<int>((gRndSeed >> 16) & 0x7fffu);
            lastPoints[ptIdx].z -= (static_cast<float>(r) * impulseRange * kInvRandMax + impulseMin);
        }
    }

    cloth->impulseTimer = currentTime + cloth->impulseTimeBetween;
}

// 0x00433150 (PDB: 0x00434490 / ?CLOTH_ClothAddWind@@YAXPAUCloth@@M@Z)
void CLOTH_ClothAddWind(Cloth* cloth, float timeMult)
{
    if (cloth->windResponse == 0.0f || (cloth->flags & 1u) == 0) {
        return;
    }

    const uint32_t t1 = gameTrackerX.currentTime & 0x3fffu;
    const float w1 = std::sin(cdc::Limit360(static_cast<float>(t1) * kWindFreq1)) * 2.0f * timeMult;
    const uint32_t t2 = gameTrackerX.currentTime & 0x3fffu;
    const float w2 = std::sin(cdc::Limit360(static_cast<float>(t2) * kWindFreq2)) * timeMult;

    for (uint32_t i = 0; i < cloth->numPoints; ++i) {
        if ((cloth->points[i].flags & 1u) == 0) {
            gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
            const int r = static_cast<int>((gRndSeed >> 16) & 0x7fffu);
            const float jitter = (static_cast<float>(r) * kInvRand65536 - 1.0f) * 0.2f;
            cloth->fd.lastPoints[i].x += (jitter + w2 + w1) * cloth->windResponse;
        }
    }
}

// 0x004332b0 (PDB: 0x004345f0 / ?CLOTH_ForwardDynamicsExecuteDistanceRules@@YAXPAVVector3@cdc@@0PAIPAUFDDistanceRule@@H@Z)
void CLOTH_ForwardDynamicsExecuteDistanceRules(
    cdc::Vector3* points,
    cdc::Vector3* colNormals,
    unsigned int* colUpdateFlags,
    FDDistanceRule* rules,
    int numRules)
{
    for (int i = 0; i < numRules; ++i) {
        const FDDistanceRule& rule = rules[i];
        const int idx0 = rule.point[0];
        const int idx1 = rule.point[1];

        const cdc::Vector3 p0 = points[idx0];
        const cdc::Vector3 p1 = points[idx1];
        const cdc::Vector3 delta = p1 - p0;
        const float dist = delta.Len3();
        const float minD = std::sqrt(rule.minDist);
        const float maxD = std::sqrt(rule.maxDist);

        float ratio;
        if (dist == 0.0f) {
            ratio = 0.0f;
        } else if (dist < minD) {
            ratio = (dist - minD) / dist;
        } else if (dist > maxD) {
            ratio = (dist - maxD) / dist;
        } else {
            continue;
        }

        const bool fixed0 = (rule.flags[0] & 1u) != 0;
        const bool fixed1 = (rule.flags[1] & 1u) != 0;
        if (!fixed0 && !fixed1) {
            ratio *= 0.5f;
        }

        const cdc::Vector3 corr = delta * ratio;

        if (!fixed0) {
            if ((colUpdateFlags[idx0 >> 5] & (1u << (idx0 & 31))) != 0) {
                const cdc::Vector3& n = colNormals[idx0];
                const float d = cdc::Dot3(n, corr);
                if (d < 0.0f) {
                    points[idx0] = p0 + (corr - n * d);
                } else {
                    points[idx0] = p0 + corr;
                }
            } else {
                points[idx0] = p0 + corr;
            }
        }

        if (!fixed1) {
            if ((colUpdateFlags[idx1 >> 5] & (1u << (idx1 & 31))) != 0) {
                const cdc::Vector3& n = colNormals[idx1];
                const float d = cdc::Dot3(n, corr);
                if (d > 0.0f) {
                    // Retail (0x004334a9..0x004334b6) computes p1 - (corr + n * d).
                    points[idx1] = points[idx1] - (corr + n * d);
                } else {
                    points[idx1] = points[idx1] - corr;
                }
            } else {
                points[idx1] = points[idx1] - corr;
            }
        }
    }
}

// 0x004334f0 (PDB: 0x00434830 / ?CLOTH_ForwardDynamicsMovePoints@@YAXPAUForwardDynamics@@M@Z)
void CLOTH_ForwardDynamicsMovePoints(ForwardDynamics* fd, float timeMult)
{
    const cdc::Vector3 halfLastDtSqAccel =
        fd->lastAdditionalAccel * (0.5f * fd->lastTimeMult * fd->lastTimeMult);
    const cdc::Vector3 halfDtSqAccel =
        fd->additionalAccel * (0.5f * timeMult * timeMult);
    const float invLastDt = 1.0f / fd->lastTimeMult;
    const cdc::Vector3 lastDtAccel = fd->lastAdditionalAccel * fd->lastTimeMult;

    for (uint32_t i = 0; i < fd->numPointMoveRules; ++i) {
        const FDPointMoveRule& rule = fd->pointMoveRules[i];
        if (rule.count != 0) {
            const uint32_t ptIdx = rule.point;
            float drag = fd->dragFactor;
            if ((fd->colUpdateFlags[ptIdx >> 5] & (1u << (ptIdx & 31))) != 0) {
                drag *= kCollisionDragScale;
            }

            const cdc::Vector3& cur = fd->points[ptIdx];
            const cdc::Vector3& prev = fd->lastPoints[ptIdx];
            const cdc::Vector3 vel =
                (((cur - prev) - halfLastDtSqAccel) * invLastDt + lastDtAccel) * drag;
            fd->lastPoints[ptIdx] = cur + vel * timeMult + halfDtSqAccel;
        }
    }

    fd->lastTimeMult = timeMult;
    fd->lastAdditionalAccel = fd->additionalAccel;

    cdc::Vector3* prevPoints = fd->lastPoints;
    fd->lastPoints = fd->points;
    fd->points = prevPoints;

    uint32_t* prevFlags = fd->lastColUpdateFlags;
    fd->lastColUpdateFlags = fd->colUpdateFlags;
    fd->colUpdateFlags = prevFlags;

    const size_t flagBytes = static_cast<size_t>((fd->numPoints >> 5) + 1) * sizeof(uint32_t);
    std::memset(fd->colUpdateFlags, 0, flagBytes);
    fd->numCollisions = 0;
}

// 0x004336d0 (PDB: 0x00434a10 / ?CLOTH_ForwardDynamicsHandleCollisions@@YAXPAUInstance@@PAUForwardDynamics@@@Z)
void CLOTH_ForwardDynamicsHandleCollisions(Instance* instance, ForwardDynamics* fd)
{
    Sphere sphere;

    if (fd->numCollideRules != 0) {
        SCollideInfo info;
        info.sphere = &sphere;
        info.collideFunc = nullptr;
        info.id = 0;
        info.segment = 0;
        info.instance = nullptr;
        info.prim = nullptr;

        for (uint32_t i = 0; i < fd->numCollideRules; ++i) {
            const FDCollideRule& rule = fd->collideRules[i];
            CLOTH_ForwardDynamicsHandleSphereCollision(
                fd, &info, static_cast<int>(rule.point), rule.radius);
        }
    }

    if (fd->numSphereCollideRules != 0) {
        SCollideInfo info;
        info.sphere = &sphere;
        info.collideFunc = nullptr;
        info.id = 0;
        info.segment = 0;
        info.instance = nullptr;
        info.prim = nullptr;

        for (uint32_t i = 0; i < fd->numSphereCollideRules; ++i) {
            const FDSphereCollideRule& rule = fd->sphereCollideRules[i];
            CLOTH_ForwardDynamicsHandleSphereCollision(
                fd, &info, static_cast<int>(rule.point), rule.radius);
        }
    }

    if (fd->numSideCollideRules != 0) {
        PCollideInfo pcol;
        pcol.collideType = 0x13;

        for (uint32_t i = 0; i < fd->numSideCollideRules; ++i) {
            const FDSideCollideRule& rule = fd->sideCollideRules[i];
            cdc::Vector3& pt0 = fd->points[rule.point[0]];
            cdc::Vector3& pt1 = fd->points[rule.point[1]];

            pcol.startPoint = pt0;
            pcol.endPoint = pt1;
            MULTIBODY_LegacyLineProbe(0x52c18a3u, &pcol, instance);
            if (pcol.type != 0) {
                const float d = cdc::Dot3(pt1 - pcol.endPoint, pcol.worldNormal);
                pt1 = pt1 - pcol.worldNormal * d;
            }
        }
    }
}

// 0x00433890 (PDB: 0x00434bd0 / ?CLOTH_RelocateForwardDynamics@@YAXPAUForwardDynamics@@ABVVector3@cdc@@@Z)
void CLOTH_RelocateForwardDynamics(ForwardDynamics* fd, const cdc::Vector3& offset)
{
    if (fd->ptList == nullptr) {
        return;
    }

    for (uint32_t i = 0; i < fd->numPoints; ++i) {
        fd->points[i] = fd->points[i] + offset;
        fd->lastPoints[i] = fd->lastPoints[i] + offset;
    }
}

// 0x004338f0 (PDB: 0x00434c30 / ?CLOTH_SegmentPivot@@YAXPAUSegment@@HPAVVector3@cdc@@@Z)
void CLOTH_SegmentPivot(Segment* segmentList, int segmentIndex, cdc::Vector3* outPivot)
{
    *outPivot = segmentList[segmentIndex].pivot;
    int parent = segmentList[segmentIndex].parent;
    while (parent != -1) {
        *outPivot = *outPivot + segmentList[parent].pivot;
        parent = segmentList[parent].parent;
    }
}

// 0x00433960 (PDB: 0x00434ca0 / ?CLOTH_ConvertMatrixToInterpState@@YAXPAUInstance@@@Z)
void CLOTH_ConvertMatrixToInterpState(Instance* instance)
{
    AnimProcessor* anim = instance->animComponent->mAnimProcessor;
    Model* model = instance->object->modelList[0];
    if (model == nullptr || model->segmentList == nullptr) {
        return;
    }

    Segment* segList = model->segmentList;
    cdc::Matrix* oldMatrices = instance->oldMatrix;
    cdc::Matrix* segMat = oldMatrices;
    int segIdx = 0;

    for (int s = anim->mSectionCount; s > 0; --s) {
        AnimFragmentProcessor* section = &anim->mSection[s];
        G2AnimInterpInfo* interpInfo = ((section->mFlags & 0x200u) != 0)
            ? &section->mAnimProcessor->mInterpInfo
            : nullptr;

        if (interpInfo->stateBlockList != nullptr) {
            continue;
        }
        if (AnimProcessor::AllocateInterpStateBlockList(section) == nullptr) {
            continue;
        }

        interpInfo->targetTime = 0.0f;
        interpInfo->duration = 10000.0f;

        G2AnimInterpStateBlock* block = interpInfo->stateBlockList;
        G2AnimQuatInfo* qi = &block->quatInfo[0];
        int remainingInBlock = 4;

        for (int k = 0; k < section->mSegCount; ++k) {
            if (segIdx == 0) {
                qi->srcQuat.x = 0.0f;
                qi->srcQuat.y = 0.0f;
                qi->srcQuat.z = 0.0f;
                qi->srcQuat.w = 1.0f;
                qi->srcTrans = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
                qi->destTrans = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            } else {
                const int parent = segList[segIdx].parent;
                const cdc::Matrix& parentMat = oldMatrices[parent];

                cdc::Matrix invParent;
                cdc::OrthonormalInverse3x3(&invParent, parentMat);

                const cdc::Vector3 deltaPos = ToVec3(segMat->col3) - ToVec3(parentMat.col3);
                qi->srcTrans = cdc::Mul3x3(invParent, deltaPos);

                cdc::Matrix relMat;
                cdc::Mul3x3(&relMat, invParent, *segMat);
                G2Quat_FromMatrixf(&qi->srcQuat, &relMat);
            }

            qi->destQuat = qi->srcQuat;
            qi->srcScale = cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
            qi->destScale = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            qi->srcTrans.w = 0.0f;
            qi->destTrans = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

            --remainingInBlock;
            if (remainingInBlock == 0) {
                block = block->next;
                qi = &block->quatInfo[0];
                remainingInBlock = 4;
            } else {
                ++qi;
            }

            ++segMat;
            ++segIdx;
        }
    }
}

// 0x00433bb0 (PDB: 0x00434ef0 / ?CLOTH_TurnOffCloth@@YAXPAUCloth@@I@Z)
void CLOTH_TurnOffCloth(Cloth* cloth, unsigned int convertToInterp)
{
    if (cloth != nullptr && cloth->instance != nullptr && (cloth->flags & 1u) != 0) {
        CLOTH_ForwardDynamicsDeallocatePoints(&cloth->fd);
        if (convertToInterp != 0) {
            CLOTH_ConvertMatrixToInterpState(cloth->instance);
        }
        cloth->flags &= ~1u;
    }
}

// 0x00433bf0 (PDB: 0x00434f30 / ?CLOTH_RelocateAllCloth@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
void CLOTH_RelocateAllCloth(Instance* instance, const cdc::Vector3& offset)
{
    for (int i = 0; i < instance->clothCount; ++i) {
        Cloth* cloth = &instance->clothList[i];
        if (cloth != nullptr && (cloth->flags & 1u) != 0) {
            CLOTH_RelocateForwardDynamics(&cloth->fd, offset);
        }
    }
}

// 0x00433c50 (PDB: 0x00434f90 / ?CLOTH_ReorientAllCloth@@YAXPAUInstance@@ABVEuler@cdc@@1@Z)
void CLOTH_ReorientAllCloth(
    Instance* instance,
    const cdc::Euler& oldRot,
    const cdc::Euler& newRot)
{
    const cdc::Vector3 pos = instance->position;
    const cdc::Vector3 negPos = cdc::Vector3::Make(-pos.x, -pos.y, -pos.z, -pos.w);
    CLOTH_RelocateAllCloth(instance, negPos);

    cdc::Euler negOldRot;
    negOldRot.x = -oldRot.x;
    negOldRot.y = -oldRot.y;
    negOldRot.z = -oldRot.z;
    negOldRot.w = 0.0f;

    cdc::Matrix invOldMat;
    invOldMat.Build(negOldRot);
    invOldMat.col3 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 1.0f);

    cdc::Matrix newMat;
    newMat.Build_XYZOrder(newRot);
    newMat.col3 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 1.0f);

    cdc::Matrix deltaMat;
    cdc::Mul3x3(&deltaMat, newMat, invOldMat);

    for (int i = 0; i < instance->clothCount; ++i) {
        Cloth* cloth = &instance->clothList[i];
        if ((cloth->flags & 1u) != 0 && cloth->fd.ptList != nullptr) {
            for (uint32_t j = 0; j < cloth->fd.numPoints; ++j) {
                cloth->fd.points[j] = cdc::Mul3x3(deltaMat, cloth->fd.points[j]);
                cloth->fd.lastPoints[j] = cdc::Mul3x3(deltaMat, cloth->fd.lastPoints[j]);
            }
        }
    }

    CLOTH_RelocateAllCloth(instance, pos);
}

// 0x00434100 (PDB: 0x00435440 / ?CLOTH_ClothApplyTransformInOrderUpTo@@YAXPAVMatrix@cdc@@IIPAVVector3@2@@Z)
void CLOTH_ClothApplyTransformInOrderUpTo(
    cdc::Matrix* matrix,
    unsigned int jointOrder,
    unsigned int upTo,
    cdc::Vector3* vec)
{
    if (upTo == 0) {
        return;
    }

    if (upTo == 3) {
        *vec = cdc::Mul3x3(*matrix, *vec);
        return;
    }

    _G2EulerAngles_Type euler;
    CLOTH_ClothGetEulerAnglesFromMatrix(matrix, jointOrder, &euler);

    cdc::Matrix partialMat;
    partialMat.Identity();
    CLOTH_ClothApplyMatrixFromEulerAngles(&euler, jointOrder, static_cast<int>(upTo), &partialMat);
    *vec = cdc::Mul3x3(partialMat, *vec);
}

// 0x004341b0 (PDB: 0x004354f0 / ?CLOTH_ClothSetPoints@@YAIPAUCloth@@I@Z)
unsigned int CLOTH_ClothSetPoints(Cloth* cloth, unsigned int setAll)
{
    cdc::Matrix* matrices = cloth->instance->matrix;
    if (matrices == nullptr) {
        return 0;
    }

    for (uint32_t i = 0; i < cloth->numPoints; ++i) {
        const ClothPoint& cp = cloth->points[i];
        cdc::Matrix* segMat = &matrices[cp.segment];
        if ((cp.flags & 1u) != 0 || setAll != 0) {
            cloth->fd.lastPoints[i] = ToVec3(segMat->col3);
            if ((cp.flags & 4u) == 0) {
                cdc::Vector3 offset = cdc::Vector3::Make(cp.x, cp.y, cp.z, 0.0f);
                CLOTH_ClothApplyTransformInOrderUpTo(segMat, cp.jointOrder, cp.upTo, &offset);
                cloth->fd.lastPoints[i] = cloth->fd.lastPoints[i] + offset;
            }
        }
    }

    if (setAll != 0) {
        for (uint32_t i = 0; i < cloth->numPoints; ++i) {
            cloth->fd.points[i] = cloth->fd.lastPoints[i];
        }
    }

    return 1;
}

// 0x004342c0 (PDB: 0x00435600 / ?CLOTH_InitClothState@@YAIPAUCloth@@@Z)
unsigned int CLOTH_InitClothState(Cloth* cloth)
{
    cloth->fd.lastTimeMult = 1.0f;
    return (CLOTH_ClothSetPoints(cloth, 1) != 0) ? 1u : 0u;
}

// 0x004342e0 (PDB: 0x00435620 / ?CLOTH_TurnOnCloth@@YAXPAUCloth@@@Z)
void CLOTH_TurnOnCloth(Cloth* cloth)
{
    if (cloth == nullptr || cloth->instance == nullptr || (cloth->flags & 1u) != 0) {
        return;
    }

    if (CLOTH_ForwardDynamicsAllocatePoints(&cloth->fd) == 0) {
        return;
    }

    Instance* inst = cloth->instance;
    bool tempMatrix = false;
    if (inst->matrix == nullptr) {
        inst->matrix = inst->matrixPool[inst->curMatrixPool] + 1;
        tempMatrix = true;
    }

    inst->animComponent->mAnimProcessor->mFlags &= ~4u;
    G2Instance_RebuildTransforms(inst);

    if (inst->oldMatrix == nullptr) {
        inst->oldMatrix = inst->matrix;
        inst->matrix = inst->matrixPool[inst->curMatrixPool ^ 1] + 1;
        G2Instance_RebuildTransforms(inst);
    }

    CLOTH_InitClothState(cloth);

    if (tempMatrix) {
        inst->matrix = nullptr;
    }

    cloth->flags |= 1u;
    cloth->stableTime = gameTrackerX.currentTime;
    cloth->time = gameTrackerX.currentTime;
    cloth->timeMult = 0.0f;
}

// 0x004343e0 (PDB: 0x00435720 / ?CLOTH_ClothConstrainMatrix@@YAXPAUClothJointMap@@PAVMatrix@cdc@@1@Z)
void CLOTH_ClothConstrainMatrix(
    ClothJointMap* map,
    cdc::Matrix* parentMatrix,
    cdc::Matrix* outMatrix)
{
    if ((map->flags & 7u) == 0) {
        return;
    }

    cdc::Matrix invParent;
    cdc::OrthonormalInverse3x3(&invParent, *parentMatrix);

    cdc::Matrix relMat;
    cdc::Mul3x3(&relMat, invParent, *outMatrix);

    _G2EulerAngles_Type euler;
    CLOTH_ClothGetEulerAnglesFromMatrix(&relMat, map->jointOrder, &euler);

    if ((map->flags & 1u) != 0) {
        euler.x = cdc::Limit180(euler.x);
        if (euler.x < map->xMin) {
            euler.x = map->xMin;
        } else if (euler.x > map->xMax) {
            euler.x = map->xMax;
        }
    }

    if ((map->flags & 2u) != 0) {
        euler.y = cdc::Limit180(euler.y);
        if (euler.y < map->yMin) {
            euler.y = map->yMin;
        } else if (euler.y > map->yMax) {
            euler.y = map->yMax;
        }
    }

    if ((map->flags & 4u) != 0) {
        euler.z = cdc::Limit180(euler.z);
        if (euler.z < map->zMin) {
            euler.z = map->zMin;
        } else if (euler.z > map->zMax) {
            euler.z = map->zMax;
        }
    }

    cdc::Matrix clampedRel;
    clampedRel.Identity();
    CLOTH_ClothApplyMatrixFromEulerAngles(&euler, map->jointOrder, 3, &clampedRel);
    cdc::Mul3x3(outMatrix, *parentMatrix, clampedRel);
}

// 0x004345b0 (PDB: 0x004358f0 / ?CLOTH_ClothJointMapToMatrix@@YAXPAUClothJointMap@@PAVVector3@cdc@@PAVMatrix@3@2@Z)
void CLOTH_ClothJointMapToMatrix(
    ClothJointMap* map,
    cdc::Vector3* points,
    cdc::Matrix* parentMatrix,
    cdc::Matrix* outMatrix)
{
    const int axis = map->axis;
    const cdc::Vector3& p0 = points[map->points[0]];
    const cdc::Vector3& p1 = points[map->points[1]];
    const cdc::Vector3 v0 = p1 - p0;
    cdc::Vector3 v2 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

    if (axis <= 2) {
        const cdc::Vector3 v1 = points[map->points[3]] - points[map->points[2]];
        cdc::Cross3(&v2, v0, v1);
    } else if (axis > 5) {
        const cdc::Vector3 v1 = points[map->points[2]] - points[map->points[3]];
        cdc::Cross3(&v2, v0, v1);
    } else {
        cdc::Vector3 target = p1 - p0;
        cdc::Vector3 parentAxis = ToVec3((&parentMatrix->col0)[axis - 3]);
        if (!target.IsZero3()) {
            parentAxis.Normalize3();
            target.Normalize3();
            const float dot = cdc::Dot3(parentAxis, target);
            cdc::Vector3 rotAxis;
            cdc::Cross3(&rotAxis, parentAxis, target);
            if (!rotAxis.IsZero3()) {
                rotAxis.Normalize3();
                const float angle = cdc::ACos(dot);
                cdc::Quat q;
                q.Build(rotAxis, angle);
                cdc::Matrix rotMat;
                rotMat.Build(q);
                rotMat.col3.x = 0.0f;
                rotMat.col3.y = 0.0f;
                rotMat.col3.z = 0.0f;
                cdc::Mul3x3(outMatrix, rotMat, *parentMatrix);
            }
        }
    }

    if (axis < 3 || axis > 5) {
        const cdc::Vector3 u0 = v0.UnitVec3();
        const cdc::Vector3 u2 = v2.UnitVec3();
        cdc::Vector3 u1;
        cdc::Cross3(&u1, u2, u0);

        switch (axis) {
        case 0:
            outMatrix->SetCol2(u0);
            outMatrix->SetCol0(u1);
            outMatrix->SetCol1(u2);
            break;
        case 1:
            outMatrix->SetCol0(u0);
            outMatrix->SetCol1(u1);
            outMatrix->SetCol2(u2);
            break;
        case 2:
            outMatrix->SetCol1(u0);
            outMatrix->SetCol2(u1);
            outMatrix->SetCol0(u2);
            break;
        case 6:
            outMatrix->SetCol0(u0);
            outMatrix->SetCol1(u2);
            outMatrix->SetCol2(u1);
            outMatrix->col0 *= -1.0f;
            break;
        case 7:
            outMatrix->SetCol1(u0);
            outMatrix->SetCol0(u2);
            outMatrix->SetCol2(u1);
            outMatrix->col2 *= -1.0f;
            break;
        case 8:
            outMatrix->SetCol2(u0);
            outMatrix->SetCol0(u2);
            outMatrix->SetCol1(u1);
            outMatrix->col1 *= -1.0f;
            break;
        default:
            break;
        }
    }

    outMatrix->col2.w = 0.0f;
    outMatrix->col1.w = 0.0f;
    outMatrix->col0.w = 0.0f;
    CLOTH_ClothConstrainMatrix(map, parentMatrix, outMatrix);
}

// 0x00434990 (PDB: 0x00435cd0 / ?CLOTH_ClothSetMatrix@@YAHPAUCloth@@HPAVMatrix@cdc@@1@Z)
int CLOTH_ClothSetMatrix(
    Cloth* cloth,
    int segmentIndex,
    cdc::Matrix* parentMatrix,
    cdc::Matrix* outMatrix)
{
    Instance* inst = cloth->instance;
    ClothJointMap* foundMap = nullptr;
    for (uint32_t i = 0; i < cloth->numJointMaps; ++i) {
        if (cloth->jointMaps[i].segment == static_cast<uint16_t>(segmentIndex)) {
            foundMap = &cloth->jointMaps[i];
            break;
        }
    }

    int updated = 0;
    if (foundMap != nullptr) {
        Segment* segList = inst->object->modelList[0]->segmentList;
        if (segList != nullptr) {
            const int parentSeg = segList[segmentIndex].parent;
            CLOTH_ClothJointMapToMatrix(foundMap, cloth->fd.points, parentMatrix, outMatrix);
            if (foundMap->center != 0xffffu) {
                outMatrix->SetTrans(cloth->fd.points[foundMap->center]);
            } else {
                cdc::Vector3 parentPivot;
                cdc::Vector3 segPivot;
                CLOTH_SegmentPivot(segList, parentSeg, &parentPivot);
                CLOTH_SegmentPivot(segList, segmentIndex, &segPivot);
                const cdc::Vector3 worldPos = cdc::Mul3x4(*parentMatrix, segPivot - parentPivot);
                outMatrix->SetTrans(worldPos);
            }
            updated = 1;
        }
    }

    if (segmentIndex == 1 && (cloth->dataFlags & 1u) == 0) {
        const cdc::Vector3 posPt = cloth->fd.points[cloth->positionPoint];
        const cdc::Vector3 delta = posPt - ToVec3(outMatrix->col3);
        for (cdc::Matrix* m = inst->matrix + 1; m != outMatrix; ++m) {
            m->col3.x += delta.x;
            m->col3.y += delta.y;
            m->col3.z += delta.z;
        }

        outMatrix->col3.x = posPt.x;
        outMatrix->col3.y = posPt.y;
        outMatrix->col3.z = posPt.z;

        inst->matrix[0].col3.x = posPt.x;
        inst->matrix[0].col3.y = posPt.y;
        inst->matrix[0].col3.z = posPt.z;

        inst->matrix[-1] = inst->matrix[0];
        updated = 1;
    }

    return updated;
}

// 0x00434c00 (PDB: 0x00435f40 / ?CLOTH_ClothUpdateSegment@@YAXPAUCloth@@H@Z)
void CLOTH_ClothUpdateSegment(Cloth* cloth, int segmentIndex)
{
    Instance* inst = cloth->instance;
    if (inst->matrix == nullptr || inst->oldMatrix == nullptr || cloth->fd.ptList == nullptr) {
        return;
    }

    cdc::Matrix* segMat = &inst->matrix[segmentIndex];
    const int parentSeg = inst->object->modelList[0]->segmentList[segmentIndex].parent;
    cdc::Matrix* parentMat = &inst->matrix[parentSeg];

    if ((inst->iflags & 0x200) == 0 && segmentIndex != 1) {
        return;
    }

    for (uint32_t i = 0; i < cloth->numPoints; ++i) {
        if (cloth->points[i].segment == static_cast<uint16_t>(segmentIndex)) {
            if ((cloth->points[i].flags & 1u) != 0) {
                cloth->fd.points[i] = ToVec3(segMat->col3);
            }
            CLOTH_ClothSetMatrix(cloth, segmentIndex, parentMat, segMat);
            return;
        }
    }
}

// 0x00434d10 (PDB: 0x00436050 / ?CLOTH_ForwardDynamicsExecutePlaneRules@@YAXPAUForwardDynamics@@PAUCloth@@@Z)
void CLOTH_ForwardDynamicsExecutePlaneRules(ForwardDynamics* fd, Cloth* cloth)
{
    for (uint32_t i = 0; i < fd->numPlaneRules; ++i) {
        const FDPlaneRule& rule = fd->planeRules[i];
        if ((rule.flags[0] & 1u) != 0) {
            continue;
        }

        const cdc::Vector3 pt = fd->points[rule.point[0]];
        float maxDist = -FLT_MAX;
        cdc::Vector3 bestNormal = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        cdc::Vector3 normals[2];

        for (int k = 0; k < 2; ++k) {
            const int markerId = -static_cast<int>(rule.planeSegment[k]);
            if (gClothMarkerCache.find(markerId) == gClothMarkerCache.end()) {
                cdc::Matrix markerMat;
                COLLIDE_GetHMarkerTransformFromID(cloth->instance, markerId, &markerMat, false);
                gClothMarkerCache[markerId].normal = ToVec3(markerMat.col2);
                gClothMarkerCache[markerId].position = ToVec3(markerMat.col3);
            }

            normals[k] = gClothMarkerCache[markerId].normal;
            const cdc::Vector3& planePos = gClothMarkerCache[markerId].position;
            const float d = cdc::Dot3(pt - planePos, normals[k]);
            if (d > maxDist) {
                maxDist = d;
                bestNormal = normals[k];
            }
        }

        if (maxDist < 0.0f) {
            fd->points[rule.point[0]] = fd->points[rule.point[0]] - bestNormal * maxDist;
        }
    }
}

// 0x004351f0 (PDB: 0x00436530 / ?CLOTH_ForwardDynamicsConstrainPoints@@YAXPAUForwardDynamics@@PAUCloth@@@Z)
void CLOTH_ForwardDynamicsConstrainPoints(ForwardDynamics* fd, Cloth* cloth)
{
    gClothMarkerCache.clear();

    for (uint32_t pass = 0; pass < fd->numPasses; ++pass) {
        CLOTH_ForwardDynamicsExecuteDistanceRules(
            fd->points, fd->colNormals, fd->colUpdateFlags, fd->distRules, static_cast<int>(fd->numDistRules));
        CLOTH_ForwardDynamicsExecuteCapsuleRules(fd);
        CLOTH_ForwardDynamicsExecutePlaneRules(fd, cloth);
        CLOTH_ForwardDynamicsExecuteHandednessRules(
            fd->points, fd->lastPoints, fd->handRules, static_cast<int>(fd->numHandRules));
        CLOTH_ForwardDynamicsExecuteDistanceRules(
            fd->points, fd->colNormals, fd->colUpdateFlags, fd->distRules, static_cast<int>(fd->numDistRules));
        CLOTH_ForwardDynamicsExecuteCapsuleRules(fd);
        CLOTH_ForwardDynamicsExecutePlaneRules(fd, cloth);
    }

    gClothMarkerCache.clear();
}

// 0x004352b0 (PDB: 0x004365f0 / ?CLOTH_ClothUpdateState@@YAHPAUCloth@@@Z)
int CLOTH_ClothUpdateState(Cloth* cloth)
{
    if (cloth == nullptr ||
        (cloth->flags & 1u) == 0 ||
        cloth->time == gameTrackerX.currentTime ||
        cloth->fd.ptList == nullptr) {
        return 0;
    }

    cloth->timeMult += gameTrackerX.timeMult;
    const float step = cloth->timeMult;
    if (!(cloth->timeMult >= step)) {
        return 0;
    }

    while (cloth->timeMult >= step) {
        CLOTH_ClothSetPoints(cloth, 0);
        CLOTH_ClothAddImpulses(cloth);
        CLOTH_ClothAddWind(cloth, step);
        CLOTH_ForwardDynamicsMovePoints(&cloth->fd, step);
        CLOTH_ForwardDynamicsHandleCollisions(cloth->instance, &cloth->fd);
        CLOTH_ForwardDynamicsConstrainPoints(&cloth->fd, cloth);
        cloth->timeMult -= step;
    }

    cloth->time = gameTrackerX.currentTime;
    return 1;
}

// 0x00435360 (PDB: 0x004366a0 / ?CLOTH_RelaxAllCloth@@YAXPAUInstance@@H@Z)
void CLOTH_RelaxAllCloth(Instance* instance, int numSteps)
{
    const float savedTimeMult = gameTrackerX.timeMult;
    gameTrackerX.timeMult = 0.5f;

    for (int step = 0; step < numSteps; ++step) {
        for (int i = 0; i < instance->clothCount; ++i) {
            Cloth* cloth = &instance->clothList[i];
            if ((cloth->flags & 1u) != 0) {
                cloth->time = gameTrackerX.currentTime - 1;
                CLOTH_ClothUpdateState(cloth);
            }
        }
    }

    gameTrackerX.timeMult = savedTimeMult;
}

// 0x00435400 (PDB: 0x00436740 / ?CLOTH_ClothUpdateAllSegments@@YAXPAUCloth@@@Z)
void CLOTH_ClothUpdateAllSegments(Cloth* cloth)
{
    if (CLOTH_ClothUpdateState(cloth) != 0 &&
        (gameTrackerX.debugFlags3 & 0x400) != 0 &&
        gLoadingCloth == 0) {
        const cdc::Vector3* points = cloth->fd.points;
        const cdc::Vector3 zeroOffset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

        for (uint32_t i = 0; i < cloth->fd.numDistRules; ++i) {
            const FDDistanceRule& rule = cloth->fd.distRules[i];
            const cdc::Vector3& p0 = points[rule.point[0]];
            const cdc::Vector3& p1 = points[rule.point[1]];
            const uint16_t f0 = rule.flags[0];
            const uint16_t f1 = rule.flags[1];

            int r = 0;
            int g = 0;
            int b = 0;
            bool drewSplit = false;

            if (((f0 | f1) & 0x8000u) != 0) {
                r = 0xff;
                b = 0xff;
            } else if (((f0 | f1) & 0x0200u) != 0) {
                r = 0xff;
            } else if (((f0 | f1) & 0x0400u) != 0) {
                g = 0xff;
            } else if (((f0 | f1) & 0x0800u) != 0) {
                b = 0xff;
            } else if (((f0 | f1) & 0x1000u) != 0) {
                r = 0x7f;
            } else if (((f0 | f1) & 0x2000u) != 0) {
                g = 0x7f;
            } else if (((f0 | f1) & 0x4000u) != 0) {
                b = 0x7f;
            } else {
                cdc::Vector3 diff = p1 - p0;
                const float len = diff.Len3();
                diff.Normalize3();
                const float halfSlack = (len - std::sqrt(rule.minDist)) * 0.5f;
                diff *= halfSlack;

                if (halfSlack > 0.0f) {
                    G2Debug_DrawLine(
                        0x5f, 0x5f, 0x5f,
                        p0.x, p0.y, p0.z,
                        p0.x + diff.x, p0.y + diff.y, p0.z + diff.z);
                    G2Debug_DrawLine(
                        0x5f, 0x5f, 0x5f,
                        p1.x, p1.y, p1.z,
                        p1.x - diff.x, p1.y - diff.y, p1.z - diff.z);
                }

                G2Debug_DrawLine(
                    0xff, 0x00, 0x00,
                    p0.x + diff.x, p0.y + diff.y, p0.z + diff.z,
                    p1.x - diff.x, p1.y - diff.y, p1.z - diff.z);
                drewSplit = true;
            }

            if (!drewSplit) {
                G2Debug_DrawLine(
                    r, g, b,
                    p0.x + zeroOffset.x, p0.y + zeroOffset.y, p0.z + zeroOffset.z,
                    p1.x + zeroOffset.x, p1.y + zeroOffset.y, p1.z + zeroOffset.z);
            }
        }
    }

    for (uint32_t i = 0; i < cloth->numPoints; ++i) {
        CLOTH_ClothUpdateSegment(cloth, cloth->points[i].segment);
    }
}

// 0x00435730 (PDB: 0x00436a70 / ?CLOTH_UpdateAllCloth@@YAXPAUInstance@@@Z)
void CLOTH_UpdateAllCloth(Instance* instance)
{
    for (int i = 0; i < instance->clothCount; ++i) {
        Cloth* cloth = &instance->clothList[i];
        if ((cloth->flags & 1u) != 0) {
            CLOTH_ClothUpdateAllSegments(cloth);
        }
    }
}
