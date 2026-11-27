// ============================================================================
// game/menu/UIItem.cpp — Retail-verified decompilation of game/menu/UIItem.obj
// Retail trl.exe range: 0x004eb270..0x004ec218 (30 live functions:
//   10 UIDrawInfo + 5 UIItem + 1 UIApplyHideFunction + 14 UIItemGroup)
// PDB module: game/menu/UIItem.obj (tr7.pdb delta -0x1840)
// ============================================================================

#include "game/menu/UIItem.h"

#include "game/menu/UIItemGroupSelector.h"
#include "game/menu/UIItemImage.h"
#include "game/menu/UIItemInventory.h"
#include "game/menu/UIItemMeter.h"
#include "game/menu/UIItemModel.h"
#include "game/menu/UIItemRRectOutline.h"
#include "game/menu/UIItemRect.h"
#include "game/menu/UIItemRoundedRect.h"
#include "game/menu/UIItemSlider.h"
#include "game/menu/UIItemText.h"
#include "game/menu/UIItemTextLog.h"
#include "game/menu/UIItemTextSelector.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_BaseItemFnTable  = 0x00f168e0;
constexpr uintptr_t kAddr_ItemGroupFnTable = 0x00f1691c;

using UIHideFn = bool (*)(int32_t);

inline bool Call_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

inline UIHideFn Call_GetHideFn(int hideFnID)
{
    return reinterpret_cast<UIHideFn (*)(int)>(0x004e5d00)(hideFnID);
}

inline UIAnimSet* Call_UIAnimGroupSets_FindAnim(UIAnimGroupSets* groupSets, int16_t animType)
{
    using Fn = UIAnimSet* (__thiscall*)(UIAnimGroupSets*, int16_t);
    return reinterpret_cast<Fn>(0x004e8670)(groupSets, animType);
}

inline void Call_UIAnimRun_ClearAnimation(UIAnimRun* run)
{
    using Fn = void (__thiscall*)(UIAnimRun*);
    reinterpret_cast<Fn>(0x004e8750)(run);
}

inline void Call_UIAnimRun_StartAnimSet(UIAnimRun* run, UIAnimSet* set)
{
    using Fn = void (__thiscall*)(UIAnimRun*, UIAnimSet*);
    reinterpret_cast<Fn>(0x004e8790)(run, set);
}

inline bool Call_UIAnimRun_IsAnimDone(UIAnimRun* run, int16_t animType)
{
    using Fn = bool (__thiscall*)(UIAnimRun*, int16_t);
    return reinterpret_cast<Fn>(0x004e8840)(run, animType);
}

inline bool Call_UIAnimRun_IsPlayingAnim(UIAnimRun* run, int16_t animType)
{
    using Fn = bool (__thiscall*)(UIAnimRun*, int16_t);
    return reinterpret_cast<Fn>(0x004e8860)(run, animType);
}

inline void ResetDrawAnimSlot(UIDrawAnim& slot)
{
    slot.colorAnim.colorDataKind = -1;
    slot.colorAnim.a = 1.0f;
    slot.colorAnim.r = 1.0f;
    slot.colorAnim.g = 1.0f;
    slot.colorAnim.b = 1.0f;

    slot.transAnim.transDataKind = -1;
    slot.transAnim.x = 0.0f;
    slot.transAnim.y = 0.0f;
    slot.transAnim.z = 0.0f;

    slot.scaleAnim.scaleDataKind = -1;
    slot.scaleAnim.x = 1.0f;
    slot.scaleAnim.y = 1.0f;
    slot.scaleAnim.z = 1.0f;
}

} // namespace

// ============================================================================
// UIDrawInfo
// ============================================================================

// Retail: 0x004eb270 | PDB: 0x004ecab0
void UIDrawInfo::Clear()
{
    std::memset(this, 0, sizeof(UIDrawInfo));
    drawAnimCount = 0;
    for (int i = 0; i < 4; ++i) {
        ResetDrawAnimSlot(drawAnimStack[i]);
    }
}

