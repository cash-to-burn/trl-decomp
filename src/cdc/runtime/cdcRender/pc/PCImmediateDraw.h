#ifndef CDC_RENDER_PC_PCIMMEDIATEDRAW_H
#define CDC_RENDER_PC_PCIMMEDIATEDRAW_H

#include <cstdint>

namespace cdc {

class PCImmediateDraw {
public:
    PCImmediateDraw();
    void Begin();
    void End();
    void DrawQuad2D(float x0, float y0, float x1, float y1, uint32_t color);

private:
    bool m_active;
    uint32_t m_quadCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCIMMEDIATEDRAW_H
