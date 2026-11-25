#include "cdc/runtime/cdcScene/SceneCellGroup.h"

#include <cstring>

namespace cdc {

SceneCellGroup::SceneCellGroup()
    : m_cells(nullptr)
    , m_cellCount(0)
    , m_groupFlags(0)
{
    std::memset(m_name, 0, sizeof(m_name));
    std::memset(m_pad64, 0, sizeof(m_pad64));
}

SceneCell* SceneCellGroup::GetCell(uint32_t index) const
{
    if (!m_cells || index >= m_cellCount) {
        return nullptr;
    }
    return m_cells[index];
}

void SceneCellGroup::SetName(const char* name)
{
    if (!name) {
        m_name[0] = '\0';
        return;
    }
    std::strncpy(m_name, name, sizeof(m_name) - 1);
    m_name[sizeof(m_name) - 1] = '\0';
}

} // namespace cdc
