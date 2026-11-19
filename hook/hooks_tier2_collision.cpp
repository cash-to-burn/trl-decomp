#include "hooks_tier2_collision.h"
#include "detour.h"
#include "log.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <windows.h>

#include "game/Multibody/collision/CollideBoxAndBox.h"
#include "game/Multibody/collision/CollideBoxAndCapsule.h"
#include "game/Multibody/collision/CollideMesh.h"
#include "game/Multibody/collision/CollideSegment.h"
#include "game/Multibody/collision/CollideSweptSphere.h"
#include "game/Multibody/collision/CollideTriAndBox.h"
#include "game/Multibody/collision/CollideTriAndCapsule.h"
#include "game/Multibody/collision/CollideUtils.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"

// Direct references to the un-wrapped decompiled implementations for the 8 Tier 2
// collision functions that are also linked via `-Wl,--wrap=...` so Tier 3A cross-TU
// callers (CollisionManager, CollisionBroker, LineProbe, Tunnel) continue routing
// through Tier 2 continuous differential verification.
extern "C" {

int __cdecl __real__Z16CollideBoxAndBoxP6CPointRKN3cdc7Vector3ES4_S4_S4_RKNS1_4QuatES7_(
    CPoint*, const cdc::Vector3&, const cdc::Vector3&,
    const cdc::Vector3&, const cdc::Vector3&,
    const cdc::Quat&, const cdc::Quat&);

int __cdecl __real__Z20CollideBoxAndCapsuleP6CPointRKN3cdc7Vector3ERKNS1_4QuatES4_S4_S4_f(
    CPoint*, const cdc::Vector3&, const cdc::Quat&, const cdc::Vector3&,
    const cdc::Vector3&, const cdc::Vector3&, float);

int __cdecl __real__Z17CollideMeshAndBoxP6CPointiRK4OBoxPK4Meshh(
    CPoint*, int, const OBox&, const Mesh*, unsigned char);

int __cdecl __real__Z21CollideMeshAndCapsuleP6CPointiPK4MeshRKN3cdc7Vector3ES7_fRK4BBoxh(
    CPoint*, int, const Mesh*, const cdc::Vector3&, const cdc::Vector3&, float, const BBox&, unsigned char);

CollideCode __cdecl __real__Z23CollideSegmentAndSpherePfPN3cdc7Vector3ERKS1_S4_RK7MSphere(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, const MSphere&);

CollideCode __cdecl __real__Z20CollideSegmentAndBoxPfPN3cdc7Vector3ERKS1_S4_RK4MBox(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, const MBox&);

CollideCode __cdecl __real__Z24CollideSegmentAndCapsulePfPN3cdc7Vector3ERKS1_S4_S4_S4_f(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&,
    const cdc::Vector3&, const cdc::Vector3&, float);

IndexedFace* __thiscall __real__ZN4Mesh14CollideSegmentEPN3cdc7Vector3ES2_RKS1_S4_h(
    Mesh*, cdc::Vector3*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, unsigned char);

} // extern "C"

namespace {

constexpr float kDiffAbsEps = 1.0e-3f;
constexpr float kDiffRelEps = 2.0e-6f;
constexpr int kMaxDiffContacts = 64;
constexpr int kMaxDiffSegResults = 64;

inline float CalcTol(float maxCoord)
{
    return std::max(kDiffAbsEps, kDiffRelEps * maxCoord);
}

// Common 6-byte prologue shared by all 17 Tier 2 retail collision targets:
// push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};

enum Tier2Slot {
    T2_CollideBoxAndBox = 0,
    T2_CollideBoxAndCapsule,
    T2_CollideMeshAndBox,
    T2_CollideMeshAndCapsule,
    T2_CollideSegmentAndSphere,
    T2_CollideSegmentAndTri,
    T2_CollideSegmentAndAlignedBox,
    T2_CollideSegmentAndBox,
    T2_CollideSegmentAndCapsule,
    T2_CollideSweptSphereAndTriangle,
    T2_CollideSweptSphereAndSphere,
    T2_CollideSweptSphereAndAlignedBox,
    T2_CollideSweptSphereAndBox,
    T2_TriAndBox_Collide,
    T2_CollideTriAndCapsule,
    T2_Mesh_CollideSegment_Results,
    T2_Mesh_CollideSegment_Face,
    T2_COUNT
};

struct Tier2Stats {
    volatile LONG hits;
    volatile LONG diffs;
    volatile LONG diffLogs;
    volatile LONG maxErrBits; // IEEE-754 non-negative float bits updated via CAS
};

InlineDetour g_detours[T2_COUNT];
Tier2Stats g_stats[T2_COUNT] = {};
DWORD g_tlsVerifyDepth = TLS_OUT_OF_INDEXES;

// ---------------------------------------------------------------------------
// Per-thread reentrancy guard so retail trampolines execute pure unhooked
// retail callees without double-counting or cross-contaminating comparisons.
// ---------------------------------------------------------------------------
inline bool IsInRetailVerify()
{
    if (g_tlsVerifyDepth == TLS_OUT_OF_INDEXES) {
        return false;
    }
    return reinterpret_cast<uintptr_t>(TlsGetValue(g_tlsVerifyDepth)) != 0;
}

struct VerifyScope {
    uintptr_t prevDepth;

    VerifyScope() : prevDepth(0)
    {
        if (g_tlsVerifyDepth != TLS_OUT_OF_INDEXES) {
            prevDepth = reinterpret_cast<uintptr_t>(TlsGetValue(g_tlsVerifyDepth));
            TlsSetValue(g_tlsVerifyDepth, reinterpret_cast<LPVOID>(prevDepth + 1));
        }
    }

