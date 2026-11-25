#include "cdc/runtime/cdcScene/SceneCell.h"

#include <cstring>

namespace cdc {

SceneCell::SceneCell()
    : m_cellID(0)
    , m_parentGroup(nullptr)
    , m_visFrame(0)
    , m_cellFlags(0)
{
    m_boundsMin.x = 0.0f; m_boundsMin.y = 0.0f; m_boundsMin.z = 0.0f; m_boundsMin.w = 1.0f;
    m_boundsMax.x = 0.0f; m_boundsMax.y = 0.0f; m_boundsMax.z = 0.0f; m_boundsMax.w = 1.0f;
    std::memset(m_pad48, 0, sizeof(m_pad48));
}

void SceneCell::SetBounds(const Vector3& minB, const Vector3& maxB)
{
    m_boundsMin = minB;
    m_boundsMax = maxB;
}

} // namespace cdc
