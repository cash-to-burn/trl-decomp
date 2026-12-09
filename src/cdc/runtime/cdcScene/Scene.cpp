#include "cdc/runtime/cdcScene/Scene.h"

#include <cstring>

namespace cdc {

Scene::Scene()
    : m_pRenderDevice(nullptr)
    , m_entityCount(0)
    , m_lightCount(0)
{
    std::memset(m_storage, 0, sizeof(m_storage));
}

Scene::Scene(IRenderDevice* pRenderDevice)
    : m_pRenderDevice(pRenderDevice)
    , m_entityCount(0)
    , m_lightCount(0)
{
    std::memset(m_storage, 0, sizeof(m_storage));
}

SceneEntity* Scene::CreateEntity()
{
    ++m_entityCount;
    return new SceneEntity(this);
}

SceneLight* Scene::CreateLight()
{
    ++m_lightCount;
    return new SceneLight(this);
}

void Scene::Render(const Matrix& viewMatrix)
{
    (void)viewMatrix;
}

void Scene::RemoveCellGroup(SceneCellGroup* pGroup)
{
    (void)pGroup;
}

} // namespace cdc
