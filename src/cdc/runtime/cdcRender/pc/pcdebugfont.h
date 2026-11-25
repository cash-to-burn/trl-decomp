#ifndef CDC_RENDER_PC_PCDEBUGFONT_H
#define CDC_RENDER_PC_PCDEBUGFONT_H

#include <cstdint>

namespace cdc {

class PCDebugFont {
public:
    PCDebugFont();
    void DrawString(float x, float y, uint32_t color, const char* text);
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCDEBUGFONT_H
