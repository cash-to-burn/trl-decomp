#ifndef CDC_SCENE_LIGHT_H
#define CDC_SCENE_LIGHT_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"
#include "cdc/runtime/cdcScene/Entity.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class IRenderLight;
class ILightResource;
class ISceneCell;
class Scene;
class SceneCell;

// Minimal PDB-verified data header returned by ILightResource::GetData() (+0x0c)
struct LightResourceData {
    uint32_t m_type;           // 0x0000 (0=Point, 1=Spot, 2=Directional/Cylinder)
    float m_range;             // 0x0004
    uint8_t m_pad08[0x08];     // 0x0008..0x000f
    float m_outerAngle;        // 0x0010 (radians; tan(m_outerAngle * 0.5f) for Spot)
    float m_radius;            // 0x0014 (for type 2)
    uint8_t m_pad18[0x1834];   // 0x0018..0x184b
    bool m_castsShadows;       // 0x184c
};

// Minimal vtable interface for ILightResource (used by SceneLight::SceneLight)
class ILightResource {
public:
    virtual void Slot00() = 0;
    virtual void Slot04() = 0;
    virtual void Slot08() = 0;
    virtual const LightResourceData* GetData() const = 0; // +0x0c
};

// Minimal vtable interface for IRenderLight (used by SceneLight & Scene)
class IRenderLight {
public:
    virtual void Release() = 0;                           // +0x00
    virtual void Slot04() = 0;
    virtual void Slot08() = 0;
    virtual void Slot0c() = 0;
    virtual void Slot10() = 0;
    virtual void Slot14() = 0;
    virtual void SetMatrix(const Matrix& mat) = 0;        // +0x18
    virtual void SetRange(float range) = 0;               // +0x1c
};

// PDB TI: 0x12a3 / size: 0x04 (4 bytes)
// Inherits ISceneEntity (+0x00..+0x34), adds +0x38..+0x50:
//   +0x38 GetLightResource
//   +0x3c SetRange
//   +0x40 GetRenderLight
//   +0x44 GetCellsContainingLight
//   +0x48 GetLightMask
//   +0x4c SetLightMask
//   +0x50 SetOnlyAffectsCurrentCell
class ISceneLight : public ISceneEntity {
public:
    virtual ILightResource* GetLightResource() const = 0;
    virtual void SetRange(float range) = 0;
    virtual IRenderLight* GetRenderLight() const = 0;
    virtual uint32_t GetCellsContainingLight(Array<ISceneCell*>& outCells) const = 0;
    virtual uint32_t GetLightMask() const = 0;
    virtual void SetLightMask(uint32_t mask) = 0;
    virtual void SetOnlyAffectsCurrentCell(bool onlyCurrent) = 0;
};
static_assert(sizeof(ISceneLight) == 0x04, "cdc::ISceneLight size mismatch");

// PDB TI: 0x1a86 / size: 0x240 (576 bytes)
class alignas(16) SceneLight : public SceneEntity, public ISceneLight {
public:
    typedef Array<SceneCell*> CellPtrArray;
    typedef Array<SceneEntity*> EntityPtrArray;

    enum PortalVisibility : uint32_t {
        kPortalOutside = 0,
        kPortalNoVertexInside = 1,
        kPortalVisible = 2,
    };

    // 0x00ecff70 (PDB: 0x00ed28a0 / ??0SceneLight@cdc@@QAE@PAVScene@1@PAVILightResource@1@@Z)
    SceneLight(Scene* pScene, ILightResource* pResource);

    // 0x00ecf7e0 (PDB: 0x00ed20f0 / ??1SceneLight@cdc@@UAE@XZ)
    ~SceneLight() override;

    // ISceneEntity overrides (shared across both bases)
    // 0x00ed0190 (PDB: 0x00ed2ac0 / ?SetMatrix@SceneLight@cdc@@UAEXABVMatrix@2@@Z)
    void SetMatrix(const Matrix& mat) override;

    // 0x00ecebe0 (via SceneEntity::GetMatrix)
    const Matrix& GetMatrix() const override { return SceneEntity::GetMatrix(); }

    // 0x00ecf920
    void SetDrawable(IDrawable* pDrawable) override { SceneEntity::SetDrawable(pDrawable); }

    // 0x00ecec00
    IDrawable* GetDrawable() const override { return SceneEntity::GetDrawable(); }

    // 0x00ecf930
    void Update() override { SceneEntity::Update(); }

    // 0x00ecfc60 (PDB: 0x00ed2590 / ?SetMoveState@SceneLight@cdc@@UAEXW4MoveState@ISceneEntity@2@@Z)
    void SetMoveState(MoveState state) override;

    // 0x00ed3e80
    MoveState GetMoveState() const override { return SceneEntity::GetMoveState(); }

    // 0x00ed01c0 (PDB: 0x00ed2af0 / ?SetEnabled@SceneLight@cdc@@UAEX_N@Z)
    void SetEnabled(bool enabled) override;

    // 0x00ecebf0
    bool IsEnabled() const override { return SceneEntity::IsEnabled(); }

    // 0x00ed02b0 (PDB: 0x00ed2be0 / ?SetCell@SceneLight@cdc@@UAEXPAVISceneCell@2@@Z)
    void SetCell(ISceneCell* pCell) override;

    // 0x00ecf910
    IScene* GetScene() const override { return SceneEntity::GetScene(); }

