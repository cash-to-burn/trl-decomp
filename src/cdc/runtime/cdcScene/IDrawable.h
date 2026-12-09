#pragma once

#ifndef CDC_SCENE_IDRAWABLE_H
#define CDC_SCENE_IDRAWABLE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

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

#endif // CDC_SCENE_IDRAWABLE_H
