#ifndef CDC_SCENE_SCENE_H
#define CDC_SCENE_SCENE_H

#include "cdc/runtime/cdcScene/Entity.h"
#include "cdc/runtime/cdcScene/Light.h"
#include "cdc/runtime/cdcScene/SceneCell.h"
#include "cdc/runtime/cdcScene/SceneCellGroup.h"

namespace cdc {

class IRenderDevice;

class IScene {
public:
    virtual ~IScene() = default;
    virtual SceneEntity* CreateEntity() = 0;
    virtual SceneLight* CreateLight() = 0;
    virtual void Render(const Matrix& viewMatrix) = 0;
};
static_assert(sizeof(IScene) == 0x04, "cdc::IScene size mismatch");

// PDB TI: 0xcce9 / size: 0x6550 (25936 bytes in PC retail)
// Full retail decompilation deferred to Batch 12B (Scene.obj).
class Scene : public IScene {
public:
    Scene();
    explicit Scene(IRenderDevice* pRenderDevice);
    ~Scene() override = default;

    SceneEntity* CreateEntity() override;
    SceneLight* CreateLight() override;
    void Render(const Matrix& viewMatrix) override;

    void RemoveCellGroup(SceneCellGroup* pGroup);

private:
    IRenderDevice* m_pRenderDevice; // 0x0004
    uint32_t m_entityCount;         // 0x0008
    uint32_t m_lightCount;          // 0x000c
    uint8_t m_storage[0x6540];      // 0x0010..0x654f
};
static_assert(sizeof(Scene) == 0x6550, "cdc::Scene size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENE_H
