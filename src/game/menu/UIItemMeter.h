#ifndef GAME_MENU_UIITEMMETER_H
#define GAME_MENU_UIITEMMETER_H

#include "game/menu/UIItem.h"

// PDB TI: 0x9a9e / size: 0x14 (20 bytes)
struct UIMeterColorRange {
    uint16_t triggerFadeGroup;  // 0x00
    uint16_t pad;               // 0x02
    float lessEqualPercent;     // 0x04
    unsigned int color;         // 0x08
    float flashTime;            // 0x0c
    float currFlashTime;        // 0x10
};
static_assert(sizeof(UIMeterColorRange) == 0x14, "UIMeterColorRange size mismatch");

// PDB TI: 0x9aa5 / size: 0x1c (28 bytes)
struct UIMeterChangeAnim {
    unsigned int color;       // 0x00
    float oldValue;           // 0x04
    float gameValue;          // 0x08
    float timerDelay;         // 0x0c
    float decRate;            // 0x10
    float initialDecDelay;    // 0x14
    float interruptDecDelay;  // 0x18
};
static_assert(sizeof(UIMeterChangeAnim) == 0x1c, "UIMeterChangeAnim size mismatch");

// PDB TI: 0x9ab0 / size: 0x58 (88 bytes)
struct UIItemMeter : public UIItem {
    uint8_t fadeGroupID;            // 0x08
    uint8_t padc;                   // 0x09
    uint16_t meterFlags;            // 0x0a
    uint16_t gameValue;             // 0x0c
    uint16_t maxGameValue;          // 0x0e
    uint16_t pad;                   // 0x10
    uint16_t anchorZ;               // 0x12
    float anchorX;                  // 0x14
    float anchorY;                  // 0x18
    float length;                   // 0x1c
    float thickness;                // 0x20
    float tileU;                    // 0x24
    float tileV;                    // 0x28
    float wideXOffset;              // 0x2c
    float increment;                // 0x30
    float minValue;                 // 0x34
    float maxValue;                 // 0x38
    int textureID;                  // 0x3c
    unsigned int color;             // 0x40
    unsigned int resetColor;        // 0x44
    UIItem* backgroundItems;        // 0x48
    int editValueSoundID;           // 0x4c
    UIMeterChangeAnim* changeAnim;  // 0x50
    int colorRangeCount;            // 0x54

    UIMeterColorRange** GetColorRanges()
    {
        return reinterpret_cast<UIMeterColorRange**>(this + 1);
    }

    void SetVirtualTable();                 // PDB: 0x004eed60
    void ProcessMeter(int ctrl);            // PDB: 0x004eed80
    void DrawMeter(float offX, float offY); // PDB: 0x004eeec0
};
static_assert(sizeof(UIItemMeter) == 0x58, "UIItemMeter size mismatch");

#endif // GAME_MENU_UIITEMMETER_H
