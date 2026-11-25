#include "cdc/runtime/cdcRender/DebugPrimitives.h"

namespace cdc {

static uint32_t s_debugLineCount = 0;

void DebugPrimitives_Flush()
{
    s_debugLineCount = 0;
}

void DebugPrimitives_AddLine(const Vector3& a, const Vector3& b, uint32_t color)
{
    (void)a;
    (void)b;
    (void)color;
    ++s_debugLineCount;
}

} // namespace cdc
