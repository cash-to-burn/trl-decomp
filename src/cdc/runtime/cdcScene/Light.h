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
class SceneLight : public SceneEntity, public ISceneLight {
public:
    explicit SceneLight(Scene* scene);
    ~SceneLight() override = default;

    void SetColor(float r, float g, float b) override;
    void SetRadius(float radius) override { m_radius = radius; }
    float GetRadius() const override { return m_radius; }

private:
    float m_colorR;          // 0x134
    float m_colorG;          // 0x138
    float m_colorB;          // 0x13c
    float m_radius;          // 0x140
    float m_innerCone;       // 0x144
    float m_outerCone;       // 0x148
    uint32_t m_lightFlags;   // 0x14c
    uint8_t m_pad150[0xf0];  // 0x150..0x23f
};
static_assert(sizeof(SceneLight) == 0x240, "cdc::SceneLight size mismatch");

} // namespace cdc

#endif // CDC_SCENE_LIGHT_H
