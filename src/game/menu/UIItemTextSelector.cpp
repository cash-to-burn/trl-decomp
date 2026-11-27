// ============================================================================
// game/menu/UIItemTextSelector.cpp — Retail-verified decompilation of
// game/menu/UIItemTextSelector.obj
// Retail trl.exe range: 0x004f2bf0..0x004f3213 (18 live functions)
// PDB module: game/menu/UIItemTextSelector.obj (tr7.pdb delta -0x1810)
// ============================================================================

#include "game/menu/UIItemTextSelector.h"

namespace {

constexpr uintptr_t kAddr_TextSelectorFnTable = 0x00f16cac;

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

inline bool Call_UIApplyHideFunction(uint16_t hideFnID, uint16_t gameValue, int32_t param,
                                     uint32_t invertFlag, int arg4, int arg5)
{
    return reinterpret_cast<bool (*)(uint32_t, uint32_t, int32_t, uint32_t, int, int)>(0x004ebd90)(
        hideFnID, gameValue, param, invertFlag, arg4, arg5);
}

inline void Call_UIItemStaticText_SetVirtualTable(UIItemStaticText* text)
{
    using Fn = void (__thiscall*)(UIItemStaticText*);
    reinterpret_cast<Fn>(0x004f12e0)(text);
}

inline void Call_UIItemStaticText_SetColor(UIItemStaticText* text, uint32_t color)
{
    using Fn = void (__thiscall*)(UIItemStaticText*, uint32_t);
    reinterpret_cast<Fn>(0x004f12f0)(text, color);
}

inline void Call_UIItemStaticText_ResetColor(UIItemStaticText* text)
{
    using Fn = void (__thiscall*)(UIItemStaticText*);
    reinterpret_cast<Fn>(0x004f1310)(text);
}

inline void Call_UIItemDynamicText_SetVirtualTable(UIItemDynamicText* dynText)
{
    using Fn = void (__thiscall*)(UIItemDynamicText*);
    reinterpret_cast<Fn>(0x004f1d10)(dynText);
}

inline void Call_UIItemStaticText_UpdateAnimOnly(void* textItem, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(void*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004f20f0)(textItem, drawInfo);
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

// Retail: 0x004f2bf0 | PDB: 0x004f4400
void UIItemTextSelector_Destroy(UIItem* item)
{
    UIItemTextSelector* sel = static_cast<UIItemTextSelector*>(item);
    int count = sel->selectorItemCount;
    UITextItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry->text != nullptr) {
            using Fn = void (*)(UIItem*);
            reinterpret_cast<Fn>(FnSlots(entry->text)[0x04 / 4])(entry->text);
        }
        if (entry->dynText != nullptr) {
            using Fn = void (*)(UIItem*);
            reinterpret_cast<Fn>(FnSlots(entry->dynText)[0x04 / 4])(entry->dynText);
        }
    }
}

// Retail: 0x004f2c30 | PDB: 0x004f4440
void UIItemTextSelector_StartAnim(UIItem* item, int animId)
{
    UIItemTextSelector* sel = static_cast<UIItemTextSelector*>(item);
    int count = sel->selectorItemCount;
    UITextItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry->text != nullptr) {
            using Fn = void (*)(UIItem*, int);
            reinterpret_cast<Fn>(FnSlots(entry->text)[0x2c / 4])(entry->text, animId);
        }
        if (entry->dynText != nullptr) {
            using Fn = void (*)(UIItem*, int);
            reinterpret_cast<Fn>(FnSlots(entry->dynText)[0x2c / 4])(entry->dynText, animId);
        }
    }
}

// Retail: 0x004f2c80 | PDB: 0x004f4490
void UIItemTextSelector_ReplaceAnim(UIItem* item, int animId, int arg2)
{
    UIItemTextSelector* sel = static_cast<UIItemTextSelector*>(item);
    int count = sel->selectorItemCount;
    UITextItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry->text != nullptr) {
            using Fn = void (*)(UIItem*, int, int);
            reinterpret_cast<Fn>(FnSlots(entry->text)[0x30 / 4])(entry->text, animId, arg2);
        }
        if (entry->dynText != nullptr) {
            using Fn = void (*)(UIItem*, int, int);
            reinterpret_cast<Fn>(FnSlots(entry->dynText)[0x30 / 4])(entry->dynText, animId, arg2);
        }
    }
}

