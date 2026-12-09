#ifndef CDC_SCENE_SCENECELL_H
#define CDC_SCENE_SCENECELL_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"
#include "cdc/runtime/cdcScene/SceneCellContainer.h"

namespace cdc {

class IRenderDevice;
class ISceneTerrainCallback;
class SceneCellGroup;
class SceneEntity;
class SceneLight;

class ISceneCell {
public:
    virtual ~ISceneCell() = default;
    virtual uint32_t GetCellID() const = 0;
    virtual SceneCellGroup* GetParentGroup() const = 0;
};
static_assert(sizeof(ISceneCell) == 0x04, "cdc::ISceneCell size mismatch");

// PDB TI: 0x1c35 / size: 0xb0 (176 bytes)
// Full retail decompilation deferred to Batch 12C (SceneCell.obj).
class SceneCell : public ISceneCell, public SceneCellContainer {
public:
    SceneCell();
    explicit SceneCell(SceneCellGroup* pCellGroup);
    ~SceneCell() override = default;

    uint32_t GetCellID() const override { return m_cellID; }
    SceneCellGroup* GetParentGroup() const override { return m_pCellGroup; }
    void SetCellID(uint32_t id) { m_cellID = id; }
    void SetParentGroup(SceneCellGroup* group) { m_pCellGroup = group; }
    void SetBounds(const Vector3& minB, const Vector3& maxB);

    void Translate(const Vector& delta);
    void AddEntity(SceneEntity* pEntity);
    void RemoveEntity(SceneEntity* pEntity);
    void UpdateStaticLightingForEntity(SceneEntity* pEntity);
    void AddLight(SceneLight* pLight);
    void RemoveLight(SceneLight* pLight);
    void RemoveStaticLight(SceneLight* pLight);
    void FlushStaticLights();
    void ProcessStaticLight(SceneLight* pLight, const CullingFrustum* pFrustum);
    void ProcessDynamicLight(
        SceneLight* pLight,
        const CullingFrustum* pFrustum,
        uint32_t lightMask,
        Array<SceneEntity*>& outEntities);
    void FindDynamicEntities(
        SceneLight* pLight,
        uint32_t lightMask,
        Array<SceneEntity*>& outEntities);
    void TraverseFromCamera(
        const Vector& eye,
        const CullingFrustum& frustum,
        Array<SceneEntity*>& outEntities,
        Array<SceneCell*>& outCells,
        Array<SceneLight*>& outLights);
    void DrawTerrain(
        IRenderDevice* pRenderDevice,
        const CullingFrustum& frustum,
        ISceneTerrainCallback* pCallback);

private:
    SceneCellGroup* m_pCellGroup; // 0x18
    uint32_t m_cellID;            // 0x1c
    Vector3 m_boundsMin;          // 0x20
    Vector3 m_boundsMax;          // 0x30
    uint32_t m_visFrame;          // 0x40
    uint32_t m_cellFlags;         // 0x44
    uint8_t m_pad48[0x68];        // 0x48..0xaf
};
static_assert(sizeof(SceneCell) == 0xb0, "cdc::SceneCell size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENECELL_H
