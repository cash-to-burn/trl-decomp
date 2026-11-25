#ifndef GAME_MENU_UIITEMGROUPSELECTOR_H
#define GAME_MENU_UIITEMGROUPSELECTOR_H

#include "game/menu/UIItem.h"

// PDB TI: 0x9b9f / size: 0x08 (8 bytes)
struct UIGroupItemSelector {
    UIItemGroup* group;  // 0x00
    float value;         // 0x04
};
static_assert(sizeof(UIGroupItemSelector) == 0x08, "UIGroupItemSelector size mismatch");

// PDB TI: 0x9b99 / size: 0x1c (28 bytes)
struct UIItemGroupSelector : public UIItem {
    uint16_t gameValue;                // 0x08
    uint16_t selectorItemCount;        // 0x0a
    float anchorX;                     // 0x0c
    float anchorY;                     // 0x10
    float elseValue;                   // 0x14
    UIGroupItemSelector* selectedItem; // 0x18

    UIGroupItemSelector** GetSelectors()
    {
        return reinterpret_cast<UIGroupItemSelector**>(this + 1);
    }
    const UIGroupItemSelector* const* GetSelectors() const
    {
        return reinterpret_cast<const UIGroupItemSelector* const*>(this + 1);
    }

    void SetVirtualTable();                                  // PDB: 0x004edb70
    void Init();                                             // PDB: 0x004edba0
    void SetColor(unsigned int color);                       // PDB: 0x004edbf0
    void SetAlphaMod(float alpha);                           // PDB: 0x004edc30
    UIGroupItemSelector* GetItemForValue(float val) const;   // PDB: 0x004edc70
    void ProcessSelector(int ctrl);                          // PDB: 0x004edce0
    void DrawSelector(float offX, float offY);               // PDB: 0x004eddb0
};
static_assert(sizeof(UIItemGroupSelector) == 0x1c, "UIItemGroupSelector size mismatch");

#endif // GAME_MENU_UIITEMGROUPSELECTOR_H
