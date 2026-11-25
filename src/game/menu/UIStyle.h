#ifndef GAME_MENU_UISTYLE_H
#define GAME_MENU_UISTYLE_H

#include <cstddef>
#include <cstdint>

struct UIAnimGroupSets;

// PDB TI: 0x99e1 / size: 0x18 (24 bytes)
struct UIStyleText {
    unsigned char textAlign;    // 0x00
    uint8_t pad01;              // 0x01
    unsigned char lineLeading;  // 0x02
    uint8_t pad03;              // 0x03
    float wrapWidth;            // 0x04
    unsigned int color;         // 0x08
    float scaleX;               // 0x0c
    float scaleY;               // 0x10
    UIAnimGroupSets* animGroup; // 0x14

    void SetDefault(); // PDB: 0x004f9eb0
};
static_assert(sizeof(UIStyleText) == 0x18, "UIStyleText size mismatch");

#endif // GAME_MENU_UISTYLE_H
