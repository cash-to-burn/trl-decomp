#ifndef CDC_SCENE_SCENE_H
#define CDC_SCENE_SCENE_H

#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"
#include "cdc/runtime/cdcScene/Entity.h"
#include "cdc/runtime/cdcScene/Light.h"
#include "cdc/runtime/cdcScene/SceneCell.h"
#include "cdc/runtime/cdcScene/SceneCellGroup.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

// PDB TI: 0xccef / size: 0xc0 (192 bytes in PC retail)
struct alignas(16) RenderViewport {
    float m_vX;                    // 0x00
    float m_vY;                    // 0x04
    float m_vWidth;                // 0x08
    float m_vHeight;               // 0x0c
    float m_vZBufNear;             // 0x10
    float m_vZBufFar;              // 0x14
    float m_vNearClip;             // 0x18
    float m_vFarClip;              // 0x1c
    float m_vFOV;                  // 0x20
    float m_vAspectRatio;          // 0x24
    float m_vOrthoWidth;           // 0x28
    float m_vOrthoHeight;          // 0x2c
    Matrix m_cViewToWorld;         // 0x30 (0x40 bytes)
    uint32_t m_eClearMode;         // 0x70
    float m_clearColor[4];         // 0x74 (0x10 bytes)
    bool m_isRenderToTexture;      // 0x84
    bool m_disableBloom;           // 0x85
    uint8_t m_pad86[2];            // 0x86
    uint32_t m_nTexWidth;          // 0x88
    uint32_t m_nTexHeight;         // 0x8c
    bool m_isKeepTexture;          // 0x90
    bool m_isRenderWaterSurface;   // 0x91
    uint8_t m_pad92[0x0e];         // 0x92..0x9f
    Vector m_waterPlane;           // 0xa0 (0x10 bytes)
    Vector m_preLitModulate;       // 0xb0 (0x10 bytes)

    RenderViewport();
};
static_assert(sizeof(RenderViewport) == 0xc0, "cdc::RenderViewport size mismatch");
static_assert(offsetof(RenderViewport, m_cViewToWorld) == 0x30, "cdc::RenderViewport::m_cViewToWorld offset mismatch");
static_assert(offsetof(RenderViewport, m_waterPlane) == 0xa0, "cdc::RenderViewport::m_waterPlane offset mismatch");
static_assert(offsetof(RenderViewport, m_preLitModulate) == 0xb0, "cdc::RenderViewport::m_preLitModulate offset mismatch");

// Minimal IRenderDevice vtable interface used by cdcScene (exact slot offsets from retail)
class IRenderDevice {
public:
    virtual void Slot00() = 0;
    virtual void Slot04() = 0;
    virtual void Slot08() = 0;
    virtual void Slot0c() = 0;
    virtual void Slot10() = 0;
    virtual void Slot14() = 0;
    virtual void Slot18() = 0;
    virtual void Slot1c() = 0;
    virtual void Slot20() = 0;
    virtual void Slot24() = 0;
    virtual void Slot28() = 0;
    virtual void Slot2c() = 0;
    virtual void Slot30() = 0;
    virtual void Slot34() = 0;
    virtual void Slot38() = 0;
    virtual void Slot3c() = 0;
    virtual void Slot40() = 0;
    virtual void Slot44() = 0;
    virtual void Slot48() = 0;
    virtual void Slot4c() = 0;
    virtual void Slot50() = 0;
    virtual void Slot54() = 0;
    virtual void Slot58() = 0;
    virtual void Slot5c() = 0;
    virtual void Slot60() = 0;
    virtual void Slot64() = 0;
    virtual void Slot68() = 0;
    virtual void Slot6c() = 0;
    virtual void Slot70() = 0;
    virtual void Slot74() = 0;
    virtual void Slot78() = 0;
    virtual void Slot7c() = 0;
    virtual void ClearActiveLights() = 0;                                                         // +0x80
    virtual void SetActiveLights(IRenderLight** ppLights, uint32_t count) = 0;                    // +0x84
    virtual void Slot88() = 0;
    virtual void Slot8c() = 0;
    virtual void Slot90() = 0;
    virtual void Slot94() = 0;
    virtual void Slot98() = 0;
    virtual void Slot9c() = 0;
    virtual void Slota0() = 0;
    virtual void Slota4() = 0;
    virtual void Slota8() = 0;
    virtual void Slotac() = 0;
    virtual void Slotb0() = 0;
    virtual void Slotb4() = 0;
    virtual void Slotb8() = 0;
    virtual void Slotbc() = 0;
    virtual void Slotc0() = 0;
    virtual void Slotc4() = 0;
    virtual IRenderLight* CreateLight(ILightResource* pRes, const Vector& pos, const Vector& dir) = 0; // +0xc8
};

