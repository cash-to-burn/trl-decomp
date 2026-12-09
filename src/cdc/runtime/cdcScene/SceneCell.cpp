#include "cdc/runtime/cdcScene/SceneCell.h"

#include "cdc/runtime/cdcScene/Entity.h"
#include "cdc/runtime/cdcScene/IDrawable.h"
#include "cdc/runtime/cdcScene/Light.h"
#include "cdc/runtime/cdcScene/Scene.h"
#include "cdc/runtime/cdcScene/SceneCellGroup.h"

#include <cmath>
#include <cstring>

namespace cdc {

namespace {

inline Vector MakeVec(float x, float y, float z, float w = 0.0f)
{
    Vector v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

inline Vector Sub3(const Vector& a, const Vector& b)
{
    return MakeVec(a.x - b.x, a.y - b.y, a.z - b.z, 0.0f);
}

inline Vector Cross3(const Vector& a, const Vector& b)
{
    return MakeVec(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
        0.0f);
}

inline Matrix MakeTranslationMatrix(const Vector& t)
{
    Matrix m;
    m.col0 = MakeVec(1.0f, 0.0f, 0.0f, 0.0f);
    m.col1 = MakeVec(0.0f, 1.0f, 0.0f, 0.0f);
    m.col2 = MakeVec(0.0f, 0.0f, 1.0f, 0.0f);
    m.col3 = MakeVec(t.x, t.y, t.z, 1.0f);
    return m;
}

inline void SetBit64(uint32_t mask[2], uint32_t bit)
{
    if (bit < 64) {
        mask[bit >> 5] |= (1u << (bit & 31u));
    }
}

inline bool TestBit64(const uint32_t mask[2], uint32_t bit)
{
    if (bit >= 64) {
        return false;
    }
    return (mask[bit >> 5] & (1u << (bit & 31u))) != 0;
}

inline uint32_t SphereIntersectsAABB(const CullingSphere& sphere, const CullingAABB& aabb)
{
    const float dx = std::fabs(sphere.m_origin.x - aabb.m_center.x);
    const float dy = std::fabs(sphere.m_origin.y - aabb.m_center.y);
    const float dz = std::fabs(sphere.m_origin.z - aabb.m_center.z);

    const float cx = (dx > aabb.m_extents.x) ? (dx - aabb.m_extents.x) : 0.0f;
    const float cy = (dy > aabb.m_extents.y) ? (dy - aabb.m_extents.y) : 0.0f;
    const float cz = (dz > aabb.m_extents.z) ? (dz - aabb.m_extents.z) : 0.0f;
    const float minDistSq = cx * cx + cy * cy + cz * cz;
    const float rSq = sphere.m_radius * sphere.m_radius;
    if (minDistSq > rSq) {
        return 0;
    }

    const float fx = dx + aabb.m_extents.x;
    const float fy = dy + aabb.m_extents.y;
    const float fz = dz + aabb.m_extents.z;
    const float maxDistSq = fx * fx + fy * fy + fz * fz;
    return (maxDistSq <= rSq) ? 2u : 1u;
}

inline uint32_t BoxIntersectsAABB(const CullingBox& box, const CullingAABB& aabb)
{
    // Compute world-space AABB of the CullingBox corners and test against aabb.
    const Vector corners[8] = {
        MakeVec(box.m_mins.x, box.m_mins.y, box.m_mins.z, 1.0f),
        MakeVec(box.m_maxs.x, box.m_mins.y, box.m_mins.z, 1.0f),
        MakeVec(box.m_mins.x, box.m_maxs.y, box.m_mins.z, 1.0f),
        MakeVec(box.m_maxs.x, box.m_maxs.y, box.m_mins.z, 1.0f),
        MakeVec(box.m_mins.x, box.m_mins.y, box.m_maxs.z, 1.0f),
        MakeVec(box.m_maxs.x, box.m_mins.y, box.m_maxs.z, 1.0f),
        MakeVec(box.m_mins.x, box.m_maxs.y, box.m_maxs.z, 1.0f),
        MakeVec(box.m_maxs.x, box.m_maxs.y, box.m_maxs.z, 1.0f),
    };

    Vector bmin = MakeVec(1e30f, 1e30f, 1e30f, 0.0f);
    Vector bmax = MakeVec(-1e30f, -1e30f, -1e30f, 0.0f);
    for (int i = 0; i < 8; ++i) {
        const Vector& c = corners[i];
        const float wx = box.m_trans.col0.x * c.x + box.m_trans.col1.x * c.y + box.m_trans.col2.x * c.z + box.m_trans.col3.x;
        const float wy = box.m_trans.col0.y * c.x + box.m_trans.col1.y * c.y + box.m_trans.col2.y * c.z + box.m_trans.col3.y;
        const float wz = box.m_trans.col0.z * c.x + box.m_trans.col1.z * c.y + box.m_trans.col2.z * c.z + box.m_trans.col3.z;
        if (wx < bmin.x) bmin.x = wx;
        if (wy < bmin.y) bmin.y = wy;
        if (wz < bmin.z) bmin.z = wz;
        if (wx > bmax.x) bmax.x = wx;
        if (wy > bmax.y) bmax.y = wy;
        if (wz > bmax.z) bmax.z = wz;
    }

    const float aminX = aabb.m_center.x - aabb.m_extents.x;
    const float aminY = aabb.m_center.y - aabb.m_extents.y;
    const float aminZ = aabb.m_center.z - aabb.m_extents.z;
    const float amaxX = aabb.m_center.x + aabb.m_extents.x;
    const float amaxY = aabb.m_center.y + aabb.m_extents.y;
    const float amaxZ = aabb.m_center.z + aabb.m_extents.z;

    if (amaxX < bmin.x || aminX > bmax.x ||
        amaxY < bmin.y || aminY > bmax.y ||
        amaxZ < bmin.z || aminZ > bmax.z) {
        return 0;
    }

    if (aminX >= bmin.x && amaxX <= bmax.x &&
        aminY >= bmin.y && amaxY <= bmax.y &&
        aminZ >= bmin.z && amaxZ <= bmax.z) {
        return 2;
    }
    return 1;
}

} // namespace

// ---------------------------------------------------------------------------
// CullingVolume AABB / Frustum helpers
// ---------------------------------------------------------------------------

// 0x005fa510
uint32_t Intersects(const CullingFrustum& frustum, const CullingAABB& aabb)
{
    bool allInside = true;
    for (uint32_t i = 0; i < frustum.m_planes.size; ++i) {
        const CullingPlane& plane = frustum.m_planes[i];
        const float dist = Dot3(plane.m_normal, aabb.m_center) - plane.m_distance;
        const float radius =
            std::fabs(plane.m_normal.x) * aabb.m_extents.x +
            std::fabs(plane.m_normal.y) * aabb.m_extents.y +
            std::fabs(plane.m_normal.z) * aabb.m_extents.z;
        if (dist > radius) {
            return 0;
        }
        if (dist > -radius) {
            allInside = false;
        }
    }
    return allInside ? 2u : 1u;
}

// 0x005fb300
uint32_t Intersects(const CullingPolytope& polytope, const CullingAABB& aabb)
{
    bool allInside = true;
    const uint32_t count = (polytope.m_planeNormals.size < polytope.m_planeBounds.size)
        ? polytope.m_planeNormals.size
        : polytope.m_planeBounds.size;
    for (uint32_t i = 0; i < count; ++i) {
        const Vector& n = polytope.m_planeNormals[i];
        const float c = Dot3(n, aabb.m_center);
        const float r =
            std::fabs(n.x) * aabb.m_extents.x +
            std::fabs(n.y) * aabb.m_extents.y +
            std::fabs(n.z) * aabb.m_extents.z;
        const float minB = polytope.m_planeBounds[i].first;
        const float maxB = polytope.m_planeBounds[i].second;
        if (c - r > maxB || c + r < minB) {
            return 0;
        }
        if (c + r > maxB || c - r < minB) {
            allInside = false;
        }
    }
    return allInside ? 2u : 1u;
}

// 0x00ed1a20 (PDB: 0x00ed4350 / ?Intersects@cdc@@YA?AW4CullingResult@1@ABVCullingMultiVolume@1@ABVCullingAABB@1@@Z)
uint32_t Intersects(const CullingMultiVolume& vol, const CullingAABB& aabb)
{
    switch (vol.m_type) {
    case CullingMultiVolume::kSphere:
        return SphereIntersectsAABB(vol.AsSphere(), aabb);
    case CullingMultiVolume::kCone:
    case CullingMultiVolume::kPreparedCone: {
        const CullingCone& cone = vol.AsCone();
        CullingSphere boundSphere;
        boundSphere.m_origin.x = cone.m_origin.x + cone.m_dir.x * (cone.m_height * 0.5f);
        boundSphere.m_origin.y = cone.m_origin.y + cone.m_dir.y * (cone.m_height * 0.5f);
        boundSphere.m_origin.z = cone.m_origin.z + cone.m_dir.z * (cone.m_height * 0.5f);
        boundSphere.m_origin.w = 0.0f;
        const float halfH = cone.m_height * 0.5f;
        boundSphere.m_radius = std::sqrt(halfH * halfH + cone.m_radius * cone.m_radius);
        return SphereIntersectsAABB(boundSphere, aabb);
    }
    case CullingMultiVolume::kCapsule:
    case CullingMultiVolume::kPreparedCapsule: {
        const CullingCapsule& cap = vol.AsCapsule();
        CullingSphere boundSphere;
        boundSphere.m_origin.x = cap.m_origin.x + cap.m_dir.x * (cap.m_height * 0.5f);
        boundSphere.m_origin.y = cap.m_origin.y + cap.m_dir.y * (cap.m_height * 0.5f);
        boundSphere.m_origin.z = cap.m_origin.z + cap.m_dir.z * (cap.m_height * 0.5f);
        boundSphere.m_origin.w = 0.0f;
        boundSphere.m_radius = cap.m_height * 0.5f + cap.m_radius;
        return SphereIntersectsAABB(boundSphere, aabb);
    }
    case CullingMultiVolume::kBox:
        return BoxIntersectsAABB(vol.AsBox(), aabb);
    case CullingMultiVolume::kFrustum:
        return Intersects(vol.AsFrustum(), aabb);
    case CullingMultiVolume::kPolytope:
        return Intersects(vol.AsPolytope(), aabb);
    case CullingMultiVolume::kNothing:
        return 0;
    case CullingMultiVolume::kEverything:
        return 2;
    default:
        return 0;
    }
}

// 0x005fa0f0
bool Intersects(const CullingFrustum& a, const CullingFrustum& b)
{
    if (a.m_vertices.size == 0 || b.m_vertices.size == 0) {
        return true;
    }
    for (uint32_t i = 0; i < a.m_planes.size; ++i) {
        const CullingPlane& plane = a.m_planes[i];
        bool allOutside = true;
        for (uint32_t v = 0; v < b.m_vertices.size; ++v) {
            if (Dot3(plane.m_normal, b.m_vertices[v]) - plane.m_distance <= 0.0f) {
                allOutside = false;
                break;
            }
        }
        if (allOutside) {
            return false;
        }
    }
    for (uint32_t i = 0; i < b.m_planes.size; ++i) {
        const CullingPlane& plane = b.m_planes[i];
        bool allOutside = true;
        for (uint32_t v = 0; v < a.m_vertices.size; ++v) {
            if (Dot3(plane.m_normal, a.m_vertices[v]) - plane.m_distance <= 0.0f) {
                allOutside = false;
                break;
            }
        }
        if (allOutside) {
            return false;
        }
    }
    return true;
}

// 0x005fd3b0
bool CullingFrustum::ClipByPortal(
    const CullingFrustum& parentFrustum,
    const Vector* pVerts,
    uint32_t numVerts)
{
    if (pVerts == nullptr || numVerts < 3) {
        return false;
    }

    Array<Vector> polyA;
    Array<Vector> polyB;
    polyA.reserve(numVerts + 8);
    polyB.reserve(numVerts + 8);
    for (uint32_t i = 0; i < numVerts; ++i) {
        polyA.push_back(pVerts[i]);
    }

    for (uint32_t p = 0; p < parentFrustum.m_planes.size; ++p) {
        if (polyA.size < 3) {
            return false;
        }
        const CullingPlane& plane = parentFrustum.m_planes[p];
        polyB.size = 0;

        for (uint32_t i = 0; i < polyA.size; ++i) {
            const Vector& v0 = polyA[i];
            const Vector& v1 = polyA[(i + 1) % polyA.size];
            const float d0 = Dot3(plane.m_normal, v0) - plane.m_distance;
            const float d1 = Dot3(plane.m_normal, v1) - plane.m_distance;
            const bool in0 = (d0 <= 0.0f);
            const bool in1 = (d1 <= 0.0f);

            if (in0) {
                polyB.push_back(v0);
            }
            if (in0 != in1) {
                const float denom = d0 - d1;
                if (std::fabs(denom) > 1e-6f) {
                    const float t = d0 / denom;
                    Vector clipPt;
                    clipPt.x = v0.x + (v1.x - v0.x) * t;
                    clipPt.y = v0.y + (v1.y - v0.y) * t;
                    clipPt.z = v0.z + (v1.z - v0.z) * t;
                    clipPt.w = 0.0f;
                    polyB.push_back(clipPt);
                }
            }
        }

        polyA.size = 0;
        for (uint32_t i = 0; i < polyB.size; ++i) {
            polyA.push_back(polyB[i]);
        }
    }

    if (polyA.size < 3) {
        return false;
    }

    m_eye = parentFrustum.m_eye;
    m_perspective = parentFrustum.m_perspective;
    m_planes.size = 0;
    m_vertices.size = 0;

    const Vector e0 = Sub3(polyA[1], polyA[0]);
    const Vector e1 = Sub3(polyA[2], polyA[0]);
    Vector portalNormal = Cross3(e0, e1);
    const float nLen = std::sqrt(Dot3(portalNormal, portalNormal));
    if (nLen > 1e-6f) {
        const float inv = 1.0f / nLen;
        portalNormal.x *= inv;
        portalNormal.y *= inv;
        portalNormal.z *= inv;
    }

    // Ensure portal plane faces toward the eye (so eye is on the positive side, interior is negative)
    if (Dot3(portalNormal, Sub3(m_eye, polyA[0])) < 0.0f) {
        portalNormal.x = -portalNormal.x;
        portalNormal.y = -portalNormal.y;
        portalNormal.z = -portalNormal.z;
    }

    // Near portal plane
    CullingPlane nearPlane;
    nearPlane.m_normal = portalNormal;
    nearPlane.m_distance = Dot3(portalNormal, polyA[0]);
    nearPlane.m_pad14[0] = nearPlane.m_pad14[1] = nearPlane.m_pad14[2] = 0;
    m_planes.push_back(nearPlane);

    // Side planes from eye through each clipped portal edge
    for (uint32_t i = 0; i < polyA.size; ++i) {
        const Vector& v0 = polyA[i];
        const Vector& v1 = polyA[(i + 1) % polyA.size];
        const Vector a = Sub3(v0, m_eye);
        const Vector b = Sub3(v1, m_eye);
        Vector sideN = Cross3(a, b);
        const float sLen = std::sqrt(Dot3(sideN, sideN));
        if (sLen > 1e-6f) {
            const float inv = 1.0f / sLen;
            sideN.x *= inv;
            sideN.y *= inv;
            sideN.z *= inv;
            CullingPlane sp;
            sp.m_normal = sideN;
            sp.m_distance = Dot3(sideN, m_eye);
            sp.m_pad14[0] = sp.m_pad14[1] = sp.m_pad14[2] = 0;
            m_planes.push_back(sp);
        }
        m_vertices.push_back(v0);
    }

    // Preserve parent far plane if present
    if (parentFrustum.m_planes.size > 0) {
        m_planes.push_back(parentFrustum.m_planes[parentFrustum.m_planes.size - 1]);
    }
    return true;
}

// ---------------------------------------------------------------------------
// SceneDynamicPortal
// ---------------------------------------------------------------------------

// 0x00ed2810 (PDB: 0x00ed5140 / ??0SceneDynamicPortal@cdc@@QAE@PAVSceneCell@1@0PBVVector@1@I@Z)
SceneDynamicPortal::SceneDynamicPortal(
    SceneCell* pOwner,
    SceneCell* pToCell,
    const Vector* pVerts,
    uint32_t numVerts)
    : m_pad04{0, 0, 0}
    , m_enabled(pToCell != nullptr)
    , m_padb1{0, 0, 0}
    , m_pOwner(pOwner)
    , m_vertices()
    , m_padc4{0, 0, 0}
{
    std::memset(&m_portal, 0, sizeof(m_portal));
    m_portal.m_pToCell = pToCell;
    m_portal.m_traversing = false;

    m_vertices.reserve(numVerts);
    for (uint32_t i = 0; i < numVerts; ++i) {
        m_vertices.push_back(pVerts[i]);
    }
    m_portal.m_pVertices = m_vertices.data;
    m_portal.m_numVertices = m_vertices.size;

    if (numVerts >= 3) {
        const Vector e0 = Sub3(m_vertices[1], m_vertices[0]);
        const Vector e1 = Sub3(m_vertices[2], m_vertices[0]);
        Vector n = Cross3(e0, e1);
        const float len = std::sqrt(Dot3(n, n));
        if (len > 0.0f) {
            const float inv = 1.0f / len;
            n.x *= inv;
            n.y *= inv;
            n.z *= inv;
        }
        m_portal.m_plane.m_normal = n;
        m_portal.m_plane.m_distance = Dot3(n, m_vertices[0]);
    }

    if (numVerts > 0) {
        Vector mins = m_vertices[0];
        Vector maxs = m_vertices[0];
        for (uint32_t i = 1; i < numVerts; ++i) {
            const Vector& v = m_vertices[i];
            if (v.x < mins.x) mins.x = v.x;
            if (v.y < mins.y) mins.y = v.y;
            if (v.z < mins.z) mins.z = v.z;
            if (v.x > maxs.x) maxs.x = v.x;
            if (v.y > maxs.y) maxs.y = v.y;
            if (v.z > maxs.z) maxs.z = v.z;
        }
        m_portal.m_bbox.m_mins = mins;
        m_portal.m_bbox.m_maxs = maxs;
        m_portal.m_bbox.m_trans = MakeTranslationMatrix(MakeVec(0.0f, 0.0f, 0.0f, 0.0f));
    }
}

// 0x00ed29b0 (PDB: 0x00ed52e0 / ?Release@SceneDynamicPortal@cdc@@UAEXXZ)
void SceneDynamicPortal::Release()
{
    if (m_pOwner != nullptr) {
        m_pOwner->RemovePortal(this);
    }
    delete this;
}

// 0x00ed1730 (PDB: 0x00ed4060 / ?IsEnabled@SceneDynamicPortal@cdc@@UBE_NXZ)
bool SceneDynamicPortal::IsEnabled() const
{
    return m_enabled;
}

// 0x00ed1740 (PDB: 0x00ed4070 / ?SetEnabled@SceneDynamicPortal@cdc@@UAEX_N@Z)
void SceneDynamicPortal::SetEnabled(bool enabled)
{
    m_enabled = enabled;
}

// 0x00ed1760 (PDB: 0x00ed4090 / ?GetOwner@SceneDynamicPortal@cdc@@UBEPAVISceneCell@2@XZ)
ISceneCell* SceneDynamicPortal::GetOwner() const
{
    return m_pOwner;
}

// 0x00ed1770 (PDB: 0x00ed40a0 / ?GetToCell@SceneDynamicPortal@cdc@@UBEPAVISceneCell@2@XZ)
ISceneCell* SceneDynamicPortal::GetToCell() const
{
    return m_portal.m_pToCell;
}

// 0x00ed1780 (PDB: 0x00ed40b0 / ?SetToCell@SceneDynamicPortal@cdc@@UAEXPAVISceneCell@2@@Z)
void SceneDynamicPortal::SetToCell(ISceneCell* pToCell)
{
    m_portal.m_pToCell = static_cast<SceneCell*>(pToCell);
}

// ---------------------------------------------------------------------------
// SceneCell
// ---------------------------------------------------------------------------

// 0x00ed2d00 (PDB: 0x00ed5630 / ??0SceneCell@cdc@@QAE@PAVSceneCellGroup@1@@Z)
SceneCell::SceneCell(SceneCellGroup* pCellGroup)
    : ISceneCell()
    , SceneCellContainer(pCellGroup != nullptr ? static_cast<Scene*>(pCellGroup->GetScene()) : nullptr)
    , m_pCellGroup(pCellGroup)
    , m_pParentCell(nullptr)
    , m_pPortals(nullptr)
    , m_numPortals(0)
    , m_omniPortalsToCells(nullptr)
    , m_numOmniPortals(0)
    , m_dynamicPortals()
    , m_pCellData(nullptr)
    , m_ownsCellData(false)
    , m_pad41{0, 0, 0}
    , m_terrainGroups()
    , m_pUserData(nullptr)
    , m_pName("Cell")
    , m_lastProcessed(0xffffffffu)
    , m_lastVisible(0xffffffffu)
    , m_entities()
    , m_lights()
    , m_dynamicLights()
    , m_viewFrustums()
    , m_lightFrustums()
    , m_pLightForFrustums(nullptr)
    , m_visited(false)
    , m_padA1{0, 0, 0}
    , m_staticLights()
{
}

// 0x00ed3bb0 (PDB: 0x00ed64e0 / ??1SceneCell@cdc@@UAE@XZ)
SceneCell::~SceneCell()
{
    RemoveCellData();

    for (SceneEntity** it = m_entities.begin(); it != m_entities.end(); ++it) {
        (*it)->RemoveDrawableCell(this);
    }
    for (SceneLight** it = m_lights.begin(); it != m_lights.end(); ++it) {
        (*it)->RemoveLightCell(this);
    }

    while (m_dynamicPortals.size != 0) {
        m_dynamicPortals[0]->Release();
    }

    if (m_pScene != nullptr) {
        const uint32_t numGroups = m_pScene->GetNumCellGroups();
        for (uint32_t g = 0; g < numGroups; ++g) {
            ISceneCellGroup* pGroup = m_pScene->GetCellGroup(g);
            const uint32_t numCells = pGroup->GetNumCells();
            for (uint32_t c = 0; c < numCells; ++c) {
                SceneCell* pOther = static_cast<SceneCell*>(pGroup->GetCell(c));
                for (SceneDynamicPortal** pit = pOther->m_dynamicPortals.begin();
                     pit != pOther->m_dynamicPortals.end();
                     ++pit) {
                    if ((*pit)->m_portal.m_pToCell == this) {
                        (*pit)->SetToCell(nullptr);
                    }
                }
            }
        }
    }
}

// 0x00ed17a0 (PDB: 0x00ed40d0 / ?GetCellGroup@SceneCell@cdc@@UBEPAVISceneCellGroup@2@XZ)
ISceneCellGroup* SceneCell::GetCellGroup() const
{
    return m_pCellGroup;
}

// 0x00ed17b0 (PDB: 0x00ed40e0 / ?SetOwnsCellData@SceneCell@cdc@@UAEX_N@Z)
void SceneCell::SetOwnsCellData(bool ownsCellData)
{
    m_ownsCellData = ownsCellData;
}

// 0x00ed17c0 (PDB: 0x00ed40f0 / ?GetNumDynamicPortals@SceneCell@cdc@@UBEIXZ)
uint32_t SceneCell::GetNumDynamicPortals() const
{
    return m_dynamicPortals.size;
}

// 0x00ed17d0 (PDB: 0x00ed4100 / ?GetDynamicPortal@SceneCell@cdc@@UBEPAVIScenePortal@2@I@Z)
IScenePortal* SceneCell::GetDynamicPortal(uint32_t index) const
{
    return m_dynamicPortals[index];
}

// 0x00ed17e0 (PDB: 0x00ed4110 / ?SetUserData@SceneCell@cdc@@UAEXPAVRCObject@2@@Z)
void SceneCell::SetUserData(RCObject* pUserData)
{
    m_pUserData = pUserData;
}

// 0x00ed1810 (PDB: 0x00ed4140 / ?GetUserData@SceneCell@cdc@@UBEPAVRCObject@2@XZ)
RCObject* SceneCell::GetUserData() const
{
    return m_pUserData.Get();
}

// 0x0041e090 (PDB: 0x004209c0 / ?SetName@SceneCell@cdc@@UAEXPBD@Z)
void SceneCell::SetName(const char* pName)
{
    m_pName = pName;
}

// 0x0041e0a0 (PDB: 0x004209d0 / ?GetName@SceneCell@cdc@@UBEPBDXZ)
const char* SceneCell::GetName() const
{
    return m_pName;
}

// 0x00ed29d0 (PDB: 0x00ed5300 / ?CreateTerrainNodes@SceneCell@cdc@@AAEIIPBUTerrainOctreeNode@2@I@Z)
uint32_t SceneCell::CreateTerrainNodes(
    uint32_t groupIndex,
    const TerrainOctreeNode* pRawNodes,
    uint32_t rawNodeIndex)
{
    TerrainGroup& group = m_terrainGroups[groupIndex];
    const uint32_t myIndex = group.nodes.size;
    Node newNode;
    std::memset(&newNode, 0, sizeof(newNode));
    group.nodes.push_back(newNode);

    IRenderTerrain* pTerrain = m_pCellData->pTerrainData[groupIndex].pTerrain;
    Vector scale = MakeVec(1.0f, 1.0f, 1.0f, 0.0f);
    Vector offset = MakeVec(0.0f, 0.0f, 0.0f, 0.0f);
    pTerrain->GetScaleOffset(&scale, &offset);

    const TerrainOctreeNode& raw = pRawNodes[rawNodeIndex];
    const Vector mins = MakeVec(
        static_cast<float>(raw.minBounds[0]) * scale.x + offset.x,
        static_cast<float>(raw.minBounds[1]) * scale.y + offset.y,
        static_cast<float>(raw.minBounds[2]) * scale.z + offset.z,
        0.0f);
    const Vector maxs = MakeVec(
        static_cast<float>(raw.maxBounds[0]) * scale.x + offset.x,
        static_cast<float>(raw.maxBounds[1]) * scale.y + offset.y,
        static_cast<float>(raw.maxBounds[2]) * scale.z + offset.z,
        0.0f);

    group.nodes[myIndex].aabb.Set(mins, maxs);
    group.nodes[myIndex].pNode = const_cast<TerrainOctreeNode*>(&raw);
    group.nodes[myIndex].numChildren = raw.numChildren;
    group.nodes[myIndex].flags = raw.flags & 0x01u;
    group.nodes[myIndex].staticLightMask[0] = 0;
    group.nodes[myIndex].staticLightMask[1] = 0;

    uint32_t subCount = 1;
    for (uint32_t i = 0; i < raw.numChildren; ++i) {
        subCount += CreateTerrainNodes(groupIndex, pRawNodes, raw.firstChild + i);
    }
    group.nodes[myIndex].numSubNodes = static_cast<uint16_t>(subCount);
    return subCount;
}

// 0x00ed3ee0 (PDB: 0x00ed6810 / ?AddCellData@SceneCell@cdc@@UAEXPAUCellData@2@_N@Z)
void SceneCell::AddCellData(CellData* pCellData, bool ownsCellData)
{
    if (m_pCellData != nullptr) {
        RemoveCellData();
    }

    m_pCellData = pCellData;
    m_ownsCellData = ownsCellData;
    if (m_pCellData == nullptr) {
        return;
    }

    const CellDataHeader& hdr = m_pCellData->header;

    // Initialize child cells and BSP container
    if (hdr.numChildCells > 0 && m_pCellGroup != nullptr) {
        SceneCell** pChildPtrs = &m_pCellGroup->GetCells()[hdr.firstChildIndex];
        for (uint32_t i = 0; i < hdr.numChildCells; ++i) {
            pChildPtrs[i]->m_pParentCell = this;
        }
        SceneCellContainer::Init(
            pChildPtrs,
            hdr.numChildCells,
            m_pCellData->pBSPNodes,
            hdr.numBSPNodes);
    }

    // Build static portals
    m_numPortals = hdr.numPortals;
    if (m_numPortals > 0) {
        m_pPortals = new ScenePortal[m_numPortals];
        const Vector& groupTrans = m_pCellGroup->GetTranslation();

        for (uint32_t i = 0; i < m_numPortals; ++i) {
            const CellPortalData& src = m_pCellData->pPortals[i];
            ScenePortal& dst = m_pPortals[i];
            std::memset(&dst, 0, sizeof(dst));

            dst.m_pVertices = &m_pCellData->pPortalVerts[src.vertexIndexStart];
            dst.m_numVertices = src.numVertices;
            dst.m_plane = src.plane;
            dst.m_plane.m_distance += Dot3(dst.m_plane.m_normal, groupTrans);

            dst.m_bbox.m_mins = src.mins;
            dst.m_bbox.m_maxs = src.maxs;
            dst.m_bbox.m_trans = MakeTranslationMatrix(groupTrans);
            dst.m_traversing = false;

            const uint32_t relation = src.packedToCell >> 28;
            const uint32_t targetIdx = src.packedToCell & 0x0fffffffu;
            if (relation == 0) {
                dst.m_pToCell = m_pParentCell;
            } else if (relation == 1) {
                if (m_pParentCell != nullptr) {
                    dst.m_pToCell = m_pParentCell->m_pChildren[targetIdx];
                } else {
                    dst.m_pToCell = static_cast<SceneCell*>(m_pCellGroup->GetCell(targetIdx));
                }
            } else if (relation == 2) {
                dst.m_pToCell = m_pChildren[targetIdx];
            } else {
                dst.m_pToCell = nullptr;
            }
        }
    }

    // Build terrain groups and octree node tables
    m_terrainGroups.reserve(hdr.numTerrainGroups);
    for (uint32_t i = 0; i < hdr.numTerrainGroups; ++i) {
        TerrainGroup tg;
        m_terrainGroups.push_back(tg);
    }
    for (uint32_t i = 0; i < hdr.numTerrainGroups; ++i) {
        m_terrainGroups[i].nodes.size = 0;
        IRenderTerrain* pTerrain = m_pCellData->pTerrainData[i].pTerrain;
        if (pTerrain != nullptr) {
            const TerrainOctreeNode* pRawNodes =
                static_cast<const TerrainOctreeNode*>(pTerrain->GetNodes(nullptr));
            if (pRawNodes != nullptr) {
                CreateTerrainNodes(i, pRawNodes, 0);
            }
        }
    }
}

// 0x00ed3120 (PDB: 0x00ed5a50 / ?RemoveCellData@SceneCell@cdc@@UAEXXZ)
void SceneCell::RemoveCellData()
{
    if (m_pCellData == nullptr) {
        return;
    }

    for (uint32_t i = 0; i < m_numChildren; ++i) {
        if (m_pChildren[i] != nullptr) {
            m_pChildren[i]->m_pParentCell = nullptr;
        }
    }
    SceneCellContainer::Init(nullptr, 0, nullptr, 0);

    delete[] m_pPortals;
    m_pPortals = nullptr;
    m_numPortals = 0;

    delete[] m_omniPortalsToCells;
    m_omniPortalsToCells = nullptr;
    m_numOmniPortals = 0;

    m_terrainGroups.clear();

    if (m_ownsCellData) {
        delete m_pCellData;
    }
    m_pCellData = nullptr;
    m_ownsCellData = false;
}

// 0x00ed4480 (PDB: 0x00ed6db0 / ?CreateDynamicPortal@SceneCell@cdc@@UAEPAVIScenePortal@2@PAVISceneCell@2@PBVVector@2@I@Z)
IScenePortal* SceneCell::CreateDynamicPortal(
    ISceneCell* pToCell,
    const Vector* pVerts,
    uint32_t numVerts)
{
    SceneDynamicPortal* pPortal = new SceneDynamicPortal(
        this,
        static_cast<SceneCell*>(pToCell),
        pVerts,
        numVerts);
    m_dynamicPortals.push_back(pPortal);
    return pPortal;
}

// 0x00ed2c40 (PDB: 0x00ed5570 / ?RemovePortal@SceneCell@cdc@@QAEXPAVSceneDynamicPortal@2@@Z)
void SceneCell::RemovePortal(SceneDynamicPortal* pPortal)
{
    for (uint32_t i = 0; i < m_dynamicPortals.size; ++i) {
        if (m_dynamicPortals[i] == pPortal) {
            m_dynamicPortals[i] = m_dynamicPortals[m_dynamicPortals.size - 1];
            --m_dynamicPortals.size;
            return;
        }
    }
}

// 0x00ed2b90 (PDB: 0x00ed54c0 / ?Translate@SceneCell@cdc@@QAEXABVVector@2@@Z)
void SceneCell::Translate(const Vector& delta)
{
    for (uint32_t i = 0; i < m_numPortals; ++i) {
        ScenePortal& portal = m_pPortals[i];
        portal.m_plane.m_distance += Dot3(portal.m_plane.m_normal, delta);
        portal.m_bbox.Translate(delta);
    }

    for (uint32_t i = 0; i < m_dynamicPortals.size; ++i) {
        SceneDynamicPortal* pDyn = m_dynamicPortals[i];
        pDyn->m_portal.m_plane.m_distance += Dot3(pDyn->m_portal.m_plane.m_normal, delta);
        pDyn->m_portal.m_bbox.Translate(delta);
        for (uint32_t v = 0; v < pDyn->m_vertices.size; ++v) {
            pDyn->m_vertices[v].x += delta.x;
            pDyn->m_vertices[v].y += delta.y;
            pDyn->m_vertices[v].z += delta.z;
        }
    }

    for (uint32_t i = 0; i < m_staticLights.size; ++i) {
        Array<CullingFrustum>& frustums = m_staticLights[i].frustums;
        for (uint32_t f = 0; f < frustums.size; ++f) {
            frustums[f].Translate(delta);
        }
    }
}

// 0x00ed33e0 (PDB: 0x00ed5d10 / ?AddEntity@SceneCell@cdc@@QAEXPAVSceneEntity@2@@Z)
void SceneCell::AddEntity(SceneEntity* pEntity)
{
    for (uint32_t i = 0; i < m_entities.size; ++i) {
        if (m_entities[i] == pEntity) {
            return;
        }
    }
    m_entities.push_back(pEntity);
    if (pEntity->m_moveState == ISceneEntity::kStatic) {
        AddStaticEntity(pEntity);
    }
}

// 0x00ed3450 (PDB: 0x00ed5d80 / ?RemoveEntity@SceneCell@cdc@@QAEXPAVSceneEntity@2@@Z)
void SceneCell::RemoveEntity(SceneEntity* pEntity)
{
    for (uint32_t i = 0; i < m_entities.size; ++i) {
        if (m_entities[i] == pEntity) {
            m_entities[i] = m_entities[m_entities.size - 1];
            --m_entities.size;
            return;
        }
    }
}

// 0x00ed2ea0 (PDB: 0x00ed57d0 / ?AddStaticEntity@SceneCell@cdc@@QAEXPAVSceneEntity@2@@Z)
void SceneCell::AddStaticEntity(SceneEntity* pEntity)
{
    for (uint32_t i = 0; i < m_staticLights.size; ++i) {
        StaticLightFrustums& entry = m_staticLights[i];
        SceneLight* pLight = entry.pLight;
        if (!Intersects(pLight->m_volume, pEntity->m_drawableVolume)) {
            continue;
        }

        bool visible = (entry.frustums.size == 0);
        for (uint32_t f = 0; !visible && f < entry.frustums.size; ++f) {
            if (Intersects(pEntity->m_drawableVolume, entry.frustums[f])) {
                visible = true;
            }
        }

        if (visible) {
            bool alreadyInEntity = false;
            for (uint32_t k = 0; k < pEntity->m_visibleStaticLights.size; ++k) {
                if (pEntity->m_visibleStaticLights[k] == pLight) {
                    alreadyInEntity = true;
                    break;
                }
            }
            if (!alreadyInEntity) {
                pEntity->m_visibleStaticLights.push_back(pLight);
            }

            bool alreadyInLight = false;
            for (uint32_t k = 0; k < pLight->m_visibleStaticEntities.size; ++k) {
                if (pLight->m_visibleStaticEntities[k] == pEntity) {
                    alreadyInLight = true;
                    break;
                }
            }
            if (!alreadyInLight) {
                pLight->m_visibleStaticEntities.push_back(pEntity);
            }
        }
    }
}

// 0x00ed34c0 (PDB: 0x00ed5df0 / ?AddLight@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
void SceneCell::AddLight(SceneLight* pLight)
{
    for (uint32_t i = 0; i < m_lights.size; ++i) {
        if (m_lights[i] == pLight) {
            return;
        }
    }
    m_lights.push_back(pLight);
}

// 0x00ed3580 (PDB: 0x00ed5eb0 / ?RemoveLight@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
void SceneCell::RemoveLight(SceneLight* pLight)
{
    for (uint32_t i = 0; i < m_lights.size; ++i) {
        if (m_lights[i] == pLight) {
            m_lights[i] = m_lights[m_lights.size - 1];
            --m_lights.size;
            break;
        }
    }
    RemoveStaticLightFromTerrain(pLight);
}

// 0x00ed1b20 (PDB: 0x00ed4450 / ?AddStaticLightToTerrainNode@SceneCell@cdc@@AAE_NPAVSceneLight@2@IAAUNode@1@_N@Z)
bool SceneCell::AddStaticLightToTerrainNode(
    SceneLight* pLight,
    uint32_t lightIndex,
    Node& node,
    bool testBounds)
{
    if (testBounds) {
        CullingAABB worldAABB = node.aabb;
        const Vector& groupTrans = m_pCellGroup->GetTranslation();
        worldAABB.m_center.x += groupTrans.x;
        worldAABB.m_center.y += groupTrans.y;
        worldAABB.m_center.z += groupTrans.z;
        const uint32_t res = Intersects(pLight->m_volume, worldAABB);
        if (res == 0) {
            return false;
        }
        if (res == 2) {
            testBounds = false;
        }
    }

    SetBit64(node.staticLightMask, lightIndex);
    node.flags |= 0x02u;

    bool anyChildLit = false;
    Node* pChild = &node + 1;
    for (uint32_t i = 0; i < node.numChildren; ++i) {
        if (AddStaticLightToTerrainNode(pLight, lightIndex, *pChild, testBounds)) {
            anyChildLit = true;
        }
        pChild += pChild->numSubNodes;
    }

    if (anyChildLit) {
        node.flags |= 0x04u;
    }
    return true;
}

// 0x00ed2fe0 (PDB: 0x00ed5910 / ?AddStaticLightToTerrain@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
void SceneCell::AddStaticLightToTerrain(SceneLight* pLight)
{
    if (m_pCellData == nullptr) {
        return;
    }

    const uint32_t numGroups = m_pCellData->header.numTerrainGroups;
    for (uint32_t i = 0; i < numGroups; ++i) {
        if ((m_pCellData->pTerrainData[i].flags & 0x01u) != 0) {
            continue;
        }
        TerrainGroup& group = m_terrainGroups[i];
        if (group.nodes.size == 0) {
            continue;
        }

        CullingAABB rootAABB = group.nodes[0].aabb;
        const Vector& groupTrans = m_pCellGroup->GetTranslation();
        rootAABB.m_center.x += groupTrans.x;
        rootAABB.m_center.y += groupTrans.y;
        rootAABB.m_center.z += groupTrans.z;

        const uint32_t res = Intersects(pLight->m_volume, rootAABB);
        if (res == 0) {
            continue;
        }

        const uint32_t lightIndex = group.staticLights.size;
        group.staticLights.push_back(pLight);
        AddStaticLightToTerrainNode(pLight, lightIndex, group.nodes[0], res == 1u);
    }
}

// 0x00ed35f0 (PDB: 0x00ed5f20 / ?RemoveStaticLightFromTerrain@SceneCell@cdc@@QAEXPAVSceneLight@2@@Z)
void SceneCell::RemoveStaticLightFromTerrain(SceneLight* pLight)
{
    // Remove from m_staticLights
    for (uint32_t i = 0; i < m_staticLights.size; ++i) {
        if (m_staticLights[i].pLight == pLight) {
            if (i + 1 < m_staticLights.size) {
                m_staticLights[i].pLight = m_staticLights[m_staticLights.size - 1].pLight;
                m_staticLights[i].frustums.clear();
                Array<CullingFrustum>& src = m_staticLights[m_staticLights.size - 1].frustums;
                for (uint32_t f = 0; f < src.size; ++f) {
                    m_staticLights[i].frustums.push_back(src[f]);
                }
            }
            m_staticLights[m_staticLights.size - 1].frustums.clear();
            --m_staticLights.size;
            break;
        }
    }

    // Remove from each terrain group's staticLights and shift node bitmasks
    for (uint32_t g = 0; g < m_terrainGroups.size; ++g) {
        TerrainGroup& group = m_terrainGroups[g];
        for (uint32_t idx = 0; idx < group.staticLights.size; ++idx) {
            if (group.staticLights[idx] == pLight) {
                const uint32_t lastIdx = group.staticLights.size - 1;
                group.staticLights[idx] = group.staticLights[lastIdx];
                --group.staticLights.size;

                for (uint32_t n = 0; n < group.nodes.size; ++n) {
                    Node& node = group.nodes[n];
                    const bool lastSet = TestBit64(node.staticLightMask, lastIdx);
                    if (idx < 64) {
                        if (lastSet) {
                            node.staticLightMask[idx >> 5] |= (1u << (idx & 31u));
                        } else {
                            node.staticLightMask[idx >> 5] &= ~(1u << (idx & 31u));
                        }
                    }
                    if (lastIdx < 64) {
                        node.staticLightMask[lastIdx >> 5] &= ~(1u << (lastIdx & 31u));
                    }
                    if (node.staticLightMask[0] == 0 && node.staticLightMask[1] == 0) {
                        node.flags &= static_cast<uint8_t>(~0x02u);
                    }
                }
                break;
            }
        }
    }
}

// 0x00ed37a0 (PDB: 0x00ed60d0 / ?FlushStaticLightData@SceneCell@cdc@@QAEXXZ)
void SceneCell::FlushStaticLightData()
{
    for (uint32_t i = 0; i < m_staticLights.size; ++i) {
        m_staticLights[i].frustums.clear();
    }
    m_staticLights.size = 0;

    for (uint32_t g = 0; g < m_terrainGroups.size; ++g) {
        TerrainGroup& group = m_terrainGroups[g];
        group.staticLights.size = 0;
        for (uint32_t n = 0; n < group.nodes.size; ++n) {
            group.nodes[n].staticLightMask[0] = 0;
            group.nodes[n].staticLightMask[1] = 0;
            group.nodes[n].flags &= static_cast<uint8_t>(~0x06u);
        }
    }
}

// 0x00ed32d0 (PDB: 0x00ed5c00 / ?FindDynamicEntitiesForLight@SceneCell@cdc@@QAEXPAVSceneLight@2@IAAV?$Array@PAVSceneEntity@cdc@@@2@@Z)
void SceneCell::FindDynamicEntitiesForLight(
    SceneLight* pLight,
    uint32_t lightMask,
    Array<SceneEntity*>& outEntities)
{
    const uint64_t uniqueVal = m_pScene->NextUniqueValue();

    // Locate this static light's frustums in this cell
    Array<CullingFrustum>* pFrustums = nullptr;
    for (uint32_t i = 0; i < m_staticLights.size; ++i) {
        if (m_staticLights[i].pLight == pLight) {
            pFrustums = &m_staticLights[i].frustums;
            break;
        }
    }

    for (uint32_t i = 0; i < m_entities.size; ++i) {
        SceneEntity* pEntity = m_entities[i];
        if (pEntity->m_moveState != ISceneEntity::kDynamic) {
            continue;
        }
        if (pEntity->m_lastStaticLightValue == uniqueVal) {
            continue;
        }
        if ((pEntity->m_drawableLightMask & lightMask) == 0) {
            continue;
        }
        if (!Intersects(pLight->m_volume, pEntity->m_drawableVolume)) {
            continue;
        }

        bool inFrustum = (pFrustums == nullptr || pFrustums->size == 0);
        if (!inFrustum) {
            for (uint32_t f = 0; f < pFrustums->size; ++f) {
                if (Intersects(pEntity->m_drawableVolume, (*pFrustums)[f])) {
                    inFrustum = true;
                    break;
                }
            }
        }

        if (inFrustum) {
            pEntity->m_lastStaticLightValue = uniqueVal;
            outEntities.push_back(pEntity);
        }
    }
}

// 0x00ed45c0 (PDB: 0x00ed6ef0 / ?TraverseForView@SceneCell@cdc@@QAEXABVVector@2@ABVCullingFrustum@2@AAV?$Array@PAVSceneEntity@cdc@@@2@AAV?$Array@PAVSceneCell@cdc@@@2@AAV?$Array@PAVSceneLight@cdc@@@2@@Z)
void SceneCell::TraverseForView(
    const Vector& eye,
    const CullingFrustum& frustum,
    Array<SceneEntity*>& outEntities,
    Array<SceneCell*>& outCells,
    Array<SceneLight*>& outLights)
{
    m_visited = true;

    const uint32_t currentFrame = m_pScene->GetCurrentFrame();
    if (m_lastVisible != currentFrame) {
        m_lastVisible = currentFrame;
        m_viewFrustums.size = 0;
        m_dynamicLights.size = 0;
        outCells.push_back(this);

        // Approve static lights reaching this visible cell
        for (uint32_t i = 0; i < m_staticLights.size; ++i) {
            SceneLight* pLight = m_staticLights[i].pLight;
            if (!pLight->m_lightApproved && pLight->m_enabled) {
                pLight->m_lightApproved = true;
                outLights.push_back(pLight);
            }
        }
    }

    m_viewFrustums.push_back(frustum);

    // Collect visible entities in this cell
    for (uint32_t i = 0; i < m_entities.size; ++i) {
        SceneEntity* pEntity = m_entities[i];
        if (!pEntity->m_enabled) {
            continue;
        }
        if (pEntity->m_lastEntityFrameIndex == currentFrame && pEntity->m_drawableVisible) {
            continue;
        }
        if (Intersects(pEntity->m_drawableVolume, frustum)) {
            pEntity->PrepareEntityForFrame();
            pEntity->m_drawableVisible = true;
            outEntities.push_back(pEntity);
        }
    }

    // Traverse static + dynamic portals
    const uint32_t totalPortals = m_numPortals + m_dynamicPortals.size;
    for (uint32_t i = 0; i < totalPortals; ++i) {
        ScenePortal* pPortal = nullptr;
        if (i < m_numPortals) {
            pPortal = &m_pPortals[i];
        } else {
            SceneDynamicPortal* pDyn = m_dynamicPortals[i - m_numPortals];
            if (!pDyn->m_enabled || pDyn->m_portal.m_pToCell == nullptr) {
                continue;
            }
            pPortal = &pDyn->m_portal;
        }

        if (pPortal->m_pToCell == nullptr || pPortal->m_traversing) {
            continue;
        }
        if (pPortal->m_pToCell->m_visited) {
            continue;
        }

        // Portal plane facing check (0x00f02adc = 1e-4f)
        const float planeDist = Dot3(pPortal->m_plane.m_normal, eye) - pPortal->m_plane.m_distance;
        if (planeDist <= 0.0001f) {
            continue;
        }

        pPortal->m_traversing = true;
        CullingFrustum clippedFrustum;
        if (clippedFrustum.ClipByPortal(frustum, pPortal->m_pVertices, pPortal->m_numVertices)) {
            pPortal->m_pToCell->TraverseForView(eye, clippedFrustum, outEntities, outCells, outLights);
        }
        pPortal->m_traversing = false;
    }

    m_visited = false;
}

// 0x00ed5ac0 (PDB: 0x00ed83f0 / ?TraverseForLight@SceneCell@cdc@@QAEXPAVSceneLight@2@PBVCullingFrustum@2@IAAV?$Array@PAVSceneEntity@cdc@@@2@@Z)
void SceneCell::TraverseForLight(
    SceneLight* pLight,
    const CullingFrustum* pFrustum,
    uint32_t lightMask,
    Array<SceneEntity*>& outEntities)
{
    m_visited = true;

    const uint32_t currentFrame = m_pScene->GetCurrentFrame();
    if (m_lastVisible == currentFrame) {
        pLight->m_lightApproved = true;

        bool alreadyAdded = false;
        for (uint32_t i = 0; i < m_dynamicLights.size; ++i) {
            if (m_dynamicLights[i] == pLight) {
                alreadyAdded = true;
                break;
            }
        }
        if (!alreadyAdded) {
            m_dynamicLights.push_back(pLight);
        }
    }

    if (m_pLightForFrustums != pLight) {
        m_pLightForFrustums = pLight;
        m_lightFrustums.size = 0;
    }
    if (pFrustum != nullptr) {
        m_lightFrustums.push_back(*pFrustum);
    }

    // Collect lit entities in this cell
    for (uint32_t i = 0; i < m_entities.size; ++i) {
        SceneEntity* pEntity = m_entities[i];
        if (!pEntity->m_enabled) {
            continue;
        }
        if ((pEntity->m_drawableLightMask & lightMask) == 0) {
            continue;
        }
        if (!Intersects(pLight->m_volume, pEntity->m_drawableVolume)) {
            continue;
        }
        if (pFrustum != nullptr && !Intersects(pEntity->m_drawableVolume, *pFrustum)) {
            continue;
        }

        bool alreadyOut = false;
        for (uint32_t k = 0; k < outEntities.size; ++k) {
            if (outEntities[k] == pEntity) {
                alreadyOut = true;
                break;
            }
        }
        if (!alreadyOut) {
            outEntities.push_back(pEntity);
        }
    }

    if (!pLight->m_dontTraverse) {
        const Vector lightPos = pLight->GetMatrix().col3;
        const uint32_t totalPortals = m_numPortals + m_dynamicPortals.size;
        for (uint32_t i = 0; i < totalPortals; ++i) {
            ScenePortal* pPortal = nullptr;
            if (i < m_numPortals) {
                pPortal = &m_pPortals[i];
            } else {
                SceneDynamicPortal* pDyn = m_dynamicPortals[i - m_numPortals];
                if (!pDyn->m_enabled || pDyn->m_portal.m_pToCell == nullptr) {
                    continue;
                }
                pPortal = &pDyn->m_portal;
            }

            if (pPortal->m_pToCell == nullptr || pPortal->m_traversing) {
                continue;
            }
            const float planeDist = Dot3(pPortal->m_plane.m_normal, lightPos) - pPortal->m_plane.m_distance;
            if (planeDist <= 0.0f) {
                continue;
            }

            pPortal->m_traversing = true;
            if (!pLight->m_castsShadows) {
                if (!pPortal->m_pToCell->m_visited) {
                    pPortal->m_pToCell->TraverseForLight(pLight, nullptr, lightMask, outEntities);
                }
            } else if (pFrustum != nullptr) {
                CullingFrustum clipped;
                if (clipped.ClipByPortal(*pFrustum, pPortal->m_pVertices, pPortal->m_numVertices)) {
                    pPortal->m_pToCell->TraverseForLight(pLight, &clipped, lightMask, outEntities);
                }
            } else {
                CullingFrustum portalFrustum;
                const SceneLight::PortalVisibility res = pLight->GenerateFrustumFromPortal(portalFrustum, *pPortal);
                if (res == SceneLight::kPortalNoVertexInside) {
                    pPortal->m_pToCell->TraverseForLight(pLight, nullptr, lightMask, outEntities);
                } else if (res == SceneLight::kPortalVisible) {
                    pPortal->m_pToCell->TraverseForLight(pLight, &portalFrustum, lightMask, outEntities);
                }
            }
            pPortal->m_traversing = false;
        }
    }

    m_visited = false;
}

// 0x00ed5de0 (PDB: 0x00ed8710 / ?TraverseForStaticLight@SceneCell@cdc@@QAEXPAVSceneLight@2@PBVCullingFrustum@2@@Z)
void SceneCell::TraverseForStaticLight(SceneLight* pLight, const CullingFrustum* pFrustum)
{
    m_visited = true;

    // Register this cell on the light
    bool cellRegistered = false;
    for (uint32_t i = 0; i < pLight->m_cellsContainingLight.size; ++i) {
        if (pLight->m_cellsContainingLight[i] == this) {
            cellRegistered = true;
            break;
        }
    }
    if (!cellRegistered) {
        pLight->m_cellsContainingLight.push_back(this);
    }

    // Find or append entry in m_staticLights
    StaticLightFrustums* pEntry = nullptr;
    for (uint32_t i = 0; i < m_staticLights.size; ++i) {
        if (m_staticLights[i].pLight == pLight) {
            pEntry = &m_staticLights[i];
            break;
        }
    }
    if (pEntry == nullptr) {
        StaticLightFrustums fresh;
        fresh.pLight = pLight;
        m_staticLights.push_back(fresh);
        pEntry = &m_staticLights[m_staticLights.size - 1];
        AddStaticLightToTerrain(pLight);
    }
    if (pFrustum != nullptr) {
        pEntry->frustums.push_back(*pFrustum);
    }

    // Link static entities in this cell to this static light
    for (uint32_t i = 0; i < m_entities.size; ++i) {
        SceneEntity* pEntity = m_entities[i];
        if (pEntity->m_moveState != ISceneEntity::kStatic) {
            continue;
        }
        if (!Intersects(pLight->m_volume, pEntity->m_drawableVolume)) {
            continue;
        }
        if (pFrustum != nullptr && !Intersects(pEntity->m_drawableVolume, *pFrustum)) {
            continue;
        }

        bool inEntity = false;
        for (uint32_t k = 0; k < pEntity->m_visibleStaticLights.size; ++k) {
            if (pEntity->m_visibleStaticLights[k] == pLight) {
                inEntity = true;
                break;
            }
        }
        if (!inEntity) {
            pEntity->m_visibleStaticLights.push_back(pLight);
        }

        bool inLight = false;
        for (uint32_t k = 0; k < pLight->m_visibleStaticEntities.size; ++k) {
            if (pLight->m_visibleStaticEntities[k] == pEntity) {
                inLight = true;
                break;
            }
        }
        if (!inLight) {
            pLight->m_visibleStaticEntities.push_back(pEntity);
        }
    }

    if (!pLight->m_dontTraverse) {
        const Vector lightPos = pLight->GetMatrix().col3;
        const uint32_t totalPortals = m_numPortals + m_dynamicPortals.size;
        for (uint32_t i = 0; i < totalPortals; ++i) {
            ScenePortal* pPortal = nullptr;
            if (i < m_numPortals) {
                pPortal = &m_pPortals[i];
            } else {
                SceneDynamicPortal* pDyn = m_dynamicPortals[i - m_numPortals];
                if (!pDyn->m_enabled || pDyn->m_portal.m_pToCell == nullptr) {
                    continue;
                }
                pPortal = &pDyn->m_portal;
            }

            if (pPortal->m_pToCell == nullptr || pPortal->m_traversing) {
                continue;
            }

            const float planeDist = Dot3(pPortal->m_plane.m_normal, lightPos) - pPortal->m_plane.m_distance;
            if (planeDist <= 0.0f) {
                continue;
            }

            pPortal->m_traversing = true;
            if (!pLight->m_castsShadows) {
                if (!pPortal->m_pToCell->m_visited) {
                    pPortal->m_pToCell->TraverseForStaticLight(pLight, nullptr);
                }
            } else if (pFrustum != nullptr) {
                CullingFrustum clipped;
                if (clipped.ClipByPortal(*pFrustum, pPortal->m_pVertices, pPortal->m_numVertices)) {
                    pPortal->m_pToCell->TraverseForStaticLight(pLight, &clipped);
                }
            } else {
                CullingFrustum portalFrustum;
                const SceneLight::PortalVisibility res = pLight->GenerateFrustumFromPortal(portalFrustum, *pPortal);
                if (res == SceneLight::kPortalNoVertexInside) {
                    pPortal->m_pToCell->TraverseForStaticLight(pLight, nullptr);
                } else if (res == SceneLight::kPortalVisible) {
                    pPortal->m_pToCell->TraverseForStaticLight(pLight, &portalFrustum);
                }
            }
            pPortal->m_traversing = false;
        }
    }

    m_visited = false;
}

// 0x00ed1c10 (PDB: 0x00ed4540 / ?DrawNode@SceneCell@cdc@@AAEXUDynamicDrawNodeData@1@ABUNode@1@AAUStaticDrawNodeData@1@@Z)
void SceneCell::DrawNode(DynamicDrawNodeData dynData, const Node& node, StaticDrawNodeData& staticData)
{
    // Test node AABB against active view frustums if visibility is not yet determined
    if (!dynData.isVisible && dynData.numViewFrustums > 0) {
        CullingFrustum* nextFrustums[64];
        uint32_t nextCount = 0;
        for (uint32_t i = 0; i < dynData.numViewFrustums; ++i) {
            const uint32_t res = Intersects(*staticData.ppViewFrustums[i], node.aabb);
            if (res == 2u) {
                dynData.isVisible = true;
                nextCount = 0;
                break;
            }
            if (res == 1u) {
                nextFrustums[nextCount++] = staticData.ppViewFrustums[i];
            }
        }
        if (!dynData.isVisible && nextCount == 0 && dynData.shadowMask == 0 &&
            dynData.staticShadowMask[0] == 0 && dynData.staticShadowMask[1] == 0) {
            return;
        }
        dynData.numViewFrustums = nextCount;
        for (uint32_t i = 0; i < nextCount; ++i) {
            staticData.ppViewFrustums[i] = nextFrustums[i];
        }
    }

    // Refine dynamic light checks
    if (dynData.lightCheckMask != 0) {
        for (uint32_t i = 0; i < 64; ++i) {
            const uint64_t bit = 1ull << i;
            if ((dynData.lightCheckMask & bit) == 0) {
                continue;
            }
            const uint32_t res = Intersects(staticData.pLights[i].lightVolume, node.aabb);
            if (res == 0u) {
                dynData.lightMask &= ~bit;
                dynData.lightCheckMask &= ~bit;
            } else if (res == 2u) {
                dynData.lightCheckMask &= ~bit;
            }
        }
    }

    // Refine dynamic shadow checks
    uint32_t numShadowLights = 0;
    if (dynData.shadowCheckMask != 0) {
        for (uint32_t i = 0; i < 64; ++i) {
            const uint64_t bit = 1ull << i;
            if ((dynData.shadowCheckMask & bit) == 0) {
                continue;
            }
            const uint32_t res = Intersects(staticData.pLights[i].shadowVolume, node.aabb);
            if (res == 0u) {
                dynData.shadowMask &= ~bit;
                dynData.shadowCheckMask &= ~bit;
            } else if (res == 2u) {
                dynData.shadowCheckMask &= ~bit;
            }
        }
    }

    // Refine static shadow checks
    if (dynData.staticShadowCheckMask[0] != 0 || dynData.staticShadowCheckMask[1] != 0) {
        for (uint32_t i = 0; i < staticData.numStaticLights && i < 64; ++i) {
            if (!TestBit64(dynData.staticShadowCheckMask, i)) {
                continue;
            }
            const uint32_t res = Intersects(staticData.pStaticLights[i].shadowVolume, node.aabb);
            if (res == 0u) {
                dynData.staticShadowMask[i >> 5] &= ~(1u << (i & 31u));
                dynData.staticShadowCheckMask[i >> 5] &= ~(1u << (i & 31u));
            } else if (res == 2u) {
                dynData.staticShadowCheckMask[i >> 5] &= ~(1u << (i & 31u));
            }
        }
    }

    // Collect shadow-casting lights for this node
    if ((node.flags & 0x01u) != 0) {
        for (uint32_t i = 0; i < 64; ++i) {
            if ((dynData.shadowMask & (1ull << i)) != 0) {
                staticData.pLightBuffer[numShadowLights++] = staticData.pLights[i].pRenderLight;
            }
        }
        if ((node.flags & 0x02u) != 0) {
            for (uint32_t i = 0; i < staticData.numStaticLights && i < 64; ++i) {
                if (TestBit64(dynData.staticShadowMask, i) && TestBit64(node.staticLightMask, i)) {
                    staticData.pLightBuffer[numShadowLights++] = staticData.pStaticLights[i].pRenderLight;
                }
            }
        }

        if (numShadowLights != 0) {
            staticData.pTerrain->DrawNodeShadows(node.pNode, staticData.pLightBuffer, numShadowLights);
        }

        if (dynData.isVisible) {
            staticData.pRD->ClearActiveLights();

            if (dynData.lightMask != 0) {
                uint32_t count = 0;
                for (uint32_t i = 0; i < 64; ++i) {
                    if ((dynData.lightMask & (1ull << i)) != 0) {
                        staticData.pLightBuffer[count++] = staticData.pLights[i].pRenderLight;
                    }
                }
                staticData.pRD->SetActiveLights(staticData.pLightBuffer, count);
            }

            if ((node.flags & 0x02u) != 0) {
                uint32_t count = 0;
                for (uint32_t i = 0; i < staticData.numStaticLights && i < 64; ++i) {
                    if (staticData.pStaticLights[i].lightApproved && TestBit64(node.staticLightMask, i)) {
                        staticData.pLightBuffer[count++] = staticData.pStaticLights[i].pRenderLight;
                    }
                }
                staticData.pRD->SetActiveLights(staticData.pLightBuffer, count);
            }

            staticData.pTerrain->DrawNode(node.pNode);
        }
    }

    // Recurse into child octree nodes
    if (node.numChildren != 0) {
        const Node* pChild = &node + 1;
        for (uint32_t i = 0; i < node.numChildren; ++i) {
            DrawNode(dynData, *pChild, staticData);
            pChild += pChild->numSubNodes;
        }
    }
}

// 0x00ed4b40 (PDB: 0x00ed7470 / ?DrawCellData@SceneCell@cdc@@QAEXPAVIRenderDevice@2@ABVCullingFrustum@2@PAVISceneTerrainCallback@2@@Z)
void SceneCell::DrawCellData(
    IRenderDevice* pRenderDevice,
    const CullingFrustum& frustum,
    ISceneTerrainCallback* pCallback)
{
    if (m_pCellData == nullptr) {
        return;
    }

    const uint32_t numGroups = m_pCellData->header.numTerrainGroups;
    if (numGroups == 0) {
        return;
    }

    const Vector& groupTrans = m_pCellGroup->GetTranslation();
    const Vector negTrans = MakeVec(-groupTrans.x, -groupTrans.y, -groupTrans.z, 0.0f);

    // Prepare view frustums in cell-local space using Scene::m_frustumBuffer
    CullingFrustum* viewFrustumPtrs[64];
    uint32_t numViewFrustums = m_viewFrustums.size;
    if (numViewFrustums > 64) {
        numViewFrustums = 64;
    }
    if (numViewFrustums == 0) {
        m_pScene->m_frustumBuffer[0] = frustum;
        m_pScene->m_frustumBuffer[0].Translate(negTrans);
        viewFrustumPtrs[0] = &m_pScene->m_frustumBuffer[0];
        numViewFrustums = 1;
    } else {
        for (uint32_t i = 0; i < numViewFrustums; ++i) {
            m_pScene->m_frustumBuffer[i] = m_viewFrustums[i];
            m_pScene->m_frustumBuffer[i].Translate(negTrans);
            viewFrustumPtrs[i] = &m_pScene->m_frustumBuffer[i];
        }
    }

    // Prepare dynamic lights reaching this cell in Scene::m_dynLightBuffer
    uint32_t numDynLights = 0;
    uint64_t baseShadowMask = 0;
    const uint32_t globalMask = m_pScene->GetGlobalLightMask();
    if (globalMask != 0) {
        for (uint32_t i = 0; i < m_dynamicLights.size && numDynLights < 64; ++i) {
            SceneLight* pLight = m_dynamicLights[i];
            if (!pLight->m_lightApproved) {
                continue;
            }
            if ((pLight->m_lightMask & globalMask) == 0) {
                continue;
            }

            LightInfo& info = m_pScene->m_dynLightBuffer[numDynLights];
            info.lightApproved = true;
            info.castsShadows = pLight->m_castsShadows;
            info.pRenderLight = pLight->GetRenderLight();
            info.pLight = pLight;
            info.lightVolume = pLight->m_volume;
            info.lightVolume.Translate(negTrans);
            if (pLight->m_castsShadows) {
                info.shadowVolume = pLight->m_shadowVolume;
                info.shadowVolume.Translate(negTrans);
                baseShadowMask |= (1ull << numDynLights);
            }
            ++numDynLights;
        }
    }

    StaticDrawNodeData staticData;
    staticData.pRD = pRenderDevice;
    staticData.ppViewFrustums = viewFrustumPtrs;
    staticData.pLights = m_pScene->m_dynLightBuffer;
    staticData.pStaticLights = m_pScene->m_staticLightBuffer;

    for (uint32_t g = 0; g < numGroups; ++g) {
        const CellTerrainData& td = m_pCellData->pTerrainData[g];
        IRenderTerrain* pTerrain = td.pTerrain;
        if (pTerrain == nullptr) {
            continue;
        }

        TerrainGroup& group = m_terrainGroups[g];
        if (group.nodes.size == 0) {
            continue;
        }

        staticData.pTerrain = pTerrain;
        staticData.transform = MakeTranslationMatrix(groupTrans);

        if (pCallback != nullptr) {
            if (!pCallback->BeforeDrawTerrain(pTerrain, td.pUserData, &staticData.transform)) {
                continue;
            }
        }

        const uint32_t terrainMask = td.lightMask & globalMask;

        DynamicDrawNodeData dynData;
        std::memset(&dynData, 0, sizeof(dynData));
        dynData.isVisible = false;
        dynData.numViewFrustums = numViewFrustums;

        for (uint32_t i = 0; i < numDynLights; ++i) {
            if ((m_pScene->m_dynLightBuffer[i].pLight->m_lightMask & terrainMask) != 0) {
                dynData.lightMask |= (1ull << i);
                dynData.lightCheckMask |= (1ull << i);
                if ((baseShadowMask & (1ull << i)) != 0) {
                    dynData.shadowMask |= (1ull << i);
                    dynData.shadowCheckMask |= (1ull << i);
                }
            }
        }

        // Prepare static lights for this terrain group
        uint32_t numStatic = group.staticLights.size;
        if (numStatic > 64) {
            numStatic = 64;
        }
        staticData.numStaticLights = numStatic;
        for (uint32_t i = 0; i < numStatic; ++i) {
            SceneLight* pLight = group.staticLights[i];
            LightInfo& info = m_pScene->m_staticLightBuffer[i];
            const bool active = pLight->m_lightApproved && ((pLight->m_lightMask & terrainMask) != 0);
            info.lightApproved = active;
            info.castsShadows = active && pLight->m_castsShadows;
            info.pRenderLight = pLight->GetRenderLight();
            info.pLight = pLight;
            if (info.castsShadows) {
                info.shadowVolume = pLight->m_shadowVolume;
                info.shadowVolume.Translate(negTrans);
                SetBit64(dynData.staticShadowMask, i);
                SetBit64(dynData.staticShadowCheckMask, i);
            }
        }

        pTerrain->BeginDraw(staticData.transform);
        DrawNode(dynData, group.nodes[0], staticData);
        pTerrain->EndDraw();
    }
}

} // namespace cdc