// Retail: 0x004eb380 | PDB: 0x004ecbc0
void UIDrawInfo::PopAnimStack()
{
    if (drawAnimCount > 0) {
        --drawAnimCount;
        ResetDrawAnimSlot(drawAnimStack[drawAnimCount]);
    }
}

// Retail: 0x004eb3f0 | PDB: 0x004ecc30
void UIDrawInfo::ApplyColorAnim(int idx, float* a, float* r, float* g, float* b)
{
    const UIColorDrawAnim& anim = drawAnimStack[idx].colorAnim;
    if (anim.colorDataKind == 0) {
        *a *= anim.a;
        *r *= anim.r;
        *g *= anim.g;
        *b *= anim.b;
    } else if (anim.colorDataKind == 1) {
        *a += anim.a;
        *r += anim.r;
        *g += anim.g;
        *b += anim.b;
    } else {
        *a = anim.a;
        *r = anim.r;
        *g = anim.g;
        *b = anim.b;
    }

    if (*a < 0.0f) {
        *a = 0.0f;
    } else if (*a > 128.0f) {
        *a = 128.0f;
    }

    if (*r < 0.0f) *r = 0.0f;
    if (*g < 0.0f) *g = 0.0f;
    if (*b < 0.0f) *b = 0.0f;

    if (*r > 255.0f) *r = 255.0f;
    if (*g > 255.0f) *g = 255.0f;
    if (*b > 255.0f) *b = 255.0f;
}

// Retail: 0x004eb540 | PDB: 0x004ecd80
uint32_t UIDrawInfo::GetDrawColor(uint32_t baseColor, float alpha, bool applyColorAnim)
{
    if (drawAnimCount == 0 && alpha == 1.0f) {
        return baseColor;
    }

    float a = static_cast<float>((baseColor >> 24) & 0xffu);
    float r = static_cast<float>((baseColor >> 16) & 0xffu);
    float g = static_cast<float>((baseColor >>  8) & 0xffu);
    float b = static_cast<float>((baseColor      ) & 0xffu);

    if (applyColorAnim) {
        for (int i = drawAnimCount - 1; i >= 0; --i) {
            if (drawAnimStack[i].colorAnim.colorDataKind != -1) {
                ApplyColorAnim(i, &a, &r, &g, &b);
            }
        }
    }

    uint32_t out = static_cast<uint32_t>(static_cast<int>(a * alpha));
    out = (out << 8) | static_cast<uint32_t>(static_cast<int>(r));
    out = (out << 8) | static_cast<uint32_t>(static_cast<int>(g));
    out = (out << 8) | static_cast<uint32_t>(static_cast<int>(b));
    return out;
}

// Retail: 0x004eb670 | PDB: 0x004eceb0
void UIDrawInfo::GetDrawColor8(float* a, uint8_t* r, uint8_t* g, uint8_t* b,
                               float alpha, bool applyColorAnim)
{
    if (drawAnimCount == 0) {
        *a *= alpha;
        return;
    }

    float fa = *a;
    float fr = static_cast<float>(*r);
    float fg = static_cast<float>(*g);
    float fb = static_cast<float>(*b);

    if (applyColorAnim) {
        for (int i = drawAnimCount - 1; i >= 0; --i) {
            if (drawAnimStack[i].colorAnim.colorDataKind != -1) {
                ApplyColorAnim(i, &fa, &fr, &fg, &fb);
            }
        }
    }

    *a = fa * alpha;
    *r = static_cast<uint8_t>(static_cast<int>(fr));
    *g = static_cast<uint8_t>(static_cast<int>(fg));
    *b = static_cast<uint8_t>(static_cast<int>(fb));
}

