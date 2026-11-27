// ============================================================================
// game/menu/UIItemInventory.cpp — Retail-verified decompilation of
// game/menu/UIItemInventory.obj
// Retail trl.exe range: 0x004eced0..0x004ed350 (18 live functions)
// PDB module: game/menu/UIItemInventory.obj (tr7.pdb delta -0x1840)
// ============================================================================

#include "game/menu/UIItemInventory.h"

namespace {

constexpr uintptr_t kAddr_InventoryFnTable = 0x00f169dc;
constexpr uintptr_t kAddr_PlayerPtr        = 0x0111707c;

inline void Call_UIItem_SetVirtualTable(UIItem* item)
{
    using Fn = void (__thiscall*)(UIItem*);
    reinterpret_cast<Fn>(0x004ebab0)(item);
}

inline int Call_Player_GetSubItemType(void* player)
{
    using Fn = int (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005a1740)(player);
}

inline void** FnSlots(UIItem* item)
{
    return reinterpret_cast<void**>(item->fnTable);
}

inline const uint8_t* ConstBytePtr(const void* p)
{
    return reinterpret_cast<const uint8_t*>(p);
}

} // namespace

// Retail: 0x004eced0 | PDB: 0x004ee710
void UIItemInventorySelector_DoFront(UIItem* item)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    int count = sel->selectorItemCount;
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x08 / 4])(drawItem);
    }
}

// Retail: 0x004ecf00 | PDB: 0x004ee740
void UIItemInventorySelector_DoBack(UIItem* item, int arg)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    int count = sel->selectorItemCount;
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*, int);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x0c / 4])(drawItem, arg);
    }
}

// Retail: 0x004ecf30 | PDB: 0x004ee770
void UIItemInventorySelector_StartAnim(UIItem* item, int animId)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    int count = sel->selectorItemCount;
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*, int);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x2c / 4])(drawItem, animId);
    }
}

// Retail: 0x004ecf60 | PDB: 0x004ee7a0
void UIItemInventorySelector_ReplaceAnim(UIItem* item, int animId, int arg2)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    int count = sel->selectorItemCount;
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*, int, int);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x30 / 4])(drawItem, animId, arg2);
    }
}

// Retail: 0x004ecfa0 | PDB: 0x004ee7e0
bool UIItemInventorySelector_IsAnimDone(UIItem* item, int animId)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    int count = sel->selectorItemCount;
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = bool (*)(UIItem*, int);
        if (!reinterpret_cast<Fn>(FnSlots(drawItem)[0x34 / 4])(drawItem, animId)) {
            return false;
        }
    }
    return true;
}

// Retail: 0x004ecff0 | PDB: 0x004ee830
void UIItemInventorySelector::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_InventoryFnTable);
    UIInventoryItemSelector** items = ItemSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        Call_UIItem_SetVirtualTable(items[i]->drawItems);
    }
}

// Retail: 0x004ed030 | PDB: 0x004ee870
bool UIItemInventorySelector::Init(void* arg)
{
    UIInventoryItemSelector** items = ItemSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = bool (*)(UIItem*, void*);
        if (!reinterpret_cast<Fn>(FnSlots(drawItem)[0x00 / 4])(drawItem, arg)) {
            return false;
        }
    }
    return true;
}

// Retail: 0x004ed080 | PDB: 0x004ee8c0
void UIItemInventorySelector::SetColor(uint32_t color)
{
    if ((itemFlags & 0x4000u) != 0) {
        return;
    }
    UIInventoryItemSelector** items = ItemSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*, uint32_t);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x18 / 4])(drawItem, color);
    }
}

// Retail: 0x004ed0d0 | PDB: 0x004ee910
void UIItemInventorySelector::SetAlphaMod(float alpha)
{
    UIInventoryItemSelector** items = ItemSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*, float);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x20 / 4])(drawItem, alpha);
    }
}