// PDB TI: 0x10e3 / size: 0x04 (4 bytes)
class ISceneTerrainCallback {
public:
    virtual ~ISceneTerrainCallback() = default;                                                   // +0x00
    virtual void BeforeDrawTerrain(ISceneCell* pCell, uint32_t groupIndex) = 0;                   // +0x04
};
static_assert(sizeof(ISceneTerrainCallback) == 0x04, "cdc::ISceneTerrainCallback size mismatch");

// PDB TI: 0x1621 / size: 0xb0 (176 bytes)
struct alignas(16) LightInfo {
    bool lightApproved;              // 0x00
    bool castsShadows;               // 0x01
    uint8_t pad02[2];                // 0x02
    IRenderLight* pRenderLight;      // 0x04
    SceneLight* pLight;              // 0x08
    uint32_t pad0c;                  // 0x0c
    CullingMultiVolume lightVolume;  // 0x10 (0x70 bytes)
    CullingPolytope shadowVolume;    // 0x80 (0x30 bytes)
};
static_assert(sizeof(LightInfo) == 0xb0, "cdc::LightInfo size mismatch");
static_assert(offsetof(LightInfo, lightVolume) == 0x10, "cdc::LightInfo::lightVolume offset mismatch");
static_assert(offsetof(LightInfo, shadowVolume) == 0x80, "cdc::LightInfo::shadowVolume offset mismatch");

// PDB TI: 0x1186 / size: 0x04 (4 bytes)
// Exact retail vtable order (0x00f092d0):
//   +0x00 Release
//   +0x04 Render
//   +0x08 CreateCellGroup
//   +0x0c GetNumCellGroups
//   +0x10 GetCellGroup
//   +0x14 CreateEntity
//   +0x18 CreateLight
//   +0x1c CreateProjector
//   +0x20 SetTerrainCallback
//   +0x24 GetTerrainCallback
//   +0x28 GetGlobalLightMask
//   +0x2c SetGlobalLightMask
//   +0x30 SetBSPProcessingEnabled
//   +0x34 IsBSPProcessingEnabled
//   +0x38 SetCameraCell
//   +0x3c UpdateAllEntities
//   +0x40 Translate
//   +0x44 FlushStaticLightData
//   +0x48 SetUserData
//   +0x4c GetUserData
//   +0x50 ~IScene
class IScene {
public:
    virtual void Release() = 0;
    virtual void Render(const RenderViewport& viewport) = 0;
    virtual ISceneCellGroup* CreateCellGroup(const CellGroupData* pData) = 0;
    virtual uint32_t GetNumCellGroups() const = 0;
    virtual ISceneCellGroup* GetCellGroup(uint32_t index) const = 0;
    virtual ISceneEntity* CreateEntity() = 0;
    virtual ISceneLight* CreateLight(ILightResource* pResource) = 0;
    virtual void* CreateProjector() = 0;
    virtual void SetTerrainCallback(ISceneTerrainCallback* pCallback) = 0;
    virtual ISceneTerrainCallback* GetTerrainCallback() const = 0;
    virtual uint32_t GetGlobalLightMask() const = 0;
    virtual void SetGlobalLightMask(uint32_t mask) = 0;
    virtual void SetBSPProcessingEnabled(bool enabled) = 0;
    virtual bool IsBSPProcessingEnabled() const = 0;
    virtual void SetCameraCell(ISceneCell* pCell) = 0;
    virtual void UpdateAllEntities() = 0;
    virtual void Translate(const Vector& delta) = 0;
    virtual void FlushStaticLightData() = 0;
    virtual void SetUserData(RCObject* pUserData) = 0;
    virtual RCObject* GetUserData() const = 0;
    virtual ~IScene() = default;
};
static_assert(sizeof(IScene) == 0x04, "cdc::IScene size mismatch");