    ~VerifyScope()
    {
        if (g_tlsVerifyDepth != TLS_OUT_OF_INDEXES) {
            TlsSetValue(g_tlsVerifyDepth, reinterpret_cast<LPVOID>(prevDepth));
        }
    }
};

// ---------------------------------------------------------------------------
// Lock-free statistics helpers
// ---------------------------------------------------------------------------
inline float BitsToFloat(LONG bits)
{
    float f = 0.0f;
    std::memcpy(&f, &bits, sizeof(f));
    return f;
}

inline LONG FloatToBits(float f)
{
    LONG bits = 0;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

void RecordMaxErr(Tier2Slot slot, float err)
{
    if (!(err > 0.0f) || !std::isfinite(err)) {
        return;
    }
    const LONG newBits = FloatToBits(err);
    for (;;) {
        const LONG curBits = g_stats[slot].maxErrBits;
        if (BitsToFloat(curBits) >= err) {
            return;
        }
        if (InterlockedCompareExchange(&g_stats[slot].maxErrBits, newBits, curBits) == curBits) {
            return;
        }
    }
}

inline bool ShouldLogDiff(Tier2Slot slot)
{
    const LONG n = InterlockedIncrement(&g_stats[slot].diffLogs);
    return (n <= 10) || (n == 100) || (n == 1000) || (n == 10000);
}

inline bool IsMilestone(LONG count)
{
    return count == 1000 || count == 100000 || count == 1000000;
}

inline bool FloatWithinTol(float a, float b, float tol, float* outErr)
{
    if (std::isnan(a) && std::isnan(b)) {
        *outErr = 0.0f;
        return true;
    }
    const float diff = std::fabs(a - b);
    *outErr = diff;
    return diff <= tol;
}

inline bool Vec3WithinTol(const cdc::Vector3& a, const cdc::Vector3& b, float tol, float* outMaxErr)
{
    float ex = 0.0f;
    float ey = 0.0f;
    float ez = 0.0f;
    const bool okX = FloatWithinTol(a.x, b.x, tol, &ex);
    const bool okY = FloatWithinTol(a.y, b.y, tol, &ey);
    const bool okZ = FloatWithinTol(a.z, b.z, tol, &ez);
    *outMaxErr = std::max(ex, std::max(ey, ez));
    return okX && okY && okZ;
}

inline float Vec3MaxAbs(const cdc::Vector3& v)
{
    const float ax = std::isfinite(v.x) ? std::fabs(v.x) : 0.0f;
    const float ay = std::isfinite(v.y) ? std::fabs(v.y) : 0.0f;
    const float az = std::isfinite(v.z) ? std::fabs(v.z) : 0.0f;
    return std::max(ax, std::max(ay, az));
}

inline bool CompareContact(const CPoint& a, const CPoint& b, bool checkFaceIndex, float* outRawErr)
{
    if (checkFaceIndex && a.faceIndex != b.faceIndex) {
        *outRawErr = 1.0e6f;
        return false;
    }
    const float maxCoord = std::max(Vec3MaxAbs(a.position), Vec3MaxAbs(b.position));
    const float coordTol = CalcTol(maxCoord);

    float posErr = 0.0f;
    float normErr = 0.0f;
    float sepErr = 0.0f;
    const bool posOk = Vec3WithinTol(a.position, b.position, coordTol, &posErr);
    const bool normOk = Vec3WithinTol(a.normal, b.normal, kDiffAbsEps, &normErr);
    const bool sepOk = FloatWithinTol(a.separation, b.separation, coordTol, &sepErr);
    *outRawErr = std::max(posErr, std::max(normErr, sepErr));
    return posOk && sepOk && normOk;
}

// Compares contact arrays (order-sensitive first, then order-insensitive best match
// if n > 1 so harmless contact permutation differences are not flagged as errors).
bool CompareContactArrays(
    const CPoint* decomp,
    int decompCount,
    const CPoint* retail,
    int retailCount,
    bool checkFaceIndex,
    float* outMaxErr)
{
    *outMaxErr = 0.0f;
    if (decompCount != retailCount) {
        *outMaxErr = 1.0e6f;
        return false;
    }
    if (decompCount <= 0) {
        return true;
    }

    float directErr = 0.0f;
    bool directOk = true;
    for (int i = 0; i < decompCount; ++i) {
        float e = 0.0f;
        if (!CompareContact(decomp[i], retail[i], checkFaceIndex, &e)) {
            directOk = false;
        }
        if (e > directErr) {
            directErr = e;
        }
    }
    if (directOk || decompCount == 1) {
        *outMaxErr = directErr;
        return directOk;
    }

    bool used[kMaxDiffContacts] = {};
    float matchedErr = 0.0f;
    bool matchedOk = true;
    const int n = std::min(decompCount, kMaxDiffContacts);
    for (int i = 0; i < n; ++i) {
        int bestJ = -1;
        float bestE = 1.0e30f;
        bool bestOk = false;
        for (int j = 0; j < n; ++j) {
            if (used[j]) {
                continue;
            }
            float e = 0.0f;
            const bool ok = CompareContact(decomp[i], retail[j], checkFaceIndex, &e);
            if (e < bestE) {
                bestE = e;
                bestOk = ok;
                bestJ = j;
            }
        }
        if (bestJ >= 0) {
            used[bestJ] = true;
            if (!bestOk) {
                matchedOk = false;
            }
            if (bestE > matchedErr) {
                matchedErr = bestE;
            }
        } else {
            matchedOk = false;
        }
    }

    *outMaxErr = matchedOk ? matchedErr : std::min(directErr, matchedErr);
    return matchedOk;
}

inline bool CodeHasHitData(CollideCode code)
{
    return code == HIT || code == HIT_CYLINDER_ENDCAP_X || code == HIT_CYLINDER_ENDCAP_Y;
}

bool CompareSegmentResult(
    CollideCode decompCode,
    float decompT,
    const cdc::Vector3& decompN,
    CollideCode retailCode,
    float retailT,
    const cdc::Vector3& retailN,
    bool hasT,
    bool hasN,
    float* outMaxErr)
{
    *outMaxErr = 0.0f;
    if (decompCode != retailCode) {
        *outMaxErr = 1.0e6f;
        return false;
    }
    if (!CodeHasHitData(decompCode)) {
        return true;
    }
    float err = 0.0f;
    bool ok = true;
    if (hasT) {
        const float tMag = std::max(
            std::isfinite(decompT) ? std::fabs(decompT) : 0.0f,
            std::isfinite(retailT) ? std::fabs(retailT) : 0.0f);
        float tErr = 0.0f;
        if (!FloatWithinTol(decompT, retailT, CalcTol(tMag), &tErr)) {
            ok = false;
        }
        err = std::max(err, tErr);
    }
    if (hasN) {
        float nErr = 0.0f;
        if (!Vec3WithinTol(decompN, retailN, kDiffAbsEps, &nErr)) {
            ok = false;
        }
        err = std::max(err, nErr);
    }
    *outMaxErr = err;
    return ok;
}

// ===========================================================================
// 1. CollideBoxAndBox @ 0x004FA270
// ===========================================================================
using Fn_CollideBoxAndBox = int(__cdecl*)(
    CPoint*, const cdc::Vector3&, const cdc::Vector3&,
    const cdc::Vector3&, const cdc::Vector3&,
    const cdc::Quat&, const cdc::Quat&);

int __cdecl Hook_CollideBoxAndBox(
    CPoint* cp,
    const cdc::Vector3& hA,
    const cdc::Vector3& hB,
    const cdc::Vector3& posA,
    const cdc::Vector3& posB,
    const cdc::Quat& qA,
    const cdc::Quat& qB)
{
    if (!g_detours[T2_CollideBoxAndBox].installed) {
        return __real__Z16CollideBoxAndBoxP6CPointRKN3cdc7Vector3ES4_S4_S4_RKNS1_4QuatES7_(cp, hA, hB, posA, posB, qA, qB);
    }
    const auto orig = reinterpret_cast<Fn_CollideBoxAndBox>(g_detours[T2_CollideBoxAndBox].trampoline);
    if (IsInRetailVerify() || cp == nullptr) {
        return orig(cp, hA, hB, posA, posB, qA, qB);
    }

    CPoint decompCp[16];
    CPoint retailCp[16];
    std::memset(decompCp, 0, sizeof(decompCp));
    std::memset(retailCp, 0, sizeof(retailCp));

    const int decompRet = __real__Z16CollideBoxAndBoxP6CPointRKN3cdc7Vector3ES4_S4_S4_RKNS1_4QuatES7_(decompCp, hA, hB, posA, posB, qA, qB);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(retailCp, hA, hB, posA, posB, qA, qB);
    }

    float maxErr = 0.0f;
    const bool match = CompareContactArrays(decompCp, decompRet, retailCp, retailRet, false, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideBoxAndBox].hits);
    if (match) {
        RecordMaxErr(T2_CollideBoxAndBox, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideBoxAndBox] posA=(%.2f,%.2f,%.2f) posB=(%.2f,%.2f,%.2f) -> decomp=%d retail=%d err=%.6f [%s]",
                posA.x, posA.y, posA.z, posB.x, posB.y, posB.z,
                decompRet, retailRet, maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideBoxAndBox]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideBoxAndBox].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideBoxAndBox].diffs);
        RecordMaxErr(T2_CollideBoxAndBox, maxErr);
        if (ShouldLogDiff(T2_CollideBoxAndBox)) {
            HookLog("DIFF #%ld [CollideBoxAndBox] decomp=%d retail=%d err=%.6f | posA=(%.2f,%.2f,%.2f) hA=(%.2f,%.2f,%.2f) posB=(%.2f,%.2f,%.2f) hB=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr,
                    posA.x, posA.y, posA.z, hA.x, hA.y, hA.z,
                    posB.x, posB.y, posB.z, hB.x, hB.y, hB.z);
            if (decompRet > 0 && retailRet > 0) {
                HookLog("  c0 decomp: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f | retail: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f",
                        decompCp[0].position.x, decompCp[0].position.y, decompCp[0].position.z,
                        decompCp[0].normal.x, decompCp[0].normal.y, decompCp[0].normal.z, decompCp[0].separation,
                        retailCp[0].position.x, retailCp[0].position.y, retailCp[0].position.z,
                        retailCp[0].normal.x, retailCp[0].normal.y, retailCp[0].normal.z, retailCp[0].separation);
            }
        }
        if (retailRet > 0) {
            std::memcpy(cp, retailCp, static_cast<size_t>(std::min(retailRet, 16)) * sizeof(CPoint));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(cp, decompCp, static_cast<size_t>(std::min(decompRet, 16)) * sizeof(CPoint));
    }
    return decompRet;
}

// ===========================================================================
// 2. CollideBoxAndCapsule @ 0x004FBD40
// ===========================================================================
using Fn_CollideBoxAndCapsule = int(__cdecl*)(
    CPoint*, const cdc::Vector3&, const cdc::Quat&, const cdc::Vector3&,
    const cdc::Vector3&, const cdc::Vector3&, float);