// Retail: 0x004ed110 | PDB: 0x004ee950
UIInventoryItemSelector* UIItemInventorySelector::GetSelectedItem() const
{
    void* player = *reinterpret_cast<void**>(kAddr_PlayerPtr);
    UIInventoryItemSelector* const* items = ItemSelectors();

    if (((selectorFlags >> 15) & 1u) != 0) {
        int8_t pickupType = *reinterpret_cast<const int8_t*>(ConstBytePtr(player) + 0x3e5);
        if (pickupType == -1) {
            return nullptr;
        }
        int16_t targetType = static_cast<int16_t>(pickupType);
        int16_t targetSub = (targetType == 1)
            ? static_cast<int16_t>(Call_Player_GetSubItemType(player))
            : static_cast<int16_t>(-1);

        for (int i = 0; i < selectorItemCount; ++i) {
            UIInventoryItemSelector* entry = items[i];
            if (entry->invItemType == targetType && entry->subItemType == targetSub) {
                return entry;
            }
        }
        return nullptr;
    }

    int count = selectorItemCount;
    for (int i = 0; i < count; ++i) {
        UIInventoryItemSelector* entry = items[i];
        int16_t itemType = entry->invItemType;
        if (itemType == -1) {
            int16_t subType = static_cast<int16_t>(
                *reinterpret_cast<const int8_t*>(ConstBytePtr(player) + 0x3e3));
            if (entry->subItemType == subType) {
                return entry;
            }
        } else {
            int16_t curType = static_cast<int16_t>(
                *reinterpret_cast<const int8_t*>(ConstBytePtr(player) + 0x3e2));
            if (itemType == curType) {
                int16_t entrySub = entry->subItemType;
                if (entrySub == -1) {
                    return entry;
                }
                int16_t curSub = static_cast<int16_t>(
                    *reinterpret_cast<const int8_t*>(ConstBytePtr(player) + 0x3e3));
                if (entrySub == curSub) {
                    return entry;
                }
            }
        }
    }
    return nullptr;
}

// Retail: 0x004ed1e0 | PDB: 0x004eea20
int UIItemInventorySelector::Process(UIMenu* menu, int ctrl)
{
    UIInventoryItemSelector* selected = GetSelectedItem();
    UIInventoryItemSelector** items = ItemSelectors();

    for (int i = 0; i < selectorItemCount; ++i) {
        UIInventoryItemSelector* entry = items[i];
        if (entry != selected) {
            UIItem* drawItem = entry->drawItems;
            using DoBackFn = void (*)(UIItem*, int);
            reinterpret_cast<DoBackFn>(FnSlots(drawItem)[0x0c / 4])(drawItem, 1);
        }
    }

    if (selected != nullptr) {
        UIItem* drawItem = selected->drawItems;
        using DoFrontFn = void (*)(UIItem*);
        reinterpret_cast<DoFrontFn>(FnSlots(drawItem)[0x08 / 4])(drawItem);

        UIItem* procItem = selected->drawItems;
        using ProcFn = int (*)(UIItem*, UIMenu*, int);
        return reinterpret_cast<ProcFn>(FnSlots(procItem)[0x14 / 4])(procItem, menu, ctrl);
    }

    return 0;
}

// Retail: 0x004ed250 | PDB: 0x004eea90
bool UIItemInventorySelector_Init(UIItem* item, void* arg)
{
    return static_cast<UIItemInventorySelector*>(item)->Init(arg);
}

// Retail: 0x004ed260 | PDB: 0x004eeaa0
void UIItemInventorySelector_Destroy(UIItem* item)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < sel->selectorItemCount; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x04 / 4])(drawItem);
    }
}

// Retail: 0x004ed2a0 | PDB: 0x004eeae0
int UIItemInventorySelector_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemInventorySelector*>(item)->Process(menu, ctrl);
}

// Retail: 0x004ed2c0 | PDB: 0x004eeb00
void UIItemInventorySelector_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) == 0) {
        static_cast<UIItemInventorySelector*>(item)->SetColor(color);
    }
}

// Retail: 0x004ed2e0 | PDB: 0x004eeb20
void UIItemInventorySelector_ResetColor(UIItem* item)
{
    UIItemInventorySelector* sel = static_cast<UIItemInventorySelector*>(item);
    UIInventoryItemSelector** items = sel->ItemSelectors();
    for (int i = 0; i < sel->selectorItemCount; ++i) {
        UIItem* drawItem = items[i]->drawItems;
        using Fn = void (*)(UIItem*);
        reinterpret_cast<Fn>(FnSlots(drawItem)[0x1c / 4])(drawItem);
    }
}

// Retail: 0x004ed320 | PDB: 0x004eeb60
void UIItemInventorySelector_SetAlphaMod(UIItem* item, float alpha)
{
    static_cast<UIItemInventorySelector*>(item)->SetAlphaMod(alpha);
}

// Retail: 0x004ed330 | PDB: 0x004eeb70
void UIItemInventorySelector_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    if ((item->itemFlags & 0x8000u) != 0) {
        return;
    }
    UIInventoryItemSelector* selected =
        static_cast<UIItemInventorySelector*>(item)->GetSelectedItem();
    if (selected != nullptr) {
        UIItem* drawItem = selected->drawItems;
        using DrawFn = void (*)(UIItem*, UIDrawInfo*);
        reinterpret_cast<DrawFn>(FnSlots(drawItem)[0x10 / 4])(drawItem, drawInfo);
    }
}
