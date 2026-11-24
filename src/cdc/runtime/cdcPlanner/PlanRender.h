#pragma once

#ifndef CDC_PLANNER_PLANRENDER_H
#define CDC_PLANNER_PLANRENDER_H

#include "cdc/runtime/cdcMath/Math.h"
#include <cstdint>

namespace cdc {

// Size: 0x04 bytes (TI: 0x4179)
class PlanRender {
public:
    virtual ~PlanRender() = default;
    virtual void DrawLine(const Vector3& p0, const Vector3& p1, unsigned int color) = 0;
    virtual void DrawTriangle(const Vector3& p0, const Vector3& p1, const Vector3& p2, unsigned int color) = 0;
};
static_assert(sizeof(PlanRender) == 0x04, "cdc::PlanRender size mismatch");

// 0x005f4af0 (PDB: 0x005f7950)
void SetPlanRender(PlanRender* pRender);
// 0x005f4b20 (PDB: 0x005f7980)
void SetDrawOrigin(const Vector3& origin);

extern PlanRender* s_pPlanRender; // 0x0117a400
extern Vector3 s_origin;          // 0x0117a410

} // namespace cdc

#endif // CDC_PLANNER_PLANRENDER_H
