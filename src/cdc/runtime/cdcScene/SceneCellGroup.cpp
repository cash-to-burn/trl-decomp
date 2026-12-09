#include "cdc/runtime/cdcScene/SceneCellGroup.h"

#include "cdc/runtime/cdcScene/Scene.h"
#include "cdc/runtime/cdcScene/SceneCell.h"

namespace cdc {

namespace {

#ifdef TRL_USE_RETAIL_GLOBALS
inline CellGroupDataHeader& DefaultCellGroupHeaderRef()
{
    return *reinterpret_cast<CellGroupDataHeader*>(0x01392de0);
}
inline CellGroupData& DefaultCellGroupDataRef()
{
    return *reinterpret_cast<CellGroupData*>(0x01392dec);
}
inline uint8_t& DefaultCellGroupInitFlagRef()
{
    return *reinterpret_cast<uint8_t*>(0x01392df4);
}
#else
CellGroupDataHeader s_defaultCellGroupHeader = {};
CellGroupData s_defaultCellGroupData = {};
uint8_t s_defaultCellGroupInitFlag = 0;

inline CellGroupDataHeader& DefaultCellGroupHeaderRef() { return s_defaultCellGroupHeader; }
inline CellGroupData& DefaultCellGroupDataRef() { return s_defaultCellGroupData; }
inline uint8_t& DefaultCellGroupInitFlagRef() { return s_defaultCellGroupInitFlag; }
#endif

} // namespace

// 0x00ed6cd0 (PDB: 0x00ed9570 / ??0SceneCellGroup@cdc@@QAE@PAVScene@1@PBUCellGroupData@1@@Z)
SceneCellGroup::SceneCellGroup(Scene* pScene, const CellGroupData* pCellGroupData)
    : ISceneCellGroup()
    , SceneCellContainer(pScene)
    , m_pScene(pScene)
    , m_cells()
    , m_volume()
    , m_pCellGroupData(pCellGroupData)
    , m_pUserData()
    , m_pName("CellGroup")
{
    m_translation.x = 0.0f;
    m_translation.y = 0.0f;
    m_translation.z = 0.0f;
    m_translation.w = 0.0f;

    m_volume.Clear();

    if (pCellGroupData == nullptr) {
        if (DefaultCellGroupInitFlagRef() == 0) {
            CellGroupDataHeader& hdr = DefaultCellGroupHeaderRef();
            hdr.numTotalCells = 1;
            hdr.numToplevelCells = 1;
            hdr.numBSPNodes = 0;

            CellGroupData& data = DefaultCellGroupDataRef();
            data.pHeader = &hdr;
            data.pBSPNodes = nullptr;

            DefaultCellGroupInitFlagRef() = 1;
        }
        pCellGroupData = &DefaultCellGroupDataRef();
        m_pCellGroupData = pCellGroupData;
        m_pName = "Default CellGroup";
    }

    m_cells.resize(pCellGroupData->pHeader->numTotalCells, nullptr);
    for (uint32_t i = 0; i < m_cells.size; ++i) {
        m_cells[i] = new SceneCell(this);
    }

    SceneCellContainer::Init(
        m_cells.data,
        pCellGroupData->pHeader->numToplevelCells,
        pCellGroupData->pBSPNodes,
        pCellGroupData->pHeader->numBSPNodes);
}

// 0x00ed6b80 (PDB: 0x00ed9420 / ??1SceneCellGroup@cdc@@UAE@XZ)
SceneCellGroup::~SceneCellGroup()
{
    for (uint32_t i = 0; i < m_cells.size; ++i) {
        delete m_cells[i];
    }
    m_pUserData = nullptr;
}

// 0x00ed6af0 (PDB: 0x00ed9390 / ?Release@SceneCellGroup@cdc@@UAEXXZ)
void SceneCellGroup::Release()
{
    m_pScene->RemoveCellGroup(this);
    delete this;
}

// 0x00ed6b10 (PDB: 0x00ed93b0 / ?GetScene@SceneCellGroup@cdc@@UBEPAVIScene@2@XZ)
IScene* SceneCellGroup::GetScene() const
{
    return m_pScene;
}

// 0x00ed6c90 (PDB: 0x00ed9530 / ?GetNumCells@SceneCellGroup@cdc@@UBEIXZ)
uint32_t SceneCellGroup::GetNumCells() const
{
    return m_cells.size;
}

// 0x00ed6ca0 (PDB: 0x00ed9540 / ?GetCell@SceneCellGroup@cdc@@UBEPAVISceneCell@2@I@Z)
ISceneCell* SceneCellGroup::GetCell(uint32_t index) const
{
    return m_cells[index];
}

// 0x00ed6b30 (PDB: 0x00ed93d0 / ?Translate@SceneCellGroup@cdc@@UAEXABVVector@2@@Z)
void SceneCellGroup::Translate(const Vector& delta)
{
    m_translation.x += delta.x;
    m_translation.y += delta.y;
    m_translation.z += delta.z;
    m_translation.w += delta.w;

    for (uint32_t i = 0; i < m_numChildren; ++i) {
        m_pChildren[i]->Translate(delta);
    }
}

// 0x00ed6c20 (PDB: 0x00ed94c0 / ?GetTranslation@SceneCellGroup@cdc@@UBEABVVector@2@XZ)
const Vector& SceneCellGroup::GetTranslation() const
{
    return m_translation;
}

// 0x00ed6b20 (PDB: 0x00ed93c0 / ?IsDefaultCellGroup@SceneCellGroup@cdc@@UBE_NXZ)
bool SceneCellGroup::IsDefaultCellGroup() const
{
    return m_pCellGroupData == nullptr;
}

// 0x00ed6c50 (PDB: 0x00ed94f0 / ?SetUserData@SceneCellGroup@cdc@@UAEXPAVRCObject@2@@Z)
void SceneCellGroup::SetUserData(RCObject* pUserData)
{
    m_pUserData = pUserData;
}

// 0x00ed6c80 (PDB: 0x00ed9520 / ?GetUserData@SceneCellGroup@cdc@@UBEPAVRCObject@2@XZ)
RCObject* SceneCellGroup::GetUserData() const
{
    return m_pUserData.Get();
}

// 0x00ed6c30 (PDB: 0x00ed94d0 / ?SetName@SceneCellGroup@cdc@@UAEXPBD@Z)
void SceneCellGroup::SetName(const char* pName)
{
    m_pName = pName;
}

// 0x00ed6c40 (PDB: 0x00ed94e0 / ?GetName@SceneCellGroup@cdc@@UBEPBDXZ)
const char* SceneCellGroup::GetName() const
{
    return m_pName;
}

} // namespace cdc
