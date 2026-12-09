#ifndef CDC_SCENE_LIGHT_H
#define CDC_SCENE_LIGHT_H

#include "cdc/runtime/cdcScene/Entity.h"

namespace cdc {

class ISceneLight {
public:
    virtual ~ISceneLight() = default;
    virtual void SetColor(float r, float g, float b) = 0;
    virtual void SetRadius(float radius) = 0;
    virtual float GetRadius() const = 0;
};
static_assert(sizeof(ISceneLight) == 0x04, "cdc::ISceneLight size mismatch");

// PDB TI: 0x1a86 / size: 0x240 (576 bytes)
// Full retail decompilation deferred to Batch 12B (Light.obj);
// fields used by Batch 12A (SceneCellContainer) are placed at exact PDB offsets.
class alignas(16) SceneLight : public SceneEntity, public ISceneLight {
public:
    explicit SceneLight(Scene* scene);
    ~SceneLight() override = default;

    void SetColor(float r, float g, float b) override;
    void SetRadius(float radius) override { m_range = radius; }
    float GetRadius() const override { return m_range; }

    int32_t m_lightIndex;                // 0x134
    void* m_pResource;                   // 0x138
    void* m_pRenderLight;                // 0x13c
    uint32_t m_lightMask;                // 0x140
    float m_range;                       // 0x144
    CellPtrArray m_cellsContainingLight; // 0x148 (0x0c bytes)
    uint8_t m_pad154[0x1c];              // 0x154..0x16f
    CullingMultiVolume m_volume;         // 0x170 (0x70 bytes)
    uint8_t m_pad1e0[0x60];              // 0x1e0..0x23f
};
static_assert(sizeof(SceneLight) == 0x240, "cdc::SceneLight size mismatch");

} // namespace cdc

#endif // CDC_SCENE_LIGHT_H
