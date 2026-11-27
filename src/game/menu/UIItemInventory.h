#ifndef GAME_MENU_UIITEMINVENTORY_H
#define GAME_MENU_UIITEMINVENTORY_H

#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9b80 / size: 0x08 (8 bytes)
struct UIInventoryItemSelector {
    int16_t invItemType;  // +0x00 (accessed as 16-bit signed WORD)
    int16_t subItemType;  // +0x02 (accessed as 16-bit signed WORD)
    UIItem* drawItems;    // +0x04
};

static_assert(sizeof(UIInventoryItemSelector) == 0x08, "UIInventoryItemSelector size mismatch");
static_assert(offsetof(UIInventoryItemSelector, invItemType) == 0x00, "UIInventoryItemSelector::invItemType offset mismatch");
static_assert(offsetof(UIInventoryItemSelector, subItemType) == 0x02, "UIInventoryItemSelector::subItemType offset mismatch");
static_assert(offsetof(UIInventoryItemSelector, drawItems)   == 0x04, "UIInventoryItemSelector::drawItems offset mismatch");

// PDB TI: 0x9b75 / size: 0x0c (12 bytes) + trailing UIInventoryItemSelector* itemSelector[selectorItemCount]
struct UIItemInventorySelector : public UIItem {
    uint16_t selectorFlags;      // +0x08 (bit 15 = 0x8000 pickup/secondary mode)
    int16_t  selectorItemCount;  // +0x0a

    UIInventoryItemSelector** ItemSelectors()
    {
        return reinterpret_cast<UIInventoryItemSelector**>(
            reinterpret_cast<uint8_t*>(this) + 0x0c);
    }

    UIInventoryItemSelector* const* ItemSelectors() const
    {
        return reinterpret_cast<UIInventoryItemSelector* const*>(
            reinterpret_cast<const uint8_t*>(this) + 0x0c);
    }

    void SetVirtualTable();                                  // Retail: 0x004ecff0 | PDB: 0x004ee830
    bool Init(void* arg);                                    // Retail: 0x004ed030 | PDB: 0x004ee870
    void SetColor(uint32_t color);                           // Retail: 0x004ed080 | PDB: 0x004ee8c0
    void SetAlphaMod(float alpha);                           // Retail: 0x004ed0d0 | PDB: 0x004ee910
    UIInventoryItemSelector* GetSelectedItem() const;        // Retail: 0x004ed110 | PDB: 0x004ee950
    int Process(UIMenu* menu, int ctrl);                     // Retail: 0x004ed1e0 | PDB: 0x004eea20
};

static_assert(sizeof(UIItemInventorySelector) == 0x0c, "UIItemInventorySelector size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemInventorySelector, selectorFlags)     == 0x08, "UIItemInventorySelector::selectorFlags offset mismatch");
static_assert(offsetof(UIItemInventorySelector, selectorItemCount) == 0x0a, "UIItemInventorySelector::selectorItemCount offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

void UIItemInventorySelector_DoFront(UIItem* item);                                     // Retail: 0x004eced0 | PDB: 0x004ee710
void UIItemInventorySelector_DoBack(UIItem* item, int arg);                             // Retail: 0x004ecf00 | PDB: 0x004ee740
void UIItemInventorySelector_StartAnim(UIItem* item, int animId);                       // Retail: 0x004ecf30 | PDB: 0x004ee770
void UIItemInventorySelector_ReplaceAnim(UIItem* item, int animId, int arg2);           // Retail: 0x004ecf60 | PDB: 0x004ee7a0
bool UIItemInventorySelector_IsAnimDone(UIItem* item, int animId);                      // Retail: 0x004ecfa0 | PDB: 0x004ee7e0
bool UIItemInventorySelector_Init(UIItem* item, void* arg);                             // Retail: 0x004ed250 | PDB: 0x004eea90
void UIItemInventorySelector_Destroy(UIItem* item);                                     // Retail: 0x004ed260 | PDB: 0x004eeaa0
int  UIItemInventorySelector_Process(UIItem* item, UIMenu* menu, int ctrl);             // Retail: 0x004ed2a0 | PDB: 0x004eeae0
void UIItemInventorySelector_SetColor(UIItem* item, uint32_t color);                    // Retail: 0x004ed2c0 | PDB: 0x004eeb00
void UIItemInventorySelector_ResetColor(UIItem* item);                                  // Retail: 0x004ed2e0 | PDB: 0x004eeb20
void UIItemInventorySelector_SetAlphaMod(UIItem* item, float alpha);                    // Retail: 0x004ed320 | PDB: 0x004eeb60
void UIItemInventorySelector_Draw(UIItem* item, UIDrawInfo* drawInfo);                  // Retail: 0x004ed330 | PDB: 0x004eeb70

#endif // GAME_MENU_UIITEMINVENTORY_H
