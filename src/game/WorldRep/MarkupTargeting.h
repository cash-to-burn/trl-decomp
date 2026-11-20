#ifndef GAME_WORLDREP_MARKUPTARGETING_H
#define GAME_WORLDREP_MARKUPTARGETING_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/markup.h"
#include <cstddef>
#include <cstdint>

struct Instance;

// PDB: TargetingQueryType (TI: 0x6af3)
enum TargetingQueryType : int32_t {
    TQ_Distance           = 0,
    TQ_HorizontalDistance = 1,
    TQ_Facing             = 2,
    TQ_VerticalRange      = 3,
};

// PDB: TargetingType (TI: 0x6af5)
enum TargetingType : int32_t {
    TT_Instance                   = 0,
    TT_Markup                     = 1,
    TT_MarkupPolyLineStart        = 2,
    TT_MarkupPolyLineEnd          = 3,
    TT_MarkupPolyLineNearestPoint = 4,
};

// Size: 0x10 bytes (TI: 0x6b0a)
struct TargetingQuery {
    /* 0x00 */ TargetingQueryType type;
    /* 0x04 */ TargetingType source;
    /* 0x08 */ TargetingType destination;
    /* 0x0c */ float value;

    // 0x005d7700 (PDB: 0x005da220 / ?Apply@TargetingQuery@@QAE_NPBVMarkUpBox@@PBUInstance@@@Z)
    bool Apply(const MarkUpBox* box, const Instance* inst);
};
static_assert(sizeof(TargetingQuery) == 0x10, "TargetingQuery size mismatch");

// Size: 0x14 bytes (TI: 0x6b22)
// Followed inline at +0x14 by TargetingQuery* queries[numQueries].
struct TargetingMarkupTest {
    /* 0x00 */ Vector3f offset;
    /* 0x0c */ MUD_FLAGS testType;
    /* 0x10 */ int numQueries;

    TargetingQuery** Queries()
    {
        return reinterpret_cast<TargetingQuery**>(this + 1);
    }

    TargetingQuery* const* Queries() const
    {
        return reinterpret_cast<TargetingQuery* const*>(this + 1);
    }

    // 0x005d7af0 (PDB: 0x005da610 / ?QueryTarget@TargetingMarkupTest@@QAE_NPBVMarkUpBox@@PBUInstance@@@Z)
    bool QueryTarget(const MarkUpBox* box, const Instance* inst);
};
static_assert(sizeof(TargetingMarkupTest) == 0x14, "TargetingMarkupTest size mismatch");

// Size: 0x0c bytes (TI: 0x6b02)
// Followed inline at +0x0c by TargetingMarkupTest* tests[numTests].
struct TargetingSearch {
    /* 0x00 */ uint32_t excludeMask;
    /* 0x04 */ uint32_t includeMask;
    /* 0x08 */ int numTests;

    TargetingMarkupTest** Tests()
    {
        return reinterpret_cast<TargetingMarkupTest**>(this + 1);
    }

    TargetingMarkupTest* const* Tests() const
    {
        return reinterpret_cast<TargetingMarkupTest* const*>(this + 1);
    }

    // 0x005d7b50 (PDB: 0x005da670 / ?RunTests@TargetingSearch@@QAEPAVMarkUpBox@@PBUInstance@@@Z)
    MarkUpBox* RunTests(const Instance* inst);
};
static_assert(sizeof(TargetingSearch) == 0x0c, "TargetingSearch size mismatch");

#endif // GAME_WORLDREP_MARKUPTARGETING_H
