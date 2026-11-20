#ifndef GAME_WORLDREP_WORLDREP_H
#define GAME_WORLDREP_WORLDREP_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/markup.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>

struct SweepAndPrune;

// PDB: MarkupTargetType
enum MarkupTargetType : int32_t {
    MT_INVALID            = 0,
    MT_LINE_SEGMENT       = 1,
    MT_WATER_VOLUME       = 2,
    MT_JUMPLANDING_VOLUME = 3,
};

// Size: 0x30 bytes (TI: 0x642a)
struct alignas(16) MarkupTarget {
    /* 0x00 */ cdc::Vector3 s0;
    /* 0x10 */ cdc::Vector3 s1;
    /* 0x20 */ MarkUpBox* box;
    /* 0x24 */ uint32_t segId;
    /* 0x28 */ uint32_t pad28[2];
};
static_assert(sizeof(MarkupTarget) == 0x30, "MarkupTarget size mismatch");

// Size: 0x1c bytes (TI: 0x6590)
struct IgnoreMarkupSegments {
    struct Entry {
        MarkUpBox* box;
        int segId;
    };

    /* 0x00 */ Entry entries[3];
    /* 0x18 */ int count;
};
static_assert(sizeof(IgnoreMarkupSegments) == 0x1c, "IgnoreMarkupSegments size mismatch");

// Size: 0x60 bytes (TI: 0x6ace)
struct alignas(16) MarkupTargetNarrowPhaseData : public MarkupTarget {
    /* 0x30 */ MarkupTargetType type;
    /* 0x34 */ uint32_t pad34[3];
    /* 0x40 */ cdc::Vector3 clamped_s0;
    /* 0x50 */ cdc::Vector3 clamped_s1;

    // 0x005d7c20 (PDB: 0x005da770 / ?ParseClientData@MarkupTargetNarrowPhaseData@@QAE_NPAXABUIgnoreMarkupSegments@@@Z)
    bool ParseClientData(void* clientData, const IgnoreMarkupSegments& ignore);
};
static_assert(sizeof(MarkupTargetNarrowPhaseData) == 0x60, "MarkupTargetNarrowPhaseData size mismatch");

// PDB: PrimDetectType
enum PrimDetectType : int32_t {
    PDT_NONE             = 0,
    PDT_END              = 1,
    PDT_CONCAVE_TURN     = 2,
    PDT_CONVEX_TURN      = 3,
    PDT_CONNECT_CONCAVE  = 4,
    PDT_CONNECT_CONVEX   = 5,
    PDT_CONNECT_STANDARD = 6,
    PDT_NUM_TYPES        = 7,
};

// Size: 0x40 bytes (TI: 0x6798)
struct alignas(16) MarkUpInfo {
    /* 0x00 */ MarkUpBox* box;
    /* 0x04 */ float t;
    /* 0x08 */ uint32_t pad08[2];
    /* 0x10 */ cdc::Vector3 pos;
    /* 0x20 */ cdc::Vector3 norm;
    /* 0x30 */ uint32_t MUDType;
    /* 0x34 */ uint32_t pad34[3];
};
static_assert(sizeof(MarkUpInfo) == 0x40, "MarkUpInfo size mismatch");

// Size: 0x50 bytes (TI: 0x69a2)
struct alignas(16) PrimDetectResult {
    /* 0x00 */ MarkUpInfo info;
    /* 0x40 */ PrimDetectType detectType;
    /* 0x44 */ float dist;
    /* 0x48 */ uint32_t pad48[2];

    // 0x005d7d90 (PDB: 0x005da8e0 / ??MPrimDetectResult@@QBE_NABU0@@Z)
    bool operator<(const PrimDetectResult& rhs) const;
};
static_assert(sizeof(PrimDetectResult) == 0x50, "PrimDetectResult size mismatch");

// Size: 0x330 bytes (TI: 0x67b6)
struct alignas(16) PrimDetectResults {
    /* 0x000 */ uint16_t nResults;
    /* 0x002 */ uint8_t pad002[0x0e];
    /* 0x010 */ PrimDetectResult result[10];
};
static_assert(sizeof(PrimDetectResults) == 0x330, "PrimDetectResults size mismatch");

// Size: 0x340 bytes (TI: 0x67b0)
struct alignas(16) PrimDetectParams {
    /* 0x000 */ const MarkUpInfo* info;
    /* 0x004 */ float searchDist;
    /* 0x008 */ uint32_t searchMUDTypes;
    /* 0x00c */ uint32_t pad00c;
    /* 0x010 */ PrimDetectResults results;
};
static_assert(sizeof(PrimDetectParams) == 0x340, "PrimDetectParams size mismatch");
static_assert(offsetof(PrimDetectParams, results) == 0x10, "PrimDetectParams::results offset mismatch");

