#ifndef GAME_PLAYER_PLAYERJUMPTARGETING_H
#define GAME_PLAYER_PLAYERJUMPTARGETING_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/markup.h"
#include <cstddef>
#include <cstdint>

// PDB: Parabola (TI: 0x5cfc, size: 0x30)
struct alignas(16) Parabola {
    /* 0x00 */ cdc::Vector3 x0;
    /* 0x10 */ cdc::Vector3 v0;
    /* 0x20 */ float az;
    /* 0x24 */ float tMax;
    /* 0x28 */ uint32_t pad28[2];

    // 0x005b47a0 (PDB: 0x005b70b0 / ?GetPos@Parabola@@QBE?AVVector3@cdc@@M@Z)
    cdc::Vector3 GetPos(float t) const;

    // 0x005b4830 (PDB: 0x005b7140 / ?GetVel@Parabola@@QBE?AVVector3@cdc@@M@Z)
    cdc::Vector3 GetVel(float t) const;
};
static_assert(sizeof(Parabola) == 0x30, "Parabola size mismatch");
static_assert(offsetof(Parabola, az) == 0x20, "Parabola::az offset mismatch");
static_assert(offsetof(Parabola, tMax) == 0x24, "Parabola::tMax offset mismatch");

// PDB: PotentialTarget (TI: 0x8779, size: 0x08)
struct PotentialTarget {
    /* 0x00 */ const MarkUpBox* mbox;
    /* 0x04 */ int lineId;
};
static_assert(sizeof(PotentialTarget) == 0x08, "PotentialTarget size mismatch");

// PDB: ValidTarget (TI: 0x8781, size: 0x70)
struct alignas(16) ValidTarget {
    /* 0x00 */ const MarkUpBox* mbox;
    /* 0x04 */ int lineId;
    /* 0x08 */ float t;
    /* 0x0c */ uint32_t pad0c;
    /* 0x10 */ cdc::Vector3 p;
    /* 0x20 */ cdc::Vector3 pVel;
    /* 0x30 */ Parabola path;
    /* 0x60 */ float planeDist;
    /* 0x64 */ float facing;
    /* 0x68 */ float splineT;
    /* 0x6c */ bool attachUpHint;
    /* 0x6d */ uint8_t pad6d[3];

    ValidTarget() = default;

    // 0x005b48a0 (PDB: 0x005b71b0 / ??0ValidTarget@@QAE@PBVMarkUpBox@@HMABVVector3@cdc@@1ABUParabola@@MMM_N@Z)
    ValidTarget(
        const MarkUpBox* inMbox,
        int inLineId,
        float inT,
        const cdc::Vector3& inP,
        const cdc::Vector3& inPVel,
        const Parabola& inPath,
        float inPlaneDist,
        float inFacing,
        float inSplineT,
        bool inAttachUpHint);

    // 0x005b4960 (PDB: 0x005b7270 / ??0ValidTarget@@QAE@ABU0@@Z)
    ValidTarget(const ValidTarget& other);
    ValidTarget& operator=(const ValidTarget& other) = default;
};
static_assert(sizeof(ValidTarget) == 0x70, "ValidTarget size mismatch");
static_assert(offsetof(ValidTarget, p) == 0x10, "ValidTarget::p offset mismatch");
static_assert(offsetof(ValidTarget, path) == 0x30, "ValidTarget::path offset mismatch");
static_assert(offsetof(ValidTarget, planeDist) == 0x60, "ValidTarget::planeDist offset mismatch");
static_assert(offsetof(ValidTarget, attachUpHint) == 0x6c, "ValidTarget::attachUpHint offset mismatch");

// PDB: JumpTargetingInput (TI: 0x8645, size: 0x60)
struct alignas(16) JumpTargetingInput {
    /* 0x00 */ cdc::Vector3 jumpStart;
    /* 0x10 */ cdc::Vector3 localJumpVel;
    /* 0x20 */ cdc::Vector3 platVel;
    /* 0x30 */ float gravity;
    /* 0x34 */ float facingDir;
    /* 0x38 */ float desiredDir;
    /* 0x3c */ float minTime;
    /* 0x40 */ float minXYDist;
    /* 0x44 */ float zRotLimit;
    /* 0x48 */ int16_t jumpMode;
    /* 0x4a */ uint16_t pad4a;
    /* 0x4c */ cdc::Array<cdc::Pair<const MarkUpBox*, int>> ignoreList;
    /* 0x58 */ uint32_t pad58[2];
};
static_assert(sizeof(JumpTargetingInput) == 0x60, "JumpTargetingInput size mismatch");
static_assert(offsetof(JumpTargetingInput, jumpMode) == 0x48, "JumpTargetingInput::jumpMode offset mismatch");
static_assert(offsetof(JumpTargetingInput, ignoreList) == 0x4c, "JumpTargetingInput::ignoreList offset mismatch");

// 0x005b5060 (PDB: 0x005b7970 / ?ParabolaVsPoint@@YAHPAMPAVVector3@cdc@@PBUParabola@@ABV12@@Z)
int ParabolaVsPoint(
    float* resultTime,
    cdc::Vector3* resultPoint,
    const Parabola* path,
    const cdc::Vector3& s);

// 0x005b5ea0 (PDB: 0x005b87b0 / ?ParabolaVsPlane@@YA_NPAMPAVVector3@cdc@@ABV12@2ABUParabola@@@Z)
bool ParabolaVsPlane(
    float* resultTime,
    cdc::Vector3* resultPoint,
    const cdc::Vector3& p0,
    const cdc::Vector3& n,
    const Parabola& path);

// 0x005b5fe0 (PDB: 0x005b88f0 / ?ParabolaCollisionProbe@@YA_NABUParabola@@@Z)
bool ParabolaCollisionProbe(const Parabola& path);

// 0x005b6160 (PDB: 0x005b8a70 / ?ComputeSplineT@@YAMABVVector3@cdc@@00@Z)
float ComputeSplineT(
    const cdc::Vector3& point,
    const cdc::Vector3& s0,
    const cdc::Vector3& s1);

// 0x005b65e0 (PDB: 0x005b8ef0 / ?ComputeMarkupExtents@@YAXAAVVector3@cdc@@000PBVMarkUpBox@@H@Z)
void ComputeMarkupExtents(
    cdc::Vector3& s0,
    cdc::Vector3& s1,
    cdc::Vector3& clamped_s0,
    cdc::Vector3& clamped_s1,
    const MarkUpBox* mbox,
    int lineId);

// 0x005b7280 (PDB: 0x005b9bf0 / ?FindValidJumpTarget@@YA_NABUJumpTargetingInput@@AAUValidTarget@@@Z)
bool FindValidJumpTarget(const JumpTargetingInput& input, ValidTarget& output);

#endif // GAME_PLAYER_PLAYERJUMPTARGETING_H
