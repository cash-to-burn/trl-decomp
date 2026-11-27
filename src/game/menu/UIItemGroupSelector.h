#ifndef GAME_MENU_UIITEMGROUPSELECTOR_H
#define GAME_MENU_UIITEMGROUPSELECTOR_H

#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9b9f / size: 0x08 (8 bytes)
struct UIGroupItemSelector {
    UIItemGroup* group;  // +0x00
    float value;         // +0x04
};

static_assert(sizeof(UIGroupItemSelector) == 0x08, "UIGroupItemSelector size mismatch");
static_assert(offsetof(UIGroupItemSelector, group) == 0x00, "UIGroupItemSelector::group offset mismatch");
static_assert(offsetof(UIGroupItemSelector, value) == 0x04, "UIGroupItemSelector::value offset mismatch");

// PDB TI: 0x9b99 / size: 0x1c (28 bytes) + trailing UIGroupItemSelector* itemSelector[selectorItemCount]
struct UIItemGroupSelector : public UIItem {
    int16_t gameValue;                 // +0x08 (accessed via movsx WORD PTR [this+0x8])
    int16_t selectorItemCount;         // +0x0a
    float anchorX;                     // +0x0c
    float anchorY;                     // +0x10
    float elseValue;                   // +0x14
    UIGroupItemSelector* selectedItem; // +0x18

    UIGroupItemSelector** GetSelectors()
    {
        return reinterpret_cast<UIGroupItemSelector**>(
            reinterpret_cast<uint8_t*>(this) + 0x1c);
    }

    UIGroupItemSelector* const* GetSelectors() const
    {
        return reinterpret_cast<UIGroupItemSelector* const*>(
            reinterpret_cast<const uint8_t*>(this) + 0x1c);
    }

    void SetVirtualTable();                                  // Retail: 0x004ec330 | PDB: 0x004edb70
    bool Init(void* arg);                                    // Retail: 0x004ec360 | PDB: 0x004edba0
    void SetColor(uint32_t color);                           // Retail: 0x004ec3b0 | PDB: 0x004edbf0
    void SetAlphaMod(float alpha);                           // Retail: 0x004ec3f0 | PDB: 0x004edc30
    UIGroupItemSelector* GetItemForValue(float val) const;   // Retail: 0x004ec430 | PDB: 0x004edc70
    int ProcessSelector(UIMenu* menu, int ctrl);             // Retail: 0x004ec4a0 | PDB: 0x004edce0
    void DrawSelector(UIDrawInfo* drawInfo);                 // Retail: 0x004ec570 | PDB: 0x004eddb0
};

static_assert(sizeof(UIItemGroupSelector) == 0x1c, "UIItemGroupSelector size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemGroupSelector, gameValue)         == 0x08, "UIItemGroupSelector::gameValue offset mismatch");
static_assert(offsetof(UIItemGroupSelector, selectorItemCount) == 0x0a, "UIItemGroupSelector::selectorItemCount offset mismatch");
static_assert(offsetof(UIItemGroupSelector, anchorX)           == 0x0c, "UIItemGroupSelector::anchorX offset mismatch");
static_assert(offsetof(UIItemGroupSelector, anchorY)           == 0x10, "UIItemGroupSelector::anchorY offset mismatch");
static_assert(offsetof(UIItemGroupSelector, elseValue)         == 0x14, "UIItemGroupSelector::elseValue offset mismatch");
static_assert(offsetof(UIItemGroupSelector, selectedItem)      == 0x18, "UIItemGroupSelector::selectedItem offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

void UIItemGroupSelector_Destroy(UIItem* item);                                     // Retail: 0x004ec220 | PDB: 0x004eda60
void UIItemGroupSelector_DoFront(UIItem* item);                                     // Retail: 0x004ec260 | PDB: 0x004edaa0
void UIItemGroupSelector_DoBack(UIItem* item, int arg);                             // Retail: 0x004ec280 | PDB: 0x004edac0
void UIItemGroupSelector_StartAnim(UIItem* item, int animId);                       // Retail: 0x004ec2a0 | PDB: 0x004edae0
void UIItemGroupSelector_ReplaceAnim(UIItem* item, int animId, int arg2);           // Retail: 0x004ec2d0 | PDB: 0x004edb10
bool UIItemGroupSelector_IsAnimDone(UIItem* item, int animId);                      // Retail: 0x004ec310 | PDB: 0x004edb50
bool UIItemGroupSelector_Init(UIItem* item, void* arg);                             // Retail: 0x004ec630 | PDB: 0x004ede70
int  UIItemGroupSelector_Process(UIItem* item, UIMenu* menu, int ctrl);             // Retail: 0x004ec640 | PDB: 0x004ede80
void UIItemGroupSelector_SetColor(UIItem* item, uint32_t color);                    // Retail: 0x004ec660 | PDB: 0x004edea0
void UIItemGroupSelector_ResetColor(UIItem* item);                                  // Retail: 0x004ec680 | PDB: 0x004edec0
void UIItemGroupSelector_SetAlphaMod(UIItem* item, float alpha);                    // Retail: 0x004ec6b0 | PDB: 0x004edef0
void UIItemGroupSelector_Draw(UIItem* item, UIDrawInfo* drawInfo);                  // Retail: 0x004ec6c0 | PDB: 0x004edf00

#endif // GAME_MENU_UIITEMGROUPSELECTOR_H