int __cdecl Hook_CollideBoxAndCapsule(
    CPoint* cp,
    const cdc::Vector3& boxCenter,
    const cdc::Quat& boxRot,
    const cdc::Vector3& boxHalfExtents,
    const cdc::Vector3& capStart,
    const cdc::Vector3& capEnd,
    float capRad)
{
    if (!g_detours[T2_CollideBoxAndCapsule].installed) {
        return __real__Z20CollideBoxAndCapsuleP6CPointRKN3cdc7Vector3ERKNS1_4QuatES4_S4_S4_f(cp, boxCenter, boxRot, boxHalfExtents, capStart, capEnd, capRad);
    }
    const auto orig = reinterpret_cast<Fn_CollideBoxAndCapsule>(g_detours[T2_CollideBoxAndCapsule].trampoline);
    if (IsInRetailVerify() || cp == nullptr) {
        return orig(cp, boxCenter, boxRot, boxHalfExtents, capStart, capEnd, capRad);
    }

    CPoint decompCp[8];
    CPoint retailCp[8];
    std::memset(decompCp, 0, sizeof(decompCp));
    std::memset(retailCp, 0, sizeof(retailCp));

    const int decompRet = __real__Z20CollideBoxAndCapsuleP6CPointRKN3cdc7Vector3ERKNS1_4QuatES4_S4_S4_f(decompCp, boxCenter, boxRot, boxHalfExtents, capStart, capEnd, capRad);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(retailCp, boxCenter, boxRot, boxHalfExtents, capStart, capEnd, capRad);
    }

    float maxErr = 0.0f;
    const bool match = CompareContactArrays(decompCp, decompRet, retailCp, retailRet, false, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideBoxAndCapsule].hits);
    if (match) {
        RecordMaxErr(T2_CollideBoxAndCapsule, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideBoxAndCapsule] box=(%.2f,%.2f,%.2f) capRad=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                boxCenter.x, boxCenter.y, boxCenter.z, capRad, decompRet, retailRet, maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideBoxAndCapsule]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideBoxAndCapsule].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideBoxAndCapsule].diffs);
        RecordMaxErr(T2_CollideBoxAndCapsule, maxErr);
        if (ShouldLogDiff(T2_CollideBoxAndCapsule)) {
            HookLog("DIFF #%ld [CollideBoxAndCapsule] decomp=%d retail=%d err=%.6f | box=(%.2f,%.2f,%.2f) h=(%.2f,%.2f,%.2f) capA=(%.2f,%.2f,%.2f) capB=(%.2f,%.2f,%.2f) r=%.2f",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr,
                    boxCenter.x, boxCenter.y, boxCenter.z,
                    boxHalfExtents.x, boxHalfExtents.y, boxHalfExtents.z,
                    capStart.x, capStart.y, capStart.z, capEnd.x, capEnd.y, capEnd.z, capRad);
            if (decompRet > 0 && retailRet > 0) {
                HookLog("  c0 decomp: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f | retail: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f",
                        decompCp[0].position.x, decompCp[0].position.y, decompCp[0].position.z,
                        decompCp[0].normal.x, decompCp[0].normal.y, decompCp[0].normal.z, decompCp[0].separation,
                        retailCp[0].position.x, retailCp[0].position.y, retailCp[0].position.z,
                        retailCp[0].normal.x, retailCp[0].normal.y, retailCp[0].normal.z, retailCp[0].separation);
            }
        }
        if (retailRet > 0) {
            std::memcpy(cp, retailCp, static_cast<size_t>(std::min(retailRet, 8)) * sizeof(CPoint));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(cp, decompCp, static_cast<size_t>(std::min(decompRet, 8)) * sizeof(CPoint));
    }
    return decompRet;
}

// ===========================================================================
// 3. CollideMeshAndBox @ 0x004FCEA0
// ===========================================================================
using Fn_CollideMeshAndBox = int(__cdecl*)(CPoint*, int, const OBox&, const Mesh*, unsigned char);

int __cdecl Hook_CollideMeshAndBox(
    CPoint* cp,
    int maxContacts,
    const OBox& box,
    const Mesh* mesh,
    unsigned char flags)
{
    if (!g_detours[T2_CollideMeshAndBox].installed) {
        return __real__Z17CollideMeshAndBoxP6CPointiRK4OBoxPK4Meshh(cp, maxContacts, box, mesh, flags);
    }
    const auto orig = reinterpret_cast<Fn_CollideMeshAndBox>(g_detours[T2_CollideMeshAndBox].trampoline);
    if (IsInRetailVerify() || cp == nullptr || maxContacts <= 0 || maxContacts > kMaxDiffContacts) {
        return orig(cp, maxContacts, box, mesh, flags);
    }

    CPoint decompCp[kMaxDiffContacts];
    CPoint retailCp[kMaxDiffContacts];
    std::memset(decompCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));
    std::memset(retailCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));

    const int decompRet = __real__Z17CollideMeshAndBoxP6CPointiRK4OBoxPK4Meshh(decompCp, maxContacts, box, mesh, flags);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(retailCp, maxContacts, box, mesh, flags);
    }

    float maxErr = 0.0f;
    const bool match = CompareContactArrays(decompCp, decompRet, retailCp, retailRet, true, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideMeshAndBox].hits);
    if (match) {
        RecordMaxErr(T2_CollideMeshAndBox, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideMeshAndBox] box=(%.2f,%.2f,%.2f) flags=0x%02X -> decomp=%d retail=%d err=%.6f [%s]",
                box.x.x, box.x.y, box.x.z, static_cast<unsigned>(flags), decompRet, retailRet, maxErr,
                match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideMeshAndBox]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideMeshAndBox].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideMeshAndBox].diffs);
        RecordMaxErr(T2_CollideMeshAndBox, maxErr);
        if (ShouldLogDiff(T2_CollideMeshAndBox)) {
            HookLog("DIFF #%ld [CollideMeshAndBox] decomp=%d retail=%d err=%.6f | box=(%.2f,%.2f,%.2f) h=(%.2f,%.2f,%.2f) max=%d flags=0x%02X",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr,
                    box.x.x, box.x.y, box.x.z, box.h.x, box.h.y, box.h.z, maxContacts, static_cast<unsigned>(flags));
            if (decompRet > 0 && retailRet > 0) {
                HookLog("  c0 decomp: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f f=%u | retail: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f f=%u",
                        decompCp[0].position.x, decompCp[0].position.y, decompCp[0].position.z,
                        decompCp[0].normal.x, decompCp[0].normal.y, decompCp[0].normal.z, decompCp[0].separation, decompCp[0].faceIndex,
                        retailCp[0].position.x, retailCp[0].position.y, retailCp[0].position.z,
                        retailCp[0].normal.x, retailCp[0].normal.y, retailCp[0].normal.z, retailCp[0].separation, retailCp[0].faceIndex);
            }
        }
        if (retailRet > 0) {
            std::memcpy(cp, retailCp, static_cast<size_t>(std::min(retailRet, maxContacts)) * sizeof(CPoint));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(cp, decompCp, static_cast<size_t>(std::min(decompRet, maxContacts)) * sizeof(CPoint));
    }
    return decompRet;
}

// ===========================================================================
// 4. CollideMeshAndCapsule @ 0x004FCFD0
// ===========================================================================
using Fn_CollideMeshAndCapsule = int(__cdecl*)(
    CPoint*, int, const Mesh*, const cdc::Vector3&, const cdc::Vector3&, float, const BBox&, unsigned char);

