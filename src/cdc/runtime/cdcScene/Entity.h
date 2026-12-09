#ifndef CDC_SCENE_ENTITY_H
#define CDC_SCENE_ENTITY_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"
#include "cdc/runtime/cdcScene/IDrawable.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class IScene;
class ISceneCell;
class Scene;
class SceneCell;
class SceneLight;

// PDB TI: 0x1108 / size: 0x04 (4 bytes)
// Exact retail vtable order (0x00f09148):
//   +0x00 SetMatrix
//   +0x04 GetMatrix
//   +0x08 SetDrawable
//   +0x0c GetDrawable
//   +0x10 Update
//   +0x14 SetMoveState
//   +0x18 GetMoveState
//   +0x1c SetEnabled
//   +0x20 IsEnabled
//   +0x24 SetCell
//   +0x28 GetScene
//   +0x2c GetCellsContainingEntity
//   +0x30 Release
//   +0x34 ~ISceneEntity
class ISceneEntity {
public:
    enum MoveState : uint32_t {
        kStatic = 0,
        kSemiStatic = 1,
        kDynamic = 2,
    };

    virtual void SetMatrix(const Matrix& mat) = 0;
    virtual const Matrix& GetMatrix() const = 0;
    virtual void SetDrawable(IDrawable* pDrawable) = 0;
    virtual IDrawable* GetDrawable() const = 0;
    virtual void Update() = 0;
    virtual void SetMoveState(MoveState state) = 0;
    virtual MoveState GetMoveState() const = 0;
    virtual void SetEnabled(bool enabled) = 0;
    virtual bool IsEnabled() const = 0;
    virtual void SetCell(ISceneCell* pCell) = 0;
    virtual IScene* GetScene() const = 0;
    virtual uint32_t GetCellsContainingEntity(Array<ISceneCell*>& outCells) const = 0;
    virtual void Release() = 0;
    virtual ~ISceneEntity() = default;
};
static_assert(sizeof(ISceneEntity) == 0x04, "cdc::ISceneEntity size mismatch");

// PDB TI: 0x1819 / size: 0x130 (304 bytes)
class alignas(16) SceneEntity : public ISceneEntity {
public:
    typedef Array<SceneLight*> LightPtrArray;
    typedef Array<SceneCell*> CellPtrArray;

    // 0x00ecf070 (PDB: 0x00ed1970 / ??0SceneEntity@cdc@@QAE@PAVScene@1@@Z)
    explicit SceneEntity(Scene* pScene);

    // 0x00eceac0 (PDB: 0x00ed13f0 / ??1SceneEntity@cdc@@UAE@XZ)
    ~SceneEntity() override;

    // 0x00ecf110 (PDB: 0x00ed1a10 / ?SetMatrix@SceneEntity@cdc@@UAEXABVMatrix@2@@Z)
    void SetMatrix(const Matrix& mat) override;

    // 0x00ecebe0 (PDB: 0x006160a0 / ?GetMatrix@SceneEntity@cdc@@UBEABVMatrix@2@XZ)
    const Matrix& GetMatrix() const override;

    // 0x00ecf1d0 (PDB: 0x00ed1ad0 / ?SetDrawable@SceneEntity@cdc@@UAEXPAVIDrawable@2@@Z)
    void SetDrawable(IDrawable* pDrawable) override;

    // 0x00ecec00 (PDB: 0x00ed2240 / ?GetDrawable@SceneEntity@cdc@@UBEPAVIDrawable@2@XZ)
    IDrawable* GetDrawable() const override;

    // 0x00ecf1f0 (PDB: 0x00ed1af0 / ?Update@SceneEntity@cdc@@UAEXXZ)
    void Update() override;

    // 0x00eced10 (PDB: 0x00ed1610 / ?SetMoveState@SceneEntity@cdc@@UAEXW4MoveState@ISceneEntity@2@@Z)
    void SetMoveState(MoveState state) override;

    // 0x00ed3e80 (PDB: 0x00ed67b0 / ?GetMoveState@SceneEntity@cdc@@UBE?AW4MoveState@ISceneEntity@2@XZ)
    MoveState GetMoveState() const override;