// Retail: 0x004eb760 | PDB: 0x004ecfa0
void UIDrawInfo::GetDrawColorF(float* a, float* r, float* g, float* b,
                               float alpha, bool applyColorAnim)
{
    if (drawAnimCount == 0) {
        *a *= alpha;
        return;
    }

    float fa = *a;
    float fr = *r;
    float fg = *g;
    float fb = *b;

    if (applyColorAnim) {
        for (int i = drawAnimCount - 1; i >= 0; --i) {
            if (drawAnimStack[i].colorAnim.colorDataKind != -1) {
                ApplyColorAnim(i, &fa, &fr, &fg, &fb);
            }
        }
    }

    *a = fa * alpha;
    *r = fr;
    *g = fg;
    *b = fb;
}

// Retail: 0x004eb830 | PDB: 0x004ed070
void UIDrawInfo::ApplyTransAnim(int idx, float* x, float* y, float* z)
{
    const UITransDrawAnim& anim = drawAnimStack[idx].transAnim;
    if (anim.transDataKind == 0) {
        *x *= anim.x;
        *y *= anim.y;
        *z *= anim.z;
    } else if (anim.transDataKind == 1) {
        *x += anim.x;
        *y += anim.y;
        *z += anim.z;
    } else {
        *x = anim.x;
        *y = anim.y;
        *z = anim.z;
    }
}

// Retail: 0x004eb8b0 | PDB: 0x004ed0f0
void UIDrawInfo::GetTransXYZ(float* x, float* y, float* z)
{
    for (int i = drawAnimCount - 1; i >= 0; --i) {
        if (drawAnimStack[i].transAnim.transDataKind != -1) {
            ApplyTransAnim(i, x, y, z);
        }
    }
}

// Retail: 0x004eb900 | PDB: 0x004ed140
void UIDrawInfo::ApplyScaleAnim(int idx, float* x, float* y, float* z)
{
    const UIScaleDrawAnim& anim = drawAnimStack[idx].scaleAnim;
    if (anim.scaleDataKind == 0) {
        *x *= anim.x;
        *y *= anim.y;
        *z *= anim.z;
    } else if (anim.scaleDataKind == 1) {
        *x += anim.x;
        *y += anim.y;
        *z += anim.z;
    } else {
        *x = anim.x;
        *y = anim.y;
        *z = anim.z;
    }
}

// Retail: 0x004eb980 | PDB: 0x004ed1c0
void UIDrawInfo::GetScaleXYZ(float* x, float* y, float* z)
{
    for (int i = drawAnimCount - 1; i >= 0; --i) {
        if (drawAnimStack[i].scaleAnim.scaleDataKind != -1) {
            ApplyScaleAnim(i, x, y, z);
        }
    }
}

// ============================================================================
// UIItem generic animation & vtable helpers
// ============================================================================

// Retail: 0x004eb9c0 | PDB: 0x004ed200
void UIItem_StartAnim(UIItem* item, int animType)
{
    UIAnimGroupSets* groupSets = item->fnTable->getAnimGroupSetsFn(item);
    if (groupSets == nullptr || (item->itemFlags & 0x8000u) != 0) {
        return;
    }

    UIAnimRun* animRun = item->fnTable->getAnimRunFn(item);
    if (animRun == nullptr) {
        return;
    }

    UIAnimSet* animSet = Call_UIAnimGroupSets_FindAnim(groupSets, static_cast<int16_t>(animType));
    if (animSet != nullptr) {
        Call_UIAnimRun_StartAnimSet(animRun, animSet);
    }
}

// Retail: 0x004eba10 | PDB: 0x004ed250
void UIItem_ReplaceAnim(UIItem* item, int oldAnimType, int newAnimType)
{
    if ((item->itemFlags & 0x8000u) != 0) {
        return;
    }

    UIAnimGroupSets* groupSets = item->fnTable->getAnimGroupSetsFn(item);
    if (groupSets == nullptr) {
        return;
    }

    UIAnimRun* animRun = item->fnTable->getAnimRunFn(item);
    if (animRun == nullptr) {
        return;
    }

    if (Call_UIAnimRun_IsPlayingAnim(animRun, static_cast<int16_t>(oldAnimType))) {
        UIAnimSet* animSet = Call_UIAnimGroupSets_FindAnim(groupSets, static_cast<int16_t>(newAnimType));
        if (animSet != nullptr) {
            Call_UIAnimRun_StartAnimSet(animRun, animSet);
        } else {
            Call_UIAnimRun_ClearAnimation(animRun);
        }
    }
}