// Retail: 0x004f2ce0 | PDB: 0x004f44f0
bool UIItemTextSelector_IsAnimDone(UIItem* item, int animId)
{
    UIItemTextSelector* sel = static_cast<UIItemTextSelector*>(item);
    int count = sel->selectorItemCount;
    UITextItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < count; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry->text != nullptr) {
            using Fn = bool (*)(UIItem*, int);
            if (!reinterpret_cast<Fn>(FnSlots(entry->text)[0x34 / 4])(entry->text, animId)) {
                return false;
            }
        }
        if (entry->dynText != nullptr) {
            using Fn = bool (*)(UIItem*, int);
            if (!reinterpret_cast<Fn>(FnSlots(entry->dynText)[0x34 / 4])(entry->dynText, animId)) {
                return false;
            }
        }
    }
    return true;
}

// Retail: 0x004f2d50 | PDB: 0x004f4560
void UIItemTextSelector::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_TextSelectorFnTable);
    UITextItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry->text != nullptr) {
            Call_UIItemStaticText_SetVirtualTable(entry->text);
        }
        if (entry->dynText != nullptr) {
            Call_UIItemDynamicText_SetVirtualTable(entry->dynText);
        }
    }
}

// Retail: 0x004f2da0 | PDB: 0x004f45b0
bool UIItemTextSelector::Init(void* arg)
{
    UITextItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry->text != nullptr) {
            using Fn = bool (*)(UIItem*, void*);
            if (!reinterpret_cast<Fn>(FnSlots(entry->text)[0x00 / 4])(entry->text, arg)) {
                return false;
            }
        }
        if (entry->dynText != nullptr) {
            using Fn = bool (*)(UIItem*, void*);
            if (!reinterpret_cast<Fn>(FnSlots(entry->dynText)[0x00 / 4])(entry->dynText, arg)) {
                return false;
            }
        }
    }
    return true;
}

// Retail: 0x004f2e10 | PDB: 0x004f4620
void UIItemTextSelector::SetColor(uint32_t color)
{
    UITextItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        Call_UIItemStaticText_SetColor(items[i]->text, color);
    }
}

// Retail: 0x004f2e50 | PDB: 0x004f4660
void UIItemTextSelector::ResetColor()
{
    UITextItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        Call_UIItemStaticText_ResetColor(items[i]->text);
    }
}

// Retail: 0x004f2e80 | PDB: 0x004f4690
void UIItemTextSelector::SetAlphaMod(float alpha)
{
    UITextItemSelector** items = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        UIItem* text = items[i]->text;
        using Fn = void (*)(UIItem*, float);
        reinterpret_cast<Fn>(FnSlots(text)[0x20 / 4])(text, alpha);
    }
}

// Retail: 0x004f2ec0 | PDB: 0x004f46d0
UITextItemSelector* UIItemTextSelector::GetItemForValue(float val) const
{
    int count = selectorItemCount;
    UITextItemSelector* const* items = GetSelectors();
    for (int i = 0; i < count; ++i) {
        UITextItemSelector* entry = items[i];
        if (entry != nullptr && entry->value == val) {
            return entry;
        }
    }
    return nullptr;
}

// Retail: 0x004f2f00 | PDB: 0x004f4710
void UIItemTextSelector::DrawTextA(UIDrawInfo* drawInfo)
{
    float val = Call_GetGameValue(static_cast<int>(gameValue));
    UITextItemSelector* selected = GetItemForValue(val);

    float ax = anchorX;
    float ay = anchorY;
    Call_UIItem_GetAnchor(this, &ax, &ay, drawInfo);

    UITextItemSelector** items = GetSelectors();
    float* infoAnchor = reinterpret_cast<float*>(drawInfo);

    for (int i = 0; i < selectorItemCount; ++i) {
        float savedX = infoAnchor[0];
        float savedY = infoAnchor[1];
        infoAnchor[0] = ax;
        infoAnchor[1] = ay;

        UITextItemSelector* entry = items[i];
        if (entry == selected) {
            if (entry->text != nullptr) {
                using DrawFn = void (*)(UIItem*, UIDrawInfo*);
                reinterpret_cast<DrawFn>(FnSlots(entry->text)[0x10 / 4])(entry->text, drawInfo);
            }
            if (entry->dynText != nullptr) {
                using DrawFn = void (*)(UIItem*, UIDrawInfo*);
                reinterpret_cast<DrawFn>(FnSlots(entry->dynText)[0x10 / 4])(entry->dynText, drawInfo);
            }
        } else {
            if (entry->text != nullptr) {
                Call_UIItemStaticText_UpdateAnimOnly(entry->text, drawInfo);
            }
            if (entry->dynText != nullptr) {
                Call_UIItemStaticText_UpdateAnimOnly(entry->dynText, drawInfo);
            }
        }

        infoAnchor[0] = savedX;
        infoAnchor[1] = savedY;
    }
}

