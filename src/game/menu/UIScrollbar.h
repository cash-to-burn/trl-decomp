#ifndef GAME_MENU_UISCROLLBAR_H
#define GAME_MENU_UISCROLLBAR_H

#include <cstddef>
#include <cstdint>

// PDB TI: 0x9a54 / size: 0x1c (28 bytes)
struct UIScrollbar {
    unsigned char scrollbarFlags;   // 0x00
    uint8_t pad01;                  // 0x01
    unsigned char anchorZ;          // 0x02
    uint8_t pad03;                  // 0x03
    float startAnchorX;             // 0x04
    float startAnchorY;             // 0x08
    float endAnchorX;               // 0x0c
    float endAnchorY;               // 0x10
    int textureID;                  // 0x14
    unsigned int color;             // 0x18

    void Draw(float scrollFrac, float thumbFrac) const; // PDB: 0x004f9b70
};
static_assert(sizeof(UIScrollbar) == 0x1c, "UIScrollbar size mismatch");

#endif // GAME_MENU_UISCROLLBAR_H
