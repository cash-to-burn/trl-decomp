#ifndef CDC_SCENE_ENTITY_H
#define CDC_SCENE_ENTITY_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class IDrawable;
class Scene;
class SceneCell;

class ISceneEntity {
public:
    virtual ~ISceneEntity() = default;
    virtual void SetDrawable(IDrawable* drawable) = 0;
    virtual IDrawable* GetDrawable() const = 0;
    virtual void SetMatrix(const Matrix& mat) = 0;
    virtual const Matrix& GetMatrix() const = 0;
    virtual void SetEnabled(bool enabled) = 0;
    virtual bool IsEnabled() const = 0;
};
static_assert(sizeof(ISceneEntity) == 0x04, "cdc::ISceneEntity size mismatch");

// PDB TI: 0x1819 / size: 0x130 (304 bytes)
// Full retail decompilation deferred to Batch 12B (Entity.obj);
// fields used by Batch 12A (SceneCellContainer) are placed at exact PDB offsets.
class alignas(16) SceneEntity : public ISceneEntity {
public:
    typedef Array<SceneCell*> CellPtrArray;

    explicit SceneEntity(Scene* scene);
    ~SceneEntity() override = default;

    void SetDrawable(IDrawable* drawable) override { m_pDrawable = drawable; }
    IDrawable* GetDrawable() const override { return m_pDrawable; }
    void SetMatrix(const Matrix& mat) override { m_matrix = mat; }
    const Matrix& GetMatrix() const override { return m_matrix; }
    void SetEnabled(bool enabled) override { m_enabled = enabled; }
    bool IsEnabled() const override { return m_enabled; }

    Scene* m_pScene;                        // 0x004
    int32_t m_entityIndex;                  // 0x008
    uint32_t m_pad0c;                       // 0x00c
    Matrix m_matrix;                        // 0x010 (0x40 bytes)
    uint32_t m_moveState;                   // 0x050
    bool m_enabled;                         // 0x054
    uint8_t m_pad55[3];                     // 0x055
    IDrawable* m_pDrawable;                 // 0x058
    SceneCell* m_pCell;                     // 0x05c
    CellPtrArray m_cellsContainingDrawable; // 0x060 (0x0c bytes)
    uint32_t m_drawableLightingMode;        // 0x06c
    uint32_t m_drawableLightMask;           // 0x070
    uint32_t m_pad74[3];                    // 0x074
    CullingMultiVolume m_drawableVolume;    // 0x080 (0x70 bytes)
    uint8_t m_padF0[0x40];                  // 0x0f0..0x12f
};
static_assert(sizeof(SceneEntity) == 0x130, "cdc::SceneEntity size mismatch");

} // namespace cdc

#endif // CDC_SCENE_ENTITY_H
