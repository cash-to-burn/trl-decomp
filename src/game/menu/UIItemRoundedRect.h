#ifndef GAME_MENU_UIITEMROUNDEDRECT_H
#define GAME_MENU_UIITEMROUNDEDRECT_H

#include "game/menu/UIItemRect.h"

// PDB TI: 0x9b45 / size: 0x4c (76 bytes)
struct UIItemRoundedRect : public UIItem {
    signed char alignHorz;          // 0x08
    signed char alignVert;          // 0x09
    uint8_t fadeGroupID;            // 0x0a
    uint8_t fadeGroupID2;           // 0x0b
    signed char regHeightAdjustID;  // 0x0c
    signed char roundTriCount;      // 0x0d
    uint16_t rectFlags;             // 0x0e
    uint16_t pad;                   // 0x10
    uint16_t anchorZ;               // 0x12
    float anchorX;                  // 0x14
    float anchorY;                  // 0x18
    float wideXOffset;              // 0x1c
    float width;                    // 0x20
    float height;                   // 0x24
    float rwidth;                   // 0x28
    float rheight;                  // 0x2c
    float topLeftU;                 // 0x30
    float topLeftV;                 // 0x34
    float bottomRightU;             // 0x38
    float bottomRightV;             // 0x3c
    int textureID;                  // 0x40
    UIStyleRect* style;             // 0x44
    UIItemRectRunData* runRect;     // 0x48

    void SetVirtualTable();                                                  // PDB: 0x004f0d10
    void DrawRoundedRect(float x, float y, float w, float h, unsigned int c);// PDB: 0x004f0d20
    void DrawRect(float offX, float offY);                                   // PDB: 0x004f0fb0
};
static_assert(sizeof(UIItemRoundedRect) == 0x4c, "UIItemRoundedRect size mismatch");

#endif // GAME_MENU_UIITEMROUNDEDRECT_H
