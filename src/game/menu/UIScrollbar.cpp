#include "game/menu/UIScrollbar.h"

#include "game/HUDMeter.h"

// PDB: 0x004f9b70 (UIScrollbar::Draw)
void UIScrollbar::Draw(float scrollFrac, float thumbFrac) const
{
    if (scrollFrac < 0.0f) {
        scrollFrac = 0.0f;
    } else if (scrollFrac > 1.0f) {
        scrollFrac = 1.0f;
    }
    if (thumbFrac < 0.05f) {
        thumbFrac = 0.05f;
    } else if (thumbFrac > 1.0f) {
        thumbFrac = 1.0f;
    }

    float trackW = endAnchorX - startAnchorX;
    float trackH = endAnchorY - startAnchorY;
    float z = static_cast<float>(anchorZ) * (1.0f / 255.0f);

    HUDMeter meter;
    // Track background
    meter.DrawRectARGB(startAnchorX, startAnchorY, trackW, trackH, (color & 0x00FFFFFFu) | 0x40000000u, nullptr, z);

    // Scrollbar thumb
    float thumbH = trackH * thumbFrac;
    float thumbY = startAnchorY + (trackH - thumbH) * scrollFrac;
    meter.DrawRectARGB(startAnchorX, thumbY, trackW, thumbH, color, nullptr, z);
}
