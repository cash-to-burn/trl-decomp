#include "cdc/runtime/cdcScene/CookedBSP.h"

namespace cdc {

CookedBSP::CookedBSP()
    : m_data(nullptr)
    , m_nodeCount(0)
{
}

CookedBSP::CookedBSP(const void* bspData, uint32_t nodeCount)
    : m_data(bspData)
    , m_nodeCount(nodeCount)
{
}

int CookedBSP::ClassifyPoint(const Vector3& point) const
{
    (void)point;
    if (!m_data || m_nodeCount == 0) {
        return -1;
    }
    return 0;
}

} // namespace cdc
