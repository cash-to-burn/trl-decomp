#ifndef GAME_MENU_UIITEMRECT_H
#define GAME_MENU_UIITEMRECT_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"

struct UIStyleRect {
    unsigned int color;
    UIAnimGroupSets* animGroup;
};

// PDB TI: 0x9b2d / size: 0x20 (32 bytes)
struct UIItemRectRunData {
    int refCount;              // 0x00
    int resetColor;            // 0x04
    int currColor;             // 0x08
    float alphaMod;            // 0x0c
    float frameTimeRemaining;  // 0x10
    UIAnimRun animRun;         // 0x14
};
static_assert(sizeof(UIItemRectRunData) == 0x20, "UIItemRectRunData size mismatch");

// PDB TI: 0x9b4c / size: 0x50 (80 bytes)
struct UIItemRect : public UIItem {
    signed char alignHorz;          // 0x08
    signed char alignVert;          // 0x09
    signed char regHeightAdjustID;  // 0x0a
    signed char textureListCount;   // 0x0b
    signed char textureIndex;       // 0x0c
    uint8_t fadeGroupID;            // 0x0d
    uint8_t fadeGroupID2;           // 0x0e
    signed char pad1;               // 0x0f
    uint16_t rectFlags;             // 0x10
    uint16_t anchorZ;               // 0x12
    uint16_t hideFnID;              // 0x14
    uint16_t hideFnGameValue;       // 0x16
    int hideFnParam;                // 0x18
    float anchorX;                  // 0x1c
    float anchorY;                  // 0x20
    float wideXOffset;              // 0x24
    float width;                    // 0x28
    float height;                   // 0x2c
    float topLeftU;                 // 0x30
    float topLeftV;                 // 0x34
    float bottomRightU;             // 0x38
    float bottomRightV;             // 0x3c
    int textureID;                  // 0x40
    UIStyleRect* style;             // 0x44
    UIItemRectRunData* runRect;     // 0x48
    float textureAnimSpeed;         // 0x4c

    void SetVirtualTable();                 // PDB: 0x004f0640
    void ProcessRect(int ctrl);             // PDB: 0x004f0650
    void DrawRect(float offX, float offY);  // PDB: 0x004f06c0
};
static_assert(sizeof(UIItemRect) == 0x50, "UIItemRect size mismatch");

#endif // GAME_MENU_UIITEMRECT_H