int __cdecl Hook_CollideMeshAndCapsule(
    CPoint* cp,
    int maxContacts,
    const Mesh* mesh,
    const cdc::Vector3& capA,
    const cdc::Vector3& capB,
    float capRad,
    const BBox& aabb,
    unsigned char flags)
{
    if (!g_detours[T2_CollideMeshAndCapsule].installed) {
        return __real__Z21CollideMeshAndCapsuleP6CPointiPK4MeshRKN3cdc7Vector3ES7_fRK4BBoxh(cp, maxContacts, mesh, capA, capB, capRad, aabb, flags);
    }
    const auto orig = reinterpret_cast<Fn_CollideMeshAndCapsule>(g_detours[T2_CollideMeshAndCapsule].trampoline);
    if (IsInRetailVerify() || cp == nullptr || maxContacts <= 0 || maxContacts > kMaxDiffContacts) {
        return orig(cp, maxContacts, mesh, capA, capB, capRad, aabb, flags);
    }

    CPoint decompCp[kMaxDiffContacts];
    CPoint retailCp[kMaxDiffContacts];
    std::memset(decompCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));
    std::memset(retailCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));

    const int decompRet = __real__Z21CollideMeshAndCapsuleP6CPointiPK4MeshRKN3cdc7Vector3ES7_fRK4BBoxh(decompCp, maxContacts, mesh, capA, capB, capRad, aabb, flags);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(retailCp, maxContacts, mesh, capA, capB, capRad, aabb, flags);
    }

    float maxErr = 0.0f;
    const bool match = CompareContactArrays(decompCp, decompRet, retailCp, retailRet, true, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideMeshAndCapsule].hits);
    if (match) {
        RecordMaxErr(T2_CollideMeshAndCapsule, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideMeshAndCapsule] capA=(%.2f,%.2f,%.2f) r=%.2f flags=0x%02X -> decomp=%d retail=%d err=%.6f [%s]",
                capA.x, capA.y, capA.z, capRad, static_cast<unsigned>(flags), decompRet, retailRet, maxErr,
                match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideMeshAndCapsule]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideMeshAndCapsule].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideMeshAndCapsule].diffs);
        RecordMaxErr(T2_CollideMeshAndCapsule, maxErr);
        if (ShouldLogDiff(T2_CollideMeshAndCapsule)) {
            HookLog("DIFF #%ld [CollideMeshAndCapsule] decomp=%d retail=%d err=%.6f | capA=(%.2f,%.2f,%.2f) capB=(%.2f,%.2f,%.2f) r=%.2f flags=0x%02X",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr,
                    capA.x, capA.y, capA.z, capB.x, capB.y, capB.z, capRad, static_cast<unsigned>(flags));
            if (decompRet > 0 && retailRet > 0) {
                HookLog("  c0 decomp: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f f=%u | retail: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f f=%u",
                        decompCp[0].position.x, decompCp[0].position.y, decompCp[0].position.z,
                        decompCp[0].normal.x, decompCp[0].normal.y, decompCp[0].normal.z, decompCp[0].separation, decompCp[0].faceIndex,
                        retailCp[0].position.x, retailCp[0].position.y, retailCp[0].position.z,
                        retailCp[0].normal.x, retailCp[0].normal.y, retailCp[0].normal.z, retailCp[0].separation, retailCp[0].faceIndex);
            }
        }
        if (retailRet > 0) {
            std::memcpy(cp, retailCp, static_cast<size_t>(std::min(retailRet, maxContacts)) * sizeof(CPoint));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(cp, decompCp, static_cast<size_t>(std::min(decompRet, maxContacts)) * sizeof(CPoint));
    }
    return decompRet;
}

// ===========================================================================
// 5. CollideSegmentAndSphere @ 0x004FD850
// ===========================================================================
using Fn_CollideSegmentAndSphere = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, const MSphere&);

CollideCode __cdecl Hook_CollideSegmentAndSphere(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const MSphere& sphere)
{
    if (!g_detours[T2_CollideSegmentAndSphere].installed) {
        return __real__Z23CollideSegmentAndSpherePfPN3cdc7Vector3ERKS1_S4_RK7MSphere(t, normal, start, dir, sphere);
    }
    const auto orig = reinterpret_cast<Fn_CollideSegmentAndSphere>(g_detours[T2_CollideSegmentAndSphere].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, start, dir, sphere);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = __real__Z23CollideSegmentAndSpherePfPN3cdc7Vector3ERKS1_S4_RK7MSphere(t ? &decompT : nullptr, normal ? &decompN : nullptr, start, dir, sphere);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, start, dir, sphere);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSegmentAndSphere].hits);
    if (match) {
        RecordMaxErr(T2_CollideSegmentAndSphere, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSegmentAndSphere] r=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                sphere.radius, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSegmentAndSphere]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSegmentAndSphere].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSegmentAndSphere].diffs);
        RecordMaxErr(T2_CollideSegmentAndSphere, maxErr);
        if (ShouldLogDiff(T2_CollideSegmentAndSphere)) {
            HookLog("DIFF #%ld [CollideSegmentAndSphere] decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | start=(%.2f,%.2f,%.2f) dir=(%.2f,%.2f,%.2f) sph=(%.2f,%.2f,%.2f,r=%.2f)",
                    static_cast<long>(diffNum), static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    start.x, start.y, start.z, dir.x, dir.y, dir.z,
                    sphere.x.x, sphere.x.y, sphere.x.z, sphere.radius);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 6. CollideSegmentAndTri @ 0x004FD9B0
// ===========================================================================
using Fn_CollideSegmentAndTri = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, const MTriangle&);