// Retail: 0x004eba70 | PDB: 0x004ed2b0
bool UIItem_IsAnimDone(UIItem* item, int animType)
{
    if ((item->itemFlags & 0x8000u) != 0) {
        return true;
    }

    UIAnimGroupSets* groupSets = item->fnTable->getAnimGroupSetsFn(item);
    if (groupSets == nullptr) {
        return true;
    }

    UIAnimRun* animRun = item->fnTable->getAnimRunFn(item);
    if (animRun == nullptr) {
        return true;
    }

    return Call_UIAnimRun_IsAnimDone(animRun, static_cast<int16_t>(animType));
}

// Retail: 0x004ebab0 | PDB: 0x004ed2f0
void UIItem::SetVirtualTable()
{
    switch (itemType) {
    case UIITEM_BASE:
        fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_BaseItemFnTable);
        break;
    case UIITEM_GROUP:
        static_cast<UIItemGroup*>(this)->SetVirtualTable();
        break;
    case UIITEM_STATIC_TEXT:
        static_cast<UIItemStaticText*>(this)->SetVirtualTable();
        break;
    case UIITEM_DYNAMIC_TEXT:
        static_cast<UIItemDynamicText*>(this)->SetVirtualTable();
        break;
    case UIITEM_TEXT_SELECTOR:
        static_cast<UIItemTextSelector*>(this)->SetVirtualTable();
        break;
    case UIITEM_EDIT_TEXT:
        static_cast<UIItemEditText*>(this)->SetVirtualTable();
        break;
    case UIITEM_MODEL:
        static_cast<UIItemModel*>(this)->SetVirtualTable();
        break;
    case UIITEM_IMAGE:
        static_cast<UIItemImage*>(this)->SetVirtualTable();
        break;
    case UIITEM_RECT:
        static_cast<UIItemRect*>(this)->SetVirtualTable();
        break;
    case UIITEM_METER:
        static_cast<UIItemMeter*>(this)->SetVirtualTable();
        break;
    case UIITEM_GROUP_SELECTOR:
        static_cast<UIItemGroupSelector*>(this)->SetVirtualTable();
        break;
    case UIITEM_INVENTORY:
        static_cast<UIItemInventorySelector*>(this)->SetVirtualTable();
        break;
    case UIITEM_SLIDER:
        static_cast<UIItemSlider*>(this)->SetVirtualTable();
        break;
    case UIITEM_ROUNDED_RECT:
        static_cast<UIItemRoundedRect*>(this)->SetVirtualTable();
        break;
    case UIITEM_RRECT_OUTLINE:
        static_cast<UIItemRRectOutline*>(this)->SetVirtualTable();
        break;
    case UIITEM_TEXT_LOG:
        static_cast<UIItemTextLog*>(this)->SetVirtualTable();
        break;
    default:
        break;
    }
}

// Retail: 0x004ebb60 | PDB: 0x004ed3a0
bool UIItem::GetAnchor(float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    if ((itemFlags & 0x1000u) != 0) {
        *ioX += drawInfo->anchorX;
        *ioY += drawInfo->anchorY;
        return true;
    }

    bool usedDrawAnchor = false;
    if (*ioX == 0.0f) {
        *ioX = drawInfo->anchorX;
        usedDrawAnchor = true;
    }
    if (*ioY == 0.0f) {
        *ioY = drawInfo->anchorY;
        usedDrawAnchor = true;
    }
    return usedDrawAnchor;
}

// ============================================================================
// UIApplyHideFunction
// ============================================================================

