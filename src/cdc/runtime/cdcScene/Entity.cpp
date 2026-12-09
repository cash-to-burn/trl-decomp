#include "cdc/runtime/cdcScene/Entity.h"

#include <cstring>

namespace cdc {

SceneEntity::SceneEntity(Scene* scene)
    : m_pScene(scene)
    , m_entityIndex(-1)
    , m_pad0c(0)
    , m_moveState(0)
    , m_enabled(true)
    , m_pad55{0, 0, 0}
    , m_pDrawable(nullptr)
    , m_pCell(nullptr)
    , m_cellsContainingDrawable()
    , m_drawableLightingMode(0)
    , m_drawableLightMask(0)
    , m_pad74{0, 0, 0}
    , m_drawableVolume()
{
    std::memset(&m_matrix, 0, sizeof(m_matrix));
    m_matrix.col0.x = 1.0f;
    m_matrix.col1.y = 1.0f;
    m_matrix.col2.z = 1.0f;
    m_matrix.col3.w = 1.0f;
    std::memset(m_padF0, 0, sizeof(m_padF0));
}

} // namespace cdc
