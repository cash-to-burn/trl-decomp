#ifndef GAME_MENU_UIITEMSLIDER_H
#define GAME_MENU_UIITEMSLIDER_H

#include "game/menu/UIItem.h"

// PDB TI: 0x9b27 / size: 0x2c (44 bytes)
struct UIItemSlider : public UIItem {
    uint16_t gameValue;   // 0x08
    uint16_t pad;         // 0x0a
    float startAnchorX;   // 0x0c
    float startAnchorY;   // 0x10
    float endAnchorX;     // 0x14
    float endAnchorY;     // 0x18
    float increment;      // 0x1c
    float minValue;       // 0x20
    float maxValue;       // 0x24
    UIItem* sliderItem;   // 0x28

    void SetVirtualTable();                   // PDB: 0x004f2730
    void DrawSlider(float offX, float offY);  // PDB: 0x004f2750
    void ProcessSlider(int ctrl);             // PDB: 0x004f2840
};
static_assert(sizeof(UIItemSlider) == 0x2c, "UIItemSlider size mismatch");

#endif // GAME_MENU_UIITEMSLIDER_H
