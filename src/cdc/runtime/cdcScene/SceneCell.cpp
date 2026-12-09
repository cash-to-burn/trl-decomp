#include "cdc/runtime/cdcScene/SceneCell.h"

#include "cdc/runtime/cdcScene/SceneCellGroup.h"

#include <cstring>

namespace cdc {

SceneCell::SceneCell()
    : ISceneCell()
    , SceneCellContainer(nullptr)
    , m_pCellGroup(nullptr)
    , m_cellID(0)
    , m_visFrame(0)
    , m_cellFlags(0)
{
    m_boundsMin.x = 0.0f; m_boundsMin.y = 0.0f; m_boundsMin.z = 0.0f; m_boundsMin.w = 1.0f;
    m_boundsMax.x = 0.0f; m_boundsMax.y = 0.0f; m_boundsMax.z = 0.0f; m_boundsMax.w = 1.0f;
    std::memset(m_pad48, 0, sizeof(m_pad48));
}

SceneCell::SceneCell(SceneCellGroup* pCellGroup)
    : ISceneCell()
    , SceneCellContainer(pCellGroup != nullptr ? pCellGroup->GetScenePtr() : nullptr)
    , m_pCellGroup(pCellGroup)
    , m_cellID(0)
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

void SceneCell::Translate(const Vector& delta) { (void)delta; }
void SceneCell::AddEntity(SceneEntity* pEntity) { (void)pEntity; }
void SceneCell::RemoveEntity(SceneEntity* pEntity) { (void)pEntity; }
void SceneCell::UpdateStaticLightingForEntity(SceneEntity* pEntity) { (void)pEntity; }
void SceneCell::AddLight(SceneLight* pLight) { (void)pLight; }
void SceneCell::RemoveLight(SceneLight* pLight) { (void)pLight; }
void SceneCell::RemoveStaticLight(SceneLight* pLight) { (void)pLight; }
void SceneCell::FlushStaticLights() {}
void SceneCell::ProcessStaticLight(SceneLight* pLight, const CullingFrustum* pFrustum)
{
    (void)pLight;
    (void)pFrustum;
}
void SceneCell::ProcessDynamicLight(
    SceneLight* pLight,
    const CullingFrustum* pFrustum,
    uint32_t lightMask,
    Array<SceneEntity*>& outEntities)
{
    (void)pLight;
    (void)pFrustum;
    (void)lightMask;
    (void)outEntities;
}
void SceneCell::FindDynamicEntities(
    SceneLight* pLight,
    uint32_t lightMask,
    Array<SceneEntity*>& outEntities)
{
    (void)pLight;
    (void)lightMask;
    (void)outEntities;
}
void SceneCell::TraverseFromCamera(
    const Vector& eye,
    const CullingFrustum& frustum,
    Array<SceneEntity*>& outEntities,
    Array<SceneCell*>& outCells,
    Array<SceneLight*>& outLights)
{
    (void)eye;
    (void)frustum;
    (void)outEntities;
    (void)outCells;
    (void)outLights;
}
void SceneCell::DrawTerrain(
    IRenderDevice* pRenderDevice,
    const CullingFrustum& frustum,
    ISceneTerrainCallback* pCallback)
{
    (void)pRenderDevice;
    (void)frustum;
    (void)pCallback;
}

} // namespace cdc
