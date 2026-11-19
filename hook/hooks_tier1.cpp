#include "hooks_tier1.h"
#include "detour.h"
#include "log.h"

#include <cmath>
#include <cstdint>
#include <windows.h>

#include "game/Multibody/collision/CollideSphere.h"
#include "game/camera/camerasupport.h"
#include "game/g2/quatg2.h"
#include "game/math3d.h"
#include "game/physicslegacy.h"

namespace {

enum Tier1Slot {
    SLOT_MATH3D_AngleDifff = 0,
    SLOT_CAMERA_CircleAnglef = 1,
    SLOT_PHYSICS_FindAFromDAndT = 2,
    SLOT_G2Quat_ToMatrixf = 3,
    SLOT_CollideSphereAndSphere = 4,
    SLOT_COUNT = 5
};

InlineDetour g_detours[SLOT_COUNT];
volatile LONG g_hitCounts[SLOT_COUNT] = { 0, 0, 0, 0, 0 };

inline bool IsMilestoneHit(LONG count)
{
    return count == 1000 || count == 100000 || count == 1000000;
}

inline bool FloatNear(float a, float b, float eps = 1.0e-4f)
{
    return std::fabs(a - b) <= eps;
}

// ---------------------------------------------------------------------------
// 1. MATH3D_AngleDifff @ 0x0045FA20 (src/game/math3d.cpp)
// ---------------------------------------------------------------------------
using Fn_MATH3D_AngleDifff = float(__cdecl*)(float, float);

float __cdecl Hook_MATH3D_AngleDifff(float current, float destination)
{
    const float decomp = ::MATH3D_AngleDifff(current, destination);
    const LONG count = InterlockedIncrement(&g_hitCounts[SLOT_MATH3D_AngleDifff]);

    if (count == 1) {
        const auto orig = reinterpret_cast<Fn_MATH3D_AngleDifff>(g_detours[SLOT_MATH3D_AngleDifff].trampoline);
        const float retail = orig(current, destination);
        HookLog("FIRST HIT [MATH3D_AngleDifff] (cur=%.5f, dst=%.5f) -> decomp=%.6f retail=%.6f [%s]",
                current, destination, decomp, retail, FloatNear(decomp, retail) ? "MATCH" : "DIFF");
    } else if (IsMilestoneHit(count)) {
        HookLog("MILESTONE [MATH3D_AngleDifff]: %ld hits", static_cast<long>(count));
    }

    return decomp;
}

// ---------------------------------------------------------------------------
// 2. CAMERA_CircleAnglef @ 0x0048CA00 (src/game/camera/camerasupport.cpp)
// ---------------------------------------------------------------------------
using Fn_CAMERA_CircleAnglef = float(__cdecl*)(float);

float __cdecl Hook_CAMERA_CircleAnglef(float angle)
{
    const float decomp = ::CAMERA_CircleAnglef(angle);
    const LONG count = InterlockedIncrement(&g_hitCounts[SLOT_CAMERA_CircleAnglef]);

    if (count == 1) {
        const auto orig = reinterpret_cast<Fn_CAMERA_CircleAnglef>(g_detours[SLOT_CAMERA_CircleAnglef].trampoline);
        const float retail = orig(angle);
        HookLog("FIRST HIT [CAMERA_CircleAnglef] (angle=%.5f) -> decomp=%.6f retail=%.6f [%s]",
                angle, decomp, retail, FloatNear(decomp, retail) ? "MATCH" : "DIFF");
    } else if (IsMilestoneHit(count)) {
        HookLog("MILESTONE [CAMERA_CircleAnglef]: %ld hits", static_cast<long>(count));
    }

    return decomp;
}

// ---------------------------------------------------------------------------
// 3. PHYSICS_FindAFromDAndT @ 0x00462340 (src/game/physicslegacy.cpp)
// ---------------------------------------------------------------------------
using Fn_PHYSICS_FindAFromDAndT = float(__cdecl*)(float, float);

float __cdecl Hook_PHYSICS_FindAFromDAndT(float dist, float time)
{
    const float decomp = ::PHYSICS_FindAFromDAndT(dist, time);
    const LONG count = InterlockedIncrement(&g_hitCounts[SLOT_PHYSICS_FindAFromDAndT]);

    if (count == 1) {
        const auto orig = reinterpret_cast<Fn_PHYSICS_FindAFromDAndT>(
            g_detours[SLOT_PHYSICS_FindAFromDAndT].trampoline);
        const float retail = orig(dist, time);
        HookLog("FIRST HIT [PHYSICS_FindAFromDAndT] (dist=%.5f, time=%.5f) -> decomp=%.6f retail=%.6f [%s]",
                dist, time, decomp, retail, FloatNear(decomp, retail) ? "MATCH" : "DIFF");
    } else if (IsMilestoneHit(count)) {
        HookLog("MILESTONE [PHYSICS_FindAFromDAndT]: %ld hits", static_cast<long>(count));
    }

    return decomp;
}

// ---------------------------------------------------------------------------
// 4. G2Quat_ToMatrixf @ 0x004E00F0 (src/game/g2/quatg2.cpp)
// ---------------------------------------------------------------------------
using Fn_G2Quat_ToMatrixf = void(__cdecl*)(cdc::Quat*, cdc::Matrix*);

void __cdecl Hook_G2Quat_ToMatrixf(cdc::Quat* quat, cdc::Matrix* matrix)
{
    ::G2Quat_ToMatrixf(quat, matrix);
    const LONG count = InterlockedIncrement(&g_hitCounts[SLOT_G2Quat_ToMatrixf]);

    if (count == 1) {
        cdc::Matrix retailMat;
        const auto orig = reinterpret_cast<Fn_G2Quat_ToMatrixf>(g_detours[SLOT_G2Quat_ToMatrixf].trampoline);
        orig(quat, &retailMat);

        float maxErr = 0.0f;
        const float* a = &matrix->col0.x;
        const float* b = &retailMat.col0.x;
        for (int i = 0; i < 16; ++i) {
            const float err = std::fabs(a[i] - b[i]);
            if (err > maxErr) {
                maxErr = err;
            }
        }
        HookLog("FIRST HIT [G2Quat_ToMatrixf] q=(%.4f,%.4f,%.4f,%.4f) maxMatErr=%.6f [%s]",
                quat->x, quat->y, quat->z, quat->w, maxErr, maxErr <= 1.0e-4f ? "MATCH" : "DIFF");
    } else if (IsMilestoneHit(count)) {
        HookLog("MILESTONE [G2Quat_ToMatrixf]: %ld hits", static_cast<long>(count));
    }
}

// ---------------------------------------------------------------------------
// 5. CollideSphereAndSphere @ 0x004FE270 (src/game/Multibody/collision/CollideSphere.cpp)
// ---------------------------------------------------------------------------
using Fn_CollideSphereAndSphere = int(__cdecl*)(CPoint*, const cdc::Vector3&, float, const cdc::Vector3&, float);

int __cdecl Hook_CollideSphereAndSphere(
    CPoint* cp,
    const cdc::Vector3& posA,
    float radA,
    const cdc::Vector3& posB,
    float radB)
{
    const int decompRet = ::CollideSphereAndSphere(cp, posA, radA, posB, radB);
    const LONG count = InterlockedIncrement(&g_hitCounts[SLOT_CollideSphereAndSphere]);

    if (count == 1) {
        CPoint retailCp = {};
        const auto orig = reinterpret_cast<Fn_CollideSphereAndSphere>(
            g_detours[SLOT_CollideSphereAndSphere].trampoline);
        const int retailRet = orig(&retailCp, posA, radA, posB, radB);

        bool match = (decompRet == retailRet);
        if (match && decompRet != 0 && cp != nullptr) {
            match = FloatNear(cp->separation, retailCp.separation) &&
                    FloatNear(cp->normal.x, retailCp.normal.x) &&
                    FloatNear(cp->normal.y, retailCp.normal.y) &&
                    FloatNear(cp->normal.z, retailCp.normal.z) &&
                    FloatNear(cp->position.x, retailCp.position.x) &&
                    FloatNear(cp->position.y, retailCp.position.y) &&
                    FloatNear(cp->position.z, retailCp.position.z);
        }
        HookLog("FIRST HIT [CollideSphereAndSphere] rA=%.3f rB=%.3f -> decomp=%d retail=%d [%s]",
                radA, radB, decompRet, retailRet, match ? "MATCH" : "DIFF");
    } else if (IsMilestoneHit(count)) {
        HookLog("MILESTONE [CollideSphereAndSphere]: %ld hits", static_cast<long>(count));
    }

    return decompRet;
}

} // namespace

