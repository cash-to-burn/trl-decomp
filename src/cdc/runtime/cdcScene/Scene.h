#ifndef CDC_SCENE_SCENE_H
#define CDC_SCENE_SCENE_H

#include "cdc/runtime/cdcScene/Entity.h"
#include "cdc/runtime/cdcScene/Light.h"
#include "cdc/runtime/cdcScene/SceneCell.h"
#include "cdc/runtime/cdcScene/SceneCellGroup.h"

namespace cdc {

class IScene {
public:
    virtual ~IScene() = default;
    virtual SceneEntity* CreateEntity() = 0;
    virtual SceneLight* CreateLight() = 0;
    virtual void Render(const Matrix& viewMatrix) = 0;
};
static_assert(sizeof(IScene) == 0x04, "cdc::IScene size mismatch");

// PDB TI: 0x1519 / size: 0x6540 (25920 bytes)
class Scene : public IScene {
public:
    Scene();
    ~Scene() override = default;

    SceneEntity* CreateEntity() override;
    SceneLight* CreateLight() override;
    void Render(const Matrix& viewMatrix) override;

private:
    uint32_t m_frameNumber;        // 0x0004
    uint32_t m_entityCount;        // 0x0008
    uint32_t m_lightCount;         // 0x000c
    uint8_t m_storage[0x6530];     // 0x0010..0x653f
};
static_assert(sizeof(Scene) == 0x6540, "cdc::Scene size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENE_H