// PDB TI: 0xcce9 / size: 0x6550 (25936 bytes in PC retail)
class alignas(16) Scene : public IScene {
public:
    typedef Array<SceneCellGroup*> CellGroupPtrArray;
    typedef Array<SceneEntity*> EntityPtrArray;
    typedef Array<SceneLight*> LightPtrArray;

    // 0x00ed0bb0 (PDB: 0x00ed34e0 / ??0Scene@cdc@@QAE@PAVIRenderDevice@1@@Z)
    explicit Scene(IRenderDevice* pRenderDevice = nullptr);

    // 0x00ed08a0 (PDB: 0x00ed31d0 / ??1Scene@cdc@@UAE@XZ)
    ~Scene() override;

    // 0x00ed03b0 (PDB: 0x00ed2ce0 / ?Release@Scene@cdc@@UAEXXZ)
    void Release() override;

    // 0x00ed0e30 (PDB: 0x00ed3760 / ?Render@Scene@cdc@@UAEXABURenderViewport@2@@Z)
    void Render(const RenderViewport& viewport) override;

    // 0x00ed1430 (PDB: 0x00ed3d60 / ?CreateCellGroup@Scene@cdc@@UAEPAVISceneCellGroup@2@PBUCellGroupData@2@@Z)
    ISceneCellGroup* CreateCellGroup(const CellGroupData* pData) override;

    // 0x0041e100 (PDB: 0x00420a30 / ?GetNumCellGroups@Scene@cdc@@UBEIXZ)
    uint32_t GetNumCellGroups() const override { return m_cellGroups.size; }

    // 0x00ed06a0 (PDB: 0x00ed2fd0 / ?GetCellGroup@Scene@cdc@@UBEPAVISceneCellGroup@2@I@Z)
    ISceneCellGroup* GetCellGroup(uint32_t index) const override;

    // 0x00ed14b0 (PDB: 0x00ed3de0 / ?CreateEntity@Scene@cdc@@UAEPAVISceneEntity@2@XZ)
    ISceneEntity* CreateEntity() override;

    // 0x00ed1510 / 0x00ed1710 (PDB: 0x00ed3e40 / 0x00ed4040)
    ISceneLight* CreateLight(ILightResource* pResource) override;

    // 0x00410150 (PDB: 0x00412a80 / ?CreateProjector@Scene@cdc@@UAEPAVISceneProjector@2@XZ)
    void* CreateProjector() override { return nullptr; }

    // 0x00ed0a40 (PDB: 0x00ed3370 / ?SetTerrainCallback@Scene@cdc@@UAEXPAVISceneTerrainCallback@2@@Z)
    void SetTerrainCallback(ISceneTerrainCallback* pCallback) override;

    // 0x0041e0e0 (PDB: 0x00420a10 / ?GetTerrainCallback@Scene@cdc@@UBEPAVISceneTerrainCallback@2@XZ)
    ISceneTerrainCallback* GetTerrainCallback() const override { return m_pTerrainCallback; }

    // 0x00ed0a50 (PDB: 0x00ed3380 / ?GetGlobalLightMask@Scene@cdc@@UBEIXZ)
    uint32_t GetGlobalLightMask() const override;

    // 0x00ed0a60 (PDB: 0x00ed3390 / ?SetGlobalLightMask@Scene@cdc@@UAEXI@Z)
    void SetGlobalLightMask(uint32_t mask) override;

    // 0x00ed0a70 (PDB: 0x00ed33a0 / ?SetBSPProcessingEnabled@Scene@cdc@@UAEX_N@Z)
    void SetBSPProcessingEnabled(bool enabled) override;

    // 0x00ed0a80 (PDB: 0x00ed33b0 / ?IsBSPProcessingEnabled@Scene@cdc@@UBE_NXZ)
    bool IsBSPProcessingEnabled() const override;

