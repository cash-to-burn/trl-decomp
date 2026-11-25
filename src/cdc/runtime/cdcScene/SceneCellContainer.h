#ifndef CDC_SCENE_SCENECELLCONTAINER_H
#define CDC_SCENE_SCENECELLCONTAINER_H

#include <cstddef>
#include <cstdint>

namespace cdc {

class SceneEntity;

// PDB TI: 0x1aed / size: 0x14 (20 bytes)
class SceneCellContainer {
public:
    SceneCellContainer();
    ~SceneCellContainer();

    void AddEntity(SceneEntity* entity);
    void RemoveEntity(SceneEntity* entity);
    uint32_t GetEntityCount() const { return m_entityCount; }
    SceneEntity* GetEntity(uint32_t index) const;

protected:
    SceneEntity** m_entities;  // 0x00
    uint32_t m_entityCount;    // 0x04
    uint32_t m_entityCapacity; // 0x08
    uint32_t m_flags;          // 0x0c
    void* m_userData;          // 0x10
};
static_assert(sizeof(SceneCellContainer) == 0x14, "cdc::SceneCellContainer size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENECELLCONTAINER_H
