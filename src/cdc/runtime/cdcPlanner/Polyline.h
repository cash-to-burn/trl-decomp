#pragma once

#ifndef CDC_PLANNER_POLYLINE_H
#define CDC_PLANNER_POLYLINE_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

struct BuildArea;

// PDB TI: 0x3f67
enum OverlapSpec {
    CHECK_2D_OVERLAP = 0,
    CHECK_3D_OVERLAP = 1,
};

// PDB TI: 0x402d
enum EdgeType {
    CONNECTED_EDGE   = 0,
    BLOCKED_EDGE     = 1,
    DROPOFF_EDGE     = 2,
    WORLDEND_EDGE    = 3,
    FINAL_PT_EDGE    = 4,
    UNSPECIFIED_EDGE = 5,
};

// Size: 0x20 bytes (TI: 0x4037)
struct alignas(16) PolySeg {
    /* 0x00 */ Vector3 m_startPos;
    /* 0x10 */ uint32_t m_typeData  : 8;
    /* 0x10 */ uint32_t m_xVert     : 1;
    /* 0x10 */ uint32_t m_extracted : 1;
    /* 0x10 */ uint32_t m_padBits   : 22;
    /* 0x14 */ uint32_t m_pad[3];

    PolySeg()
        : m_startPos(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_typeData(0)
        , m_xVert(0)
        , m_extracted(0)
        , m_padBits(0)
    {
        m_pad[0] = 0;
        m_pad[1] = 0;
        m_pad[2] = 0;
    }

    PolySeg(const Vector3& pos, uint32_t typeData = 0, uint32_t xVert = 0, uint32_t extracted = 0)
        : m_startPos(pos)
        , m_typeData(typeData & 0xffu)
        , m_xVert(xVert & 1u)
        , m_extracted(extracted & 1u)
        , m_padBits(0)
    {
        m_pad[0] = 0;
        m_pad[1] = 0;
        m_pad[2] = 0;
    }
};
static_assert(sizeof(PolySeg) == 0x20, "cdc::PolySeg size mismatch");
static_assert(offsetof(PolySeg, m_startPos) == 0x00, "cdc::PolySeg::m_startPos offset mismatch");
static_assert(sizeof(List<PolySeg>::Node) == 0x30, "cdc::List<PolySeg>::Node size mismatch");
static_assert(offsetof(List<PolySeg>::Node, m_data) == 0x10, "cdc::List<PolySeg>::Node::m_data offset mismatch");

// Size: 0x04 bytes (TI: 0x3f70)
struct Polyline {
    /* 0x00 */ List<PolySeg> m_pts;

    // 0x005f66e0 (PDB: 0x005c00b140)
    Polyline();
    // 0x005f66f0 (PDB: 0x005f9540)
    Polyline(const Polyline& other);
    Polyline& operator=(const Polyline& other) = default;

    // 0x005f65d0 (PDB: 0x005f9430)
    void Swap(Polyline& other);
    // 0x005f6900 (PDB: 0x005f9750)
    void Reverse();
};
static_assert(sizeof(Polyline) == 0x04, "cdc::Polyline size mismatch");

// Size: 0x20 bytes (TI: 0x3e23)
struct alignas(16) PortalLink {
    /* 0x00 */ Vector3    m_srcPos;
    /* 0x10 */ BuildArea* m_pDstArea;
    /* 0x14 */ int        m_siblingPortalIndex;
    /* 0x18 */ bool       m_usable;
    /* 0x19 */ uint8_t    m_pad19;
    /* 0x1a */ uint16_t   m_userData;
    /* 0x1c */ uint16_t   m_portalID;
    /* 0x1e */ uint16_t   m_pad1e;

    PortalLink()
        : m_srcPos(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_pDstArea(nullptr)
        , m_siblingPortalIndex(0)
        , m_usable(false)
        , m_pad19(0)
        , m_userData(0)
        , m_portalID(0)
        , m_pad1e(0)
    {
    }
};
static_assert(sizeof(PortalLink) == 0x20, "cdc::PortalLink size mismatch");
static_assert(offsetof(PortalLink, m_pDstArea) == 0x10, "cdc::PortalLink::m_pDstArea offset mismatch");
static_assert(offsetof(PortalLink, m_siblingPortalIndex) == 0x14, "cdc::PortalLink::m_siblingPortalIndex offset mismatch");
static_assert(offsetof(PortalLink, m_usable) == 0x18, "cdc::PortalLink::m_usable offset mismatch");
static_assert(offsetof(PortalLink, m_userData) == 0x1a, "cdc::PortalLink::m_userData offset mismatch");
static_assert(offsetof(PortalLink, m_portalID) == 0x1c, "cdc::PortalLink::m_portalID offset mismatch");

// Size: 0x1c bytes (TI: 0x3ff4)
struct BuildArea {
    /* 0x00 */ Polyline          m_polyline;
    /* 0x04 */ Array<BuildArea*> m_adjBuildAreas;
    /* 0x10 */ Array<PortalLink> m_portalLinks;

