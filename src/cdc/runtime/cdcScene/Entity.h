#ifndef CDC_SCENE_ENTITY_H
#define CDC_SCENE_ENTITY_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class IDrawable;
class Scene;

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
class SceneEntity : public ISceneEntity {
public:
    explicit SceneEntity(Scene* scene);
    ~SceneEntity() override = default;

    void SetDrawable(IDrawable* drawable) override { m_drawable = drawable; }
    IDrawable* GetDrawable() const override { return m_drawable; }
    void SetMatrix(const Matrix& mat) override { m_matrix = mat; }
    const Matrix& GetMatrix() const override { return m_matrix; }
    void SetEnabled(bool enabled) override { m_enabled = enabled; }
    bool IsEnabled() const override { return m_enabled; }

protected:
    Scene* m_scene;          // 0x004
    IDrawable* m_drawable;   // 0x008
    bool m_enabled;          // 0x00c
    uint8_t m_pad0d[3];      // 0x00d
    Matrix m_matrix;         // 0x010 (0x40 bytes)
    Vector3 m_boundsMin;     // 0x050
    Vector3 m_boundsMax;     // 0x060
    uint32_t m_entityFlags;  // 0x070
    uint32_t m_visFrame;     // 0x074
    uint8_t m_pad78[0xb8];   // 0x078..0x12f
};
static_assert(sizeof(SceneEntity) == 0x130, "cdc::SceneEntity size mismatch");

} // namespace cdc

#endif // CDC_SCENE_ENTITY_H