CollideCode __cdecl Hook_CollideSegmentAndTri(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const MTriangle& tri)
{
    const auto orig = reinterpret_cast<Fn_CollideSegmentAndTri>(g_detours[T2_CollideSegmentAndTri].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, start, dir, tri);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = ::CollideSegmentAndTri(t ? &decompT : nullptr, normal ? &decompN : nullptr, start, dir, tri);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, start, dir, tri);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSegmentAndTri].hits);
    if (match) {
        RecordMaxErr(T2_CollideSegmentAndTri, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSegmentAndTri] start=(%.2f,%.2f,%.2f) -> decomp=%d retail=%d err=%.6f [%s]",
                start.x, start.y, start.z, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr,
                match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSegmentAndTri]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSegmentAndTri].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSegmentAndTri].diffs);
        RecordMaxErr(T2_CollideSegmentAndTri, maxErr);
        if (ShouldLogDiff(T2_CollideSegmentAndTri)) {
            HookLog("DIFF #%ld [CollideSegmentAndTri] decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | start=(%.2f,%.2f,%.2f) dir=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    start.x, start.y, start.z, dir.x, dir.y, dir.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 7. CollideSegmentAndAlignedBox @ 0x004FDB80
// ===========================================================================
using Fn_CollideSegmentAndAlignedBox = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, const BBox&);

CollideCode __cdecl Hook_CollideSegmentAndAlignedBox(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const BBox& box)
{
    const auto orig = reinterpret_cast<Fn_CollideSegmentAndAlignedBox>(g_detours[T2_CollideSegmentAndAlignedBox].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, start, dir, box);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = ::CollideSegmentAndAlignedBox(t ? &decompT : nullptr, normal ? &decompN : nullptr, start, dir, box);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, start, dir, box);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSegmentAndAlignedBox].hits);
    if (match) {
        RecordMaxErr(T2_CollideSegmentAndAlignedBox, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSegmentAndAlignedBox] inT=%.4f -> decomp=%d retail=%d err=%.6f [%s]",
                inT, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSegmentAndAlignedBox]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSegmentAndAlignedBox].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSegmentAndAlignedBox].diffs);
        RecordMaxErr(T2_CollideSegmentAndAlignedBox, maxErr);
        if (ShouldLogDiff(T2_CollideSegmentAndAlignedBox)) {
            HookLog("DIFF #%ld [CollideSegmentAndAlignedBox] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | start=(%.2f,%.2f,%.2f) dir=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    start.x, start.y, start.z, dir.x, dir.y, dir.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 8. CollideSegmentAndBox @ 0x004FDD10
// ===========================================================================
using Fn_CollideSegmentAndBox = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, const MBox&);

CollideCode __cdecl Hook_CollideSegmentAndBox(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const MBox& box)
{
    if (!g_detours[T2_CollideSegmentAndBox].installed) {
        return __real__Z20CollideSegmentAndBoxPfPN3cdc7Vector3ERKS1_S4_RK4MBox(t, normal, start, dir, box);
    }
    const auto orig = reinterpret_cast<Fn_CollideSegmentAndBox>(g_detours[T2_CollideSegmentAndBox].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, start, dir, box);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = __real__Z20CollideSegmentAndBoxPfPN3cdc7Vector3ERKS1_S4_RK4MBox(t ? &decompT : nullptr, normal ? &decompN : nullptr, start, dir, box);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, start, dir, box);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSegmentAndBox].hits);
    if (match) {
        RecordMaxErr(T2_CollideSegmentAndBox, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSegmentAndBox] inT=%.4f -> decomp=%d retail=%d err=%.6f [%s]",
                inT, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSegmentAndBox]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSegmentAndBox].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSegmentAndBox].diffs);
        RecordMaxErr(T2_CollideSegmentAndBox, maxErr);
        if (ShouldLogDiff(T2_CollideSegmentAndBox)) {
            HookLog("DIFF #%ld [CollideSegmentAndBox] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | start=(%.2f,%.2f,%.2f) dir=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    start.x, start.y, start.z, dir.x, dir.y, dir.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 9. CollideSegmentAndCapsule @ 0x004FDE00
// ===========================================================================
using Fn_CollideSegmentAndCapsule = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&,
    const cdc::Vector3&, const cdc::Vector3&, float);

CollideCode __cdecl Hook_CollideSegmentAndCapsule(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const cdc::Vector3& capA,
    const cdc::Vector3& capB,
    float radius)
{
    if (!g_detours[T2_CollideSegmentAndCapsule].installed) {
        return __real__Z24CollideSegmentAndCapsulePfPN3cdc7Vector3ERKS1_S4_S4_S4_f(t, normal, start, dir, capA, capB, radius);
    }
    const auto orig = reinterpret_cast<Fn_CollideSegmentAndCapsule>(g_detours[T2_CollideSegmentAndCapsule].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, start, dir, capA, capB, radius);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = __real__Z24CollideSegmentAndCapsulePfPN3cdc7Vector3ERKS1_S4_S4_S4_f(t ? &decompT : nullptr, normal ? &decompN : nullptr, start, dir, capA, capB, radius);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, start, dir, capA, capB, radius);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSegmentAndCapsule].hits);
    if (match) {
        RecordMaxErr(T2_CollideSegmentAndCapsule, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSegmentAndCapsule] r=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                radius, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSegmentAndCapsule]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSegmentAndCapsule].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSegmentAndCapsule].diffs);
        RecordMaxErr(T2_CollideSegmentAndCapsule, maxErr);
        if (ShouldLogDiff(T2_CollideSegmentAndCapsule)) {
            HookLog("DIFF #%ld [CollideSegmentAndCapsule] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | r=%.2f start=(%.2f,%.2f,%.2f) dir=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr, radius,
                    start.x, start.y, start.z, dir.x, dir.y, dir.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 10. CollideSweptSphereAndTriangle @ 0x004FE620
// ===========================================================================
using Fn_CollideSweptSphereAndTriangle = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const MSphere&, const cdc::Vector3&, const MTriangle&);

CollideCode __cdecl Hook_CollideSweptSphereAndTriangle(
    float* t,
    cdc::Vector3* normal,
    const MSphere& sphere,
    const cdc::Vector3& dir,
    const MTriangle& tri)
{
    const auto orig = reinterpret_cast<Fn_CollideSweptSphereAndTriangle>(g_detours[T2_CollideSweptSphereAndTriangle].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, sphere, dir, tri);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = ::CollideSweptSphereAndTriangle(t ? &decompT : nullptr, normal ? &decompN : nullptr, sphere, dir, tri);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, sphere, dir, tri);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndTriangle].hits);
    if (match) {
        RecordMaxErr(T2_CollideSweptSphereAndTriangle, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSweptSphereAndTriangle] r=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                sphere.radius, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSweptSphereAndTriangle]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSweptSphereAndTriangle].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndTriangle].diffs);
        RecordMaxErr(T2_CollideSweptSphereAndTriangle, maxErr);
        if (ShouldLogDiff(T2_CollideSweptSphereAndTriangle)) {
            HookLog("DIFF #%ld [CollideSweptSphereAndTriangle] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | sph=(%.2f,%.2f,%.2f,r=%.2f) dir=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    sphere.x.x, sphere.x.y, sphere.x.z, sphere.radius, dir.x, dir.y, dir.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 11. CollideSweptSphereAndSphere @ 0x004FE9D0
// ===========================================================================
using Fn_CollideSweptSphereAndSphere = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const MSphere&, const cdc::Vector3&, const MSphere&);

CollideCode __cdecl Hook_CollideSweptSphereAndSphere(
    float* t,
    cdc::Vector3* normal,
    const MSphere& sphereA,
    const cdc::Vector3& dir,
    const MSphere& sphereB)
{
    const auto orig = reinterpret_cast<Fn_CollideSweptSphereAndSphere>(g_detours[T2_CollideSweptSphereAndSphere].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, sphereA, dir, sphereB);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = ::CollideSweptSphereAndSphere(t ? &decompT : nullptr, normal ? &decompN : nullptr, sphereA, dir, sphereB);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, sphereA, dir, sphereB);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndSphere].hits);
    if (match) {
        RecordMaxErr(T2_CollideSweptSphereAndSphere, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSweptSphereAndSphere] rA=%.2f rB=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                sphereA.radius, sphereB.radius, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr,
                match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSweptSphereAndSphere]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSweptSphereAndSphere].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndSphere].diffs);
        RecordMaxErr(T2_CollideSweptSphereAndSphere, maxErr);
        if (ShouldLogDiff(T2_CollideSweptSphereAndSphere)) {
            HookLog("DIFF #%ld [CollideSweptSphereAndSphere] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 12. CollideSweptSphereAndAlignedBox @ 0x004FEA30
// ===========================================================================
using Fn_CollideSweptSphereAndAlignedBox = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const MSphere&, const cdc::Vector3&, const BBox&);

CollideCode __cdecl Hook_CollideSweptSphereAndAlignedBox(
    float* t,
    cdc::Vector3* normal,
    const MSphere& sphere,
    const cdc::Vector3& dir,
    const BBox& box)
{
    const auto orig = reinterpret_cast<Fn_CollideSweptSphereAndAlignedBox>(g_detours[T2_CollideSweptSphereAndAlignedBox].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, sphere, dir, box);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = ::CollideSweptSphereAndAlignedBox(t ? &decompT : nullptr, normal ? &decompN : nullptr, sphere, dir, box);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, sphere, dir, box);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndAlignedBox].hits);
    if (match) {
        RecordMaxErr(T2_CollideSweptSphereAndAlignedBox, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSweptSphereAndAlignedBox] inT=%.4f r=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                inT, sphere.radius, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSweptSphereAndAlignedBox]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSweptSphereAndAlignedBox].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndAlignedBox].diffs);
        RecordMaxErr(T2_CollideSweptSphereAndAlignedBox, maxErr);
        if (ShouldLogDiff(T2_CollideSweptSphereAndAlignedBox)) {
            HookLog("DIFF #%ld [CollideSweptSphereAndAlignedBox] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | sph=(%.2f,%.2f,%.2f,r=%.2f) dir=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    sphere.x.x, sphere.x.y, sphere.x.z, sphere.radius, dir.x, dir.y, dir.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 13. CollideSweptSphereAndBox @ 0x004FED10
// ===========================================================================
using Fn_CollideSweptSphereAndBox = CollideCode(__cdecl*)(
    float*, cdc::Vector3*, const MSphere&, const cdc::Vector3&, const OBox&);

CollideCode __cdecl Hook_CollideSweptSphereAndBox(
    float* t,
    cdc::Vector3* normal,
    const MSphere& sphere,
    const cdc::Vector3& dir,
    const OBox& box)
{
    const auto orig = reinterpret_cast<Fn_CollideSweptSphereAndBox>(g_detours[T2_CollideSweptSphereAndBox].trampoline);
    if (IsInRetailVerify()) {
        return orig(t, normal, sphere, dir, box);
    }

    const float inT = t ? *t : 1.0f;
    float decompT = inT;
    float retailT = inT;
    cdc::Vector3 decompN = normal ? *normal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    const CollideCode decompRet = ::CollideSweptSphereAndBox(t ? &decompT : nullptr, normal ? &decompN : nullptr, sphere, dir, box);
    CollideCode retailRet = NO_HIT;
    {
        VerifyScope guard;
        retailRet = orig(t ? &retailT : nullptr, normal ? &retailN : nullptr, sphere, dir, box);
    }

    float maxErr = 0.0f;
    const bool match = CompareSegmentResult(decompRet, decompT, decompN, retailRet, retailT, retailN, t != nullptr, normal != nullptr, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndBox].hits);
    if (match) {
        RecordMaxErr(T2_CollideSweptSphereAndBox, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideSweptSphereAndBox] inT=%.4f r=%.2f -> decomp=%d retail=%d err=%.6f [%s]",
                inT, sphere.radius, static_cast<int>(decompRet), static_cast<int>(retailRet), maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideSweptSphereAndBox]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideSweptSphereAndBox].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideSweptSphereAndBox].diffs);
        RecordMaxErr(T2_CollideSweptSphereAndBox, maxErr);
        if (ShouldLogDiff(T2_CollideSweptSphereAndBox)) {
            HookLog("DIFF #%ld [CollideSweptSphereAndBox] inT=%.4f decomp=%d(t=%.4f) retail=%d(t=%.4f) err=%.6f | sph=(%.2f,%.2f,%.2f,r=%.2f) box=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), inT, static_cast<int>(decompRet), decompT,
                    static_cast<int>(retailRet), retailT, maxErr,
                    sphere.x.x, sphere.x.y, sphere.x.z, sphere.radius, box.x.x, box.x.y, box.x.z);
        }
        if (t) *t = retailT;
        if (normal) *normal = retailN;
        return retailRet;
    }

    if (t) *t = decompT;
    if (normal) *normal = decompN;
    return decompRet;
}

