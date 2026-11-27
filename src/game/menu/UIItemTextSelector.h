#ifndef GAME_MENU_UIITEMTEXTSELECTOR_H
#define GAME_MENU_UIITEMTEXTSELECTOR_H

#include "game/menu/UIItem.h"
#include "game/menu/UIItemText.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9ad9 / size: 0x0c (12 bytes)
struct UITextItemSelector {
    UIItemStaticText*  text;     // +0x00
    UIItemDynamicText* dynText;  // +0x04
    float              value;    // +0x08
};

static_assert(sizeof(UITextItemSelector) == 0x0c, "UITextItemSelector size mismatch");
static_assert(offsetof(UITextItemSelector, text)    == 0x00, "UITextItemSelector::text offset mismatch");
static_assert(offsetof(UITextItemSelector, dynText) == 0x04, "UITextItemSelector::dynText offset mismatch");
static_assert(offsetof(UITextItemSelector, value)   == 0x08, "UITextItemSelector::value offset mismatch");

// PDB TI: 0x9ae7 / size: 0x20 (32 bytes) + trailing UITextItemSelector* itemSelector[selectorItemCount]
struct UIItemTextSelector : public UIItem {
    int16_t  gameValue;          // +0x08 (accessed via movsx WORD PTR [this+0x8])
    uint16_t textSelFlags;       // +0x0a (bit 15 = 0x8000 read-only)
    uint16_t hideFnID;           // +0x0c
    uint16_t hideFnGameValue;    // +0x0e
    int32_t  hideFnParam;        // +0x10
    int32_t  selectorItemCount;  // +0x14
    float    anchorX;            // +0x18
    float    anchorY;            // +0x1c

    UITextItemSelector** GetSelectors()
    {
        return reinterpret_cast<UITextItemSelector**>(
            reinterpret_cast<uint8_t*>(this) + 0x20);
    }

    UITextItemSelector* const* GetSelectors() const
    {
        return reinterpret_cast<UITextItemSelector* const*>(
            reinterpret_cast<const uint8_t*>(this) + 0x20);
    }

    void SetVirtualTable();                                 // Retail: 0x004f2d50 | PDB: 0x004f4560
    bool Init(void* arg);                                   // Retail: 0x004f2da0 | PDB: 0x004f45b0
    void SetColor(uint32_t color);                          // Retail: 0x004f2e10 | PDB: 0x004f4620
    void ResetColor();                                      // Retail: 0x004f2e50 | PDB: 0x004f4660
    void SetAlphaMod(float alpha);                          // Retail: 0x004f2e80 | PDB: 0x004f4690
    UITextItemSelector* GetItemForValue(float val) const;   // Retail: 0x004f2ec0 | PDB: 0x004f46d0
    void DrawTextA(UIDrawInfo* drawInfo);                   // Retail: 0x004f2f00 | PDB: 0x004f4710
    int  ProcessText(UIMenu* menu, int ctrl);               // Retail: 0x004f30c0 | PDB: 0x004f48d0
};

static_assert(sizeof(UIItemTextSelector) == 0x20, "UIItemTextSelector size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemTextSelector, gameValue)         == 0x08, "UIItemTextSelector::gameValue offset mismatch");
static_assert(offsetof(UIItemTextSelector, textSelFlags)      == 0x0a, "UIItemTextSelector::textSelFlags offset mismatch");
static_assert(offsetof(UIItemTextSelector, hideFnID)          == 0x0c, "UIItemTextSelector::hideFnID offset mismatch");
static_assert(offsetof(UIItemTextSelector, hideFnGameValue)   == 0x0e, "UIItemTextSelector::hideFnGameValue offset mismatch");
static_assert(offsetof(UIItemTextSelector, hideFnParam)       == 0x10, "UIItemTextSelector::hideFnParam offset mismatch");
static_assert(offsetof(UIItemTextSelector, selectorItemCount) == 0x14, "UIItemTextSelector::selectorItemCount offset mismatch");
static_assert(offsetof(UIItemTextSelector, anchorX)           == 0x18, "UIItemTextSelector::anchorX offset mismatch");
static_assert(offsetof(UIItemTextSelector, anchorY)           == 0x1c, "UIItemTextSelector::anchorY offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

void UIItemTextSelector_Destroy(UIItem* item);                                     // Retail: 0x004f2bf0 | PDB: 0x004f4400
void UIItemTextSelector_StartAnim(UIItem* item, int animId);                       // Retail: 0x004f2c30 | PDB: 0x004f4440
void UIItemTextSelector_ReplaceAnim(UIItem* item, int animId, int arg2);           // Retail: 0x004f2c80 | PDB: 0x004f4490
bool UIItemTextSelector_IsAnimDone(UIItem* item, int animId);                      // Retail: 0x004f2ce0 | PDB: 0x004f44f0
bool UIItemTextSelector_Init(UIItem* item, void* arg);                             // Retail: 0x004f3000 | PDB: 0x004f4810
void UIItemTextSelector_SetColor(UIItem* item, uint32_t color);                    // Retail: 0x004f3010 | PDB: 0x004f4820
void UIItemTextSelector_ResetColor(UIItem* item);                                  // Retail: 0x004f3030 | PDB: 0x004f4840
void UIItemTextSelector_Draw(UIItem* item, UIDrawInfo* drawInfo);                  // Retail: 0x004f3060 | PDB: 0x004f4870
void UIItemTextSelector_SetAlphaMod(UIItem* item, float alpha);                    // Retail: 0x004f30b0 | PDB: 0x004f48c0
int  UIItemTextSelector_Process(UIItem* item, UIMenu* menu, int ctrl);             // Retail: 0x004f3200 | PDB: 0x004f4a10

#endif // GAME_MENU_UIITEMTEXTSELECTOR_H
