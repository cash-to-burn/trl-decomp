#ifndef GAME_MENU_UIITEMRRECTOUTLINE_H
#define GAME_MENU_UIITEMRRECTOUTLINE_H

#include "game/menu/UIItemRect.h"

// PDB TI: 0x9b3a / size: 0x50 (80 bytes)
struct UIItemRRectOutline : public UIItem {
    signed char alignHorz;          // 0x08
    signed char alignVert;          // 0x09
    uint8_t fadeGroupID;            // 0x0a
    uint8_t fadeGroupID2;           // 0x0b
    signed char regHeightAdjustID;  // 0x0c
    signed char roundQuadCount;     // 0x0d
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
    float thickness;                // 0x30
    float topLeftU;                 // 0x34
    float topLeftV;                 // 0x38
    float bottomRightU;             // 0x3c
    float bottomRightV;             // 0x40
    int textureID;                  // 0x44
    UIStyleRect* style;             // 0x48
    UIItemRectRunData* runRect;     // 0x4c

    void SetVirtualTable();                                                  // PDB: 0x004f18b0
    void DrawRoundedRect(float x, float y, float w, float h, unsigned int c);// PDB: 0x004f18c0
    void DrawRect(float offX, float offY);                                   // PDB: 0x004f1c70
};
static_assert(sizeof(UIItemRRectOutline) == 0x50, "UIItemRRectOutline size mismatch");

#endif // GAME_MENU_UIITEMRRECTOUTLINE_H