// Retail: 0x004ebd90 | PDB: 0x004ed5d0
bool UIApplyHideFunction(int16_t hideFnID, int16_t gameValue, int32_t param,
                         bool invertFlag, int16_t arg4, int16_t arg5)
{
    if (hideFnID == 0) {
        return false;
    }

    UIHideFn fn = Call_GetHideFn(hideFnID);
    if (fn == nullptr) {
        return false;
    }

    int32_t arg = param;
    if (hideFnID == 0x21 || hideFnID == 0x22 || hideFnID == 0x23) {
        arg = gameValue;
    } else if (hideFnID == 0x2d) {
        arg = arg4;
    } else if (hideFnID == 0x2e) {
        arg = arg5;
    }

    bool res = fn(arg);
    return invertFlag ? !res : res;
}

// ============================================================================
// UIItemGroup
// ============================================================================

// Retail: 0x004ebbd0 | PDB: 0x004ed410
void UIItemGroup_Destroy(UIItem* item)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->destroyFn(items[i]);
    }
}

// Retail: 0x004ebc00 | PDB: 0x004ed440
void UIItemGroup_DoBack(UIItem* item, bool b)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->doBackFn(items[i], b);
    }
}

// Retail: 0x004ebc30 | PDB: 0x004ed470
int UIItemGroup_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    if ((item->itemFlags & 0x2000u) != 0) {
        return 0;
    }

    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        int res = items[i]->fnTable->procFn(items[i], menu, ctrl);
        if (res != 0) {
            return res;
        }
    }
    return 0;
}

// Retail: 0x004ebc80 | PDB: 0x004ed4c0
void UIItemGroup_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }

    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->setColorFn(items[i], color);
    }
}

// Retail: 0x004ebcc0 | PDB: 0x004ed500
void UIItemGroup_ResetColor(UIItem* item)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->resetColorFn(items[i]);
    }
}

// Retail: 0x004ebcf0 | PDB: 0x004ed530
void UIItemGroup_SetAlphaMod(UIItem* item, float alpha)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->setAlphaModFn(items[i], alpha);
    }
}

// Retail: 0x004ebd20 | PDB: 0x004ed560
bool UIItemGroup::CheckGroupLoop(UIItemGroup* ancestor)
{
    UIItemGroup* cur = this;
    for (;;) {
        if (cur == ancestor) {
            return true;
        }
        UIItem** items = cur->GetItems();
        int i = 0;
        for (; i < cur->itemCount; ++i) {
            UIItem* child = items[i];
            if (child->itemType == UIITEM_GROUP) {
                UIItemGroup* childGroup = static_cast<UIItemGroup*>(child);
                if (ancestor != nullptr) {
                    if (childGroup->CheckGroupLoop(ancestor)) {
                        continue;
                    }
                }
                ancestor = cur;
                cur = childGroup;
                break;
            }
        }
        if (i >= cur->itemCount) {
            return false;
        }
    }
}

// Retail: 0x004ebe20 | PDB: 0x004ed660
bool UIItemGroup_Init(UIItem* item, UIInitInfo* initInfo)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    if (group->CheckGroupLoop(nullptr)) {
        return false;
    }

    group->wasHidden = 1;
    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        if (!items[i]->fnTable->initFn(items[i], initInfo)) {
            return false;
        }
    }
    return true;
}

// Retail: 0x004ebe80 | PDB: 0x004ed6c0
void UIItemGroup_DoFront(UIItem* item)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    if ((group->itemFlags & 0x8000u) != 0) {
        return;
    }

    bool invert = ((group->itemFlags >> 10) & 1u) != 0;
    if (UIApplyHideFunction(group->hideFnID, group->hideFnGameValue, group->hideFnParam, invert, 0, 0)) {
        return;
    }

    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->doFrontFn(items[i]);
    }
}

