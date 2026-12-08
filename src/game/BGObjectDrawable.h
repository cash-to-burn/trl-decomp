#ifndef GAME_BGOBJECTDRAWABLE_H
#define GAME_BGOBJECTDRAWABLE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct BGInstance;

namespace cdc {

class ISceneLight;

// Retail vtable: 0x00f065d8 (10 slots, 0x00..0x24)
class IDrawable {
public:
    virtual void OnEntityRelease() = 0;                                                         // +0x00
    virtual bool GetBoundingSphere(Vector* center, float* radius) const = 0;                    // +0x04
    virtual bool GetBoundingBox(Vector* minOut, Vector* maxOut) const = 0;                      // +0x08
    virtual uint32_t GetLightingMode() const = 0;                                               // +0x0c
    virtual uint32_t GetLightMask() const = 0;                                                  // +0x10
    virtual void Draw(const Matrix& mat, bool flag) = 0;                                        // +0x14
    virtual void DrawShadow(const Matrix& mat, const ISceneLight& light, bool b1, bool b2) = 0; // +0x18
    virtual void DrawToProjector(const Matrix& mat, bool flag) = 0;                             // +0x1c
    virtual void DrawWithProjector(const Matrix& mat, bool flag) = 0;                           // +0x20
    virtual ~IDrawable() = default;                                                             // +0x24
};
static_assert(sizeof(IDrawable) == 0x04, "cdc::IDrawable size mismatch");

} // namespace cdc

// PDB TI: 0x8190 / size: 0x0c (12 bytes) / Retail vtable: 0x00f06600
class BGObjectDrawable : public cdc::IDrawable {
public:
    // Retail: 0x005c09e0 | PDB: 0x005c3180
    explicit BGObjectDrawable(BGInstance* bgInstance);

    // Retail: 0x005c0a00 | PDB: 0x005c31a0
    ~BGObjectDrawable() override;

    // Retail: 0x005c0c20 | PDB: 0x005c3100
    void OnEntityRelease() override;

    // Retail: 0x005c0970 | PDB: 0x005c3110
    bool GetBoundingSphere(cdc::Vector* center, float* radius) const override;

    // Retail: 0x005e2a40 | PDB: 0x004c3790
    bool GetBoundingBox(cdc::Vector* minOut, cdc::Vector* maxOut) const override;

    // Retail: 0x005c09b0 | PDB: 0x005c3150
    uint32_t GetLightingMode() const override;

    // Retail: 0x005c09a0 | PDB: 0x005c3140
    uint32_t GetLightMask() const override;

    // Retail: 0x005c0a40 | PDB: 0x005c31e0
    void Draw(const cdc::Matrix& mat, bool flag) override;

    // Retail: 0x005c0b00 | PDB: 0x005c32a0
    void DrawShadow(const cdc::Matrix& mat, const cdc::ISceneLight& light, bool b1, bool b2) override;

    // Retail: 0x004693a0 | PDB: 0x0055d060
    void DrawToProjector(const cdc::Matrix& mat, bool flag) override;

    // Retail: 0x004693a0 | PDB: 0x0055d060
    void DrawWithProjector(const cdc::Matrix& mat, bool flag) override;

    // Retail: 0x005c09c0 | PDB: 0x005c3160
    void KillSCI();

private:
    /* 0x04 */ BGInstance* m_bgInstance;
    /* 0x08 */ void* m_sci; // cdc::ShadowCasterInstance*
};
static_assert(sizeof(BGObjectDrawable) == 0x0c, "BGObjectDrawable size mismatch");

#endif // GAME_BGOBJECTDRAWABLE_H
