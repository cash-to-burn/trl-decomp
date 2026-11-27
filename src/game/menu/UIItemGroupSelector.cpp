// ============================================================================
// game/menu/UIItemGroupSelector.cpp — Retail-verified decompilation of
// game/menu/UIItemGroupSelector.obj
// Retail trl.exe range: 0x004ec220..0x004ec6d4 (19 live functions)
// PDB module: game/menu/UIItemGroupSelector.obj (tr7.pdb delta -0x1840)
// ============================================================================

#include "game/menu/UIItemGroupSelector.h"

namespace {

constexpr uintptr_t kAddr_GroupSelectorFnTable = 0x00f1695c;

inline void Call_SetGameValue(int gameValueId, float value, bool notify)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(gameValueId, value, notify);
}

inline float Call_GetGameValue(int gameValueId)
{
    return reinterpret_cast<float (*)(int)>(0x004525b0)(gameValueId);
}

inline void Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIItem*, float*, float*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void Call_UIItemGroup_SetVirtualTable(UIItemGroup* group)
{
    using Fn = void (__thiscall*)(UIItemGroup*);
    reinterpret_cast<Fn>(0x004ec1e0)(group);
}

inline void Call_UIMenu_OnChangeSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3fb0)(menu);
}

inline void** FnSlots(UIItem* item)
{
    return reinterpret_cast<void**>(item->fnTable);
}

} // namespace

// Retail: 0x004ec220 | PDB: 0x004eda60
void UIItemGroupSelector_Destroy(UIItem* item)
{
    UIItemGroupSelector* sel = static_cast<UIItemGroupSelector*>(item);
    int count = sel->selectorItemCount;
    UIGroupItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* group = items[i]->group;
        using Fn = void (*)(UIItem*);
        reinterpret_cast<Fn>(FnSlots(group)[0x04 / 4])(group);
    }
    sel->selectedItem = nullptr;
}

// Retail: 0x004ec260 | PDB: 0x004edaa0
void UIItemGroupSelector_DoFront(UIItem* item)
{
    UIGroupItemSelector* cur = static_cast<UIItemGroupSelector*>(item)->selectedItem;
    if (cur != nullptr) {
        UIItem* group = cur->group;
        using Fn = void (*)(UIItem*);
        reinterpret_cast<Fn>(FnSlots(group)[0x08 / 4])(group);
    }
}

// Retail: 0x004ec280 | PDB: 0x004edac0
void UIItemGroupSelector_DoBack(UIItem* item, int arg)
{
    UIGroupItemSelector* cur = static_cast<UIItemGroupSelector*>(item)->selectedItem;
    if (cur != nullptr) {
        UIItem* group = cur->group;
        using Fn = void (*)(UIItem*, int);
        reinterpret_cast<Fn>(FnSlots(group)[0x0c / 4])(group, arg);
    }
}

// Retail: 0x004ec2a0 | PDB: 0x004edae0
void UIItemGroupSelector_StartAnim(UIItem* item, int animId)
{
    UIItemGroupSelector* sel = static_cast<UIItemGroupSelector*>(item);
    int count = sel->selectorItemCount;
    UIGroupItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* group = items[i]->group;
        using Fn = void (*)(UIItem*, int);
        reinterpret_cast<Fn>(FnSlots(group)[0x2c / 4])(group, animId);
    }
}

// Retail: 0x004ec2d0 | PDB: 0x004edb10
void UIItemGroupSelector_ReplaceAnim(UIItem* item, int animId, int arg2)
{
    UIItemGroupSelector* sel = static_cast<UIItemGroupSelector*>(item);
    int count = sel->selectorItemCount;
    UIGroupItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UIItem* group = items[i]->group;
        using Fn = void (*)(UIItem*, int, int);
        reinterpret_cast<Fn>(FnSlots(group)[0x30 / 4])(group, animId, arg2);
    }
}

// Retail: 0x004ec310 | PDB: 0x004edb50
bool UIItemGroupSelector_IsAnimDone(UIItem* item, int animId)
{
    UIGroupItemSelector* cur = static_cast<UIItemGroupSelector*>(item)->selectedItem;
    if (cur != nullptr) {
        UIItem* group = cur->group;
        using Fn = bool (*)(UIItem*, int);
        return reinterpret_cast<Fn>(FnSlots(group)[0x34 / 4])(group, animId);
    }
    return true;
}

// Retail: 0x004ec330 | PDB: 0x004edb70
void UIItemGroupSelector::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_GroupSelectorFnTable);
    UIGroupItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        Call_UIItemGroup_SetVirtualTable(items[i]->group);
    }
}

// Retail: 0x004ec360 | PDB: 0x004edba0
bool UIItemGroupSelector::Init(void* arg)
{
    UIGroupItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* group = items[i]->group;
        using Fn = bool (*)(UIItem*, void*);
        if (!reinterpret_cast<Fn>(FnSlots(group)[0x00 / 4])(group, arg)) {
            return false;
        }
    }
    return true;
}

// Retail: 0x004ec3b0 | PDB: 0x004edbf0
void UIItemGroupSelector::SetColor(uint32_t color)
{
    UIGroupItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* group = items[i]->group;
        using Fn = void (*)(UIItem*, uint32_t);
        reinterpret_cast<Fn>(FnSlots(group)[0x18 / 4])(group, color);
    }
}

// Retail: 0x004ec3f0 | PDB: 0x004edc30
void UIItemGroupSelector::SetAlphaMod(float alpha)
{
    UIGroupItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* group = items[i]->group;
        using Fn = void (*)(UIItem*, float);
        reinterpret_cast<Fn>(FnSlots(group)[0x20 / 4])(group, alpha);
    }
}