    // 0x00ecf130 (PDB: 0x00ed1a30 / ?SetEnabled@SceneEntity@cdc@@UAEX_N@Z)
    void SetEnabled(bool enabled) override;

    // 0x00ecebf0 (PDB: 0x00ed2260 / ?IsEnabled@SceneEntity@cdc@@UBE_NXZ)
    bool IsEnabled() const override;

    // 0x00ecf200 (PDB: 0x00ed1b00 / ?SetCell@SceneEntity@cdc@@UAEXPAVISceneCell@2@@Z)
    void SetCell(ISceneCell* pCell) override;

    // 0x00ece750 (PDB: 0x00ed1080 / ?GetScene@SceneEntity@cdc@@UBEPAVIScene@2@XZ)
    IScene* GetScene() const override;

    // 0x00ecedf0 (PDB: 0x00ed16f0 / ?GetCellsContainingEntity@SceneEntity@cdc@@UBEIAAV?$Array@PAVISceneCell@cdc@@@2@@Z)
    uint32_t GetCellsContainingEntity(Array<ISceneCell*>& outCells) const override;

    // 0x00ecf290 (PDB: 0x00ed1070 / ?Release@SceneEntity@cdc@@UAEXXZ)
    void Release() override;

    // +0x38 vtable slot: 0x00ecec10 (PDB: 0x00ed1510 / ?Translate@SceneEntity@cdc@@UAEXABVVector@2@@Z)
    virtual void Translate(const Vector& delta);

    // 0x00ecec40 (PDB: 0x00ed1540 / ?RemoveDrawableCell@SceneEntity@cdc@@QAEXPAVSceneCell@2@@Z)
    void RemoveDrawableCell(SceneCell* pCell);

    // 0x00ecec90 (PDB: 0x00ed1590 / ?RemoveStaticLight@SceneEntity@cdc@@QAEXPAVSceneLight@2@@Z)
    void RemoveStaticLight(SceneLight* pLight);

    // 0x00ecedb0 (PDB: 0x00ed16b0 / ?PrepareEntityForFrame@SceneEntity@cdc@@QAEXXZ)
    void PrepareEntityForFrame();

    // 0x00ecee70 (PDB: 0x00ed1770 / ?UpdateData@SceneEntity@cdc@@QAEX_N@Z)
    void UpdateData(bool cellChanged);

    Scene* m_pScene;                               // 0x004
    int32_t m_entityIndex;                         // 0x008
    uint32_t m_pad0c;                              // 0x00c
    Matrix m_matrix;                               // 0x010 (0x40 bytes)
    MoveState m_moveState;                         // 0x050
    bool m_enabled;                                // 0x054
    uint8_t m_pad55[3];                            // 0x055
    IDrawable* m_pDrawable;                        // 0x058
    SceneCell* m_pCell;                            // 0x05c
    CellPtrArray m_cellsContainingDrawable;        // 0x060 (0x0c bytes)
    uint32_t m_drawableLightingMode;               // 0x06c
    uint32_t m_drawableLightMask;                  // 0x070
    uint32_t m_pad74[3];                           // 0x074
    CullingMultiVolume m_drawableVolume;           // 0x080 (0x70 bytes)
    uint32_t m_lastEntityFrameIndex;               // 0x0f0
    bool m_drawableVisible;                        // 0x0f4
    uint8_t m_padF5[3];                            // 0x0f5
    SceneLight* m_pLastLightProcessed;             // 0x0f8
    bool m_drawableIntersectsLightVolume;          // 0x0fc
    bool m_drawableVisibleForLight;                // 0x0fd
    uint8_t m_padFE[2];                            // 0x0fe
    LightPtrArray m_visibleLights;                 // 0x100 (0x0c bytes)
    LightPtrArray m_visibleStaticLights;           // 0x10c (0x0c bytes)
    uint64_t m_lastStaticLightValue;               // 0x118 (0x08 bytes)
    bool m_drawableIntersectsStaticLightVolume;    // 0x120
    bool m_drawableVisibleForCurrentStaticLight;   // 0x121
    uint8_t m_pad122[0x0e];                        // 0x122..0x12f
};
static_assert(sizeof(SceneEntity) == 0x130, "cdc::SceneEntity size mismatch");

} // namespace cdc

#endif // CDC_SCENE_ENTITY_H
