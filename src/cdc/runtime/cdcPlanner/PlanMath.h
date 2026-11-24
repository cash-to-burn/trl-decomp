#pragma once

#ifndef CDC_PLANNER_PLANMATH_H
#define CDC_PLANNER_PLANMATH_H

#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"

namespace cdc {

// 0x005f4830 (PDB: 0x005f7690)
Vector3 GetClosestPointToLineSegment(const Vector3& pos, const Vector3& segStart, const Vector3& segEnd);
// 0x005f4950 (PDB: 0x005f77b0)
float DistanceFromPointToLineSegment2D(const Vector3& pos, const Vector3& segStart, const Vector3& segEnd);
// 0x005f49b0 (PDB: 0x005f7810)
float Round(float val);
// 0x005f49d0 (PDB: 0x005f7830)
float GetDistToBox(const Vector3& pos, const Box& box);

} // namespace cdc

#endif // CDC_PLANNER_PLANMATH_H