void HooksTier1_Install()
{
    HookLog("--- Installing Tier 1 Pure __cdecl Hooks ---");

    // 0x0045FA20: fld [esp+0x8]; sub esp, 0x8 (7 bytes)
    static const uint8_t kPrologue_MATH3D_AngleDifff[7] = {
        0xD9, 0x44, 0x24, 0x08, 0x83, 0xEC, 0x08
    };
    Detour_Install(
        &g_detours[SLOT_MATH3D_AngleDifff],
        "MATH3D_AngleDifff",
        0x0045FA20,
        reinterpret_cast<void*>(&Hook_MATH3D_AngleDifff),
        kPrologue_MATH3D_AngleDifff,
        sizeof(kPrologue_MATH3D_AngleDifff));

    // 0x0048CA00: fld [esp+0x4]; fcomp ds:0xf017c0 (10 bytes)
    static const uint8_t kPrologue_CAMERA_CircleAnglef[10] = {
        0xD9, 0x44, 0x24, 0x04, 0xD8, 0x1D, 0xC0, 0x17, 0xF0, 0x00
    };
    Detour_Install(
        &g_detours[SLOT_CAMERA_CircleAnglef],
        "CAMERA_CircleAnglef",
        0x0048CA00,
        reinterpret_cast<void*>(&Hook_CAMERA_CircleAnglef),
        kPrologue_CAMERA_CircleAnglef,
        sizeof(kPrologue_CAMERA_CircleAnglef));

    // 0x00462340: fld ds:0xf0e98c (6 bytes)
    static const uint8_t kPrologue_PHYSICS_FindAFromDAndT[6] = {
        0xD9, 0x05, 0x8C, 0xE9, 0xF0, 0x00
    };
    Detour_Install(
        &g_detours[SLOT_PHYSICS_FindAFromDAndT],
        "PHYSICS_FindAFromDAndT",
        0x00462340,
        reinterpret_cast<void*>(&Hook_PHYSICS_FindAFromDAndT),
        kPrologue_PHYSICS_FindAFromDAndT,
        sizeof(kPrologue_PHYSICS_FindAFromDAndT));

    // 0x004E00F0: push ebp; mov ebp, esp; and esp, 0xfffffff0 (6 bytes)
    static const uint8_t kPrologue_G2Quat_ToMatrixf[6] = {
        0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
    };
    Detour_Install(
        &g_detours[SLOT_G2Quat_ToMatrixf],
        "G2Quat_ToMatrixf",
        0x004E00F0,
        reinterpret_cast<void*>(&Hook_G2Quat_ToMatrixf),
        kPrologue_G2Quat_ToMatrixf,
        sizeof(kPrologue_G2Quat_ToMatrixf));

    // 0x004FE270: push ebp; mov ebp, esp; and esp, 0xfffffff0 (6 bytes)
    static const uint8_t kPrologue_CollideSphereAndSphere[6] = {
        0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
    };
    Detour_Install(
        &g_detours[SLOT_CollideSphereAndSphere],
        "CollideSphereAndSphere",
        0x004FE270,
        reinterpret_cast<void*>(&Hook_CollideSphereAndSphere),
        kPrologue_CollideSphereAndSphere,
        sizeof(kPrologue_CollideSphereAndSphere));

    int installedCount = 0;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (g_detours[i].installed) {
            ++installedCount;
        }
    }
    HookLog("--- Tier 1 Hook Install Complete: %d / %d active ---", installedCount, static_cast<int>(SLOT_COUNT));
}

void HooksTier1_Remove()
{
    for (int i = 0; i < SLOT_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier1_LogSummary()
{
    HookLog("=== Tier 1 Hook Execution Summary ===");
    for (int i = 0; i < SLOT_COUNT; ++i) {
        HookLog("  %-26s @ 0x%08lX [%s]: %ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hitCounts[i]));
    }
}