// Retail: 0x004f3000 | PDB: 0x004f4810
bool UIItemTextSelector_Init(UIItem* item, void* arg)
{
    return static_cast<UIItemTextSelector*>(item)->Init(arg);
}

// Retail: 0x004f3010 | PDB: 0x004f4820
void UIItemTextSelector_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) == 0) {
        static_cast<UIItemTextSelector*>(item)->SetColor(color);
    }
}

// Retail: 0x004f3030 | PDB: 0x004f4840
void UIItemTextSelector_ResetColor(UIItem* item)
{
    UIItemTextSelector* sel = static_cast<UIItemTextSelector*>(item);
    UITextItemSelector** items = sel->GetSelectors();
    for (int i = 0; i < sel->selectorItemCount; ++i) {
        Call_UIItemStaticText_ResetColor(items[i]->text);
    }
}

// Retail: 0x004f3060 | PDB: 0x004f4870
void UIItemTextSelector_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemTextSelector* sel = static_cast<UIItemTextSelector*>(item);
    if ((sel->itemFlags & 0x8000u) != 0) {
        return;
    }
    if (Call_UIApplyHideFunction(sel->hideFnID, sel->hideFnGameValue, sel->hideFnParam,
                                 (static_cast<uint32_t>(sel->itemFlags) >> 10) & 1u, 0, 0)) {
        return;
    }
    sel->DrawTextA(drawInfo);
}

// Retail: 0x004f30b0 | PDB: 0x004f48c0
void UIItemTextSelector_SetAlphaMod(UIItem* item, float alpha)
{
    static_cast<UIItemTextSelector*>(item)->SetAlphaMod(alpha);
}

// Retail: 0x004f30c0 | PDB: 0x004f48d0
int UIItemTextSelector::ProcessText(UIMenu* menu, int ctrl)
{
    float val = Call_GetGameValue(static_cast<int>(gameValue));
    UITextItemSelector* cur = GetItemForValue(val);

    if (cur != nullptr) {
        if (cur->text != nullptr) {
            using ProcFn = int (*)(UIItem*, UIMenu*, int);
            reinterpret_cast<ProcFn>(FnSlots(cur->text)[0x14 / 4])(cur->text, menu, ctrl);
        } else if (cur->dynText != nullptr) {
            using ProcFn = int (*)(UIItem*, UIMenu*, int);
            reinterpret_cast<ProcFn>(FnSlots(cur->dynText)[0x14 / 4])(cur->dynText, menu, ctrl);
        }
    }

    if ((textSelFlags & 0x8000u) != 0) {
        return 0;
    }

    bool canEngage = (ctrl == 5) &&
                     (menu == nullptr || *reinterpret_cast<const uint16_t*>(menu) != 0x0406u);
    if (!canEngage && ctrl != 3 && ctrl != 4) {
        return 0;
    }

    int count = selectorItemCount;
    UITextItemSelector** items = GetSelectors();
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
        UITextItemSelector* next = items[curIdx];
        if (menu != nullptr) {
            Call_UIMenu_OnChangeSound(menu);
        }
        if (next != nullptr) {
            Call_SetGameValue(static_cast<int>(gameValue), next->value, true);
            if (next->text != nullptr) {
                using ProcFn = int (*)(UIItem*, UIMenu*, int);
                reinterpret_cast<ProcFn>(FnSlots(next->text)[0x14 / 4])(next->text, menu, ctrl);
            } else if (next->dynText != nullptr) {
                using ProcFn = int (*)(UIItem*, UIMenu*, int);
                reinterpret_cast<ProcFn>(FnSlots(next->dynText)[0x14 / 4])(next->dynText, menu, ctrl);
            }
        }
    }

    return ctrl;
}

// Retail: 0x004f3200 | PDB: 0x004f4a10
int UIItemTextSelector_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemTextSelector*>(item)->ProcessText(menu, ctrl);
}
