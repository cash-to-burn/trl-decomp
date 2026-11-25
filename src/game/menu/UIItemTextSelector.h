#ifndef GAME_MENU_UIITEMTEXTSELECTOR_H
#define GAME_MENU_UIITEMTEXTSELECTOR_H

#include "game/menu/UIItem.h"
#include "game/menu/UIItemText.h"

// PDB TI: 0x9ad9 / size: 0x0c (12 bytes)
struct UITextItemSelector {
    UIItemStaticText* text;      // 0x00
    UIItemDynamicText* dynText;  // 0x04
    float value;                 // 0x08
};
static_assert(sizeof(UITextItemSelector) == 0x0c, "UITextItemSelector size mismatch");

// PDB TI: 0x9ae7 / size: 0x20 (32 bytes)
struct UIItemTextSelector : public UIItem {
    uint16_t gameValue;          // 0x08
    uint16_t textSelFlags;       // 0x0a
    uint16_t hideFnID;           // 0x0c
    uint16_t hideFnGameValue;    // 0x0e
    int hideFnParam;             // 0x10
    int selectorItemCount;       // 0x14
    float anchorX;               // 0x18
    float anchorY;               // 0x1c

    UITextItemSelector** GetSelectors()
    {
        return reinterpret_cast<UITextItemSelector**>(this + 1);
    }
    const UITextItemSelector* const* GetSelectors() const
    {
        return reinterpret_cast<const UITextItemSelector* const*>(this + 1);
    }

    void SetVirtualTable();                                 // PDB: 0x004f4560
    void Init();                                            // PDB: 0x004f45b0
    void SetColor(unsigned int color);                      // PDB: 0x004f4620
    void ResetColor();                                      // PDB: 0x004f4660
    void SetAlphaMod(float alpha);                          // PDB: 0x004f4690
    UITextItemSelector* GetItemForValue(float val) const;   // PDB: 0x004f46d0
    void DrawTextA(float offX, float offY);                 // PDB: 0x004f4710
    void ProcessText(int ctrl);                             // PDB: 0x004f48d0
};
static_assert(sizeof(UIItemTextSelector) == 0x20, "UIItemTextSelector size mismatch");

#endif // GAME_MENU_UIITEMTEXTSELECTOR_H
