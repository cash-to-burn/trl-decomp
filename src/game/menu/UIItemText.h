#ifndef GAME_MENU_UIITEMTEXT_H
#define GAME_MENU_UIITEMTEXT_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"
#include "game/menu/UIStyle.h"

struct UIItemStaticTextRun {
    int refCount;            // 0x00
    unsigned int resetColor; // 0x04
    unsigned int currColor;  // 0x08
    float alphaMod;          // 0x0c
    UIAnimRun animRun;       // 0x10
};

// PDB TI: 0x9af9 / size: 0x24 (36 bytes)
struct UIItemStaticText : public UIItem {
    uint8_t fadeGroupID;          // 0x08
    uint8_t fadeGroupID2;         // 0x09
    uint16_t textID;              // 0x0a
    uint16_t textFlags;           // 0x0c
    uint16_t registerHeight;      // 0x0e
    float anchorX;                // 0x10
    float anchorY;                // 0x14
    float wideXOffset;            // 0x18
    UIStyleText* style;           // 0x1c
    UIItemStaticTextRun* runText; // 0x20

    void SetVirtualTable();                  // PDB: 0x004f2b10
    void SetColor(unsigned int color);       // PDB: 0x004f2b20
    void ResetColor();                       // PDB: 0x004f2b40
    void DrawTextA(float offX, float offY);  // PDB: 0x004f2b60
    void NoDrawTextUpdateAnim();             // PDB: 0x004f3920
};
static_assert(sizeof(UIItemStaticText) == 0x24, "UIItemStaticText size mismatch");

// PDB TI: 0x9aed / size: 0x30 (48 bytes)
struct UIItemDynamicText : public UIItemStaticText {
    signed char dontFormatOrAllocate; // 0x24
    signed char usedAllocTextSize;    // 0x25
    uint16_t gameTextID;              // 0x26
    uint16_t registeredDataID;        // 0x28
    uint16_t allocTextSize;           // 0x2a
    char* allocText;                  // 0x2c

    void SetVirtualTable();                  // PDB: 0x004f3540
    void ProcessText(int ctrl);              // PDB: 0x004f3550
    void DrawTextA(float offX, float offY);  // PDB: 0x004f3660
    void NoDrawTextUpdateAnim();             // PDB: 0x004f3920
};
static_assert(sizeof(UIItemDynamicText) == 0x30, "UIItemDynamicText size mismatch");

#endif // GAME_MENU_UIITEMTEXT_H
