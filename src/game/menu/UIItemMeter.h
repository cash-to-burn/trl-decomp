#ifndef GAME_MENU_UIITEMMETER_H
#define GAME_MENU_UIITEMMETER_H

#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIInitInfo;
struct UIMenu;

// PDB TI: 0x9a9e / size: 0x14 (20 bytes)
struct UIMeterColorRange {
    int16_t  triggerFadeGroup;  // +0x00
    uint16_t pad;               // +0x02
    float    lessEqualPercent;  // +0x04
    uint32_t color;             // +0x08
    float    flashTime;         // +0x0c
    float    currFlashTime;     // +0x10
};

static_assert(sizeof(UIMeterColorRange) == 0x14, "UIMeterColorRange size mismatch");
static_assert(offsetof(UIMeterColorRange, triggerFadeGroup) == 0x00, "UIMeterColorRange::triggerFadeGroup offset mismatch");
static_assert(offsetof(UIMeterColorRange, lessEqualPercent) == 0x04, "UIMeterColorRange::lessEqualPercent offset mismatch");
static_assert(offsetof(UIMeterColorRange, color)            == 0x08, "UIMeterColorRange::color offset mismatch");
static_assert(offsetof(UIMeterColorRange, flashTime)        == 0x0c, "UIMeterColorRange::flashTime offset mismatch");
static_assert(offsetof(UIMeterColorRange, currFlashTime)    == 0x10, "UIMeterColorRange::currFlashTime offset mismatch");

// PDB TI: 0x9aa5 / size: 0x1c (28 bytes)
struct UIMeterChangeAnim {
    uint32_t color;              // +0x00
    float    oldValue;           // +0x04
    float    gameValue;          // +0x08
    float    timerDelay;         // +0x0c
    float    decRate;            // +0x10
    float    initialDecDelay;    // +0x14
    float    interruptDecDelay;  // +0x18

    void Update(float newVal);   // Retail: 0x004ed360 | PDB: 0x004eeba0
};

static_assert(sizeof(UIMeterChangeAnim) == 0x1c, "UIMeterChangeAnim size mismatch");
static_assert(offsetof(UIMeterChangeAnim, color)             == 0x00, "UIMeterChangeAnim::color offset mismatch");
static_assert(offsetof(UIMeterChangeAnim, oldValue)          == 0x04, "UIMeterChangeAnim::oldValue offset mismatch");
static_assert(offsetof(UIMeterChangeAnim, gameValue)         == 0x08, "UIMeterChangeAnim::gameValue offset mismatch");
static_assert(offsetof(UIMeterChangeAnim, timerDelay)        == 0x0c, "UIMeterChangeAnim::timerDelay offset mismatch");
static_assert(offsetof(UIMeterChangeAnim, decRate)           == 0x10, "UIMeterChangeAnim::decRate offset mismatch");
static_assert(offsetof(UIMeterChangeAnim, initialDecDelay)   == 0x14, "UIMeterChangeAnim::initialDecDelay offset mismatch");
static_assert(offsetof(UIMeterChangeAnim, interruptDecDelay) == 0x18, "UIMeterChangeAnim::interruptDecDelay offset mismatch");

// PDB TI: 0x9ab0 / size: 0x58 (88 bytes)
struct UIItemMeter : public UIItem {
    uint8_t            fadeGroupID;      // +0x08
    uint8_t            padc;             // +0x09
    uint16_t           meterFlags;       // +0x0a (bit 9=hideBgWhenEmpty, 10=noPosScale, 11=noWideScale, 12=swapUV, 13=invertDir, 14=reverseAlign, 15=vertical)
    int16_t            gameValue;        // +0x0c
    int16_t            maxGameValue;     // +0x0e
    uint16_t           pad;              // +0x10
    int16_t            anchorZ;          // +0x12
    float              anchorX;          // +0x14
    float              anchorY;          // +0x18
    float              length;           // +0x1c
    float              thickness;        // +0x20
    float              tileU;            // +0x24
    float              tileV;            // +0x28
    float              wideXOffset;      // +0x2c
    float              increment;        // +0x30
    float              minValue;         // +0x34
    float              maxValue;         // +0x38
    int32_t            textureID;        // +0x3c
    uint32_t           color;            // +0x40
    uint32_t           resetColor;       // +0x44
    UIItem*            backgroundItems;  // +0x48
    int32_t            editValueSoundID; // +0x4c
    UIMeterChangeAnim* changeAnim;       // +0x50
    int32_t            colorRangeCount;  // +0x54

