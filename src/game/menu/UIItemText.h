#ifndef GAME_MENU_UIITEMTEXT_H
#define GAME_MENU_UIITEMTEXT_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"
#include "game/menu/UIStyle.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIInitInfo;
struct UIMenu;

// PDB TI: 0x9adb / size: 0x1c (28 bytes)
struct UIItemStaticTextRun {
    const char* text;      // +0x00
    uint32_t    currColor; // +0x04
    float       alphaMod;  // +0x08
    uint32_t    refCount;  // +0x0c
    UIAnimRun   animRun;   // +0x10
};

static_assert(sizeof(UIItemStaticTextRun) == 0x1c, "UIItemStaticTextRun size mismatch");
static_assert(offsetof(UIItemStaticTextRun, text)      == 0x00, "UIItemStaticTextRun::text offset mismatch");
static_assert(offsetof(UIItemStaticTextRun, currColor) == 0x04, "UIItemStaticTextRun::currColor offset mismatch");
static_assert(offsetof(UIItemStaticTextRun, alphaMod)  == 0x08, "UIItemStaticTextRun::alphaMod offset mismatch");
static_assert(offsetof(UIItemStaticTextRun, refCount)  == 0x0c, "UIItemStaticTextRun::refCount offset mismatch");
static_assert(offsetof(UIItemStaticTextRun, animRun)   == 0x10, "UIItemStaticTextRun::animRun offset mismatch");

// PDB TI: 0x9af9 / size: 0x24 (36 bytes)
struct UIItemStaticText : public UIItem {
    uint8_t              fadeGroupID;    // +0x08
    uint8_t              fadeGroupID2;   // +0x09
    int16_t              textID;         // +0x0a
    uint16_t             textFlags;      // +0x0c (bit 14 = regHeightConsumer, bit 15 = noWrap/noWideScale)
    int16_t              registerHeight; // +0x0e
    float                anchorX;        // +0x10
    float                anchorY;        // +0x14
    float                wideXOffset;    // +0x18
    UIStyleText*         style;          // +0x1c
    UIItemStaticTextRun* runText;        // +0x20

    void SetVirtualTable();                             // Retail: 0x004f12e0 | PDB: 0x004f2b10
    void SetColor(uint32_t color);                      // Retail: 0x004f12f0 | PDB: 0x004f2b20
    void ResetColor();                                  // Retail: 0x004f1310 | PDB: 0x004f2b40
    void DrawTextA(UIDrawInfo* drawInfo);               // Retail: 0x004f1330 | PDB: 0x004f2b60
    void NoDrawTextUpdateAnim(UIDrawInfo* drawInfo);    // Retail: 0x004f20f0 | PDB: 0x004f3920
};

