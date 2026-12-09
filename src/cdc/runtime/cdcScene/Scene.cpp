#include "cdc/runtime/cdcScene/Scene.h"

#include "cdc/runtime/cdcScene/SceneManager.h"

#include <cstring>

namespace cdc {

RenderViewport::RenderViewport()
{
    std::memset(this, 0, sizeof(*this));
    m_cViewToWorld.col0.x = 1.0f;
    m_cViewToWorld.col1.y = 1.0f;
    m_cViewToWorld.col2.z = 1.0f;
    m_cViewToWorld.col3.w = 1.0f;
    m_preLitModulate.x = 1.0f;
    m_preLitModulate.y = 1.0f;
    m_preLitModulate.z = 1.0f;
    m_preLitModulate.w = 1.0f;
}

// ---------------------------------------------------------------------------
// CullingFrustum / CullingPolytope / Intersects helpers (Scene.obj)
// ---------------------------------------------------------------------------

void CullingFrustum::SetFromViewport(const RenderViewport& viewport)
{
    m_eye = viewport.m_cViewToWorld.col3;
    m_perspective = (viewport.m_vFOV > 0.0f);
    m_planes.size = 0;
    m_vertices.size = 0;
}

void CullingFrustum::SetFromPortal(
    const Vector& eye,
    const Vector& negNormal,
    float nearDist,
    float farDist,
    const Vector* pVerts,
    uint32_t numVerts)
{
    (void)negNormal;
    (void)nearDist;
    (void)farDist;
    m_eye = eye;
    m_perspective = true;
    m_planes.size = 0;
    m_vertices.size = 0;
    for (uint32_t i = 0; i < numVerts; ++i) {
        m_vertices.push_back(pVerts[i]);
    }
}

void CullingPolytope::CreateShadowHull(
    const CullingFrustum& frustum,
    const Vector& pointOrDir,
    bool isPerspective)
{
    (void)isPerspective;
    m_vertices.size = 0;
    m_planeNormals.size = 0;
    m_planeBounds.size = 0;
    m_edges.size = 0;
    for (uint32_t i = 0; i < frustum.m_vertices.size; ++i) {
        m_vertices.push_back(frustum.m_vertices[i]);
    }
    m_vertices.push_back(pointOrDir);
}

// 0x00ed03d0 (PDB: 0x00ed2d00)
bool Intersects(const CullingMultiVolume& vol, const CullingSphere& sphere)
{
    switch (vol.GetType()) {
    case CullingMultiVolume::kSphere: {
        const CullingSphere& a = vol.AsSphere();
        const float dx = a.m_origin.x - sphere.m_origin.x;
        const float dy = a.m_origin.y - sphere.m_origin.y;
        const float dz = a.m_origin.z - sphere.m_origin.z;
        const float rSum = a.m_radius + sphere.m_radius;
        return (dx * dx + dy * dy + dz * dz) <= (rSum * rSum);
    }
    case CullingMultiVolume::kBox: {
        CullingMultiVolume sphereVol;
        sphereVol.SetSphere(sphere.m_radius, sphere.m_origin);
        return Intersects(sphereVol, vol.AsBox());
    }
    case CullingMultiVolume::kNothing:
        return false;
    default:
        return true;
    }
}

// 0x00ed0470 (PDB: 0x00ed2da0)
bool Intersects(const CullingMultiVolume& vol, const CullingCone& cone)
{
    (void)cone;
    if (vol.GetType() == CullingMultiVolume::kNothing) {
        return false;
    }
    return true;
}

// 0x00ed04d0 (PDB: 0x00ed2e00)
bool Intersects(const CullingMultiVolume& vol, const CullingCapsule& capsule)
{
    (void)capsule;
    if (vol.GetType() == CullingMultiVolume::kNothing) {
        return false;
    }
    return true;
}

// 0x00ed0530 (PDB: 0x00ed2e60)
bool Intersects(const CullingMultiVolume& vol, const CullingFrustum& frustum)
{
    switch (vol.GetType()) {
    case CullingMultiVolume::kSphere: {
        const CullingSphere& s = vol.AsSphere();
        for (uint32_t i = 0; i < frustum.m_planes.size; ++i) {
            const CullingPlane& p = frustum.m_planes[i];
            if (Dot3(p.m_normal, s.m_origin) - p.m_distance > s.m_radius) {
                return false;
            }
        }
        return true;
    }
    case CullingMultiVolume::kNothing:
        return false;
    default:
        return true;
    }
}

// 0x00ed05b0 (PDB: 0x00ed2ee0)
bool Intersects(const CullingMultiVolume& vol, const CullingPolytope& polytope)
{
    switch (vol.GetType()) {
    case CullingMultiVolume::kSphere: {
        const CullingSphere& s = vol.AsSphere();
        for (uint32_t i = 0; i < polytope.m_planeNormals.size && i < polytope.m_planeBounds.size; ++i) {
            const float d = Dot3(polytope.m_planeNormals[i], s.m_origin);
            if (d + s.m_radius < polytope.m_planeBounds[i].first ||
                d - s.m_radius > polytope.m_planeBounds[i].second) {
                return false;
            }
        }
        return true;
    }
    case CullingMultiVolume::kNothing:
        return false;
    default:
        return true;
    }
}

// 0x00ed0610 (PDB: 0x00ed2f40)
bool Intersects(const CullingMultiVolume& a, const CullingMultiVolume& b)
{
    switch (b.GetType()) {
    case CullingMultiVolume::kSphere:
        return Intersects(a, b.AsSphere());
    case CullingMultiVolume::kCone:
        return Intersects(a, b.AsCone());
    case CullingMultiVolume::kCapsule:
        return Intersects(a, b.AsCapsule());
    case CullingMultiVolume::kBox:
        return Intersects(a, b.AsBox());
    case CullingMultiVolume::kFrustum:
        return Intersects(a, b.AsFrustum());
    case CullingMultiVolume::kPolytope:
        return Intersects(a, b.AsPolytope());
    case CullingMultiVolume::kNothing:
        return false;
    case CullingMultiVolume::kEverything:
        return a.GetType() != CullingMultiVolume::kNothing;
    default:
        return true;
    }
}

// ---------------------------------------------------------------------------
// cdc::Scene implementation (0x00ed03b0..0x00ed1728)
// ---------------------------------------------------------------------------

// 0x00ed0bb0 (PDB: 0x00ed34e0 / ??0Scene@cdc@@QAE@PAVIRenderDevice@1@@Z)
Scene::Scene(IRenderDevice* pRenderDevice)
    : IScene()
    , m_pRenderDevice(pRenderDevice)
    , m_bspProcessing(true)
    , m_pad09{0, 0, 0}
    , m_cellGroups()
    , m_hasDefaultCellGroup(true)
    , m_pad19{0, 0, 0}
    , m_pTerrainCallback(nullptr)
    , m_cameraCell(nullptr)
    , m_entities()
    , m_lights()
    , m_pad3c(0)
    , m_viewport()
    , m_viewFrustum()
    , m_globalLightMask(0xffffffffu)
    , m_currentFrame(1)
    , m_uniqueValue(0)
    , m_pUserData()
    , m_pad6544{0, 0, 0}
{
    SceneCellGroup* pDefaultGroup = new SceneCellGroup(this, nullptr);
    m_cellGroups.push_back(pDefaultGroup);

    for (uint32_t i = 0; i < 64; ++i) {
        m_frustumBuffer[i].Reserve(32, 64);
    }
    for (uint32_t i = 0; i < 64; ++i) {
        m_dynLightBuffer[i].shadowVolume.Reserve(32, 64, 64);
    }
    for (uint32_t i = 0; i < 64; ++i) {
        m_staticLightBuffer[i].shadowVolume.Reserve(32, 64, 64);
    }
}

// 0x00ed08a0 (PDB: 0x00ed31d0 / ??1Scene@cdc@@UAE@XZ)
Scene::~Scene()
{
    while (m_entities.size != 0) {
        delete m_entities[0];
    }
    if (m_hasDefaultCellGroup) {
        m_cellGroups[0]->Release();
    }
    ScenePrivate::RemoveScene(this);
    m_pUserData = nullptr;
}

// 0x00ed03b0 (PDB: 0x00ed2ce0 / ?Release@Scene@cdc@@UAEXXZ)
void Scene::Release()
{
    delete this;
}

// 0x00ed03c0 (PDB: 0x00ed2cf0 / ?SetCameraCell@Scene@cdc@@UAEXPAVISceneCell@2@@Z)
void Scene::SetCameraCell(ISceneCell* pCell)
{
    m_cameraCell = static_cast<SceneCell*>(pCell);
}

// 0x00ed06a0 (PDB: 0x00ed2fd0 / ?GetCellGroup@Scene@cdc@@UBEPAVISceneCellGroup@2@I@Z)
ISceneCellGroup* Scene::GetCellGroup(uint32_t index) const
{
    return m_cellGroups[index];
}

// 0x00ed06b0 (PDB: 0x00ed2fe0 / ?UpdateAllEntities@Scene@cdc@@UAEXXZ)
void Scene::UpdateAllEntities()
{
    for (SceneEntity** it = m_entities.begin(); it != m_entities.end(); ++it) {
        (*it)->Update();
    }
}

// 0x00ed06e0 (PDB: 0x00ed3010 / ?Translate@Scene@cdc@@UAEXABVVector@2@@Z)
void Scene::Translate(const Vector& delta)
{
    for (SceneCellGroup** it = m_cellGroups.begin(); it != m_cellGroups.end(); ++it) {
        (*it)->Translate(delta);
    }
    for (SceneEntity** it = m_entities.begin(); it != m_entities.end(); ++it) {
        (*it)->Translate(delta);
    }
}

// 0x00ed0740 (PDB: 0x00ed3070 / ?UpdateEntity@Scene@cdc@@QAEXPAVSceneEntity@2@@Z)
void Scene::UpdateEntity(SceneEntity* pEntity)
{
    for (SceneCellGroup** it = m_cellGroups.begin(); it != m_cellGroups.end(); ++it) {
        SceneCellGroup* pGroup = *it;
        if (Intersects(pEntity->m_drawableVolume, pGroup->GetVolume())) {
            pGroup->ProcessEntity(pEntity);
        }
    }
}

// 0x00ed07a0 (PDB: 0x00ed30d0 / ?UpdateLight@Scene@cdc@@QAEXPAVSceneLight@2@@Z)
void Scene::UpdateLight(SceneLight* pLight)
{
    for (SceneCellGroup** it = m_cellGroups.begin(); it != m_cellGroups.end(); ++it) {
        SceneCellGroup* pGroup = *it;
        if (Intersects(pLight->m_volume, pGroup->GetVolume())) {
            const Vector lightPos = pLight->GetMatrix().col3;
            SceneCell* pOriginCell = pGroup->GetCellFromPoint(lightPos);
            if (pOriginCell != nullptr) {
                pLight->m_pCellContainingOrigin = pOriginCell;
                pGroup->ProcessLight(pLight);
            }
        }
    }
}

// 0x00ed0a40 (PDB: 0x00ed3370 / ?SetTerrainCallback@Scene@cdc@@UAEXPAVISceneTerrainCallback@2@@Z)
void Scene::SetTerrainCallback(ISceneTerrainCallback* pCallback)
{
    m_pTerrainCallback = pCallback;
}

// 0x00ed0a50 (PDB: 0x00ed3380 / ?GetGlobalLightMask@Scene@cdc@@UBEIXZ)
uint32_t Scene::GetGlobalLightMask() const
{
    return m_globalLightMask;
}

// 0x00ed0a60 (PDB: 0x00ed3390 / ?SetGlobalLightMask@Scene@cdc@@UAEXI@Z)
void Scene::SetGlobalLightMask(uint32_t mask)
{
    m_globalLightMask = mask;
}

// 0x00ed0a70 (PDB: 0x00ed33a0 / ?SetBSPProcessingEnabled@Scene@cdc@@UAEX_N@Z)
void Scene::SetBSPProcessingEnabled(bool enabled)
{
    m_bspProcessing = enabled;
}

// 0x00ed0a80 (PDB: 0x00ed33b0 / ?IsBSPProcessingEnabled@Scene@cdc@@UBE_NXZ)
bool Scene::IsBSPProcessingEnabled() const
{
    return m_bspProcessing;
}

// 0x00ed0a90 (PDB: 0x00ed33c0 / ?SetUserData@Scene@cdc@@UAEXPAVRCObject@2@@Z)
void Scene::SetUserData(RCObject* pUserData)
{
    m_pUserData = pUserData;
}

// 0x00ed0ac0 (PDB: 0x00ed33f0 / ?GetUserData@Scene@cdc@@UBEPAVRCObject@2@XZ)
RCObject* Scene::GetUserData() const
{
    return m_pUserData.Get();
}

// 0x00ed0ad0 (PDB: 0x00ed3400 / ?FlushStaticLightData@Scene@cdc@@UAEXXZ)
void Scene::FlushStaticLightData()
{
    for (SceneEntity** it = m_entities.begin(); it != m_entities.end(); ++it) {
        (*it)->m_visibleStaticLights.size = 0;
    }

    for (SceneLight** it = m_lights.begin(); it != m_lights.end(); ++it) {
        SceneLight* pLight = *it;
        for (SceneCell** cit = pLight->m_cellsContainingLight.begin(); cit != pLight->m_cellsContainingLight.end(); ++cit) {
            (*cit)->FlushStaticLights();
        }
        pLight->m_cellsContainingLight.size = 0;
        pLight->m_visibleStaticEntities.size = 0;
    }

    for (SceneLight** it = m_lights.begin(); it != m_lights.end(); ++it) {
        SceneLight* pLight = *it;
        if (pLight->m_pCell != nullptr) {
            pLight->UpdateData(true);
        }
    }
}

// 0x00ed0e30 (PDB: 0x00ed3760 / ?Render@Scene@cdc@@UAEXABURenderViewport@2@@Z)
void Scene::Render(const RenderViewport& viewport)
{
    m_viewport = viewport;
    m_viewFrustum.SetFromViewport(m_viewport);

    const Vector cameraPos = m_viewport.m_cViewToWorld.col3;
    SceneCell* pCameraCell = nullptr;

    if (m_bspProcessing) {
        for (SceneCellGroup** it = m_cellGroups.begin(); it != m_cellGroups.end(); ++it) {
            SceneCellGroup* pGroup = *it;
            if (Intersects(pGroup->GetVolume(), cameraPos)) {
                pCameraCell = pGroup->GetCellFromPoint(viewport.m_cViewToWorld.col3);
            }
        }
    } else {
        pCameraCell = m_cameraCell;
    }

    if (pCameraCell == nullptr) {
        return;
    }

    Array<SceneEntity*> visibleEntities;
    Array<SceneCell*> visibleCells;
    Array<SceneLight*> visibleLights;
    pCameraCell->TraverseFromCamera(cameraPos, m_viewFrustum, visibleEntities, visibleCells, visibleLights);

    Array<SceneEntity*> litEntities;
    for (SceneLight** it = m_lights.begin(); it != m_lights.end(); ++it) {
        SceneLight* pLight = *it;
        if (!pLight->m_enabled) {
            continue;
        }
        if (!m_bspProcessing && pLight->m_pCell == nullptr) {
            continue;
        }
        const uint32_t activeMask = pLight->m_lightMask & m_globalLightMask;
        if (activeMask == 0) {
            continue;
        }

        litEntities.size = 0;
        if (pLight->m_moveState == ISceneEntity::kDynamic) {
            pLight->m_pCellContainingOrigin->ProcessDynamicLight(pLight, nullptr, activeMask, litEntities);
        } else {
            if (!pLight->m_lightApproved) {
                continue;
            }
            pLight->FindDynamicEntities(litEntities);
        }

        if (!pLight->m_lightApproved) {
            continue;
        }

        if (pLight->m_castsShadows) {
            pLight->CreateShadowVolume(m_viewFrustum);
        }

        for (SceneEntity** eit = litEntities.begin(); eit != litEntities.end(); ++eit) {
            SceneEntity* pEntity = *eit;
            if (pEntity->m_drawableVisible && (pEntity->m_drawableLightingMode & 0x60u) == 0x40u) {
                pEntity->m_visibleLights.push_back(pLight);
            }
            if (pLight->m_castsShadows && (pEntity->m_drawableLightingMode & 0x01u) != 0) {
                if (Intersects(pEntity->m_drawableVolume, pLight->m_shadowVolume)) {
                    IDrawable* pDrawable = pEntity->GetDrawable();
                    pDrawable->DrawShadow(pEntity->GetMatrix(), *pLight, true, true);
                }
            }
        }

        for (SceneEntity** eit = pLight->m_visibleStaticEntities.begin(); eit != pLight->m_visibleStaticEntities.end(); ++eit) {
            SceneEntity* pEntity = *eit;
            if (pLight->m_castsShadows &&
                (pEntity->m_drawableLightingMode & 0x01u) != 0 &&
                (pEntity->m_drawableLightMask & activeMask) != 0) {
                if (Intersects(pEntity->m_drawableVolume, pLight->m_shadowVolume)) {
                    IDrawable* pDrawable = pEntity->GetDrawable();
                    pDrawable->DrawShadow(pEntity->GetMatrix(), *pLight, true, true);
                }
            }
        }
    }

    for (SceneCell** cit = visibleCells.begin(); cit != visibleCells.end(); ++cit) {
        (*cit)->DrawTerrain(m_pRenderDevice, m_viewFrustum, m_pTerrainCallback);
    }

    IRenderLight* activeRenderLights[128];
    for (SceneEntity** eit = visibleEntities.begin(); eit != visibleEntities.end(); ++eit) {
        SceneEntity* pEntity = *eit;
        if (!pEntity->m_drawableVisible) {
            continue;
        }

        uint32_t lightCount = 0;
        for (SceneLight** lit = pEntity->m_visibleLights.begin(); lit != pEntity->m_visibleLights.end(); ++lit) {
            activeRenderLights[lightCount++] = (*lit)->GetRenderLight();
        }

        const uint32_t entityMask = pEntity->m_drawableLightMask & m_globalLightMask;
        for (SceneLight** lit = pEntity->m_visibleStaticLights.begin(); lit != pEntity->m_visibleStaticLights.end(); ++lit) {
            SceneLight* pLight = *lit;
            if (pLight->m_lightApproved && (pLight->m_lightMask & entityMask) != 0) {
                activeRenderLights[lightCount++] = pLight->GetRenderLight();
            }
        }

        m_pRenderDevice->ClearActiveLights();
        if (lightCount != 0) {
            m_pRenderDevice->SetActiveLights(activeRenderLights, lightCount);
        }

        IDrawable* pDrawable = pEntity->GetDrawable();
        pDrawable->Draw(pEntity->GetMatrix(), true);
    }

    ++m_currentFrame;
}

// 0x00ed1430 (PDB: 0x00ed3d60 / ?CreateCellGroup@Scene@cdc@@UAEPAVISceneCellGroup@2@PBUCellGroupData@2@@Z)
ISceneCellGroup* Scene::CreateCellGroup(const CellGroupData* pData)
{
    if (m_hasDefaultCellGroup) {
        m_cellGroups[0]->Release();
        m_hasDefaultCellGroup = false;
    }

    SceneCellGroup* pGroup = new SceneCellGroup(this, pData);
    m_cellGroups.push_back(pGroup);
    return pGroup;
}

// 0x00ed14b0 (PDB: 0x00ed3de0 / ?CreateEntity@Scene@cdc@@UAEPAVISceneEntity@2@XZ)
ISceneEntity* Scene::CreateEntity()
{
    SceneEntity* pEntity = new SceneEntity(this);
    pEntity->m_entityIndex = static_cast<int32_t>(m_entities.size);
    m_entities.push_back(pEntity);
    return pEntity;
}

// 0x00ed1510 / 0x00ed1710 (PDB: 0x00ed3e40 / 0x00ed4040)
ISceneLight* Scene::CreateLight(ILightResource* pResource)
{
    SceneLight* pLight = new SceneLight(this, pResource);
    pLight->m_entityIndex = static_cast<int32_t>(m_entities.size);
    m_entities.push_back(pLight);
    pLight->m_lightIndex = static_cast<int32_t>(m_lights.size);
    m_lights.push_back(pLight);
    return pLight;
}

// 0x00ed15b0 (PDB: 0x00ed3ee0 / ?RemoveCellGroup@Scene@cdc@@QAEXPAVSceneCellGroup@2@@Z)
void Scene::RemoveCellGroup(SceneCellGroup* pGroup)
{
    for (SceneCellGroup** it = m_cellGroups.begin(); it != m_cellGroups.end(); ++it) {
        if (*it == pGroup) {
            m_cellGroups.erase(it, it + 1);
            break;
        }
    }

    if (!m_hasDefaultCellGroup && m_cellGroups.size == 0) {
        SceneCellGroup* pDefaultGroup = new SceneCellGroup(this, nullptr);
        m_cellGroups.push_back(pDefaultGroup);
        m_hasDefaultCellGroup = true;
    }
}

// 0x00ed1680 (PDB: 0x00ed3fb0 / ?RemoveEntity@Scene@cdc@@QAEXPAVSceneEntity@2@@Z)
void Scene::RemoveEntity(SceneEntity* pEntity)
{
    const int32_t idx = pEntity->m_entityIndex;
    SceneEntity* pLast = m_entities[m_entities.size - 1];
    m_entities[static_cast<uint32_t>(idx)] = pLast;
    pLast->m_entityIndex = idx;
    m_entities.resize(m_entities.size - 1, nullptr);
}

// 0x00ed16c0 (PDB: 0x00ed3ff0 / ?RemoveLight@Scene@cdc@@QAEXPAVSceneLight@2@@Z)
void Scene::RemoveLight(SceneLight* pLight)
{
    const int32_t idx = pLight->m_lightIndex;
    SceneLight* pLast = m_lights[m_lights.size - 1];
    m_lights[static_cast<uint32_t>(idx)] = pLast;
    pLast->m_lightIndex = idx;
    m_lights.resize(m_lights.size - 1, nullptr);
}

} // namespace cdc
