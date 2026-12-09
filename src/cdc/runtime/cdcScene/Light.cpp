#include "cdc/runtime/cdcScene/Light.h"

#include "cdc/runtime/cdcScene/Scene.h"
#include "cdc/runtime/cdcScene/SceneCell.h"

#include <cmath>

namespace cdc {

namespace {

inline Vector ScaleAddVec4(const Vector& base, const Vector& dir, float s)
{
    Vector r;
    r.x = base.x + dir.x * s;
    r.y = base.y + dir.y * s;
    r.z = base.z + dir.z * s;
    r.w = base.w + dir.w * s;
    return r;
}

inline Vector ScaleVec4(const Vector& v, float s)
{
    Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
}

// 4x4 affine matrix inverse used by Intersects(CullingBox, Vector) (0x00ecf600)
Matrix InvertAffineMatrix(const Matrix& m)
{
    const float a00 = m.col0.x, a01 = m.col1.x, a02 = m.col2.x;
    const float a10 = m.col0.y, a11 = m.col1.y, a12 = m.col2.y;
    const float a20 = m.col0.z, a21 = m.col1.z, a22 = m.col2.z;

    const float c00 = a11 * a22 - a12 * a21;
    const float c01 = a12 * a20 - a10 * a22;
    const float c02 = a10 * a21 - a11 * a20;
    const float det = a00 * c00 + a01 * c01 + a02 * c02;

    Matrix inv;
    const float invDet = (det != 0.0f) ? (1.0f / det) : 0.0f;

    inv.col0.x = c00 * invDet;
    inv.col1.x = (a02 * a21 - a01 * a22) * invDet;
    inv.col2.x = (a01 * a12 - a02 * a11) * invDet;
    inv.col0.y = c01 * invDet;
    inv.col1.y = (a00 * a22 - a02 * a20) * invDet;
    inv.col2.y = (a02 * a10 - a00 * a12) * invDet;
    inv.col0.z = c02 * invDet;
    inv.col1.z = (a01 * a20 - a00 * a21) * invDet;
    inv.col2.z = (a00 * a11 - a01 * a10) * invDet;
    inv.col0.w = 0.0f;
    inv.col1.w = 0.0f;
    inv.col2.w = 0.0f;

    const float tx = m.col3.x, ty = m.col3.y, tz = m.col3.z;
    inv.col3.x = -(inv.col0.x * tx + inv.col1.x * ty + inv.col2.x * tz);
    inv.col3.y = -(inv.col0.y * tx + inv.col1.y * ty + inv.col2.y * tz);
    inv.col3.z = -(inv.col0.z * tx + inv.col1.z * ty + inv.col2.z * tz);
    inv.col3.w = 1.0f;
    return inv;
}

inline Vector TransformPoint(const Matrix& m, const Vector& p)
{
    Vector r;
    r.x = m.col0.x * p.x + m.col1.x * p.y + m.col2.x * p.z + m.col3.x;
    r.y = m.col0.y * p.x + m.col1.y * p.y + m.col2.y * p.z + m.col3.y;
    r.z = m.col0.z * p.x + m.col1.z * p.y + m.col2.z * p.z + m.col3.z;
    r.w = 1.0f;
    return r;
}

bool IntersectsConePoint(const CullingCone& cone, const Vector& pt)
{
    const float dx = pt.x - cone.m_origin.x;
    const float dy = pt.y - cone.m_origin.y;
    const float dz = pt.z - cone.m_origin.z;
    const float h = dx * cone.m_dir.x + dy * cone.m_dir.y + dz * cone.m_dir.z;
    if (h < 0.0f || h > cone.m_height || cone.m_height <= 0.0f) {
        return false;
    }
    const float r = cone.m_radius * (h / cone.m_height);
    const float px = dx - cone.m_dir.x * h;
    const float py = dy - cone.m_dir.y * h;
    const float pz = dz - cone.m_dir.z * h;
    return (px * px + py * py + pz * pz) <= (r * r);
}

bool IntersectsCapsulePoint(const CullingCapsule& cap, const Vector& pt)
{
    const float dx = pt.x - cap.m_origin.x;
    const float dy = pt.y - cap.m_origin.y;
    const float dz = pt.z - cap.m_origin.z;
    float h = dx * cap.m_dir.x + dy * cap.m_dir.y + dz * cap.m_dir.z;
    if (h < 0.0f) h = 0.0f;
    if (h > cap.m_height) h = cap.m_height;
    const float px = dx - cap.m_dir.x * h;
    const float py = dy - cap.m_dir.y * h;
    const float pz = dz - cap.m_dir.z * h;
    return (px * px + py * py + pz * pz) <= (cap.m_radius * cap.m_radius);
}

bool IntersectsPolytopePoint(const CullingPolytope& poly, const Vector& pt)
{
    for (uint32_t i = 0; i < poly.m_planeNormals.size && i < poly.m_planeBounds.size; ++i) {
        const float d = Dot3(poly.m_planeNormals[i], pt);
        if (d < poly.m_planeBounds[i].first || d > poly.m_planeBounds[i].second) {
            return false;
        }
    }
    return true;
}

} // namespace

// 0x00ecf600 (PDB: 0x00ed1f10 / ?Intersects@cdc@@YA_NABVCullingBox@1@ABVVector@1@@Z)
bool Intersects(const CullingBox& box, const Vector& point)
{
    const Matrix inv = InvertAffineMatrix(box.m_trans);
    const Vector local = TransformPoint(inv, point);
    if (local.x <= box.m_mins.x || local.x > box.m_maxs.x) return false;
    if (local.y <= box.m_mins.y || local.y > box.m_maxs.y) return false;
    if (local.z <= box.m_mins.z || local.z > box.m_maxs.z) return false;
    return true;
}

// 0x00ecf6c0 (PDB: 0x00ed1fd0 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVVector@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const Vector& point)
{
    switch (vol.GetType()) {
    case CullingMultiVolume::kSphere:
        return Intersects(vol.AsSphere(), point);
    case CullingMultiVolume::kCone:
        return IntersectsConePoint(vol.AsCone(), point);
    case CullingMultiVolume::kCapsule:
        return IntersectsCapsulePoint(vol.AsCapsule(), point);
    case CullingMultiVolume::kBox:
        return Intersects(vol.AsBox(), point);
    case CullingMultiVolume::kFrustum:
        return Intersects(vol.AsFrustum(), point);
    case CullingMultiVolume::kPolytope:
        return IntersectsPolytopePoint(vol.AsPolytope(), point);
    case CullingMultiVolume::kNothing:
        return false;
    default:
        return true;
    }
}

// 0x00ecf4b0 (PDB: 0x00ed1da0 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingBox@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingBox& box)
{
    switch (vol.GetType()) {
    case CullingMultiVolume::kSphere: {
        const CullingSphere& s = vol.AsSphere();
        const Matrix inv = InvertAffineMatrix(box.m_trans);
        const Vector local = TransformPoint(inv, s.m_origin);
        float distSq = 0.0f;
        if (local.x < box.m_mins.x) { const float d = box.m_mins.x - local.x; distSq += d * d; }
        else if (local.x > box.m_maxs.x) { const float d = local.x - box.m_maxs.x; distSq += d * d; }
        if (local.y < box.m_mins.y) { const float d = box.m_mins.y - local.y; distSq += d * d; }
        else if (local.y > box.m_maxs.y) { const float d = local.y - box.m_maxs.y; distSq += d * d; }
        if (local.z < box.m_mins.z) { const float d = box.m_mins.z - local.z; distSq += d * d; }
        else if (local.z > box.m_maxs.z) { const float d = local.z - box.m_maxs.z; distSq += d * d; }
        return distSq <= (s.m_radius * s.m_radius);
    }
    case CullingMultiVolume::kNothing:
        return false;
    default:
        return true;
    }
}

// 0x00ecff70 (PDB: 0x00ed28a0 / ??0SceneLight@cdc@@QAE@PAVScene@1@PAVILightResource@1@@Z)
SceneLight::SceneLight(Scene* pScene, ILightResource* pResource)
    : SceneEntity(pScene)
    , ISceneLight()
    , m_lightIndex(-1)
    , m_pResource(pResource)
    , m_pRenderLight(nullptr)
    , m_lightMask(0xffffffffu)
    , m_range(1.0f)
    , m_cellsContainingLight()
    , m_dontTraverse(false)
    , m_pad155{0, 0, 0}
    , m_lightType(0)
    , m_radiusValue(0.0f)
    , m_castsShadows(false)
    , m_pad161{}
    , m_volume()
    , m_pCellContainingOrigin(nullptr)
    , m_lastLightFrameIndex(0xffffffffu)
    , m_shadowVolume()
    , m_lightCheckValue(0)
    , m_lightVisible(false)
    , m_lightApproved(false)
    , m_pad222{}
    , m_lastUniqueValue(0)
    , m_visibleStaticEntities()
    , m_pad23c(0)
{
    Vector pos;
    pos.x = 0.0f; pos.y = 0.0f; pos.z = 0.0f; pos.w = 0.0f;
    Vector dir;
    dir.x = 0.0f; dir.y = 0.0f; dir.z = -1.0f; dir.w = 0.0f;

    m_pRenderLight = m_pScene->GetRenderDevice()->CreateLight(m_pResource, pos, dir);

    const LightResourceData* pData = m_pResource->GetData();
    m_lightType = pData->m_type;
    m_range = pData->m_range;
    m_castsShadows = pData->m_castsShadows;

    if (m_lightType == 1) {
        m_radiusValue = std::tan(pData->m_outerAngle * 0.5f);
    } else if (m_lightType == 2) {
        m_radiusValue = pData->m_radius;
    }

    UpdateData(true);
}

// 0x00ecf7e0 (PDB: 0x00ed20f0 / ??1SceneLight@cdc@@UAE@XZ)
SceneLight::~SceneLight()
{
    for (SceneCell** it = m_cellsContainingLight.begin(); it != m_cellsContainingLight.end(); ++it) {
        (*it)->RemoveLight(this);
    }
    for (SceneEntity** it = m_visibleStaticEntities.begin(); it != m_visibleStaticEntities.end(); ++it) {
        (*it)->RemoveStaticLight(this);
    }
    m_pScene->RemoveLight(this);
    if (m_pRenderLight != nullptr) {
        m_pRenderLight->Release();
    }
}

// 0x00ecf2a0 (PDB: 0x00ed1b90 / ?SetOnlyAffectsCurrentCell@SceneLight@cdc@@UAEX_N@Z)
void SceneLight::SetOnlyAffectsCurrentCell(bool onlyCurrent)
{
    m_dontTraverse = onlyCurrent;
}

// 0x00ecf900 (PDB: 0x00ed2210 / ?SetLightMask@SceneLight@cdc@@UAEXI@Z)
void SceneLight::SetLightMask(uint32_t mask)
{
    m_lightMask = mask;
}

// 0x00ecf2b0 (PDB: 0x00ed1ba0 / ?PrepareLightForFrame@SceneLight@cdc@@QAEXXZ)
void SceneLight::PrepareLightForFrame()
{
    const uint32_t curFrame = m_pScene->GetCurrentFrame();
    if (m_lastLightFrameIndex != curFrame) {
        m_lastLightFrameIndex = curFrame;
        m_lightCheckValue = 0;
        m_lightVisible = false;
        m_lightApproved = false;
    }
}

// 0x00ecf540 (PDB: 0x00ed1e50 / ?CreateShadowVolume@SceneLight@cdc@@QAEXABVCullingFrustum@2@@Z)
void SceneLight::CreateShadowVolume(const CullingFrustum& frustum)
{
    if (m_lightType == 2) {
        float minProj = 0.0f;
        float maxProj = 0.0f;
        const Vector dir = m_matrix.col2;
        frustum.GetMinMaxAlongAxis(&minProj, &maxProj, dir);
        const float originProj = Dot3(dir, m_matrix.col3);
        const Vector offset = ScaleVec4(dir, originProj - minProj);
        m_shadowVolume.CreateShadowHull(frustum, offset, false);
    } else {
        m_shadowVolume.CreateShadowHull(frustum, m_matrix.col3, true);
    }
}

// 0x00ecf9f0 (PDB: 0x00ed2320 / ?FindDynamicEntities@SceneLight@cdc@@QAEXAAV?$Array@PAVSceneEntity@cdc@@@2@@Z)
void SceneLight::FindDynamicEntities(EntityPtrArray& outEntities)
{
    const uint32_t mask = m_pScene->GetGlobalLightMask() & m_lightMask;
    for (SceneCell** it = m_cellsContainingLight.begin(); it != m_cellsContainingLight.end(); ++it) {
        (*it)->FindDynamicEntities(this, mask, outEntities);
    }
}

// 0x00ecfa50 (PDB: 0x00ed2380 / ?Translate@SceneLight@cdc@@UAEXABVVector@2@@Z)
void SceneLight::Translate(const Vector& delta)
{
    SceneEntity::Translate(delta);
    m_volume.Translate(delta);
    m_pRenderLight->SetMatrix(m_matrix);
}

// 0x00ecfa80 (PDB: 0x00ed23b0 / ?RemoveLightCell@SceneLight@cdc@@QAEXPAVSceneCell@2@@Z)
void SceneLight::RemoveLightCell(SceneCell* pCell)
{
    for (uint32_t i = 0; i < m_cellsContainingLight.size; ++i) {
        if (m_cellsContainingLight[i] == pCell) {
            m_cellsContainingLight[i] = m_cellsContainingLight[m_cellsContainingLight.size - 1];
            if (m_cellsContainingLight.size > 0) {
                --m_cellsContainingLight.size;
            }
            return;
        }
    }
}

// 0x00ecfae0 (PDB: 0x00ed2410 / ?RemoveStaticEntity@SceneLight@cdc@@QAEXPAVSceneEntity@2@@Z)
void SceneLight::RemoveStaticEntity(SceneEntity* pEntity)
{
    for (SceneEntity** it = m_visibleStaticEntities.begin(); it != m_visibleStaticEntities.end(); ++it) {
        if (*it == pEntity) {
            *it = m_visibleStaticEntities[m_visibleStaticEntities.size - 1];
            if (m_visibleStaticEntities.size > 0) {
                --m_visibleStaticEntities.size;
            }
            return;
        }
    }
}

// 0x00ecfb40 (PDB: 0x00ed2470 / ?GenerateFrustumFromPortal@SceneLight@cdc@@QAE?AW4PortalVisibility@12@AAVCullingFrustum@2@ABVScenePortal@2@@Z)
SceneLight::PortalVisibility SceneLight::GenerateFrustumFromPortal(
    CullingFrustum& outFrustum,
    const ScenePortal& portal)
{
    if (!Intersects(m_volume, portal.m_bbox)) {
        return kPortalOutside;
    }

    uint32_t i = 0;
    for (; i < portal.m_numVertices; ++i) {
        if (Intersects(m_volume, portal.m_pVertices[i])) {
            break;
        }
    }
    if (i == portal.m_numVertices) {
        return kPortalNoVertexInside;
    }

    const Vector eye = m_matrix.col3;
    const Vector negNormal = ScaleVec4(portal.m_plane.m_normal, -1.0f);
    const float nearDist = Dot3(eye, portal.m_plane.m_normal) - portal.m_plane.m_distance;
    outFrustum.SetFromPortal(eye, negNormal, nearDist, m_range, portal.m_pVertices, portal.m_numVertices);
    return kPortalVisible;
}

// 0x00ecfc60 (PDB: 0x00ed2590 / ?SetMoveState@SceneLight@cdc@@UAEXW4MoveState@ISceneEntity@2@@Z)
void SceneLight::SetMoveState(MoveState state)
{
    const MoveState oldState = m_moveState;
    SceneEntity::SetMoveState(state);

    if (!m_enabled) {
        return;
    }

    const bool wasDynamic = (oldState == kDynamic);
    const bool isDynamic = (m_moveState == kDynamic);

    if (!wasDynamic && isDynamic) {
        for (SceneCell** it = m_cellsContainingLight.begin(); it != m_cellsContainingLight.end(); ++it) {
            (*it)->RemoveStaticLight(this);
        }
        for (SceneEntity** it = m_visibleStaticEntities.begin(); it != m_visibleStaticEntities.end(); ++it) {
            (*it)->RemoveStaticLight(this);
        }
        m_visibleStaticEntities.size = 0;
    } else if (wasDynamic && !isDynamic) {
        m_lastUniqueValue = m_pScene->NextUniqueValue();
        if (m_pCellContainingOrigin != nullptr) {
            m_pCellContainingOrigin->ProcessStaticLight(this, nullptr);
        }
    }
}

// 0x00ecfd60 (PDB: 0x00ed2690 / ?UpdateData@SceneLight@cdc@@QAEX_N@Z)
void SceneLight::UpdateData(bool cellChanged)
{
    if (!m_enabled) {
        return;
    }

    if (m_lightType == 0) {
        m_volume.SetSphere(m_range, m_matrix.col3);
    } else if (m_lightType == 1) {
        const Vector endPt = ScaleAddVec4(m_matrix.col3, m_matrix.col2, m_range);
        m_volume.SetCone(m_matrix.col3, endPt, m_radiusValue * m_range);
    } else if (m_lightType == 2) {
        const Vector endPt = ScaleAddVec4(m_matrix.col3, m_matrix.col2, m_range);
        m_volume.SetCapsule(m_matrix.col3, endPt, m_radiusValue);
    }

    m_lastUniqueValue = m_pScene->NextUniqueValue();

    if (m_pScene->IsBSPProcessingEnabled() || m_moveState != kDynamic || cellChanged) {
        for (SceneCell** it = m_cellsContainingLight.begin(); it != m_cellsContainingLight.end(); ++it) {
            (*it)->RemoveLight(this);
        }
        for (SceneEntity** it = m_visibleStaticEntities.begin(); it != m_visibleStaticEntities.end(); ++it) {
            (*it)->RemoveStaticLight(this);
        }
        m_cellsContainingLight.size = 0;
        m_visibleStaticEntities.size = 0;
    }

    if (m_pScene->IsBSPProcessingEnabled()) {
        m_pScene->UpdateLight(this);
    } else if (cellChanged && m_pCell != nullptr) {
        m_pCellContainingOrigin = m_pCell;
    }

    if (m_moveState != kDynamic && m_pCellContainingOrigin != nullptr) {
        m_pCellContainingOrigin->ProcessStaticLight(this, nullptr);
    }
}

// 0x00ed0190 (PDB: 0x00ed2ac0 / ?SetMatrix@SceneLight@cdc@@UAEXABVMatrix@2@@Z)
void SceneLight::SetMatrix(const Matrix& mat)
{
    SceneEntity::SetMatrix(mat);
    m_pRenderLight->SetMatrix(mat);
    UpdateData(false);
}

// 0x00ed01c0 (PDB: 0x00ed2af0 / ?SetEnabled@SceneLight@cdc@@UAEX_N@Z)
void SceneLight::SetEnabled(bool enabled)
{
    const bool wasEnabled = m_enabled;
    SceneEntity::SetEnabled(enabled);

    if (!wasEnabled && m_enabled) {
        UpdateData(true);
    } else if (wasEnabled && !m_enabled) {
        for (SceneCell** it = m_cellsContainingLight.begin(); it != m_cellsContainingLight.end(); ++it) {
            (*it)->RemoveLight(this);
        }
        for (SceneEntity** it = m_visibleStaticEntities.begin(); it != m_visibleStaticEntities.end(); ++it) {
            (*it)->RemoveStaticLight(this);
        }
        m_pCellContainingOrigin = nullptr;
        m_cellsContainingLight.size = 0;
        m_visibleStaticEntities.size = 0;
    }
}

// 0x00ed0280 (PDB: 0x00ed2bb0 / ?SetRange@SceneLight@cdc@@UAEXM@Z)
void SceneLight::SetRange(float range)
{
    m_range = range;
    m_pRenderLight->SetRange(range);
    UpdateData(false);
}

// 0x00ed02b0 (PDB: 0x00ed2be0 / ?SetCell@SceneLight@cdc@@UAEXPAVISceneCell@2@@Z)
void SceneLight::SetCell(ISceneCell* pCell)
{
    SceneCell* pSceneCell = static_cast<SceneCell*>(pCell);
    if (m_pCell != pSceneCell && !m_pScene->IsBSPProcessingEnabled()) {
        SceneEntity::SetCell(pCell);
        UpdateData(true);
    }
}

// 0x00ed02e0 (PDB: 0x00ed2c10 / ?GetCellsContainingLight@SceneLight@cdc@@UBEIAAV?$Array@PAVISceneCell@cdc@@@2@@Z)
uint32_t SceneLight::GetCellsContainingLight(Array<ISceneCell*>& outCells) const
{
    if (!m_enabled) {
        return 0;
    }
    outCells.reserve(outCells.size + m_cellsContainingLight.size);
    for (uint32_t i = 0; i < m_cellsContainingLight.size; ++i) {
        outCells.push_back(m_cellsContainingLight[i]);
    }
    return m_cellsContainingLight.size;
}

} // namespace cdc