    // 0x005f69c0 (PDB: 0x005f9860)
    BuildArea();

    // 0x005f6660 (PDB: 0x005f94c0)
    void AddIfAdj(BuildArea* pOther);
    // 0x005e56e0 (PDB: 0x005f9810)
    void RemoveAdj(BuildArea* pOther);
};
static_assert(sizeof(BuildArea) == 0x1c, "cdc::BuildArea size mismatch");
static_assert(offsetof(BuildArea, m_adjBuildAreas) == 0x04, "cdc::BuildArea::m_adjBuildAreas offset mismatch");
static_assert(offsetof(BuildArea, m_portalLinks) == 0x10, "cdc::BuildArea::m_portalLinks offset mismatch");

// Size: 0x0c bytes (TI: 0x3c87)
struct AreaSet {
    /* 0x00 */ Array<BuildArea*> m_buildAreas;

    // 0x005e4d90 (PDB: 0x005e7ae0)
    AreaSet();
    // 0x005f6f30 (PDB: 0x005f9dd0)
    ~AreaSet();
};
static_assert(sizeof(AreaSet) == 0x0c, "cdc::AreaSet size mismatch");

// 0x005f5700 (PDB: 0x005f8560)
bool DoesLineSegementIntersectPolylineSection(
    const Vector3& p0,
    const Vector3& p1,
    const List<PolySeg>::const_iterator& startIter,
    const List<PolySeg>::const_iterator& endIter,
    OverlapSpec overlapSpec);

// 0x005f5b20 (PDB: 0x005f8980)
bool DoesLineSegementIntersectPolyline(
    const Vector3& p0,
    const Vector3& p1,
    const Polyline& polyline,
    const List<PolySeg>::const_iterator& splitIter,
    OverlapSpec overlapSpec);

// 0x005f5b90 (PDB: 0x005f89f0)
bool DoesLineSegementIntersectPolyline(
    const Vector3& p0,
    const Vector3& p1,
    const Polyline& polyline,
    OverlapSpec overlapSpec);

// 0x005f5bd0 (PDB: 0x005f8a30)
bool GetSharedEdgeIters(
    Polyline& polyA,
    Polyline& polyB,
    List<PolySeg>::iterator& iterA,
    List<PolySeg>::iterator& iterB);

// 0x005f5cc0 (PDB: 0x005f8b20)
void ComputeAreas(const Polyline& poly, float& outArea, Vector3& outWeightedCentroid);

// 0x005f5e00 (PDB: 0x005f8c60)
Vector3 CalcCentroid(const Polyline& poly);

// 0x005f5f30 (PDB: 0x005f8d90)
bool IsPosInsideNonConvexPolyline2D(const Polyline& poly, const Vector3& pos);

// 0x005f6040 (PDB: 0x005f8ea0)
float GetDistFromPosToBuildArea(const Vector3& pos, const BuildArea& area);

// 0x005f6340 (PDB: 0x005f91a0)
bool DoesPolylineContainPoint(const Polyline& poly, const Vector3& pos);

// 0x005f63a0 (PDB: 0x005f9200)
void RemoveNearlyCoincidentVerticies2D(Polyline& poly, float minDist);

// 0x005f64c0 (PDB: 0x005f9320)
void GridSnapPolyline(Polyline& poly);

// 0x005f6540 (PDB: 0x005f93a0)
BuildArea* GetClosestBuildAreaToPos(const Array<AreaSet*>& areaSets, const Vector3& pos, float maxDist);

// 0x005f6730 (PDB: 0x005f9580)
void RemoveColinearSegmentsOfTheSameTypeWhichAreNotShared(BuildArea& area);

// 0x005f69e0 (PDB: 0x005f9880)
BuildArea* CombineIfStillConvex(BuildArea& areaA, BuildArea& areaB);

// 0x005f6d80 (PDB: 0x005f9c20)
void CombinePolylinesMaintainingConvexity(AreaSet& areaSet);

} // namespace cdc

#endif // CDC_PLANNER_POLYLINE_H
