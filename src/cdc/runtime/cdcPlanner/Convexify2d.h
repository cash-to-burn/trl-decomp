#pragma once

#ifndef CDC_PLANNER_CONVEXIFY2D_H
#define CDC_PLANNER_CONVEXIFY2D_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcPlanner/Polyline.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

struct CTri;

// Size: 0x08 bytes
struct CPos {
    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;

    CPos() : m_x(0.0f), m_y(0.0f) {}
    CPos(float x, float y) : m_x(x), m_y(y) {}
};
static_assert(sizeof(CPos) == 0x08, "cdc::CPos size mismatch");

// Size: 0x1c bytes (TI: 0x4c34)
struct CVert {
    /* 0x00 */ CPos     m_pos;
    /* 0x08 */ int16_t  m_index;
    /* 0x0a */ int16_t  m_isEar;
    /* 0x0c */ CVert*   m_next;
    /* 0x10 */ CVert*   m_prev;
    /* 0x14 */ EdgeType m_edgeType;
    /* 0x18 */ CTri*    m_pEdgeTri;

    CVert()
        : m_pos()
        , m_index(0)
        , m_isEar(0)
        , m_next(nullptr)
        , m_prev(nullptr)
        , m_edgeType(CONNECTED_EDGE)
        , m_pEdgeTri(nullptr)
    {
    }
};
static_assert(sizeof(CVert) == 0x1c, "cdc::CVert size mismatch");
static_assert(offsetof(CVert, m_index) == 0x08, "cdc::CVert::m_index offset mismatch");
static_assert(offsetof(CVert, m_isEar) == 0x0a, "cdc::CVert::m_isEar offset mismatch");
static_assert(offsetof(CVert, m_next) == 0x0c, "cdc::CVert::m_next offset mismatch");
static_assert(offsetof(CVert, m_prev) == 0x10, "cdc::CVert::m_prev offset mismatch");
static_assert(offsetof(CVert, m_edgeType) == 0x14, "cdc::CVert::m_edgeType offset mismatch");
static_assert(offsetof(CVert, m_pEdgeTri) == 0x18, "cdc::CVert::m_pEdgeTri offset mismatch");

// Size: 0x08 bytes (TI: 0x4c55)
struct CSide {
    /* 0x00 */ CVert*   m_pVert;
    /* 0x04 */ EdgeType m_type;

    CSide() : m_pVert(nullptr), m_type(CONNECTED_EDGE) {}
    CSide(CVert* pVert, EdgeType type) : m_pVert(pVert), m_type(type) {}
};
static_assert(sizeof(CSide) == 0x08, "cdc::CSide size mismatch");

// Size: 0x20 bytes (TI: 0x4d33)
struct CTri {
    /* 0x00 */ CVert*     m_pVerts[3];
    /* 0x0c */ CTri*      m_pAdjTris[3];
    /* 0x18 */ int16_t    m_extracted;
    /* 0x1a */ int16_t    m_index;
    /* 0x1c */ BuildArea* m_pBuildArea;

    CTri()
        : m_extracted(0)
        , m_index(0)
        , m_pBuildArea(nullptr)
    {
        m_pVerts[0] = m_pVerts[1] = m_pVerts[2] = nullptr;
        m_pAdjTris[0] = m_pAdjTris[1] = m_pAdjTris[2] = nullptr;
    }
};
static_assert(sizeof(CTri) == 0x20, "cdc::CTri size mismatch");
static_assert(offsetof(CTri, m_pAdjTris) == 0x0c, "cdc::CTri::m_pAdjTris offset mismatch");
static_assert(offsetof(CTri, m_extracted) == 0x18, "cdc::CTri::m_extracted offset mismatch");
static_assert(offsetof(CTri, m_index) == 0x1a, "cdc::CTri::m_index offset mismatch");
static_assert(offsetof(CTri, m_pBuildArea) == 0x1c, "cdc::CTri::m_pBuildArea offset mismatch");

// 0x005ed530 (PDB: 0x005f0290)
bool LeftOfSeg(const CVert* a, const CVert* b, const CVert* c);

// 0x005ed570 (PDB: 0x005f02d0)
bool DoSegsIntersect(const CVert* a, const CVert* b, const CVert* c, const CVert* d);

// 0x005ed610 (PDB: 0x005f0370)
bool WouldDiagonalIntersectOtherEdges(const CVert* a, const CVert* b);

// 0x005ed6b0 (PDB: 0x005f0410)
bool InCone(const CVert* a, const CVert* b);

// 0x005ed730 (PDB: 0x005f0490)
void InitEars(CVert* pHead);

// 0x005ed780 (PDB: 0x005f04e0)
int Triangulate(CVert* pHead, int numVerts, CTri* pOutTris);

// 0x005ed920 (PDB: 0x005f0680)
bool CanAdjTriBeAdded(CTri* pBaseTri, CTri* pAdjTri, CVert* pLeftVert, CVert* pRightVert);

// 0x005ed9f0 (PDB: 0x005f0750)
EdgeType GetTypeOfEdgeAfterVert(CTri* pTri, CVert* pVert);

// 0x005edc20 (PDB: 0x005f08a0)
BuildArea* ExtractConvexArea(CVert* pVerts, CTri* pStartTri, int numTris, float zVal);

// 0x005ee4a0 (PDB: 0x005f1120)
void ExtractConvexAreas(CVert* pVerts, CTri* pTris, int numTris, float zVal, AreaSet*& pOutAreaSet);

// 0x005ee590 (PDB: 0x005f1210)
void Convexify2d(Polyline& poly, unsigned int flags, AreaSet* pOutAreaSet);

// 0x005ee7c0 (PDB: 0x005f1440)
void Convexify2d(List<Polyline>& polys, unsigned int flags, Array<AreaSet*>& outAreaSets);

} // namespace cdc

#endif // CDC_PLANNER_CONVEXIFY2D_H