// ===========================================================================
// 14. TriAndBox::Collide @ 0x00500000 (__thiscall — core of CollideTriAndBox)
// ===========================================================================
using Fn_TriAndBox_Collide = int(__thiscall*)(
    TriAndBox*, CPoint*, int, const OBox*, const MTriangle*, unsigned char);

int __thiscall Hook_TriAndBox_Collide(
    TriAndBox* self,
    CPoint* cp,
    int maxContacts,
    const OBox* obox,
    const MTriangle* tri,
    unsigned char adj)
{
    const auto orig = reinterpret_cast<Fn_TriAndBox_Collide>(g_detours[T2_TriAndBox_Collide].trampoline);
    if (IsInRetailVerify() || self == nullptr || cp == nullptr || maxContacts <= 0 || maxContacts > kMaxDiffContacts) {
        return orig(self, cp, maxContacts, obox, tri, adj);
    }

    TriAndBox retailSelf = *self;
    CPoint decompCp[kMaxDiffContacts];
    CPoint retailCp[kMaxDiffContacts];
    std::memset(decompCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));
    std::memset(retailCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));

    const int decompRet = self->Collide(decompCp, maxContacts, obox, tri, adj);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(&retailSelf, retailCp, maxContacts, obox, tri, adj);
    }

    float maxErr = 0.0f;
    const bool match = CompareContactArrays(decompCp, decompRet, retailCp, retailRet, false, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_TriAndBox_Collide].hits);
    if (match) {
        RecordMaxErr(T2_TriAndBox_Collide, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [TriAndBox::Collide (__thiscall)] adj=0x%02X -> decomp=%d retail=%d err=%.6f [%s]",
                static_cast<unsigned>(adj), decompRet, retailRet, maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [TriAndBox::Collide]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_TriAndBox_Collide].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_TriAndBox_Collide].diffs);
        RecordMaxErr(T2_TriAndBox_Collide, maxErr);
        if (ShouldLogDiff(T2_TriAndBox_Collide)) {
            HookLog("DIFF #%ld [TriAndBox::Collide] decomp=%d retail=%d err=%.6f | adj=0x%02X box=(%.2f,%.2f,%.2f)",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr, static_cast<unsigned>(adj),
                    obox ? obox->x.x : 0.0f, obox ? obox->x.y : 0.0f, obox ? obox->x.z : 0.0f);
            if (decompRet > 0 && retailRet > 0) {
                HookLog("  c0 decomp: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f | retail: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f",
                        decompCp[0].position.x, decompCp[0].position.y, decompCp[0].position.z,
                        decompCp[0].normal.x, decompCp[0].normal.y, decompCp[0].normal.z, decompCp[0].separation,
                        retailCp[0].position.x, retailCp[0].position.y, retailCp[0].position.z,
                        retailCp[0].normal.x, retailCp[0].normal.y, retailCp[0].normal.z, retailCp[0].separation);
            }
        }
        *self = retailSelf;
        if (retailRet > 0) {
            std::memcpy(cp, retailCp, static_cast<size_t>(std::min(retailRet, maxContacts)) * sizeof(CPoint));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(cp, decompCp, static_cast<size_t>(std::min(decompRet, maxContacts)) * sizeof(CPoint));
    }
    return decompRet;
}

// ===========================================================================
// 15. CollideTriAndCapsule @ 0x00500AC0
// ===========================================================================
using Fn_CollideTriAndCapsule = int(__cdecl*)(
    CPoint*, int, const MTriangle&, const cdc::Vector3&, const cdc::Vector3&, float, unsigned char);

int __cdecl Hook_CollideTriAndCapsule(
    CPoint* cp,
    int maxContacts,
    const MTriangle& tri,
    const cdc::Vector3& capA,
    const cdc::Vector3& capB,
    float capRad,
    unsigned char adj)
{
    const auto orig = reinterpret_cast<Fn_CollideTriAndCapsule>(g_detours[T2_CollideTriAndCapsule].trampoline);
    if (IsInRetailVerify() || cp == nullptr || maxContacts <= 0 || maxContacts > kMaxDiffContacts) {
        return orig(cp, maxContacts, tri, capA, capB, capRad, adj);
    }

    CPoint decompCp[kMaxDiffContacts];
    CPoint retailCp[kMaxDiffContacts];
    std::memset(decompCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));
    std::memset(retailCp, 0, static_cast<size_t>(maxContacts) * sizeof(CPoint));

    const int decompRet = ::CollideTriAndCapsule(decompCp, maxContacts, tri, capA, capB, capRad, adj);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(retailCp, maxContacts, tri, capA, capB, capRad, adj);
    }

    float maxErr = 0.0f;
    const bool match = CompareContactArrays(decompCp, decompRet, retailCp, retailRet, false, &maxErr);
    const LONG hit = InterlockedIncrement(&g_stats[T2_CollideTriAndCapsule].hits);
    if (match) {
        RecordMaxErr(T2_CollideTriAndCapsule, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [CollideTriAndCapsule] r=%.2f adj=0x%02X -> decomp=%d retail=%d err=%.6f [%s]",
                capRad, static_cast<unsigned>(adj), decompRet, retailRet, maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [CollideTriAndCapsule]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_CollideTriAndCapsule].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_CollideTriAndCapsule].diffs);
        RecordMaxErr(T2_CollideTriAndCapsule, maxErr);
        if (ShouldLogDiff(T2_CollideTriAndCapsule)) {
            HookLog("DIFF #%ld [CollideTriAndCapsule] decomp=%d retail=%d err=%.6f | capA=(%.2f,%.2f,%.2f) capB=(%.2f,%.2f,%.2f) r=%.2f adj=0x%02X",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr,
                    capA.x, capA.y, capA.z, capB.x, capB.y, capB.z, capRad, static_cast<unsigned>(adj));
            if (decompRet > 0 && retailRet > 0) {
                HookLog("  c0 decomp: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f | retail: pos=(%.3f,%.3f,%.3f) n=(%.3f,%.3f,%.3f) sep=%.4f",
                        decompCp[0].position.x, decompCp[0].position.y, decompCp[0].position.z,
                        decompCp[0].normal.x, decompCp[0].normal.y, decompCp[0].normal.z, decompCp[0].separation,
                        retailCp[0].position.x, retailCp[0].position.y, retailCp[0].position.z,
                        retailCp[0].normal.x, retailCp[0].normal.y, retailCp[0].normal.z, retailCp[0].separation);
            }
        }
        if (retailRet > 0) {
            std::memcpy(cp, retailCp, static_cast<size_t>(std::min(retailRet, maxContacts)) * sizeof(CPoint));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(cp, decompCp, static_cast<size_t>(std::min(decompRet, maxContacts)) * sizeof(CPoint));
    }
    return decompRet;
}

// ===========================================================================
// 16. Mesh::CollideSegment(SegmentResult*, ...) @ 0x005030A0 (__thiscall)
// ===========================================================================
using Fn_Mesh_CollideSegment_Results = int(__thiscall*)(
    Mesh*, SegmentResult*, int, const cdc::Vector3&, const cdc::Vector3&, unsigned char);