// Retail: 0x004ec430 | PDB: 0x004edc70
UIGroupItemSelector* UIItemGroupSelector::GetItemForValue(float val) const
{
    int count = selectorItemCount;
    UIGroupItemSelector* const* items = GetSelectors();

    for (int i = 0; i < count; ++i) {
        UIGroupItemSelector* entry = items[i];
        if (entry != nullptr && entry->value == val) {
            return entry;
        }
    }

    for (int i = 0; i < count; ++i) {
        UIGroupItemSelector* entry = items[i];
        if (entry != nullptr && entry->value == elseValue) {
            return entry;
        }
    }

    return nullptr;
}

// Retail: 0x004ec4a0 | PDB: 0x004edce0
int UIItemGroupSelector::ProcessSelector(UIMenu* menu, int ctrl)
{
    float val = Call_GetGameValue(static_cast<int>(gameValue));

    if (ctrl == 3 || ctrl == 4) {
        int count = selectorItemCount;
        UIGroupItemSelector** items = GetSelectors();
        int curIdx = -1;
        for (int i = 0; i < count; ++i) {
            if (items[i] != nullptr && items[i]->value == val) {
                curIdx = i;
                break;
            }
        }

        if (ctrl == 3) {
            --curIdx;
            if (curIdx < 0) {
                curIdx = count - 1;
            }
        } else {
            ++curIdx;
            if (curIdx >= count) {
                curIdx = 0;
            }
        }

        if (curIdx >= 0 && curIdx < count) {
            UIGroupItemSelector* next = items[curIdx];
            if (menu != nullptr) {
                Call_UIMenu_OnChangeSound(menu);
            }
            if (next != nullptr) {
                Call_SetGameValue(static_cast<int>(gameValue), next->value, true);
            }
        }
    }

    UIGroupItemSelector* cur = GetItemForValue(val);
    if (cur != nullptr && cur->group != nullptr) {
        UIItem* group = cur->group;
        using ProcFn = int (*)(UIItem*, UIMenu*, int);
        reinterpret_cast<ProcFn>(FnSlots(group)[0x14 / 4])(group, menu, ctrl);
    }

    return ctrl;
}

// Retail: 0x004ec570 | PDB: 0x004eddb0
void UIItemGroupSelector::DrawSelector(UIDrawInfo* drawInfo)
{
    float val = Call_GetGameValue(static_cast<int>(gameValue));
    UIGroupItemSelector* sel = GetItemForValue(val);

    if (sel != selectedItem) {
        if (selectedItem != nullptr) {
            UIItem* oldGroup = selectedItem->group;
            using DoBackFn = void (*)(UIItem*, int);
            reinterpret_cast<DoBackFn>(FnSlots(oldGroup)[0x0c / 4])(oldGroup, 1);
        }
        if (sel != nullptr) {
            UIItem* newGroup = sel->group;
            using DoFrontFn = void (*)(UIItem*);
            reinterpret_cast<DoFrontFn>(FnSlots(newGroup)[0x08 / 4])(newGroup);
        }
        selectedItem = sel;
    }

    float ax = anchorX;
    float ay = anchorY;
    Call_UIItem_GetAnchor(this, &ax, &ay, drawInfo);

    if (sel != nullptr) {
        float* infoAnchor = reinterpret_cast<float*>(drawInfo);
        float savedX = infoAnchor[0];
        float savedY = infoAnchor[1];
        infoAnchor[0] = ax;
        infoAnchor[1] = ay;

        UIItem* group = sel->group;
        using DrawFn = void (*)(UIItem*, UIDrawInfo*);
        reinterpret_cast<DrawFn>(FnSlots(group)[0x10 / 4])(group, drawInfo);

        infoAnchor[0] = savedX;
        infoAnchor[1] = savedY;
    }
}

// Retail: 0x004ec630 | PDB: 0x004ede70
bool UIItemGroupSelector_Init(UIItem* item, void* arg)
{
    return static_cast<UIItemGroupSelector*>(item)->Init(arg);
}

// Retail: 0x004ec640 | PDB: 0x004ede80
int UIItemGroupSelector_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemGroupSelector*>(item)->ProcessSelector(menu, ctrl);
}

// Retail: 0x004ec660 | PDB: 0x004edea0
void UIItemGroupSelector_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) == 0) {
        static_cast<UIItemGroupSelector*>(item)->SetColor(color);
    }
}

// Retail: 0x004ec680 | PDB: 0x004edec0
void UIItemGroupSelector_ResetColor(UIItem* item)
{
    UIItemGroupSelector* sel = static_cast<UIItemGroupSelector*>(item);
    UIGroupItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < sel->selectorItemCount; ++i) {
        UIItem* group = items[i]->group;
        using Fn = void (*)(UIItem*);
        reinterpret_cast<Fn>(FnSlots(group)[0x1c / 4])(group);
    }
}

// Retail: 0x004ec6b0 | PDB: 0x004edef0
void UIItemGroupSelector_SetAlphaMod(UIItem* item, float alpha)
{
    static_cast<UIItemGroupSelector*>(item)->SetAlphaMod(alpha);
}

// Retail: 0x004ec6c0 | PDB: 0x004edf00
void UIItemGroupSelector_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    if ((item->itemFlags & 0x8000u) == 0) {
        static_cast<UIItemGroupSelector*>(item)->DrawSelector(drawInfo);
    }
}
