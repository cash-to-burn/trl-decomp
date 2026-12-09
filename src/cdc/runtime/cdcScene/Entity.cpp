#include "cdc/runtime/cdcScene/Entity.h"

#include "cdc/runtime/cdcScene/Light.h"
#include "cdc/runtime/cdcScene/Scene.h"
#include "cdc/runtime/cdcScene/SceneCell.h"

#include <cstring>

namespace cdc {

// 0x00ecf070 (PDB: 0x00ed1970 / ??0SceneEntity@cdc@@QAE@PAVScene@1@@Z)
SceneEntity::SceneEntity(Scene* pScene)
    : ISceneEntity()
    , m_pScene(pScene)
    , m_entityIndex(-1)
    , m_pad0c(0)
    , m_moveState(kDynamic)
    , m_enabled(true)
    , m_pad55{0, 0, 0}
    , m_pDrawable(nullptr)
    , m_pCell(nullptr)
    , m_cellsContainingDrawable()
    , m_drawableLightingMode(0)
    , m_drawableLightMask(0xffffffffu)
    , m_pad74{0, 0, 0}
    , m_drawableVolume()
    , m_lastEntityFrameIndex(0xffffffffu)
    , m_drawableVisible(false)
    , m_padF5{0, 0, 0}
    , m_pLastLightProcessed(nullptr)
    , m_drawableIntersectsLightVolume(false)
    , m_drawableVisibleForLight(false)
    , m_padFE{0, 0}
    , m_visibleLights()
    , m_visibleStaticLights()
    , m_lastStaticLightValue(0)
    , m_drawableIntersectsStaticLightVolume(false)
    , m_drawableVisibleForCurrentStaticLight(false)
    , m_pad122{}
{
    std::memset(&m_matrix, 0, sizeof(m_matrix));
    m_matrix.col0.x = 1.0f;
    m_matrix.col1.y = 1.0f;
    m_matrix.col2.z = 1.0f;
    m_matrix.col3.w = 1.0f;

    UpdateData(true);
}

// 0x00eceac0 (PDB: 0x00ed13f0 / ??1SceneEntity@cdc@@UAE@XZ)
SceneEntity::~SceneEntity()
{
    for (SceneCell** it = m_cellsContainingDrawable.begin(); it != m_cellsContainingDrawable.end(); ++it) {
        (*it)->RemoveEntity(this);
    }
    for (SceneLight** it = m_visibleStaticLights.begin(); it != m_visibleStaticLights.end(); ++it) {
        (*it)->RemoveStaticEntity(this);
    }
    m_pScene->RemoveEntity(this);
    if (m_pDrawable != nullptr) {
        m_pDrawable->OnEntityRelease();
    }
}

// 0x00ecf110 (PDB: 0x00ed1a10 / ?SetMatrix@SceneEntity@cdc@@UAEXABVMatrix@2@@Z)
void SceneEntity::SetMatrix(const Matrix& mat)
{
    m_matrix = mat;
    UpdateData(false);
}

// 0x00ecebe0 (PDB: 0x006160a0 / ?GetMatrix@SceneEntity@cdc@@UBEABVMatrix@2@XZ)
const Matrix& SceneEntity::GetMatrix() const
{
    return m_matrix;
}

// 0x00ecf1d0 (PDB: 0x00ed1ad0 / ?SetDrawable@SceneEntity@cdc@@UAEXPAVIDrawable@2@@Z)
void SceneEntity::SetDrawable(IDrawable* pDrawable)
{
    m_pDrawable = pDrawable;
    UpdateData(false);
}

// 0x00ecec00 (PDB: 0x00ed2240 / ?GetDrawable@SceneEntity@cdc@@UBEPAVIDrawable@2@XZ)
IDrawable* SceneEntity::GetDrawable() const
{
    return m_pDrawable;
}

// 0x00ecf1f0 (PDB: 0x00ed1af0 / ?Update@SceneEntity@cdc@@UAEXXZ)
void SceneEntity::Update()
{
    UpdateData(false);
}

// 0x00eced10 (PDB: 0x00ed1610 / ?SetMoveState@SceneEntity@cdc@@UAEXW4MoveState@ISceneEntity@2@@Z)
void SceneEntity::SetMoveState(MoveState state)
{
    const bool wasDynamic = (m_moveState == kDynamic);
    const bool isDynamic = (state == kDynamic);
    m_moveState = state;

    if (!m_enabled) {
        return;
    }

    if (!wasDynamic && isDynamic) {
        for (SceneLight** it = m_visibleStaticLights.begin(); it != m_visibleStaticLights.end(); ++it) {
            (*it)->RemoveStaticEntity(this);
        }
        m_visibleStaticLights.size = 0;
    } else if (wasDynamic && !isDynamic) {
        for (SceneCell** it = m_cellsContainingDrawable.begin(); it != m_cellsContainingDrawable.end(); ++it) {
            (*it)->UpdateStaticLightingForEntity(this);
        }
    }
}

// 0x00ed3e80 (PDB: 0x00ed67b0 / ?GetMoveState@SceneEntity@cdc@@UBE?AW4MoveState@ISceneEntity@2@XZ)
ISceneEntity::MoveState SceneEntity::GetMoveState() const
{
    return m_moveState;
}

// 0x00ecf130 (PDB: 0x00ed1a30 / ?SetEnabled@SceneEntity@cdc@@UAEX_N@Z)
void SceneEntity::SetEnabled(bool enabled)
{
    const bool wasEnabled = m_enabled;
    m_enabled = enabled;

    if (!wasEnabled && enabled) {
        UpdateData(true);
    } else if (wasEnabled && !enabled) {
        for (SceneCell** it = m_cellsContainingDrawable.begin(); it != m_cellsContainingDrawable.end(); ++it) {
            (*it)->RemoveEntity(this);
        }
        for (SceneLight** it = m_visibleStaticLights.begin(); it != m_visibleStaticLights.end(); ++it) {
            (*it)->RemoveStaticEntity(this);
        }
        m_cellsContainingDrawable.size = 0;
        m_visibleStaticLights.size = 0;
    }
}

// 0x00ecebf0 (PDB: 0x00ed2260 / ?IsEnabled@SceneEntity@cdc@@UBE_NXZ)
bool SceneEntity::IsEnabled() const
{
    return m_enabled;
}

// 0x00ecf200 (PDB: 0x00ed1b00 / ?SetCell@SceneEntity@cdc@@UAEXPAVISceneCell@2@@Z)
void SceneEntity::SetCell(ISceneCell* pCell)
{
    SceneCell* pSceneCell = static_cast<SceneCell*>(pCell);
    if (m_pCell != pSceneCell && !m_pScene->IsBSPProcessingEnabled()) {
        m_pCell = pSceneCell;
        UpdateData(true);
    }
}

// 0x00ece750 (PDB: 0x00ed1080 / ?GetScene@SceneEntity@cdc@@UBEPAVIScene@2@XZ)
IScene* SceneEntity::GetScene() const
{
    return m_pScene;
}

// 0x00ecedf0 (PDB: 0x00ed16f0 / ?GetCellsContainingEntity@SceneEntity@cdc@@UBEIAAV?$Array@PAVISceneCell@cdc@@@2@@Z)
uint32_t SceneEntity::GetCellsContainingEntity(Array<ISceneCell*>& outCells) const
{
    if (!m_enabled) {
        return 0;
    }
    outCells.reserve(outCells.size + m_cellsContainingDrawable.size);
    for (uint32_t i = 0; i < m_cellsContainingDrawable.size; ++i) {
        outCells.push_back(m_cellsContainingDrawable[i]);
    }
    return m_cellsContainingDrawable.size;
}

// 0x00ecf290 (PDB: 0x00ed1070 / ?Release@SceneEntity@cdc@@UAEXXZ)
void SceneEntity::Release()
{
    delete this;
}

// 0x00ecec10 (PDB: 0x00ed1510 / ?Translate@SceneEntity@cdc@@UAEXABVVector@2@@Z)
void SceneEntity::Translate(const Vector& delta)
{
    m_matrix.col3.x += delta.x;
    m_matrix.col3.y += delta.y;
    m_matrix.col3.z += delta.z;
    m_drawableVolume.Translate(delta);
}

// 0x00ecec40 (PDB: 0x00ed1540 / ?RemoveDrawableCell@SceneEntity@cdc@@QAEXPAVSceneCell@2@@Z)
void SceneEntity::RemoveDrawableCell(SceneCell* pCell)
{
    for (uint32_t i = 0; i < m_cellsContainingDrawable.size; ++i) {
        if (m_cellsContainingDrawable[i] == pCell) {
            m_cellsContainingDrawable[i] = m_cellsContainingDrawable[m_cellsContainingDrawable.size - 1];
            if (m_cellsContainingDrawable.size > 0) {
                --m_cellsContainingDrawable.size;
            }
            return;
        }
    }
}

// 0x00ecec90 (PDB: 0x00ed1590 / ?RemoveStaticLight@SceneEntity@cdc@@QAEXPAVSceneLight@2@@Z)
void SceneEntity::RemoveStaticLight(SceneLight* pLight)
{
    for (SceneLight** it = m_visibleStaticLights.begin(); it != m_visibleStaticLights.end(); ++it) {
        if (*it == pLight) {
            *it = m_visibleStaticLights[m_visibleStaticLights.size - 1];
            if (m_visibleStaticLights.size > 0) {
                --m_visibleStaticLights.size;
            }
            return;
        }
    }
}

// 0x00ecedb0 (PDB: 0x00ed16b0 / ?PrepareEntityForFrame@SceneEntity@cdc@@QAEXXZ)
void SceneEntity::PrepareEntityForFrame()
{
    const uint32_t curFrame = m_pScene->GetCurrentFrame();
    if (m_lastEntityFrameIndex != curFrame) {
        m_lastEntityFrameIndex = curFrame;
        m_drawableVisible = false;
        m_pLastLightProcessed = nullptr;
        m_drawableIntersectsLightVolume = false;
        m_drawableVisibleForLight = false;
        m_visibleLights.size = 0;
    }
}

// 0x00ecee70 (PDB: 0x00ed1770 / ?UpdateData@SceneEntity@cdc@@QAEX_N@Z)
void SceneEntity::UpdateData(bool cellChanged)
{
    if (!m_enabled || GetDrawable() == nullptr) {
        m_drawableVisible = false;
        m_visibleLights.size = 0;
        return;
    }

    m_drawableLightMask = m_pDrawable->GetLightMask();
    m_drawableLightingMode = m_pDrawable->GetLightingMode();

    if (m_pDrawable == nullptr) {
        m_drawableVolume.SetNothing();
    } else {
        Vector center;
        float radius = 0.0f;
        if (m_pDrawable->GetBoundingSphere(&center, &radius)) {
            m_drawableVolume.SetSphere(radius, center);
        } else {
            Vector minB;
            Vector maxB;
            if (m_pDrawable->GetBoundingBox(&minB, &maxB)) {
                m_drawableVolume.SetBox(minB, maxB);
            } else {
                m_drawableVolume.SetEverything();
            }
        }
    }

    m_drawableVolume.Transform(m_matrix);

    if (m_moveState != kDynamic) {
        for (SceneLight** it = m_visibleStaticLights.begin(); it != m_visibleStaticLights.end(); ++it) {
            (*it)->RemoveStaticEntity(this);
        }
        m_visibleStaticLights.size = 0;
    }

    if (m_pScene->IsBSPProcessingEnabled()) {
        for (SceneCell** it = m_cellsContainingDrawable.begin(); it != m_cellsContainingDrawable.end(); ++it) {
            (*it)->RemoveEntity(this);
        }
        m_cellsContainingDrawable.size = 0;
        m_pScene->UpdateEntity(this);
        return;
    }

    if (cellChanged) {
        for (SceneCell** it = m_cellsContainingDrawable.begin(); it != m_cellsContainingDrawable.end(); ++it) {
            (*it)->RemoveEntity(this);
        }
        m_cellsContainingDrawable.resize(1, nullptr);
        m_cellsContainingDrawable[0] = m_pCell;
        m_pCell->AddEntity(this);
    } else if (m_moveState != kDynamic) {
        m_pCell->UpdateStaticLightingForEntity(this);
    }
}

} // namespace cdc