    // 0x00ed03c0 (PDB: 0x00ed2cf0 / ?SetCameraCell@Scene@cdc@@UAEXPAVISceneCell@2@@Z)
    void SetCameraCell(ISceneCell* pCell) override;

    // 0x00ed06b0 (PDB: 0x00ed2fe0 / ?UpdateAllEntities@Scene@cdc@@UAEXXZ)
    void UpdateAllEntities() override;

    // 0x00ed06e0 (PDB: 0x00ed3010 / ?Translate@Scene@cdc@@UAEXABVVector@2@@Z)
    void Translate(const Vector& delta) override;

    // 0x00ed0ad0 (PDB: 0x00ed3400 / ?FlushStaticLightData@Scene@cdc@@UAEXXZ)
    void FlushStaticLightData() override;

    // 0x00ed0a90 (PDB: 0x00ed33c0 / ?SetUserData@Scene@cdc@@UAEXPAVRCObject@2@@Z)
    void SetUserData(RCObject* pUserData) override;

    // 0x00ed0ac0 (PDB: 0x00ed33f0 / ?GetUserData@Scene@cdc@@UBEPAVRCObject@2@XZ)
    RCObject* GetUserData() const override;

    // Non-virtual retail methods
    // 0x00ed0740 (PDB: 0x00ed3070 / ?UpdateEntity@Scene@cdc@@QAEXPAVSceneEntity@2@@Z)
    void UpdateEntity(SceneEntity* pEntity);

    // 0x00ed07a0 (PDB: 0x00ed30d0 / ?UpdateLight@Scene@cdc@@QAEXPAVSceneLight@2@@Z)
    void UpdateLight(SceneLight* pLight);

    // 0x00ed15b0 (PDB: 0x00ed3ee0 / ?RemoveCellGroup@Scene@cdc@@QAEXPAVSceneCellGroup@2@@Z)
    void RemoveCellGroup(SceneCellGroup* pGroup);

    // 0x00ed1680 (PDB: 0x00ed3fb0 / ?RemoveEntity@Scene@cdc@@QAEXPAVSceneEntity@2@@Z)
    void RemoveEntity(SceneEntity* pEntity);

    // 0x00ed16c0 (PDB: 0x00ed3ff0 / ?RemoveLight@Scene@cdc@@QAEXPAVSceneLight@2@@Z)
    void RemoveLight(SceneLight* pLight);

    IRenderDevice* GetRenderDevice() const { return m_pRenderDevice; }
    uint32_t GetCurrentFrame() const { return m_currentFrame; }
    uint64_t NextUniqueValue() { return ++m_uniqueValue; }

    IRenderDevice* m_pRenderDevice;              // 0x0004
    bool m_bspProcessing;                        // 0x0008
    uint8_t m_pad09[3];                          // 0x0009
    CellGroupPtrArray m_cellGroups;              // 0x000c (0x0c bytes)
    bool m_hasDefaultCellGroup;                  // 0x0018
    uint8_t m_pad19[3];                          // 0x0019
    ISceneTerrainCallback* m_pTerrainCallback;   // 0x001c
    SceneCell* m_cameraCell;                     // 0x0020
    EntityPtrArray m_entities;                   // 0x0024 (0x0c bytes)
    LightPtrArray m_lights;                      // 0x0030 (0x0c bytes)
    uint32_t m_pad3c;                            // 0x003c
    RenderViewport m_viewport;                   // 0x0040 (0xc0 bytes)
    CullingFrustum m_viewFrustum;                // 0x0100 (0x30 bytes)
    uint32_t m_globalLightMask;                  // 0x0130
    uint32_t m_currentFrame;                     // 0x0134
    uint64_t m_uniqueValue;                      // 0x0138
    CullingFrustum m_frustumBuffer[64];          // 0x0140 (0xc00 bytes)
    LightInfo m_dynLightBuffer[64];              // 0x0d40 (0x2c00 bytes)
    LightInfo m_staticLightBuffer[64];           // 0x3940 (0x2c00 bytes)
    RCPtr<RCObject> m_pUserData;                 // 0x6540 (0x04 bytes)
    uint32_t m_pad6544[3];                       // 0x6544..0x654f
};
static_assert(sizeof(Scene) == 0x6550, "cdc::Scene size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENE_H