    UIMeterColorRange** GetColorRanges()
    {
        return reinterpret_cast<UIMeterColorRange**>(this + 1);
    }

    void SetVirtualTable();                  // Retail: 0x004ed520 | PDB: 0x004eed60
    int  ProcessMeter(UIMenu* menu, int ctrl); // Retail: 0x004ed540 | PDB: 0x004eed80
    void DrawMeter(UIDrawInfo* drawInfo);    // Retail: 0x004ed680 | PDB: 0x004eeec0
};

static_assert(sizeof(UIItemMeter) == 0x58, "UIItemMeter size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemMeter, fadeGroupID)      == 0x08, "UIItemMeter::fadeGroupID offset mismatch");
static_assert(offsetof(UIItemMeter, meterFlags)       == 0x0a, "UIItemMeter::meterFlags offset mismatch");
static_assert(offsetof(UIItemMeter, gameValue)        == 0x0c, "UIItemMeter::gameValue offset mismatch");
static_assert(offsetof(UIItemMeter, maxGameValue)     == 0x0e, "UIItemMeter::maxGameValue offset mismatch");
static_assert(offsetof(UIItemMeter, anchorZ)          == 0x12, "UIItemMeter::anchorZ offset mismatch");
static_assert(offsetof(UIItemMeter, anchorX)          == 0x14, "UIItemMeter::anchorX offset mismatch");
static_assert(offsetof(UIItemMeter, anchorY)          == 0x18, "UIItemMeter::anchorY offset mismatch");
static_assert(offsetof(UIItemMeter, length)           == 0x1c, "UIItemMeter::length offset mismatch");
static_assert(offsetof(UIItemMeter, thickness)        == 0x20, "UIItemMeter::thickness offset mismatch");
static_assert(offsetof(UIItemMeter, tileU)            == 0x24, "UIItemMeter::tileU offset mismatch");
static_assert(offsetof(UIItemMeter, tileV)            == 0x28, "UIItemMeter::tileV offset mismatch");
static_assert(offsetof(UIItemMeter, wideXOffset)      == 0x2c, "UIItemMeter::wideXOffset offset mismatch");
static_assert(offsetof(UIItemMeter, increment)        == 0x30, "UIItemMeter::increment offset mismatch");
static_assert(offsetof(UIItemMeter, minValue)         == 0x34, "UIItemMeter::minValue offset mismatch");
static_assert(offsetof(UIItemMeter, maxValue)         == 0x38, "UIItemMeter::maxValue offset mismatch");
static_assert(offsetof(UIItemMeter, textureID)        == 0x3c, "UIItemMeter::textureID offset mismatch");
static_assert(offsetof(UIItemMeter, color)            == 0x40, "UIItemMeter::color offset mismatch");
static_assert(offsetof(UIItemMeter, resetColor)       == 0x44, "UIItemMeter::resetColor offset mismatch");
static_assert(offsetof(UIItemMeter, backgroundItems)  == 0x48, "UIItemMeter::backgroundItems offset mismatch");
static_assert(offsetof(UIItemMeter, editValueSoundID) == 0x4c, "UIItemMeter::editValueSoundID offset mismatch");
static_assert(offsetof(UIItemMeter, changeAnim)       == 0x50, "UIItemMeter::changeAnim offset mismatch");
static_assert(offsetof(UIItemMeter, colorRangeCount)  == 0x54, "UIItemMeter::colorRangeCount offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool UIItemMeter_Init(UIItem* item, UIInitInfo* initInfo);      // Retail: 0x004ed440 | PDB: 0x004eec80
void UIItemMeter_Destroy(UIItem* item);                         // Retail: 0x004ed490 | PDB: 0x004eecd0
void UIItemMeter_DoFront(UIItem* item);                         // Retail: 0x004ed4b0 | PDB: 0x004eecf0
void UIItemMeter_DoBack(UIItem* item, bool b);                  // Retail: 0x004ed4d0 | PDB: 0x004eed10
void UIItemMeter_SetColor(UIItem* item, uint32_t color);        // Retail: 0x004ed4f0 | PDB: 0x004eed30
void UIItemMeter_ResetColor(UIItem* item);                      // Retail: 0x004ed510 | PDB: 0x004eed50
int  UIItemMeter_Process(UIItem* item, UIMenu* menu, int ctrl); // Retail: 0x004ee120 | PDB: 0x004ef960
void UIItemMeter_Draw(UIItem* item, UIDrawInfo* drawInfo);      // Retail: 0x004ee140 | PDB: 0x004ef980

#endif // GAME_MENU_UIITEMMETER_H