int __thiscall Hook_Mesh_CollideSegment_Results(
    Mesh* self,
    SegmentResult* results,
    int maxResults,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    unsigned char flags)
{
    const auto orig = reinterpret_cast<Fn_Mesh_CollideSegment_Results>(g_detours[T2_Mesh_CollideSegment_Results].trampoline);
    if (IsInRetailVerify() || self == nullptr || results == nullptr || maxResults <= 0 || maxResults > kMaxDiffSegResults) {
        return orig(self, results, maxResults, start, end, flags);
    }

    SegmentResult decompRes[kMaxDiffSegResults];
    SegmentResult retailRes[kMaxDiffSegResults];
    std::memset(decompRes, 0, static_cast<size_t>(maxResults) * sizeof(SegmentResult));
    std::memset(retailRes, 0, static_cast<size_t>(maxResults) * sizeof(SegmentResult));

    const int decompRet = self->CollideSegment(decompRes, maxResults, start, end, flags);
    int retailRet = 0;
    {
        VerifyScope guard;
        retailRet = orig(self, retailRes, maxResults, start, end, flags);
    }

    float maxErr = 0.0f;
    bool match = (decompRet == retailRet);
    if (match && decompRet > 0) {
        const int n = std::min(decompRet, maxResults);
        bool used[kMaxDiffSegResults] = {};
        for (int i = 0; i < n; ++i) {
            int bestJ = -1;
            float bestE = 1.0e30f;
            for (int j = 0; j < n; ++j) {
                if (used[j] || decompRes[i].face != retailRes[j].face) {
                    continue;
                }
                const float e = std::fabs(decompRes[i].lambda - retailRes[j].lambda);
                if (e < bestE) {
                    bestE = e;
                    bestJ = j;
                }
            }
            if (bestJ < 0) {
                match = false;
                maxErr = 1.0e6f;
                break;
            }
            used[bestJ] = true;
            if (bestE > maxErr) {
                maxErr = bestE;
            }
            const float lamMag = std::max(std::fabs(decompRes[i].lambda), std::fabs(retailRes[bestJ].lambda));
            if (bestE > CalcTol(lamMag)) {
                match = false;
            }
        }
    } else if (!match) {
        maxErr = 1.0e6f;
    }

    const LONG hit = InterlockedIncrement(&g_stats[T2_Mesh_CollideSegment_Results].hits);
    if (match) {
        RecordMaxErr(T2_Mesh_CollideSegment_Results, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [Mesh::CollideSegment(Results) (__thiscall)] flags=0x%02X -> decomp=%d retail=%d err=%.6f [%s]",
                static_cast<unsigned>(flags), decompRet, retailRet, maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [Mesh::CollideSegment(Results)]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_Mesh_CollideSegment_Results].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_Mesh_CollideSegment_Results].diffs);
        RecordMaxErr(T2_Mesh_CollideSegment_Results, maxErr);
        if (ShouldLogDiff(T2_Mesh_CollideSegment_Results)) {
            HookLog("DIFF #%ld [Mesh::CollideSegment(Results)] decomp=%d retail=%d err=%.6f | start=(%.2f,%.2f,%.2f) end=(%.2f,%.2f,%.2f) flags=0x%02X",
                    static_cast<long>(diffNum), decompRet, retailRet, maxErr,
                    start.x, start.y, start.z, end.x, end.y, end.z, static_cast<unsigned>(flags));
        }
        if (retailRet > 0) {
            std::memcpy(results, retailRes, static_cast<size_t>(std::min(retailRet, maxResults)) * sizeof(SegmentResult));
        }
        return retailRet;
    }

    if (decompRet > 0) {
        std::memcpy(results, decompRes, static_cast<size_t>(std::min(decompRet, maxResults)) * sizeof(SegmentResult));
    }
    return decompRet;
}

// ===========================================================================
// 17. Mesh::CollideSegment(Vector3*, Vector3*, ...) @ 0x00503350 (__thiscall)
// ===========================================================================
using Fn_Mesh_CollideSegment_Face = IndexedFace*(__thiscall*)(
    Mesh*, cdc::Vector3*, cdc::Vector3*, const cdc::Vector3&, const cdc::Vector3&, unsigned char);

IndexedFace* __thiscall Hook_Mesh_CollideSegment_Face(
    Mesh* self,
    cdc::Vector3* hitPoint,
    cdc::Vector3* hitNormal,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    unsigned char flags)
{
    if (!g_detours[T2_Mesh_CollideSegment_Face].installed) {
        return __real__ZN4Mesh14CollideSegmentEPN3cdc7Vector3ES2_RKS1_S4_h(self, hitPoint, hitNormal, start, end, flags);
    }
    const auto orig = reinterpret_cast<Fn_Mesh_CollideSegment_Face>(g_detours[T2_Mesh_CollideSegment_Face].trampoline);
    if (IsInRetailVerify() || self == nullptr) {
        return orig(self, hitPoint, hitNormal, start, end, flags);
    }

    cdc::Vector3 decompPt = hitPoint ? *hitPoint : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailPt = decompPt;
    cdc::Vector3 decompN = hitNormal ? *hitNormal : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 retailN = decompN;

    IndexedFace* decompFace = __real__ZN4Mesh14CollideSegmentEPN3cdc7Vector3ES2_RKS1_S4_h(
        self,
        hitPoint ? &decompPt : nullptr,
        hitNormal ? &decompN : nullptr,
        start, end, flags);

    IndexedFace* retailFace = nullptr;
    {
        VerifyScope guard;
        retailFace = orig(
            self,
            hitPoint ? &retailPt : nullptr,
            hitNormal ? &retailN : nullptr,
            start, end, flags);
    }

    float maxErr = 0.0f;
    bool match = (decompFace == retailFace);
    if (match && decompFace != nullptr) {
        if (hitPoint != nullptr) {
            const float ptMag = std::max(Vec3MaxAbs(decompPt), Vec3MaxAbs(retailPt));
            float ptErr = 0.0f;
            if (!Vec3WithinTol(decompPt, retailPt, CalcTol(ptMag), &ptErr)) {
                match = false;
            }
            maxErr = std::max(maxErr, ptErr);
        }
        if (hitNormal != nullptr) {
            float nErr = 0.0f;
            if (!Vec3WithinTol(decompN, retailN, kDiffAbsEps, &nErr)) {
                match = false;
            }
            maxErr = std::max(maxErr, nErr);
        }
    } else if (!match) {
        maxErr = 1.0e6f;
    }

    const LONG hit = InterlockedIncrement(&g_stats[T2_Mesh_CollideSegment_Face].hits);
    if (match) {
        RecordMaxErr(T2_Mesh_CollideSegment_Face, maxErr);
    }

    if (hit == 1) {
        HookLog("FIRST HIT [Mesh::CollideSegment(Face) (__thiscall)] flags=0x%02X -> decomp=%p retail=%p err=%.6f [%s]",
                static_cast<unsigned>(flags), static_cast<void*>(decompFace), static_cast<void*>(retailFace),
                maxErr, match ? "MATCH" : "DIFF");
    } else if (IsMilestone(hit)) {
        HookLog("MILESTONE [Mesh::CollideSegment(Face)]: %ld hits (%ld diffs)",
                static_cast<long>(hit), static_cast<long>(g_stats[T2_Mesh_CollideSegment_Face].diffs));
    }

    if (!match) {
        const LONG diffNum = InterlockedIncrement(&g_stats[T2_Mesh_CollideSegment_Face].diffs);
        RecordMaxErr(T2_Mesh_CollideSegment_Face, maxErr);
        if (ShouldLogDiff(T2_Mesh_CollideSegment_Face)) {
            HookLog("DIFF #%ld [Mesh::CollideSegment(Face)] decomp=%p retail=%p err=%.6f | start=(%.2f,%.2f,%.2f) end=(%.2f,%.2f,%.2f) flags=0x%02X",
                    static_cast<long>(diffNum), static_cast<void*>(decompFace), static_cast<void*>(retailFace), maxErr,
                    start.x, start.y, start.z, end.x, end.y, end.z, static_cast<unsigned>(flags));
            if (hitPoint && decompFace && retailFace) {
                HookLog("  pt decomp=(%.3f,%.3f,%.3f) retail=(%.3f,%.3f,%.3f) | n decomp=(%.3f,%.3f,%.3f) retail=(%.3f,%.3f,%.3f)",
                        decompPt.x, decompPt.y, decompPt.z, retailPt.x, retailPt.y, retailPt.z,
                        decompN.x, decompN.y, decompN.z, retailN.x, retailN.y, retailN.z);
            }
        }
        if (hitPoint) *hitPoint = retailPt;
        if (hitNormal) *hitNormal = retailN;
        return retailFace;
    }

    if (hitPoint) *hitPoint = decompPt;
    if (hitNormal) *hitNormal = decompN;
    return decompFace;
}

} // namespace

