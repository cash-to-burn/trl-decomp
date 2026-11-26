#ifndef GAME_MENU_UISCROLLBAR_H
#define GAME_MENU_UISCROLLBAR_H

#include <cstddef>
#include <cstdint>

struct UIItem;

// PDB TI: 0x9a54 / size: 0x1c (28 bytes)
struct UIScrollbar {
    int16_t scrollbarFlags; // 0x00
    int16_t anchorZ;        // 0x02
    float startAnchorX;     // 0x04
    float startAnchorY;     // 0x08
    float endAnchorX;       // 0x0c
    float endAnchorY;       // 0x10
    int32_t textureID;      // 0x14
    uint32_t color;         // 0x18

    void Draw(UIItem* owner, int startIndex, int endIndex, int totalItems) const; // 0x004f8040 (PDB: 0x004f9b70)
};
static_assert(sizeof(UIScrollbar) == 0x1c, "UIScrollbar size mismatch");
static_assert(offsetof(UIScrollbar, scrollbarFlags) == 0x00, "UIScrollbar::scrollbarFlags offset mismatch");
static_assert(offsetof(UIScrollbar, anchorZ) == 0x02, "UIScrollbar::anchorZ offset mismatch");
static_assert(offsetof(UIScrollbar, startAnchorX) == 0x04, "UIScrollbar::startAnchorX offset mismatch");
static_assert(offsetof(UIScrollbar, startAnchorY) == 0x08, "UIScrollbar::startAnchorY offset mismatch");
static_assert(offsetof(UIScrollbar, endAnchorX) == 0x0c, "UIScrollbar::endAnchorX offset mismatch");
static_assert(offsetof(UIScrollbar, endAnchorY) == 0x10, "UIScrollbar::endAnchorY offset mismatch");
static_assert(offsetof(UIScrollbar, textureID) == 0x14, "UIScrollbar::textureID offset mismatch");
static_assert(offsetof(UIScrollbar, color) == 0x18, "UIScrollbar::color offset mismatch");

#endif // GAME_MENU_UISCROLLBAR_H