namespace cdc {

template <typename T>
struct QSortComparer {
    // 0x005d8090 (PDB: 0x005dabe0 / ?Compare@?$QSortComparer@UPrimDetectResult@@@cdc@@SAHPBX0@Z)
    static int Compare(const void* a, const void* b)
    {
        const T& lhs = *static_cast<const T*>(a);
        const T& rhs = *static_cast<const T*>(b);
        if (lhs < rhs) {
            return -1;
        }
        return (rhs < lhs) ? 1 : 0;
    }
};

// 0x005d8ac0 (PDB: 0x005db610 / ??$Sort@UPrimDetectResult@@@cdc@@YAXPAUPrimDetectResult@@0@Z)
template <typename T>
void Sort(T* begin, T* end)
{
    std::qsort(begin, static_cast<size_t>(end - begin), sizeof(T), &QSortComparer<T>::Compare);
}

} // namespace cdc

// 0x005d7d20 (PDB: 0x005da870 / ?PLAYER_GetOrderedMarkupExtents@@YAXPAVMarkUpBox@@HMAAVVector3@cdc@@1@Z)
void PLAYER_GetOrderedMarkupExtents(MarkUpBox* box, int segIdx, float dirSign, cdc::Vector3& outStart, cdc::Vector3& outEnd);

// 0x005d7d70 (PDB: 0x005da8c0 / ?PLAYER_ForgetLastMarkup@@YAXXZ)
void PLAYER_ForgetLastMarkup();

// 0x005d7e70 (PDB: 0x005da9c0 / ?PLAYER_PolyLineGetSegmentDirection@@YA?AVVector3@cdc@@PBVMarkUpBox@@HM@Z)
cdc::Vector3 PLAYER_PolyLineGetSegmentDirection(const MarkUpBox* markup, int seg, float zRot);

// 0x005d7f80 (PDB: 0x005daad0 / ?playerCalcPolyLinePoint@@YA_NPAVMarkUpBox@@MPAVVector3@cdc@@@Z)
bool playerCalcPolyLinePoint(MarkUpBox* box, float t, cdc::Vector3* outPoint);

// 0x005d80c0 (PDB: 0x005dac10 / ?PLAYER_NearestPointOnLine@@YAMPAVVector3@cdc@@ABV12@11@Z)
float PLAYER_NearestPointOnLine(cdc::Vector3* outPoint, const cdc::Vector3& lineA, const cdc::Vector3& lineB, const cdc::Vector3& point);

// 0x005d8230 (PDB: 0x005dad80 / ?PLAYER_PolyLineGetNearestPointTarget@@YA?AVVector3@cdc@@PBUPolyLine@@ABV12@PAM2PBVMatrix@2@@Z)
cdc::Vector3 PLAYER_PolyLineGetNearestPointTarget(const PolyLine* polyLine, const cdc::Vector3& pos, float* outT, float* outRot, const cdc::Matrix* mat);

// 0x005d8590 (PDB: 0x005db0e0 / ?PLAYER_PolyLineGet2NearestPointTargets@@YA?AVVector3@cdc@@PBUPolyLine@@ABV12@PAM222PAV12@PBVMatrix@2@@Z)
cdc::Vector3 PLAYER_PolyLineGet2NearestPointTargets(
    const PolyLine* polyLine,
    const cdc::Vector3& pos,
    float* outT1,
    float* outRot1,
    float* outT2,
    float* outRot2,
    cdc::Vector3* outPt2,
    const cdc::Matrix* mat);

// 0x005d9200 (PDB: 0x005dbd50 / ?PLAYER_MarkupFindIntersections@@YAPAVMarkUpBox@@ABVVector3@cdc@@0PAVSweepAndPrune@@PAUPrimDetectParams@@@Z)
MarkUpBox* PLAYER_MarkupFindIntersections(const cdc::Vector3& start, const cdc::Vector3& end, SweepAndPrune* sap, PrimDetectParams* params);

// 0x005d9370 (PDB: 0x005dbec0 / ?PLAYER_MarkupDetectForward@@YAHAAUPrimDetectParams@@@Z)
int PLAYER_MarkupDetectForward(PrimDetectParams& params);

#endif // GAME_WORLDREP_WORLDREP_H
