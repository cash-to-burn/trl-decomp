#ifndef CDC_RENDER_DEBUGPRIMITIVES_H
#define CDC_RENDER_DEBUGPRIMITIVES_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

namespace cdc {

void DebugPrimitives_Flush();
void DebugPrimitives_AddLine(const Vector3& a, const Vector3& b, uint32_t color);

} // namespace cdc

#endif // CDC_RENDER_DEBUGPRIMITIVES_H
