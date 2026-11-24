#pragma once

#ifndef CDC_PLANNER_EXTRACTPATH_H
#define CDC_PLANNER_EXTRACTPATH_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/AreaDBase.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

// Size: 0x50 bytes (TI: 0x4ac1)
struct alignas(16) EdgePortal {
    enum Type {
        EDGE_PORTAL     = 0,
        START_PORTAL    = 1,
        END_PORTAL      = 2,
        PLAN_PORTAL_SRC = 3,
        PLAN_PORTAL_DST = 4,
        INVALID_PORTAL  = 5,
    };

    /* 0x00 */ Vector3 m_rawL;
    /* 0x10 */ Vector3 m_rawR;
    /* 0x20 */ Vector3 m_insetL;
    /* 0x30 */ Vector3 m_insetR;
    /* 0x40 */ int m_type;
    /* 0x44 */ uint16_t m_userData;
    /* 0x46 */ uint8_t m_pad[10];

    EdgePortal()
        : m_rawL(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_rawR(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_insetL(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_insetR(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_type(EDGE_PORTAL)
        , m_userData(0)
    {
        for (int i = 0; i < 10; ++i) {
            m_pad[i] = 0;
        }
    }

    // 0x005ee940 (PDB: 0x005f15c0)
    EdgePortal(const Vector3& posL, const Vector3& posR, int type, uint16_t userData);
};
static_assert(sizeof(EdgePortal) == 0x50, "cdc::EdgePortal size mismatch");
static_assert(offsetof(EdgePortal, m_insetL) == 0x20, "EdgePortal::m_insetL offset mismatch");
static_assert(offsetof(EdgePortal, m_type) == 0x40, "EdgePortal::m_type offset mismatch");
static_assert(offsetof(EdgePortal, m_userData) == 0x44, "EdgePortal::m_userData offset mismatch");

// Size: 0x20 bytes (TI: 0x4b78)
struct alignas(16) ViewAngle {
    enum State {
        EMPTY  = 0,
        VALID  = 1,
        CLOSED = 2,
    };

    /* 0x00 */ Vector3 m_origin;
    /* 0x10 */ int m_state;
    /* 0x14 */ float m_minAngle;
    /* 0x18 */ float m_maxAngle;
    /* 0x1c */ uint32_t m_pad;

    ViewAngle()
        : m_origin(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_state(EMPTY)
        , m_minAngle(0.0f)
        , m_maxAngle(0.0f)
        , m_pad(0)
    {}

    explicit ViewAngle(const Vector3& origin)
        : m_origin(origin)
        , m_state(EMPTY)
        , m_minAngle(0.0f)
        , m_maxAngle(0.0f)
        , m_pad(0)
    {}

    // 0x005ee9d0 (PDB: 0x005f1650)
    Vector3 GetCloserPos2D(const Vector3& a, const Vector3& b) const;
    // 0x005eead0 (PDB: 0x005f1750)
    bool AnglesReversed(const Vector3& posL, const Vector3& posR) const;
    // 0x005eebf0 (PDB: 0x005f1870)
    void Update(const Vector3& posL, const Vector3& posR);

    bool ContainsPos(const Vector3& pos) const;
};
static_assert(sizeof(ViewAngle) == 0x20, "cdc::ViewAngle size mismatch");
static_assert(offsetof(ViewAngle, m_state) == 0x10, "ViewAngle::m_state offset mismatch");
static_assert(offsetof(ViewAngle, m_minAngle) == 0x14, "ViewAngle::m_minAngle offset mismatch");
static_assert(offsetof(ViewAngle, m_maxAngle) == 0x18, "ViewAngle::m_maxAngle offset mismatch");

// Size: 0x20 bytes — extracted corner point in ExtractMinDistPath / GetNextCornerInPath
struct alignas(16) CornerPt {
    /* 0x00 */ Vector3 m_pos;
    /* 0x10 */ int m_portalIndex;
    /* 0x14 */ int m_type;
    /* 0x18 */ uint16_t m_userData;
    /* 0x1a */ uint8_t m_pad[6];

    CornerPt()
        : m_pos(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_portalIndex(-1)
        , m_type(EdgePortal::INVALID_PORTAL)
        , m_userData(0)
    {
        for (int i = 0; i < 6; ++i) {
            m_pad[i] = 0;
        }
    }
};
static_assert(sizeof(CornerPt) == 0x20, "cdc::CornerPt size mismatch");

// 0x005ee850 (PDB: 0x005f14d0)
Vector3 UnitVecSafe(const Vector3& v);

// 0x005eede0 (PDB: 0x005f1a60)
void GetNextCornerInPath(
    const Array<EdgePortal>& portals,
    int curPortalIdx,
    const Vector3& curPos,
    CornerPt& outCorner);

// 0x005ef230 (PDB: 0x005f2000)
void GeneratePortals(
    const Vector3& startPos,
    const Vector3& endPos,
    const Array<APLink>& areaPath,
    float agentRadius,
    BasePtr basePtr,
    Array<EdgePortal>& outPortals);

// 0x005ef6b0 (PDB: 0x005f2480)
void AddFarEndPortalIfNeeded(
    const EdgePortal& prevPortal,
    const EdgePortal& curPortal,
    float rotSign,
    float agentRadius,
    Array<EdgePortal>& outPortals);

// 0x005ef990 (PDB: 0x005f2760)
void AddAdditionalPortals(Array<EdgePortal>& portals, float agentRadius);

// 0x005efb10 (PDB: 0x005f28e0)
void ExtractMinDistPath(const Array<EdgePortal>& portals, Array<CornerPt>& outCorners);

// 0x005efd80 (PDB: 0x005f2b50)
Path* GeneratePolylinePathWithinAreaPath(
    const Vector3& startPos,
    const Vector3& endPos,
    const Array<APLink>& areaPath,
    float agentRadius,
    BasePtr basePtr);

} // namespace cdc

#endif // CDC_PLANNER_EXTRACTPATH_H
