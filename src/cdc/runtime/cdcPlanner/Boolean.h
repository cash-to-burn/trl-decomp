#pragma once

#ifndef CDC_PLANNER_BOOLEAN_H
#define CDC_PLANNER_BOOLEAN_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Polyline.h"
#include <cstddef>

namespace cdc {

// PDB enum cdc::IterSpec
enum IterSpec {
    POLYLINE_A        = 0,
    POLYLINE_B        = 1,
    INVALID_ITER_SPEC = 2,
};

// Size: 0x0c bytes
struct ABIter {
    /* 0x00 */ List<PolySeg>::iterator m_iter;
    /* 0x04 */ IterSpec                m_spec;
    /* 0x08 */ Polyline*               m_polyline;

    ABIter()
        : m_iter()
        , m_spec(INVALID_ITER_SPEC)
        , m_polyline(nullptr)
    {
    }

    ABIter(List<PolySeg>::iterator iter, IterSpec spec, Polyline* pPoly)
        : m_iter(iter)
        , m_spec(spec)
        , m_polyline(pPoly)
    {
    }
};
static_assert(sizeof(ABIter) == 0x0c, "cdc::ABIter size mismatch");
static_assert(offsetof(ABIter, m_spec) == 0x04, "cdc::ABIter::m_spec offset mismatch");
static_assert(offsetof(ABIter, m_polyline) == 0x08, "cdc::ABIter::m_polyline offset mismatch");

// 0x005eba10 (PDB: 0x005ee770)
void MarkSharedVerts(Polyline& polyA, Polyline& polyB);

// 0x005ebab0 (PDB: 0x005ee810)
bool SnapSegmentOnAToVertOnBOnce(Polyline& polyA, Polyline& polyB);

// 0x005ebd00 (PDB: 0x005eea60)
void AddSegmentIntersectionVerts(Polyline& polyA, Polyline& polyB);

// 0x005ec1e0 (PDB: 0x005eef40)
List<PolySeg>::iterator GetNonExtractedIterOnAOutsideB(Polyline& polyA, Polyline& polyB);

// 0x005ec270 (PDB: 0x005eefd0)
List<PolySeg>::iterator GetNextXIter(Polyline& poly, const List<PolySeg>::iterator& startIter);

// 0x005ec2c0 (PDB: 0x005ef020)
void CopyIntervalExceptEnd(
    const Polyline& src,
    List<PolySeg>::const_iterator startIter,
    List<PolySeg>::const_iterator endIter,
    Polyline& dst);

// 0x005ec340 (PDB: 0x005ef0a0)
void MarkIntervalAsExtracted(
    Polyline& poly,
    List<PolySeg>::iterator startIter,
    List<PolySeg>::iterator endIter);

// 0x005ec3a0 (PDB: 0x005ef100)
List<PolySeg>::iterator GetBestIter(Polyline& poly, const Vector3& pos, float inAngle);

// 0x005ec4b0 (PDB: 0x005ef210)
bool GetStartIterForNextInterval(
    const ABIter& curIter,
    Polyline& polyA,
    Polyline& polyB,
    ABIter& outNext);

// 0x005ec680 (PDB: 0x005ef3e0)
bool FindAndCopyNextInterval(
    ABIter& curIter,
    Polyline& polyA,
    Polyline& polyB,
    Polyline& outPoly);

// 0x005ec730 (PDB: 0x005ef490)
bool ExtractOneBooleanPolyline(Polyline& polyA, Polyline& polyB, Polyline& outPoly);

// 0x005ec7d0 (PDB: 0x005ef530)
void RemoveZeroAreaEars(Polyline& poly);

// 0x005ecb10 (PDB: 0x005ef870)
bool BooleanSubtractOverlappingPolylines(Polyline& polyA, Polyline& polyB, List<Polyline>& outPolys);

// 0x005ecc60 (PDB: 0x005ef9c0)
bool ExtractExteriorPolyline(Polyline& outExt, List<Polyline>& polys);

// 0x005ecd90 (PDB: 0x005efaf0)
void RemoveHoles(List<Polyline>& polys);

// 0x005ece90 (PDB: 0x005efbf0)
bool BooleanSubtract(Polyline& polyA, List<Polyline>& subtractList, List<Polyline>& outPolys);

// 0x005ed260 (PDB: 0x005effc0)
void BooleanAdd(List<Polyline>& polys, bool keepHoles, bool reverseForSplice);

} // namespace cdc

#endif // CDC_PLANNER_BOOLEAN_H
