#ifndef CDC_SCENE_COOKEDBSP_H
#define CDC_SCENE_COOKEDBSP_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

// PDB TI: 0x1ac5 / size: 0x08 (8 bytes)
class CookedBSP {
public:
    CookedBSP();
    explicit CookedBSP(const void* bspData, uint32_t nodeCount);

    int ClassifyPoint(const Vector3& point) const;
    const void* GetData() const { return m_data; }
    uint32_t GetNodeCount() const { return m_nodeCount; }

private:
    const void* m_data;    // 0x00
    uint32_t m_nodeCount;  // 0x04
};
static_assert(sizeof(CookedBSP) == 0x08, "cdc::CookedBSP size mismatch");

} // namespace cdc

#endif // CDC_SCENE_COOKEDBSP_H
