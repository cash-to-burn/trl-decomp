#include "cdc/runtime/cdcPlanner/PlanRender.h"

namespace cdc {

PlanRender* s_pPlanRender = nullptr;                      // 0x0117a400
Vector3 s_origin = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f); // 0x0117a410

// 0x005f4af0 (PDB: 0x005f7950)
void SetPlanRender(PlanRender* pRender)
{
    if (s_pPlanRender != nullptr) {
        delete s_pPlanRender;
    }
    s_pPlanRender = pRender;
}

// 0x005f4b20 (PDB: 0x005f7980)
void SetDrawOrigin(const Vector3& origin)
{
    s_origin = origin;
}

} // namespace cdc
