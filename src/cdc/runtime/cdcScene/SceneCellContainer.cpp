#include "cdc/runtime/cdcScene/SceneCellContainer.h"

#include "cdc/runtime/cdcScene/Entity.h"
#include "cdc/runtime/cdcScene/Light.h"
#include "cdc/runtime/cdcScene/SceneCell.h"

#include <cmath>

namespace cdc {

namespace {

inline Vector ScaleVec3(const Vector& v, float s)
{
    Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
}

inline Vector AddVec4(const Vector& a, const Vector& b)
{
    Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
}

// Local CellReceiver for ProcessEntity (vtable at 0x00f0944c)
struct EntityCellReceiver final : public SceneCellContainer::CellReceiver {
    SceneCell** m_pChildren;  // 0x04
    SceneEntity* m_pEntity;   // 0x08

    // 0x00ed69f0 (PDB: 0x00ed9290)
    void ReceiveCell(uint32_t cellIndex) override
    {
        SceneCell* pCell = m_pChildren[cellIndex];
        if (pCell->ProcessEntity(m_pEntity)) {
            pCell->AddEntity(m_pEntity);
            m_pEntity->m_cellsContainingDrawable.push_back(pCell);
        }
    }
};

// Local CellReceiver for ProcessLight (vtable at 0x00f09440)
struct LightCellReceiver final : public SceneCellContainer::CellReceiver {
    SceneCell** m_pChildren;  // 0x04
    SceneLight* m_pLight;     // 0x08

