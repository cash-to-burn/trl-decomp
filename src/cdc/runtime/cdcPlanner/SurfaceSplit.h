#pragma once

#ifndef CDC_PLANNER_SURFACESPLIT_H
#define CDC_PLANNER_SURFACESPLIT_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Polyline.h"
#include <cstddef>

namespace cdc {

// Size: 0x30 bytes (TI: 0x4152)
struct alignas(16) PPos {
    /* 0x00 */ Vector3                 m_pos;
    /* 0x10 */ Vector3                 m_cornerUnitVec;
    /* 0x20 */ float                   m_dist;
    /* 0x24 */ float                   m_pathDist;
    /* 0x28 */ List<PolySeg>::iterator m_iter;
    /* 0x2c */ float                   m_cosAngleThreshold;

    PPos()
        : m_pos(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_cornerUnitVec(Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_dist(0.0f)
        , m_pathDist(0.0f)
        , m_iter()
        , m_cosAngleThreshold(0.0f)
    {
    }
};
static_assert(sizeof(PPos) == 0x30, "cdc::PPos size mismatch");
static_assert(offsetof(PPos, m_cornerUnitVec) == 0x10, "cdc::PPos::m_cornerUnitVec offset mismatch");
static_assert(offsetof(PPos, m_dist) == 0x20, "cdc::PPos::m_dist offset mismatch");
static_assert(offsetof(PPos, m_pathDist) == 0x24, "cdc::PPos::m_pathDist offset mismatch");
static_assert(offsetof(PPos, m_iter) == 0x28, "cdc::PPos::m_iter offset mismatch");
static_assert(offsetof(PPos, m_cosAngleThreshold) == 0x2c, "cdc::PPos::m_cosAngleThreshold offset mismatch");

// 0x005f7050 (PDB: 0x005f9ef0)
Vector3 CalcUnitVecForCorner(int idx, const Array<PPos>& pts);

// 0x005f7260 (PDB: 0x005fa050)
void CreatePPosArrayFromPolyline(Polyline& poly, Array<PPos>& outArr);

// 0x005f7440 (PDB: 0x005fa230)
void CombineExteriorPolylineAndOneInteriorPolyline(
    Polyline& extPoly,
    Polyline& intPoly,
    const List<Polyline>& otherHoles);

// 0x005f77e0 (PDB: 0x005fa5d0)
void SpliceHolesIntoExteriorPolyline(Polyline& extPoly, List<Polyline>& holes);

} // namespace cdc

#endif // CDC_PLANNER_SURFACESPLIT_H
