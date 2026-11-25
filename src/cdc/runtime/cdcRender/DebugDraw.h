#ifndef CDC_RENDER_DEBUGDRAW_H
#define CDC_RENDER_DEBUGDRAW_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

namespace cdc {

void RenderDebugDraw_Line(const Vector3& a, const Vector3& b, uint32_t color);
void RenderDebugDraw_Box(const Vector3& minB, const Vector3& maxB, uint32_t color);
void RenderDebugDraw_Sphere(const Vector3& center, float radius, uint32_t color);

} // namespace cdc

#endif // CDC_RENDER_DEBUGDRAW_H
