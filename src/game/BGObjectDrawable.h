#ifndef GAME_BGOBJECTDRAWABLE_H
#define GAME_BGOBJECTDRAWABLE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct BGInstance;

namespace cdc {

class IDrawable {
public:
    virtual ~IDrawable() = default;
    virtual void Draw(const Matrix* viewMatrix, uint32_t flags) = 0;
    virtual bool GetBoundingSphere(Vector3* center, float* radius) const = 0;
    virtual bool GetBoundingBox(Vector3* minOut, Vector3* maxOut) const = 0;
    virtual uint32_t GetLightMask() const { return 0xFFFFFFFFu; }
    virtual int GetLightingMode() const { return 0; }
    virtual void DrawToProjector(void* projector) { (void)projector; }
    virtual void DrawWithProjector(void* projector) { (void)projector; }
    virtual void OnEntityRelease() {}
};
static_assert(sizeof(IDrawable) == 0x04, "cdc::IDrawable size mismatch");

} // namespace cdc

// PDB TI: 0x8190 / size: 0x0c (12 bytes)
class BGObjectDrawable : public cdc::IDrawable {
public:
    explicit BGObjectDrawable(BGInstance* bgInstance); // PDB: 0x005c3180
    ~BGObjectDrawable() override = default;

    void Draw(const cdc::Matrix* viewMatrix, uint32_t flags) override; // PDB: 0x005c31e0
    bool GetBoundingSphere(cdc::Vector3* center, float* radius) const override; // PDB: 0x005c3110
    bool GetBoundingBox(cdc::Vector3* minOut, cdc::Vector3* maxOut) const override; // PDB: 0x004c3790
    uint32_t GetLightMask() const override; // PDB: 0x005c3140
    int GetLightingMode() const override;   // PDB: 0x005c3150
    void DrawToProjector(void* projector) override;   // PDB: 0x0055d060
    void DrawWithProjector(void* projector) override; // PDB: 0x0055d060
    void OnEntityRelease() override;                  // PDB: 0x005c3100
    void KillSCI();                                   // PDB: 0x005c3160

private:
    BGInstance* m_bgInstance; // 0x04
    void* m_sceneEntity;      // 0x08
};
static_assert(sizeof(BGObjectDrawable) == 0x0c, "BGObjectDrawable size mismatch");

#endif // GAME_BGOBJECTDRAWABLE_H
