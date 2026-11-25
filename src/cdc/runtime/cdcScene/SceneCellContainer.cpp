#include "cdc/runtime/cdcScene/SceneCellContainer.h"

#include <cstdlib>
#include <cstring>

namespace cdc {

SceneCellContainer::SceneCellContainer()
    : m_entities(nullptr)
    , m_entityCount(0)
    , m_entityCapacity(0)
    , m_flags(0)
    , m_userData(nullptr)
{
}

SceneCellContainer::~SceneCellContainer()
{
    std::free(m_entities);
    m_entities = nullptr;
    m_entityCount = 0;
    m_entityCapacity = 0;
}

void SceneCellContainer::AddEntity(SceneEntity* entity)
{
    if (!entity) {
        return;
    }
    if (m_entityCount >= m_entityCapacity) {
        uint32_t newCap = (m_entityCapacity == 0) ? 16u : (m_entityCapacity * 2u);
        SceneEntity** next = static_cast<SceneEntity**>(
            std::realloc(m_entities, sizeof(SceneEntity*) * newCap));
        if (!next) {
            return;
        }
        m_entities = next;
        m_entityCapacity = newCap;
    }
    m_entities[m_entityCount++] = entity;
}

void SceneCellContainer::RemoveEntity(SceneEntity* entity)
{
    if (!entity || !m_entities) {
        return;
    }
    for (uint32_t i = 0; i < m_entityCount; ++i) {
        if (m_entities[i] == entity) {
            m_entities[i] = m_entities[--m_entityCount];
            return;
        }
    }
}

SceneEntity* SceneCellContainer::GetEntity(uint32_t index) const
{
    if (!m_entities || index >= m_entityCount) {
        return nullptr;
    }
    return m_entities[index];
}

} // namespace cdc
