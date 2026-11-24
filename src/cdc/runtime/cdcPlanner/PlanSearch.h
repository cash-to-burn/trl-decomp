#pragma once

#ifndef CDC_PLANNER_PLANSEARCH_H
#define CDC_PLANNER_PLANSEARCH_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/AreaDBase.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstdint>

namespace cdc {

// Open list entry for Area A* search (4 bytes: AreaRef + fCost)
struct AreaOpenNode {
    /* 0x00 */ AreaRef m_areaRef;
    /* 0x02 */ uint16_t m_fCost;

    AreaOpenNode() : m_areaRef(), m_fCost(0) {}
    AreaOpenNode(AreaRef ref, uint16_t fCost) : m_areaRef(ref), m_fCost(fCost) {}
};
static_assert(sizeof(AreaOpenNode) == 0x04, "cdc::AreaOpenNode size mismatch");

// 0x005f4cb0 (PDB: 0x005f7b10)
bool ExtractAreaPath(
    Area* pEndArea,
    const PathGenSpec& spec,
    BasePtr basePtr,
    Array<APLink>& outPath);

// 0x005f5170 (PDB: 0x005f7fd0)
void CoreExpandNode(
    AreaRef adjRef,
    BasePtr basePtr,
    Area* pCurArea,
    const Vector3& curPos,
    const Vector3& endPos,
    List<AreaOpenNode>& openList);

// 0x005f52e0 (PDB: 0x005f8140)
void ExpandNode(
    const AreaOpenNode& curNode,
    List<AreaOpenNode>& openList,
    const Vector3& endPos,
    const PathGenSpec& spec,
    BasePtr basePtr);

// 0x005f5400 (PDB: 0x005f8260)
void ClearSearchData(
    List<AreaOpenNode>& openList,
    const Array<AreaRef>& closedList,
    BasePtr basePtr);

// 0x005f5470 (PDB: 0x005f82d0)
void FindAreaPath(
    Area* pStartArea,
    Area* pEndArea,
    const Vector3& startPos,
    const Vector3& endPos,
    const PathGenSpec& spec,
    BasePtr basePtr,
    Array<APLink>& outPath);

} // namespace cdc

#endif // CDC_PLANNER_PLANSEARCH_H
