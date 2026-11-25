#include "cdc/runtime/cdcScene/Entity.h"

#include <cstring>

namespace cdc {

SceneEntity::SceneEntity(Scene* scene)
    : m_scene(scene)
    , m_drawable(nullptr)
    , m_enabled(true)
    , m_pad0d{0, 0, 0}
    , m_entityFlags(0)
    , m_visFrame(0)
{
    std::memset(&m_matrix, 0, sizeof(m_matrix));
    m_matrix.col0.x = 1.0f;
    m_matrix.col1.y = 1.0f;
    m_matrix.col2.z = 1.0f;
    m_matrix.col3.w = 1.0f;
    m_boundsMin.x = 0.0f; m_boundsMin.y = 0.0f; m_boundsMin.z = 0.0f; m_boundsMin.w = 1.0f;
    m_boundsMax.x = 0.0f; m_boundsMax.y = 0.0f; m_boundsMax.z = 0.0f; m_boundsMax.w = 1.0f;
    std::memset(m_pad78, 0, sizeof(m_pad78));
}

} // namespace cdc