    // 0x00ed6a60 (PDB: 0x00ed9300)
    void ReceiveCell(uint32_t cellIndex) override
    {
        SceneCell* pCell = m_pChildren[cellIndex];
        if (pCell->ProcessLight(m_pLight)) {
            pCell->AddLight(m_pLight);
            m_pLight->m_cellsContainingLight.push_back(pCell);
        }
    }
};

} // namespace

// 0x00ed6280 (PDB: 0x00ed8b20 / ??0SceneCellContainer@cdc@@QAE@PAVScene@1@@Z)
SceneCellContainer::SceneCellContainer(Scene* pScene)
    : m_pScene(pScene)
    , m_pChildren(nullptr)
    , m_numChildren(0)
    , m_bsp()
{
}

// 0x00ed62a0 (PDB: 0x00ed8b40 / ??1SceneCellContainer@cdc@@QAE@XZ)
SceneCellContainer::~SceneCellContainer() = default;

// 0x00ed62b0 (PDB: 0x00ed8b50 / ?Init@SceneCellContainer@cdc@@QAEXPAPAVSceneCell@2@IPAUNode@CookedBSP@2@I@Z)
void SceneCellContainer::Init(
    SceneCell** pChildren,
    uint32_t numChildren,
    CookedBSP::Node* pBSPNodes,
    uint32_t numBSPNodes)
{
    m_pChildren = pChildren;
    m_numChildren = numChildren;
    m_bsp.Init(numBSPNodes, pBSPNodes);
}

// 0x00ed62e0 (PDB: 0x00ed8b80 / ?Uninit@SceneCellContainer@cdc@@QAEXXZ)
void SceneCellContainer::Uninit()
{
    m_pChildren = nullptr;
    m_numChildren = 0;
    m_bsp.Init(0, nullptr);
}

// 0x00ed6300 (PDB: 0x00ed8ba0 / ?GetCellFromPoint@SceneCellContainer@cdc@@QAEPAVSceneCell@2@ABVVector@2@@Z)
SceneCell* SceneCellContainer::GetCellFromPoint(const Vector& point)
{
    if (m_bsp.GetNumNodes() == 0) {
        return m_pChildren[0];
    }

    const uint32_t cellIndex = cdc::GetCellFromPoint(m_bsp, point);
    if (cellIndex == CookedBSP::CELL_VOID) {
        return nullptr;
    }

    SceneCell* pCell = m_pChildren[cellIndex];
    if (pCell->GetNumChildren() > 0) {
        SceneCell* pSubCell = pCell->GetCellFromPoint(point);
        if (pSubCell != nullptr) {
            return pSubCell;
        }
    }
    return pCell;
}

// 0x00ed6360 (PDB: 0x00ed8c00)
void SceneCellContainer::TraverseNodeUsingSphere(
    CellReceiver* pReceiver,
    CookedBSP::Node* pNode,
    const CullingSphere* pSphere,
    bool* pHitVoid)
{
    for (;;) {
        const float dist = Dot3(pNode->m_normal, pSphere->m_origin) - pNode->m_distance;
        if (dist <= pSphere->m_radius) {
            if (pNode->m_back.nodeIndex == CookedBSP::NODE_LEAF) {
                if (pNode->m_back.cellIndex != CookedBSP::CELL_VOID) {
                    pReceiver->ReceiveCell(pNode->m_back.cellIndex);
                } else {
                    *pHitVoid = true;
                }
            } else {
                TraverseNodeUsingSphere(pReceiver, pNode->m_back.pNode, pSphere, pHitVoid);
            }
        }

        if (-pSphere->m_radius <= dist) {
            if (pNode->m_front.nodeIndex != CookedBSP::NODE_LEAF) {
                pNode = pNode->m_front.pNode;
                continue;
            }
            if (pNode->m_front.cellIndex != CookedBSP::CELL_VOID) {
                pReceiver->ReceiveCell(pNode->m_front.cellIndex);
            } else {
                *pHitVoid = true;
            }
        }
        return;
    }
}

// 0x00ed6420 (PDB: 0x00ed8cc0)
void SceneCellContainer::TraverseNodeUsingCone(
    CellReceiver* pReceiver,
    CookedBSP::Node* pNode,
    const Vector* p0,
    float r0,
    const Vector* p1,
    float r1,
    bool* pHitVoid)
{
    const float negR0 = -r0;
    const float negR1 = -r1;

    for (;;) {
        const float d0 = Dot3(pNode->m_normal, *p0) - pNode->m_distance;
        const float d1 = Dot3(pNode->m_normal, *p1) - pNode->m_distance;

        if (d0 <= r0 || d1 <= r1) {
            if (pNode->m_back.nodeIndex == CookedBSP::NODE_LEAF) {
                if (pNode->m_back.cellIndex != CookedBSP::CELL_VOID) {
                    pReceiver->ReceiveCell(pNode->m_back.cellIndex);
                } else {
                    *pHitVoid = true;
                }
            } else {
                TraverseNodeUsingCone(pReceiver, pNode->m_back.pNode, p0, r0, p1, r1, pHitVoid);
            }
        }

        if (negR0 <= d0 || negR1 <= d1) {
            if (pNode->m_front.nodeIndex != CookedBSP::NODE_LEAF) {
                pNode = pNode->m_front.pNode;
                continue;
            }
            if (pNode->m_front.cellIndex != CookedBSP::CELL_VOID) {
                pReceiver->ReceiveCell(pNode->m_front.cellIndex);
            } else {
                *pHitVoid = true;
            }
        }
        return;
    }
}

// 0x00ed6550 (PDB: 0x00ed8df0)
SceneCellContainer::TransformedBox::TransformedBox(const CullingBox& box)
{
    Vector halfExtents;
    halfExtents.x = (box.m_maxs.x - box.m_mins.x) * 0.5f;
    halfExtents.y = (box.m_maxs.y - box.m_mins.y) * 0.5f;
    halfExtents.z = (box.m_maxs.z - box.m_mins.z) * 0.5f;
    halfExtents.w = (box.m_maxs.w - box.m_mins.w) * 0.5f;

    Vector localCenter;
    localCenter.x = (box.m_mins.x + box.m_maxs.x) * 0.5f;
    localCenter.y = (box.m_mins.y + box.m_maxs.y) * 0.5f;
    localCenter.z = (box.m_mins.z + box.m_maxs.z) * 0.5f;
    localCenter.w = (box.m_mins.w + box.m_maxs.w) * 0.5f;

    x = ScaleVec3(box.m_trans.col0, halfExtents.x);
    y = ScaleVec3(box.m_trans.col1, halfExtents.y);
    z = ScaleVec3(box.m_trans.col2, halfExtents.z);

    t.x = box.m_trans.col0.x * localCenter.x +
          box.m_trans.col1.x * localCenter.y +
          box.m_trans.col2.x * localCenter.z +
          box.m_trans.col3.x;
    t.y = box.m_trans.col0.y * localCenter.x +
          box.m_trans.col1.y * localCenter.y +
          box.m_trans.col2.y * localCenter.z +
          box.m_trans.col3.y;
    t.z = box.m_trans.col0.z * localCenter.x +
          box.m_trans.col1.z * localCenter.y +
          box.m_trans.col2.z * localCenter.z +
          box.m_trans.col3.z;
    t.w = 1.0f;
}

// 0x00ed6660 (PDB: 0x00ed8f00)
void SceneCellContainer::TransformedBox::GetMinMax(const Vector& axis, float* outMin, float* outMax) const
{
    const float centerProj = Dot3(axis, t);
    const float extent = std::fabs(Dot3(axis, x)) +
                         std::fabs(Dot3(axis, y)) +
                         std::fabs(Dot3(axis, z));
    *outMin = centerProj - extent;
    *outMax = centerProj + extent;
}

// 0x00ed6880 (PDB: 0x00ed9120)
void SceneCellContainer::TraverseNodeUsingBox(
    CellReceiver* pReceiver,
    CookedBSP::Node* pNode,
    const TransformedBox* pBox,
    bool* pHitVoid)
{
    for (;;) {
        float minVal = 0.0f;
        float maxVal = 0.0f;
        const float planeDist = pNode->m_distance;
        pBox->GetMinMax(pNode->m_normal, &minVal, &maxVal);

        if (minVal <= planeDist) {
            if (pNode->m_back.nodeIndex == CookedBSP::NODE_LEAF) {
                if (pNode->m_back.cellIndex != CookedBSP::CELL_VOID) {
                    pReceiver->ReceiveCell(pNode->m_back.cellIndex);
                } else {
                    *pHitVoid = true;
                }
            } else {
                TraverseNodeUsingBox(pReceiver, pNode->m_back.pNode, pBox, pHitVoid);
            }
        }

        if (maxVal > planeDist) {
            if (pNode->m_front.nodeIndex != CookedBSP::NODE_LEAF) {
                pNode = pNode->m_front.pNode;
                continue;
            }
            if (pNode->m_front.cellIndex != CookedBSP::CELL_VOID) {
                pReceiver->ReceiveCell(pNode->m_front.cellIndex);
            } else {
                *pHitVoid = true;
            }
        }
        return;
    }
}

// 0x00ed6770 (PDB: 0x00ed9010 / ?ProcessLight@SceneCellContainer@cdc@@QAE_NPAVSceneLight@2@@Z)
bool SceneCellContainer::ProcessLight(SceneLight* pLight)
{
    if (m_numChildren == 0) {
        return true;
    }

    LightCellReceiver receiver;
    receiver.m_pChildren = m_pChildren;
    receiver.m_pLight = pLight;

    if (m_bsp.GetNumNodes() == 0) {
        receiver.ReceiveCell(0);
        return false;
    }

    const CullingMultiVolume& volume = pLight->m_volume;
    bool hitVoid = false;

    if (volume.GetType() == CullingMultiVolume::kSphere) {
        TraverseNodeUsingSphere(&receiver, m_bsp.GetNodes(), &volume.AsSphere(), &hitVoid);
        return hitVoid;
    }

    if (volume.GetType() == CullingMultiVolume::kCone) {
        const CullingCone& cone = volume.AsCone();
        const Vector endPt = AddVec4(cone.m_origin, ScaleVec3(cone.m_dir, cone.m_height));
        TraverseNodeUsingCone(&receiver, m_bsp.GetNodes(), &cone.m_origin, 0.0f, &endPt, cone.m_radius, &hitVoid);
    } else if (volume.GetType() == CullingMultiVolume::kCapsule) {
        const CullingCapsule& capsule = volume.AsCapsule();
        const Vector endPt = AddVec4(capsule.m_origin, ScaleVec3(capsule.m_dir, capsule.m_height));
        TraverseNodeUsingCone(&receiver, m_bsp.GetNodes(), &capsule.m_origin, capsule.m_radius, &endPt, capsule.m_radius, &hitVoid);
    }

    return hitVoid;
}

// 0x00ed6930 (PDB: 0x00ed91d0 / ?ProcessEntity@SceneCellContainer@cdc@@QAE_NPAVSceneEntity@2@@Z)
bool SceneCellContainer::ProcessEntity(SceneEntity* pEntity)
{
    if (m_numChildren == 0) {
        return true;
    }

    EntityCellReceiver receiver;
    receiver.m_pChildren = m_pChildren;
    receiver.m_pEntity = pEntity;

    if (m_bsp.GetNumNodes() == 0) {
        receiver.ReceiveCell(0);
        return false;
    }

    const CullingMultiVolume& volume = pEntity->m_drawableVolume;
    bool hitVoid = false;

    if (volume.GetType() == CullingMultiVolume::kSphere) {
        TraverseNodeUsingSphere(&receiver, m_bsp.GetNodes(), &volume.AsSphere(), &hitVoid);
        return hitVoid;
    }

    if (volume.GetType() == CullingMultiVolume::kBox) {
        TransformedBox box(volume.AsBox());
        TraverseNodeUsingBox(&receiver, m_bsp.GetNodes(), &box, &hitVoid);
    }

    return hitVoid;
}

} // namespace cdc