// Retail: 0x004ebef0 | PDB: 0x004ed730
void UIItemGroup_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    bool hidden = ((group->itemFlags & 0x8000u) != 0);

    if (!hidden) {
        bool invert = ((group->itemFlags >> 10) & 1u) != 0;
        hidden = UIApplyHideFunction(group->hideFnID, group->hideFnGameValue, group->hideFnParam, invert, 0, 0);
        if (!hidden) {
            float ax = group->anchorX;
            float ay = group->anchorY;
            group->GetAnchor(&ax, &ay, drawInfo);
            drawInfo->anchorX = ax;
            drawInfo->anchorY = ay;

            if (group->onVisStartAnim != -1 && group->wasHidden != 0) {
                group->fnTable->startAnimFn(group, group->onVisStartAnim);
            }

            if (Call_IsWidescreen()) {
                drawInfo->anchorX += group->wideXOffset;
            }

            float savedAnchorY = drawInfo->anchorY;
            float savedMaxY = drawInfo->maxAnchorY;
            bool stackY = ((group->itemFlags & 0x0800u) != 0);
            if (stackY) {
                drawInfo->maxAnchorY = savedAnchorY;
            }

            UIItem** items = group->GetItems();
            for (int i = 0; i < group->itemCount; ++i) {
                items[i]->fnTable->drawFn(items[i], drawInfo);
                if (stackY) {
                    drawInfo->anchorY = drawInfo->maxAnchorY;
                }
            }

            if ((group->itemFlags & 0x0040u) == 0) {
                drawInfo->anchorY    = savedAnchorY;
                drawInfo->maxAnchorY = savedMaxY;
            }

            if (Call_IsWidescreen()) {
                drawInfo->anchorX -= group->wideXOffset;
            }
        }
    }

    group->wasHidden = hidden ? 1u : 0u;
}

// Retail: 0x004ec050 | PDB: 0x004ed890
void UIItemGroup_StartAnim(UIItem* item, int animType)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    if ((group->itemFlags & 0x8000u) != 0) {
        return;
    }

    bool invert = ((group->itemFlags >> 10) & 1u) != 0;
    if (UIApplyHideFunction(group->hideFnID, group->hideFnGameValue, group->hideFnParam, invert, 0, 0)) {
        return;
    }

    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->startAnimFn(items[i], animType);
    }
}

// Retail: 0x004ec0d0 | PDB: 0x004ed910
void UIItemGroup_ReplaceAnim(UIItem* item, int oldAnimType, int newAnimType)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    if ((group->itemFlags & 0x8000u) != 0) {
        return;
    }

    bool invert = ((group->itemFlags >> 10) & 1u) != 0;
    if (UIApplyHideFunction(group->hideFnID, group->hideFnGameValue, group->hideFnParam, invert, 0, 0)) {
        return;
    }

    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        items[i]->fnTable->replaceAnimFn(items[i], oldAnimType, newAnimType);
    }
}

// Retail: 0x004ec150 | PDB: 0x004ed990
bool UIItemGroup_IsAnimDone(UIItem* item, int animType)
{
    UIItemGroup* group = static_cast<UIItemGroup*>(item);
    if ((group->itemFlags & 0x8000u) != 0) {
        return true;
    }

    bool invert = ((group->itemFlags >> 10) & 1u) != 0;
    if (UIApplyHideFunction(group->hideFnID, group->hideFnGameValue, group->hideFnParam, invert, 0, 0)) {
        return true;
    }

    UIItem** items = group->GetItems();
    for (int i = 0; i < group->itemCount; ++i) {
        if (!items[i]->fnTable->isAnimDoneFn(items[i], animType)) {
            return false;
        }
    }
    return true;
}

// Retail: 0x004ec1e0 | PDB: 0x004eda20
void UIItemGroup::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_ItemGroupFnTable);
    if (CheckGroupLoop(nullptr)) {
        return;
    }

    UIItem** items = GetItems();
    for (int i = 0; i < itemCount; ++i) {
        items[i]->SetVirtualTable();
    }
}