static_assert(sizeof(UIItemStaticText) == 0x24, "UIItemStaticText size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemStaticText, fadeGroupID)    == 0x08, "UIItemStaticText::fadeGroupID offset mismatch");
static_assert(offsetof(UIItemStaticText, fadeGroupID2)   == 0x09, "UIItemStaticText::fadeGroupID2 offset mismatch");
static_assert(offsetof(UIItemStaticText, textID)         == 0x0a, "UIItemStaticText::textID offset mismatch");
static_assert(offsetof(UIItemStaticText, textFlags)      == 0x0c, "UIItemStaticText::textFlags offset mismatch");
static_assert(offsetof(UIItemStaticText, registerHeight) == 0x0e, "UIItemStaticText::registerHeight offset mismatch");
static_assert(offsetof(UIItemStaticText, anchorX)        == 0x10, "UIItemStaticText::anchorX offset mismatch");
static_assert(offsetof(UIItemStaticText, anchorY)        == 0x14, "UIItemStaticText::anchorY offset mismatch");
static_assert(offsetof(UIItemStaticText, wideXOffset)    == 0x18, "UIItemStaticText::wideXOffset offset mismatch");
static_assert(offsetof(UIItemStaticText, style)          == 0x1c, "UIItemStaticText::style offset mismatch");
static_assert(offsetof(UIItemStaticText, runText)        == 0x20, "UIItemStaticText::runText offset mismatch");

// PDB TI: 0x9b1f / size: 0x3c (60 bytes)
struct UIItemEditText : public UIItemStaticText {
    uint16_t editTextFlags; // +0x24 (bit 13 = percent, bit 14 = mm:ss, bit 15 = hh:mm:ss)
    int16_t  gameValue;     // +0x26
    float    increment;     // +0x28
    float    minValue;      // +0x2c
    float    maxValue;      // +0x30
    int32_t  allocTextSize; // +0x34
    char*    allocText;     // +0x38

    void SetVirtualTable();              // Retail: 0x004f1600 | PDB: 0x004f2e30
    void UpdateText();                   // Retail: 0x004f1610 | PDB: 0x004f2e40
    void DrawTextA(UIDrawInfo* drawInfo);// Retail: 0x004f1820 | PDB: 0x004f3050
};

static_assert(sizeof(UIItemEditText) == 0x3c, "UIItemEditText size mismatch");
static_assert(offsetof(UIItemEditText, editTextFlags) == 0x24, "UIItemEditText::editTextFlags offset mismatch");
static_assert(offsetof(UIItemEditText, gameValue)     == 0x26, "UIItemEditText::gameValue offset mismatch");
static_assert(offsetof(UIItemEditText, increment)     == 0x28, "UIItemEditText::increment offset mismatch");
static_assert(offsetof(UIItemEditText, minValue)      == 0x2c, "UIItemEditText::minValue offset mismatch");
static_assert(offsetof(UIItemEditText, maxValue)      == 0x30, "UIItemEditText::maxValue offset mismatch");
static_assert(offsetof(UIItemEditText, allocTextSize) == 0x34, "UIItemEditText::allocTextSize offset mismatch");
static_assert(offsetof(UIItemEditText, allocText)     == 0x38, "UIItemEditText::allocText offset mismatch");

// PDB TI: 0x9aed / size: 0x30 (48 bytes)
struct UIItemDynamicText : public UIItemStaticText {
    int8_t  dontFormatOrAllocate; // +0x24
    int8_t  usedAllocTextSize;    // +0x25
    int16_t gameTextID;           // +0x26
    int16_t registeredDataID;     // +0x28
    int16_t allocTextSize;        // +0x2a
    char*   allocText;            // +0x2c

    void SetVirtualTable();                          // Retail: 0x004f1d10 | PDB: 0x004f3540
    int  ProcessText(UIMenu* menu, int ctrl);        // Retail: 0x004f1d20 | PDB: 0x004f3550
    void DrawTextA(UIDrawInfo* drawInfo);            // Retail: 0x004f1e30 | PDB: 0x004f3660
    void NoDrawTextUpdateAnim(UIDrawInfo* drawInfo); // Retail: 0x004f20f0 (ICF) | PDB: 0x004f3920
};

static_assert(sizeof(UIItemDynamicText) == 0x30, "UIItemDynamicText size mismatch");
static_assert(offsetof(UIItemDynamicText, dontFormatOrAllocate) == 0x24, "UIItemDynamicText::dontFormatOrAllocate offset mismatch");
static_assert(offsetof(UIItemDynamicText, usedAllocTextSize)    == 0x25, "UIItemDynamicText::usedAllocTextSize offset mismatch");
static_assert(offsetof(UIItemDynamicText, gameTextID)           == 0x26, "UIItemDynamicText::gameTextID offset mismatch");
static_assert(offsetof(UIItemDynamicText, registeredDataID)     == 0x28, "UIItemDynamicText::registeredDataID offset mismatch");
static_assert(offsetof(UIItemDynamicText, allocTextSize)        == 0x2a, "UIItemDynamicText::allocTextSize offset mismatch");
static_assert(offsetof(UIItemDynamicText, allocText)            == 0x2c, "UIItemDynamicText::allocText offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool             UIItemStaticText_Init(UIItem* item, UIInitInfo* initInfo);   // Retail: 0x004f1170 | PDB: 0x004f29a0
void             UIItemStaticText_Destroy(UIItem* item);                      // Retail: 0x004f1230 | PDB: 0x004f2a60
void             UIItemStaticText_SetAlphaMod(UIItem* item, float alpha);     // Retail: 0x004f1290 | PDB: 0x004f2ac0
UIAnimRun*       UIItemStaticText_GetAnimRun(UIItem* item);                   // Retail: 0x004f12b0 | PDB: 0x004f2ae0
UIAnimGroupSets* UIItemStaticText_GetAnimGroupSets(UIItem* item);             // Retail: 0x004f12d0 | PDB: 0x004f2b00
void             UIItemStaticText_Draw(UIItem* item, UIDrawInfo* drawInfo);   // Retail: 0x004f2130 | PDB: 0x004f3960
void             UIItemStaticText_SetColor(UIItem* item, uint32_t color);     // Retail: 0x004f2170 | PDB: 0x004f39a0
void             UIItemStaticText_ResetColor(UIItem* item);                   // Retail: 0x004f2190 | PDB: 0x004f39c0

bool             UIItemEditText_Init(UIItem* item, UIInitInfo* initInfo);     // Retail: 0x004f21b0 | PDB: 0x004f39e0
int              UIItemEditText_Process(UIItem* item, UIMenu* menu, int ctrl);// Retail: 0x004f2230 | PDB: 0x004f3a60
void             UIItemEditText_Draw(UIItem* item, UIDrawInfo* drawInfo);     // Retail: 0x004f2280 | PDB: 0x004f3ab0

bool             UIItemDynamicText_Init(UIItem* item, UIInitInfo* initInfo);  // Retail: 0x004f1ae0 | PDB: 0x004f3310
void             UIItemDynamicText_Destroy(UIItem* item);                     // Retail: 0x004f1cb0 | PDB: 0x004f34e0
int              UIItemDynamicText_Process(UIItem* item, UIMenu* menu, int ctrl); // Retail: 0x004f22c0 | PDB: 0x004f3af0
void             UIItemDynamicText_Draw(UIItem* item, UIDrawInfo* drawInfo);  // Retail: 0x004f22e0 | PDB: 0x004f3b10

#endif // GAME_MENU_UIITEMTEXT_H
