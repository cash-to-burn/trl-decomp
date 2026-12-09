#ifndef CDC_SCENE_SCENECELLGROUP_H
#define CDC_SCENE_SCENECELLGROUP_H

#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"
#include "cdc/runtime/cdcScene/SceneCellContainer.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class IScene;
class ISceneCell;
class Scene;
class SceneCell;

// PDB TI: 0x1c86 / size: 0x0c (12 bytes)
struct CellGroupDataHeader {
    uint32_t numTotalCells;     // 0x00
    uint32_t numToplevelCells;  // 0x04
    uint32_t numBSPNodes;       // 0x08
};
static_assert(sizeof(CellGroupDataHeader) == 0x0c, "cdc::CellGroupDataHeader size mismatch");

// PDB TI: 0x1c78 / size: 0x08 (8 bytes)
struct CellGroupData {
    const CellGroupDataHeader* pHeader;  // 0x00
    CookedBSP::Node* pBSPNodes;          // 0x04
};
static_assert(sizeof(CellGroupData) == 0x08, "cdc::CellGroupData size mismatch");

// PDB TI: 0x10b2 / size: 0x04 (4 bytes)
// Exact retail vtable order (0x00f09464):
//   +0x00 Release
//   +0x04 GetScene
//   +0x08 GetNumCells
//   +0x0c GetCell
//   +0x10 Translate
//   +0x14 GetTranslation
//   +0x18 IsDefaultCellGroup
//   +0x1c SetUserData
//   +0x20 GetUserData
//   +0x24 SetName
//   +0x28 GetName
//   +0x2c ~ISceneCellGroup
class ISceneCellGroup {
public:
    virtual void Release() = 0;
    virtual IScene* GetScene() const = 0;
    virtual uint32_t GetNumCells() const = 0;
    virtual ISceneCell* GetCell(uint32_t index) const = 0;
    virtual void Translate(const Vector& delta) = 0;
    virtual const Vector& GetTranslation() const = 0;
    virtual bool IsDefaultCellGroup() const = 0;
    virtual void SetUserData(RCObject* pUserData) = 0;
    virtual RCObject* GetUserData() const = 0;
    virtual void SetName(const char* pName) = 0;
    virtual const char* GetName() const = 0;
    virtual ~ISceneCellGroup() = default;
};
static_assert(sizeof(ISceneCellGroup) == 0x04, "cdc::ISceneCellGroup size mismatch");

// PDB TI: 0x1be2 / size: 0xd0 (208 bytes)
class alignas(16) SceneCellGroup : public ISceneCellGroup, public SceneCellContainer {
public:
    typedef Array<SceneCell*> CellPtrArray;

    // 0x00ed6cd0 (PDB: 0x00ed9570 / ??0SceneCellGroup@cdc@@QAE@PAVScene@1@PBUCellGroupData@1@@Z)
    SceneCellGroup(Scene* pScene, const CellGroupData* pCellGroupData);

    // 0x00ed6b80 (PDB: 0x00ed9420 / ??1SceneCellGroup@cdc@@UAE@XZ)
    ~SceneCellGroup() override;

    // 0x00ed6af0 (PDB: 0x00ed9390 / ?Release@SceneCellGroup@cdc@@UAEXXZ)
    void Release() override;

    // 0x00ed6b10 (PDB: 0x00ed93b0 / ?GetScene@SceneCellGroup@cdc@@UBEPAVIScene@2@XZ)
    IScene* GetScene() const override;

    // 0x00ed6c90 (PDB: 0x00ed9530 / ?GetNumCells@SceneCellGroup@cdc@@UBEIXZ)
    uint32_t GetNumCells() const override;

    // 0x00ed6ca0 (PDB: 0x00ed9540 / ?GetCell@SceneCellGroup@cdc@@UBEPAVISceneCell@2@I@Z)
    ISceneCell* GetCell(uint32_t index) const override;

    // 0x00ed6b30 (PDB: 0x00ed93d0 / ?Translate@SceneCellGroup@cdc@@UAEXABVVector@2@@Z)
    void Translate(const Vector& delta) override;

    // 0x00ed6c20 (PDB: 0x00ed94c0 / ?GetTranslation@SceneCellGroup@cdc@@UBEABVVector@2@XZ)
    const Vector& GetTranslation() const override;

    // 0x00ed6b20 (PDB: 0x00ed93c0 / ?IsDefaultCellGroup@SceneCellGroup@cdc@@UBE_NXZ)
    bool IsDefaultCellGroup() const override;

    // 0x00ed6c50 (PDB: 0x00ed94f0 / ?SetUserData@SceneCellGroup@cdc@@UAEXPAVRCObject@2@@Z)
    void SetUserData(RCObject* pUserData) override;

    // 0x00ed6c80 (PDB: 0x00ed9520 / ?GetUserData@SceneCellGroup@cdc@@UBEPAVRCObject@2@XZ)
    RCObject* GetUserData() const override;

    // 0x00ed6c30 (PDB: 0x00ed94d0 / ?SetName@SceneCellGroup@cdc@@UAEXPBD@Z)
    void SetName(const char* pName) override;

    // 0x00ed6c40 (PDB: 0x00ed94e0 / ?GetName@SceneCellGroup@cdc@@UBEPBDXZ)
    const char* GetName() const override;

    CellPtrArray& GetCells() { return m_cells; }
    const CellPtrArray& GetCells() const { return m_cells; }
    const CullingMultiVolume& GetVolume() const { return m_volume; }

private:
    Scene* m_pScene;                      // 0x18
    CellPtrArray m_cells;                 // 0x1c
    uint32_t m_pad28[2];                  // 0x28
    CullingMultiVolume m_volume;          // 0x30
    const CellGroupData* m_pCellGroupData;// 0xa0
    RCPtr<RCObject> m_pUserData;          // 0xa4
    uint32_t m_padA8[2];                  // 0xa8
    Vector m_translation;                 // 0xb0
    const char* m_pName;                  // 0xc0
    uint32_t m_padC4[3];                  // 0xc4
};

static_assert(sizeof(SceneCellGroup) == 0xd0, "cdc::SceneCellGroup size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENECELLGROUP_H
