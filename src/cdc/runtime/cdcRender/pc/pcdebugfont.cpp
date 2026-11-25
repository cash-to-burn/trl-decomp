#include "cdc/runtime/cdcRender/pc/pcdebugfont.h"

namespace cdc {

PCDebugFont::PCDebugFont() = default;

void PCDebugFont::DrawString(float x, float y, uint32_t color, const char* text)
{
    (void)x;
    (void)y;
    (void)color;
    (void)text;
}

} // namespace cdc
