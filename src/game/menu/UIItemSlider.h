#ifndef GAME_MENU_UIITEMSLIDER_H
#define GAME_MENU_UIITEMSLIDER_H

#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9b27 / size: 0x2c (44 bytes)
struct UIItemSlider : public UIItem {
    int16_t gameValue;    // +0x08 (PDB: unsigned char/short, accessed via movsx WORD PTR [this+0x8])
    uint16_t pad;         // +0x0a
    float startAnchorX;   // +0x0c
    float startAnchorY;   // +0x10
    float endAnchorX;     // +0x14
    float endAnchorY;     // +0x18
    float increment;      // +0x1c
    float minValue;       // +0x20
    float maxValue;       // +0x24
    UIItem* sliderItem;   // +0x28

    void SetVirtualTable();                             // Retail: 0x004f0f00 | PDB: 0x004f2730
    void DrawSlider(UIDrawInfo* drawInfo);              // Retail: 0x004f0f20 | PDB: 0x004f2750
    int ProcessSlider(UIMenu* menu, int ctrl);          // Retail: 0x004f1010 | PDB: 0x004f2840
};

static_assert(sizeof(UIItemSlider) == 0x2c, "UIItemSlider size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemSlider, gameValue)    == 0x08, "UIItemSlider::gameValue offset mismatch");
static_assert(offsetof(UIItemSlider, pad)          == 0x0a, "UIItemSlider::pad offset mismatch");
static_assert(offsetof(UIItemSlider, startAnchorX) == 0x0c, "UIItemSlider::startAnchorX offset mismatch");
static_assert(offsetof(UIItemSlider, startAnchorY) == 0x10, "UIItemSlider::startAnchorY offset mismatch");
static_assert(offsetof(UIItemSlider, endAnchorX)   == 0x14, "UIItemSlider::endAnchorX offset mismatch");
static_assert(offsetof(UIItemSlider, endAnchorY)   == 0x18, "UIItemSlider::endAnchorY offset mismatch");
static_assert(offsetof(UIItemSlider, increment)    == 0x1c, "UIItemSlider::increment offset mismatch");
static_assert(offsetof(UIItemSlider, minValue)     == 0x20, "UIItemSlider::minValue offset mismatch");
static_assert(offsetof(UIItemSlider, maxValue)     == 0x24, "UIItemSlider::maxValue offset mismatch");
static_assert(offsetof(UIItemSlider, sliderItem)   == 0x28, "UIItemSlider::sliderItem offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool UIItemSlider_Init(UIItem* item);                                      // Retail: 0x004f0de0 | PDB: 0x004f2610
void UIItemSlider_Destroy(UIItem* item);                                   // Retail: 0x004f0e00 | PDB: 0x004f2630
void UIItemSlider_DoFront(UIItem* item);                                   // Retail: 0x004f0e20 | PDB: 0x004f2650
void UIItemSlider_DoBack(UIItem* item);                                    // Retail: 0x004f0e40 | PDB: 0x004f2670
void UIItemSlider_SetColor(UIItem* item, uint32_t color);                  // Retail: 0x004f0e60 | PDB: 0x004f2690
void UIItemSlider_ResetColor(UIItem* item);                                // Retail: 0x004f0e80 | PDB: 0x004f26b0
void UIItemSlider_StartAnim(UIItem* item, int animId);                     // Retail: 0x004f0ea0 | PDB: 0x004f26d0
void UIItemSlider_ReplaceAnim(UIItem* item, int animId);                   // Retail: 0x004f0ec0 | PDB: 0x004f26f0
bool UIItemSlider_IsAnimDone(UIItem* item);                                // Retail: 0x004f0ee0 | PDB: 0x004f2710
void UIItemSlider_Draw(UIItem* item, UIDrawInfo* drawInfo);                // Retail: 0x004f0ff0 | PDB: 0x004f2820
int  UIItemSlider_Process(UIItem* item, UIMenu* menu, int ctrl);           // Retail: 0x004f1150 | PDB: 0x004f2980

#endif // GAME_MENU_UIITEMSLIDER_H