// Linker `--wrap` shims so cross-TU calls from Tier 3A Multibody code (CollisionManager,
// CollisionBroker, LineProbe, Tunnel) still flow through Tier 2 differential verification.
extern "C" {

int __cdecl __wrap__Z16CollideBoxAndBoxP6CPointRKN3cdc7Vector3ES4_S4_S4_RKNS1_4QuatES7_(
    CPoint* cp,
    const cdc::Vector3& hA,
    const cdc::Vector3& hB,
    const cdc::Vector3& posA,
    const cdc::Vector3& posB,
    const cdc::Quat& qA,
    const cdc::Quat& qB)
{
    return Hook_CollideBoxAndBox(cp, hA, hB, posA, posB, qA, qB);
}

int __cdecl __wrap__Z20CollideBoxAndCapsuleP6CPointRKN3cdc7Vector3ERKNS1_4QuatES4_S4_S4_f(
    CPoint* cp,
    const cdc::Vector3& boxCenter,
    const cdc::Quat& boxRot,
    const cdc::Vector3& boxHalfExtents,
    const cdc::Vector3& capStart,
    const cdc::Vector3& capEnd,
    float capRad)
{
    return Hook_CollideBoxAndCapsule(cp, boxCenter, boxRot, boxHalfExtents, capStart, capEnd, capRad);
}

int __cdecl __wrap__Z17CollideMeshAndBoxP6CPointiRK4OBoxPK4Meshh(
    CPoint* cp,
    int maxContacts,
    const OBox& box,
    const Mesh* mesh,
    unsigned char flags)
{
    return Hook_CollideMeshAndBox(cp, maxContacts, box, mesh, flags);
}

int __cdecl __wrap__Z21CollideMeshAndCapsuleP6CPointiPK4MeshRKN3cdc7Vector3ES7_fRK4BBoxh(
    CPoint* cp,
    int maxContacts,
    const Mesh* mesh,
    const cdc::Vector3& capA,
    const cdc::Vector3& capB,
    float capRad,
    const BBox& aabb,
    unsigned char flags)
{
    return Hook_CollideMeshAndCapsule(cp, maxContacts, mesh, capA, capB, capRad, aabb, flags);
}

CollideCode __cdecl __wrap__Z23CollideSegmentAndSpherePfPN3cdc7Vector3ERKS1_S4_RK7MSphere(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const MSphere& sphere)
{
    return Hook_CollideSegmentAndSphere(t, normal, start, dir, sphere);
}

CollideCode __cdecl __wrap__Z20CollideSegmentAndBoxPfPN3cdc7Vector3ERKS1_S4_RK4MBox(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const MBox& box)
{
    return Hook_CollideSegmentAndBox(t, normal, start, dir, box);
}

CollideCode __cdecl __wrap__Z24CollideSegmentAndCapsulePfPN3cdc7Vector3ERKS1_S4_S4_S4_f(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    const cdc::Vector3& capA,
    const cdc::Vector3& capB,
    float radius)
{
    return Hook_CollideSegmentAndCapsule(t, normal, start, dir, capA, capB, radius);
}

IndexedFace* __thiscall __wrap__ZN4Mesh14CollideSegmentEPN3cdc7Vector3ES2_RKS1_S4_h(
    Mesh* self,
    cdc::Vector3* hitPoint,
    cdc::Vector3* hitNormal,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    unsigned char flags)
{
    return Hook_Mesh_CollideSegment_Face(self, hitPoint, hitNormal, start, end, flags);
}

} // extern "C"

void HooksTier2_Install()
{
    g_tlsVerifyDepth = TlsAlloc();
    HookLog("--- Installing Tier 2 Multibody Collision Differential Hooks (tol=max(%.0e, %.0e*coord)) ---",
            kDiffAbsEps, kDiffRelEps);

    struct HookSpec {
        Tier2Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
    };

    const HookSpec specs[T2_COUNT] = {
        { T2_CollideBoxAndBox,                "CollideBoxAndBox",                0x004FA270, reinterpret_cast<void*>(&Hook_CollideBoxAndBox) },
        { T2_CollideBoxAndCapsule,            "CollideBoxAndCapsule",            0x004FBD40, reinterpret_cast<void*>(&Hook_CollideBoxAndCapsule) },
        { T2_CollideMeshAndBox,               "CollideMeshAndBox",               0x004FCEA0, reinterpret_cast<void*>(&Hook_CollideMeshAndBox) },
        { T2_CollideMeshAndCapsule,           "CollideMeshAndCapsule",           0x004FCFD0, reinterpret_cast<void*>(&Hook_CollideMeshAndCapsule) },
        { T2_CollideSegmentAndSphere,         "CollideSegmentAndSphere",         0x004FD850, reinterpret_cast<void*>(&Hook_CollideSegmentAndSphere) },
        { T2_CollideSegmentAndTri,            "CollideSegmentAndTri",            0x004FD9B0, reinterpret_cast<void*>(&Hook_CollideSegmentAndTri) },
        { T2_CollideSegmentAndAlignedBox,     "CollideSegmentAndAlignedBox",     0x004FDB80, reinterpret_cast<void*>(&Hook_CollideSegmentAndAlignedBox) },
        { T2_CollideSegmentAndBox,            "CollideSegmentAndBox",            0x004FDD10, reinterpret_cast<void*>(&Hook_CollideSegmentAndBox) },
        { T2_CollideSegmentAndCapsule,        "CollideSegmentAndCapsule",        0x004FDE00, reinterpret_cast<void*>(&Hook_CollideSegmentAndCapsule) },
        { T2_CollideSweptSphereAndTriangle,   "CollideSweptSphereAndTriangle",   0x004FE620, reinterpret_cast<void*>(&Hook_CollideSweptSphereAndTriangle) },
        { T2_CollideSweptSphereAndSphere,     "CollideSweptSphereAndSphere",     0x004FE9D0, reinterpret_cast<void*>(&Hook_CollideSweptSphereAndSphere) },
        { T2_CollideSweptSphereAndAlignedBox, "CollideSweptSphereAndAlignedBox", 0x004FEA30, reinterpret_cast<void*>(&Hook_CollideSweptSphereAndAlignedBox) },
        { T2_CollideSweptSphereAndBox,        "CollideSweptSphereAndBox",        0x004FED10, reinterpret_cast<void*>(&Hook_CollideSweptSphereAndBox) },
        { T2_TriAndBox_Collide,               "TriAndBox::Collide",              0x00500000, reinterpret_cast<void*>(&Hook_TriAndBox_Collide) },
        { T2_CollideTriAndCapsule,            "CollideTriAndCapsule",            0x00500AC0, reinterpret_cast<void*>(&Hook_CollideTriAndCapsule) },
        { T2_Mesh_CollideSegment_Results,     "Mesh::CollideSegment(Res)",       0x005030A0, reinterpret_cast<void*>(&Hook_Mesh_CollideSegment_Results) },
        { T2_Mesh_CollideSegment_Face,        "Mesh::CollideSegment(Face)",      0x00503350, reinterpret_cast<void*>(&Hook_Mesh_CollideSegment_Face) },
    };

    int active = 0;
    for (int i = 0; i < T2_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           kPrologue_FrameAlign16, sizeof(kPrologue_FrameAlign16))) {
            ++active;
        }
    }
    HookLog("--- Tier 2 Hook Install Complete: %d / %d active ---", active, static_cast<int>(T2_COUNT));
}

void HooksTier2_Remove()
{
    for (int i = 0; i < T2_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
    if (g_tlsVerifyDepth != TLS_OUT_OF_INDEXES) {
        TlsFree(g_tlsVerifyDepth);
        g_tlsVerifyDepth = TLS_OUT_OF_INDEXES;
    }
}

void HooksTier2_LogSummary()
{
    HookLog("=== Tier 2 Multibody Collision Differential Summary ===");
    for (int i = 0; i < T2_COUNT; ++i) {
        HookLog("  %-32s @ 0x%08lX [%s]: %8ld hits | %6ld diffs | maxErr=%.6f",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_stats[i].hits),
                static_cast<long>(g_stats[i].diffs),
                BitsToFloat(g_stats[i].maxErrBits));
    }
}