    // 0x00ecf940
    uint32_t GetCellsContainingEntity(Array<ISceneCell*>& outCells) const override
    {
        return SceneEntity::GetCellsContainingEntity(outCells);
    }

    // 0x00ecf290
    void Release() override { SceneEntity::Release(); }

    // 0x00ecfa50 (PDB: 0x00ed2380 / ?Translate@SceneLight@cdc@@UAEXABVVector@2@@Z)
    void Translate(const Vector& delta) override;

    // ISceneLight overrides
    // 0x0041e0f0 (PDB: 0x00420a20 / ?GetLightResource@SceneLight@cdc@@UBEPAVILightResource@2@XZ)
    ILightResource* GetLightResource() const override { return m_pResource; }

    // 0x00ed0280 (PDB: 0x00ed2bb0 / ?SetRange@SceneLight@cdc@@UAEXM@Z)
    void SetRange(float range) override;

    // 0x0041e100 (PDB: 0x00420a30 / ?GetRenderLight@SceneLight@cdc@@UBEPAVIRenderLight@2@XZ)
    IRenderLight* GetRenderLight() const override { return m_pRenderLight; }

    // 0x00ed02e0 (PDB: 0x00ed2c10 / ?GetCellsContainingLight@SceneLight@cdc@@UBEIAAV?$Array@PAVISceneCell@cdc@@@2@@Z)
    uint32_t GetCellsContainingLight(Array<ISceneCell*>& outCells) const override;

    // 0x00416ee0 (PDB: 0x00419810 / ?GetLightMask@SceneLight@cdc@@UBEIXZ)
    uint32_t GetLightMask() const override { return m_lightMask; }

    // 0x00ecf900 (PDB: 0x00ed2210 / ?SetLightMask@SceneLight@cdc@@UAEXI@Z)
    void SetLightMask(uint32_t mask) override;

    // 0x00ecf2a0 (PDB: 0x00ed1b90 / ?SetOnlyAffectsCurrentCell@SceneLight@cdc@@UAEX_N@Z)
    void SetOnlyAffectsCurrentCell(bool onlyCurrent) override;

    // Non-virtual retail methods
    // 0x00ecf2b0 (PDB: 0x00ed1ba0 / ?PrepareLightForFrame@SceneLight@cdc@@QAEXXZ)
    void PrepareLightForFrame();

    // 0x00ecf540 (PDB: 0x00ed1e50 / ?CreateShadowVolume@SceneLight@cdc@@QAEXABVCullingFrustum@2@@Z)
    void CreateShadowVolume(const CullingFrustum& frustum);

    // 0x00ecf9f0 (PDB: 0x00ed2320 / ?FindDynamicEntities@SceneLight@cdc@@QAEXAAV?$Array@PAVSceneEntity@cdc@@@2@@Z)
    void FindDynamicEntities(EntityPtrArray& outEntities);

    // 0x00ecfa80 (PDB: 0x00ed23b0 / ?RemoveLightCell@SceneLight@cdc@@QAEXPAVSceneCell@2@@Z)
    void RemoveLightCell(SceneCell* pCell);

    // 0x00ecfae0 (PDB: 0x00ed2410 / ?RemoveStaticEntity@SceneLight@cdc@@QAEXPAVSceneEntity@2@@Z)
    void RemoveStaticEntity(SceneEntity* pEntity);

    // 0x00ecfb40 (PDB: 0x00ed2470 / ?GenerateFrustumFromPortal@SceneLight@cdc@@QAE?AW4PortalVisibility@12@AAVCullingFrustum@2@ABVScenePortal@2@@Z)
    PortalVisibility GenerateFrustumFromPortal(CullingFrustum& outFrustum, const ScenePortal& portal);

    // 0x00ecfd60 (PDB: 0x00ed2690 / ?UpdateData@SceneLight@cdc@@QAEX_N@Z)
    void UpdateData(bool cellChanged);

    int32_t m_lightIndex;                  // 0x134
    ILightResource* m_pResource;           // 0x138
    IRenderLight* m_pRenderLight;          // 0x13c
    uint32_t m_lightMask;                  // 0x140
    float m_range;                         // 0x144
    CellPtrArray m_cellsContainingLight;   // 0x148 (0x0c bytes)
    bool m_dontTraverse;                   // 0x154
    uint8_t m_pad155[3];                   // 0x155
    uint32_t m_lightType;                  // 0x158
    float m_radiusValue;                   // 0x15c
    bool m_castsShadows;                   // 0x160
    uint8_t m_pad161[0x0f];                // 0x161..0x16f
    CullingMultiVolume m_volume;           // 0x170 (0x70 bytes; PDB: m_lightVolume)
    SceneCell* m_pCellContainingOrigin;    // 0x1e0
    uint32_t m_lastLightFrameIndex;        // 0x1e4
    CullingPolytope m_shadowVolume;        // 0x1e8 (0x30 bytes)
    uint64_t m_lightCheckValue;            // 0x218 (0x08 bytes)
    bool m_lightVisible;                   // 0x220
    bool m_lightApproved;                  // 0x221
    uint8_t m_pad222[6];                   // 0x222..0x227
    uint64_t m_lastUniqueValue;            // 0x228 (0x08 bytes)
    EntityPtrArray m_visibleStaticEntities;// 0x230 (0x0c bytes)
    uint32_t m_pad23c;                     // 0x23c..0x23f
};
static_assert(sizeof(SceneLight) == 0x240, "cdc::SceneLight size mismatch");

} // namespace cdc

#endif // CDC_SCENE_LIGHT_H
