#ifndef GAME_MENU_UISTYLE_H
#define GAME_MENU_UISTYLE_H

#include <cstddef>
#include <cstdint>

struct UIAnimGroupSets;

// PDB TI: 0x992d
enum UITextAlignment : int {
    kTextAlignLeft = 0,
    kTextAlignCenter = 1,
    kTextAlignRight = 2
};

// PDB TI: 0x99e1 / size: 0x18 (24 bytes)
struct UIStyleText {
    int16_t textAlign;          // 0x00
    int16_t lineLeading;        // 0x02
    float wrapWidth;            // 0x04
    uint32_t color;             // 0x08
    float scaleX;               // 0x0c
    float scaleY;               // 0x10
    UIAnimGroupSets* animGroup; // 0x14

    void SetDefault(); // 0x004f8380 (PDB: 0x004f9eb0)
};
static_assert(sizeof(UIStyleText) == 0x18, "UIStyleText size mismatch");
static_assert(offsetof(UIStyleText, textAlign) == 0x00, "UIStyleText::textAlign offset mismatch");
static_assert(offsetof(UIStyleText, lineLeading) == 0x02, "UIStyleText::lineLeading offset mismatch");
static_assert(offsetof(UIStyleText, wrapWidth) == 0x04, "UIStyleText::wrapWidth offset mismatch");
static_assert(offsetof(UIStyleText, color) == 0x08, "UIStyleText::color offset mismatch");
static_assert(offsetof(UIStyleText, scaleX) == 0x0c, "UIStyleText::scaleX offset mismatch");
static_assert(offsetof(UIStyleText, scaleY) == 0x10, "UIStyleText::scaleY offset mismatch");
static_assert(offsetof(UIStyleText, animGroup) == 0x14, "UIStyleText::animGroup offset mismatch");

#endif // GAME_MENU_UISTYLE_H
