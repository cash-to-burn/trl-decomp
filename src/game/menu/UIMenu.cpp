#include "game/menu/UIMenu.h"

#include "game/menu/UIMemoryManager.h"
#include "game/menu/UIMenuHandler.h"
#include "game/menu/UIMouse.h"
#include "game/menu/UIScreen.h"
#include "game/menu/UISystem.h"

#include <cstdint>

namespace {

// Retail globals
constexpr uintptr_t kGlobalWidescreenScaleXAddr = 0x010fc860; // float
constexpr uintptr_t kGlobalWidescreenScaleYAddr = 0x010fc864; // float
constexpr uintptr_t kGlobalLastPushTimeAddr     = 0x01113868; // uint32_t
constexpr uintptr_t kGlobalUISystemPtrAddr      = 0x01116140; // UISystem*

constexpr float kInterItemPixelScale = 1.0f / 448.0f;

using RetailMenuCommandFn = int(__cdecl*)(UIMenu*, UIMenuItem*, int, char*, int);
using RetailDisableFn     = bool(__cdecl*)(int);

// Retail functions
uint32_t Retail_WIN_TimeMS()
{
    using Fn = uint32_t(__cdecl*)();
    return reinterpret_cast<Fn>(0x004025f0)();
}

bool Retail_RND_IsWidescreen()
{
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x0040c6b0)();
}

float Retail_GAMEVALUE_GetValue(int id)
{
    using Fn = float(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004525b0)(id);
}

RetailMenuCommandFn Retail_LookupMenuCommand(int commandId)
{
    using Fn = RetailMenuCommandFn(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e5ce0)(commandId);
}

UIScreenProcessFn Retail_LookupProcessFn(int processFnId)
{
    using Fn = UIScreenProcessFn(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e5cf0)(processFnId);
}

RetailDisableFn Retail_LookupDisableFn(int disableFnId)
{
    using Fn = RetailDisableFn(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e5d00)(disableFnId);
}

void Retail_DYNSFX_StartSfx(int sfxId)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x005c5530)(sfxId);
}

float InterItemSpacingToNorm(int16_t spacing)
{
    return (spacing != 0) ? (static_cast<float>(spacing) * kInterItemPixelScale) : 0.0f;
}

} // namespace

// Retail: 0x004f36b0 | PDB: 0x004f4f20
UIMenu* UIMenuLookup(int menuID)
{
    if (menuID == 0) {
        return nullptr;
    }
    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    return uiSys->GetMenu(static_cast<int16_t>(menuID));
}

// Retail: 0x004f36d0 | PDB: 0x004f4f40
bool UIMenuItem::Init(UIInitInfo* initInfo)
{
    bool ok = true;
    if (textItem != nullptr) {
        ok = textItem->fnTable->initFn(textItem, initInfo);
        if (!ok) {
            return false;
        }
    }
    if (drawItems != nullptr) {
        ok = drawItems->fnTable->initFn(drawItems, initInfo);
    }
    if (!ok) {
        return false;
    }
    if (selectedItems != nullptr) {
        ok = selectedItems->fnTable->initFn(selectedItems, initInfo);
    }
    if (!ok) {
        return false;
    }
    if (textSelector != nullptr) {
        ok = textSelector->Init(initInfo);
    }
    if (!ok) {
        return false;
    }
    if (subMenu != nullptr) {
        ok = subMenu->Init(initInfo);
    }
    if (!ok) {
        return false;
    }
    if (dataList != nullptr) {
        return dataList->Init(initInfo->menu);
    }
    return ok;
}

// Retail: 0x004f3760 | PDB: 0x004f4fd0
void UIMenuItem::Destroy()
{
    if (textItem != nullptr) {
        textItem->fnTable->destroyFn(textItem);
    }
    if (textSelector != nullptr) {
        textSelector->fnTable->destroyFn(textSelector);
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->destroyFn(drawItems);
    }
    if (selectedItems != nullptr) {
        selectedItems->fnTable->destroyFn(selectedItems);
    }
    if (subMenu != nullptr) {
        subMenu->Destroy();
    }
    if (dataList != nullptr) {
        dataList->Destroy();
    }
    subMenu = nullptr;
}

// Retail: 0x004f37d0 | PDB: 0x004f5040
void UIMenuItem::DoBack(bool isPushing)
{
    if (textItem != nullptr) {
        textItem->fnTable->doBackFn(textItem, isPushing);
    }
    if (textSelector != nullptr) {
        textSelector->fnTable->doBackFn(textSelector, isPushing);
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->doBackFn(drawItems, isPushing);
    }
    if (selectedItems != nullptr && (flags & 1u) != 0) {
        selectedItems->fnTable->doBackFn(selectedItems, isPushing);
    }
    if (subMenu != nullptr) {
        subMenu->DoBack(isPushing);
    }
}

// Retail: 0x004f3840 | PDB: 0x004f50b0
void UIMenuItem::ReplaceAnim(int oldAnim, int newAnim)
{
    if (textItem != nullptr) {
        textItem->fnTable->replaceAnimFn(textItem, oldAnim, newAnim);
    }
    if (textSelector != nullptr) {
        textSelector->fnTable->replaceAnimFn(textSelector, oldAnim, newAnim);
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->replaceAnimFn(drawItems, oldAnim, newAnim);
    }
    if ((flags & 1u) != 0 && selectedItems != nullptr) {
        selectedItems->fnTable->replaceAnimFn(selectedItems, oldAnim, newAnim);
    }
}

// Retail: 0x004f38b0 | PDB: 0x004f5120
bool UIMenuItem::IsAnimDone(int animType)
{
    if (textItem != nullptr && !textItem->fnTable->isAnimDoneFn(textItem, animType)) {
        return false;
    }
    if (textSelector != nullptr && !textSelector->fnTable->isAnimDoneFn(textSelector, animType)) {
        return false;
    }
    if (drawItems != nullptr && !drawItems->fnTable->isAnimDoneFn(drawItems, animType)) {
        return false;
    }
    return true;
}

// Retail: 0x004f3910 | PDB: 0x004f5180
bool UIMenuItem::CanSelect() const
{
    if ((flags & 0x40000000u) != 0) {
        return false;
    }
    if ((flags & 0x80000000u) != 0) {
        return false;
    }
    if ((flags & 0x20000000u) != 0) {
        return false;
    }
    return true;
}

// Retail: 0x004f3940 | PDB: 0x004f51b0
void UIMenuItem::SetColor(uint32_t color)
{
    if (textItem != nullptr && (textItem->itemFlags & 0x4000u) == 0) {
        textItem->SetColor(color);
    }
    if (textSelector != nullptr && (textSelector->itemFlags & 0x4000u) == 0) {
        textSelector->SetColor(color);
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->setColorFn(drawItems, color);
    }
}

// Retail: 0x004f3990 | PDB: 0x004f5200
void UIMenuItem::ResetColor()
{
    if (textItem != nullptr) {
        textItem->ResetColor();
    }
    if (textSelector != nullptr) {
        textSelector->ResetColor();
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->resetColorFn(drawItems);
    }
}

// Retail: 0x004f39c0 | PDB: 0x004f5230
void UIMenu::SetVirtualTable()
{
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        UIMenuItem* item = items[i];
        if (item->textItem != nullptr) {
            item->textItem->SetVirtualTable();
        }
        if (item->drawItems != nullptr) {
            item->drawItems->SetVirtualTable();
        }
        if (item->selectedItems != nullptr) {
            item->selectedItems->SetVirtualTable();
        }
        if (item->textSelector != nullptr) {
            item->textSelector->SetVirtualTable();
        }
        if (item->subMenuID != 0) {
            item->subMenu = UIMenuLookup(item->subMenuID);
            if (item->subMenu != nullptr) {
                item->subMenu->SetVirtualTable();
            }
        }
    }
    if (selector != nullptr) {
        selector->SetVirtualTable();
    }
    if (closedItems != nullptr) {
        closedItems->SetVirtualTable();
    }
    if (backgroundItems != nullptr) {
        backgroundItems->SetVirtualTable();
    }
}

// Retail: 0x004f3a70 | PDB: 0x004f52e0
bool UIMenu::IsAnimDone(int animType, bool recursive)
{
    if (((menuFlags >> 15) & 1u) != 0) {
        if (closedItems != nullptr) {
            return closedItems->fnTable->isAnimDoneFn(closedItems, animType);
        }
        return true;
    }

    if (runMenu != nullptr && !runMenu->animRun.IsAnimDone(static_cast<int16_t>(animType))) {
        return false;
    }

    if (recursive) {
        if (runMenu != nullptr && runMenu->selectedIndex >= 0 && selector != nullptr) {
            if (!selector->fnTable->isAnimDoneFn(selector, animType)) {
                return false;
            }
        }
        if (backgroundItems != nullptr && !backgroundItems->fnTable->isAnimDoneFn(backgroundItems, animType)) {
            return false;
        }
        UIMenuItem** items = GetMenuItems();
        for (int32_t i = 0; i < menuItemCount; ++i) {
            if ((items[i]->flags & 0x80000000u) == 0 && !items[i]->IsAnimDone(animType)) {
                return false;
            }
        }
    }
    return true;
}

// Retail: 0x004f3b50 | PDB: 0x004f53c0
UIMenuItem* UIMenu::GetCancelItem() const
{
    const UIMenuItem* const* items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        uint32_t f = items[i]->flags;
        if ((f & 0x08000000u) != 0) {
            bool selectable = ((f & 0x40000000u) == 0) &&
                              ((f & 0x80000000u) == 0) &&
                              ((f & 0x20000000u) == 0);
            if (selectable || (f & 0x00100000u) != 0) {
                return const_cast<UIMenuItem*>(items[i]);
            }
        }
    }
    return nullptr;
}

// Retail: 0x004f3bb0 | PDB: 0x004f5420
UIMenuItem* UIMenu::GetSelectedItem() const
{
    if (runMenu != nullptr && runMenu->selectedIndex >= 0 && runMenu->selectedIndex < menuItemCount) {
        return const_cast<UIMenuItem*>(GetMenuItems()[runMenu->selectedIndex]);
    }
    return nullptr;
}

// Retail: 0x004f3bd0 (SecuROM-wrapped) | PDB: 0x004f5440
int UIMenu::GetSelectedIndex() const
{
    return (runMenu != nullptr) ? runMenu->selectedIndex : -1;
}

// Retail: 0x004f3bf0 (SecuROM-wrapped) | PDB: 0x004f5460
void UIMenu::SelectFirst()
{
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        if (items[i]->CanSelect()) {
            SelectItem(i, false);
            return;
        }
    }
    SelectItem(-1, false);
}

// Retail: 0x004f3cb0 (SecuROM-wrapped) | PDB: 0x004f5520
bool UIMenu::SelectFromGameValue(int value)
{
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        if (items[i]->commandParm == value && items[i]->CanSelect()) {
            SelectItem(i, false);
            return true;
        }
    }
    return false;
}

// Retail: 0x004f3d30 | PDB: 0x004f55a0
void UIMenu::DoFront()
{
    if (runMenu == nullptr) {
        return;
    }
    if (closedItems != nullptr) {
        closedItems->fnTable->doFrontFn(closedItems);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->doFrontFn(backgroundItems);
    }
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        UIMenuItem* item = items[i];
        if (item->textItem != nullptr) {
            item->textItem->fnTable->doFrontFn(item->textItem);
        }
        if (item->textSelector != nullptr) {
            item->textSelector->fnTable->doFrontFn(item->textSelector);
        }
        if (item->drawItems != nullptr) {
            item->drawItems->fnTable->doFrontFn(item->drawItems);
        }
        if (item->selectedItems != nullptr && (item->flags & 1u) != 0) {
            item->selectedItems->fnTable->doFrontFn(item->selectedItems);
        }
        if (item->subMenu != nullptr) {
            item->subMenu->DoFront();
        }
    }
}

// Retail: 0x004f3de0 | PDB: 0x004f5650
void UIMenu::DoBack(bool isPushing)
{
    if (runMenu == nullptr) {
        return;
    }
    if (closedItems != nullptr) {
        closedItems->fnTable->doBackFn(closedItems, isPushing);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->doBackFn(backgroundItems, isPushing);
    }
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        items[i]->DoBack(isPushing);
    }
}

// Retail: 0x004f3e40 | PDB: 0x004f56b0
void UIMenu::Open()
{
    if (runMenu == nullptr || runMenu->isOpen) {
        return;
    }
    runMenu->isOpen = true;
    Retail_DYNSFX_StartSfx(menuStyle->openSoundID);

    bool selected = false;
    if (selectGameValue != 0) {
        int val = static_cast<int>(Retail_GAMEVALUE_GetValue(selectGameValue));
        selected = SelectFromGameValue(val);
    }
    if (!selected) {
        SelectFirst();
    }

    if (menuStyle->animGroup != nullptr) {
        UIAnimSet* set = menuStyle->animGroup->FindAnim(3);
        if (set != nullptr) {
            runMenu->animRun.StartAnimSet(set);
            runMenu->state = 1;
        } else {
            runMenu->animRun.ClearAnimation();
        }
    }

    if (selector != nullptr) {
        selector->fnTable->startAnimFn(selector, 3);
    }
}

// Retail: 0x004f3ee0 | PDB: 0x004f5750
bool UIMenu::IsSelectedItemOpen() const
{
    UIMenuItem* item = GetSelectedItem();
    if (item == nullptr) {
        return false;
    }
    if (item->subMenu != nullptr && item->subMenu->runMenu != nullptr && item->subMenu->runMenu->isOpen) {
        return true;
    }
    if (item->dataList != nullptr && item->dataList->runDataList != nullptr && item->dataList->runDataList->isOpen) {
        return true;
    }
    return false;
}

// Retail: 0x004f3f30 (SecuROM-wrapped) | PDB: 0x004f57a0
uint32_t UIMenu::GetSelectionColor() const
{
    return (menuStyle != nullptr) ? menuStyle->selectedColor : 0x80808080u;
}

// Retail: 0x004f3f50 (SecuROM-wrapped) | PDB: 0x004f57c0
uint32_t UIMenu::GetDisabledColor() const
{
    return (menuStyle != nullptr) ? menuStyle->disabledColor : 0x80808080u;
}

// Retail: 0x004f3f70 (SecuROM-wrapped) | PDB: 0x004f57e0
void UIMenu::PlayAcceptSound() const
{
    if (menuStyle != nullptr) {
        Retail_DYNSFX_StartSfx(menuStyle->acceptSoundID);
    }
}

// Retail: 0x004f3f90 (SecuROM-wrapped) | PDB: 0x004f5800
void UIMenu::PlayMoveSound() const
{
    if (menuStyle != nullptr) {
        Retail_DYNSFX_StartSfx(menuStyle->moveSoundID);
    }
}

// Retail: 0x004f3fb0 (SecuROM-wrapped) | PDB: 0x004f5820
void UIMenu::PlayToggleSound() const
{
    if (menuStyle != nullptr) {
        Retail_DYNSFX_StartSfx(menuStyle->toggleSoundID);
    }
}

// Retail: 0x004f3fd0 (SecuROM-wrapped) | PDB: 0x004f5840
void UIMenu::PlayMeterSound() const
{
    if (menuStyle != nullptr) {
        Retail_DYNSFX_StartSfx(menuStyle->meterSoundID);
    }
}

// Retail: 0x004f3ff0 (SecuROM-wrapped) | PDB: 0x004f5860
void UIMenu::PlayFailSound() const
{
    if (menuStyle != nullptr) {
        Retail_DYNSFX_StartSfx(menuStyle->failSoundID);
    }
}

// Retail: 0x004f4010 (SecuROM-wrapped) | PDB: 0x004f5880
void UIMenu::PlayCancelSound() const
{
    if (menuStyle != nullptr) {
        Retail_DYNSFX_StartSfx(menuStyle->cancelSoundID);
    }
}

// Retail: 0x004f4030 | PDB: 0x004f58a0
void UIMenuItem::StartAnim(int animType)
{
    if (textItem != nullptr) {
        textItem->fnTable->startAnimFn(textItem, animType);
    }
    if (textSelector != nullptr) {
        textSelector->fnTable->startAnimFn(textSelector, animType);
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->startAnimFn(drawItems, animType);
    }
    if ((flags & 1u) != 0 && selectedItems != nullptr) {
        selectedItems->fnTable->startAnimFn(selectedItems, animType);
    }
    if (subMenu != nullptr && subMenu->runMenu != nullptr && subMenu->runMenu->isOpen) {
        if (animType == 12 || animType == 11) {
            subMenu->StartAnim(animType, true);
        }
    }
}

// Retail: 0x004f40c0 | PDB: 0x004f5930
bool UIMenuItem::Draw(UIMenu* menu, UIDrawInfo* drawInfo)
{
    if ((flags & 0x80000000u) != 0) {
        return false;
    }

    if ((flags & 1u) != 0 && selectedItems != nullptr) {
        bool subOpen = (subMenu != nullptr && subMenu->runMenu != nullptr && subMenu->runMenu->isOpen);
        if (!subOpen) {
            float savedX = drawInfo->anchorX;
            float savedY = drawInfo->anchorY;
            float savedMaxY = drawInfo->maxAnchorY;
            selectedItems->fnTable->drawFn(selectedItems, drawInfo);
            drawInfo->anchorX = savedX;
            drawInfo->anchorY = savedY;
            drawInfo->maxAnchorY = savedMaxY;
        }
    }

    if (textItem != nullptr) {
        textItem->fnTable->drawFn(textItem, drawInfo);
    }
    if (dataList == nullptr && textItem != nullptr && (textItem->itemFlags & 0x8000u) == 0) {
        UIMouse::SetRegionTypeMenuItem(menu, this);
    }

    if (drawItems != nullptr) {
        drawItems->fnTable->drawFn(drawItems, drawInfo);
    }
    if (dataList == nullptr && drawItems != nullptr) {
        UIMouse::UpdateRegionTypeMeter(menu, this);
        UIMouse::SetRegionTypeMultiMenuItems(menu, this);
    }

    if (textSelector != nullptr) {
        textSelector->fnTable->drawFn(textSelector, drawInfo);
    }
    if (dataList == nullptr && textSelector != nullptr && (textSelector->itemFlags & 0x8000u) == 0) {
        UIMouse::SetRegionTypeMenuItem(menu, this);
    }

    if (subMenu != nullptr) {
        bool shouldDrawSub = false;
        if ((flags & 1u) != 0) {
            shouldDrawSub = true;
        } else {
            bool subOpen = (subMenu->runMenu != nullptr && subMenu->runMenu->isOpen);
            if (!subOpen && subMenu->closedItems != nullptr) {
                shouldDrawSub = true;
            }
        }
        if (shouldDrawSub) {
            UIDrawInfo subDrawInfo = *drawInfo;
            float spacing = InterItemSpacingToNorm(menu->menuStyle->interItemSpace);
            subDrawInfo.anchorY = subDrawInfo.maxAnchorY + spacing;
            drawInfo->anchorY = drawInfo->maxAnchorY + spacing;
            subMenu->Draw(&subDrawInfo);
            drawInfo->maxAnchorY = subDrawInfo.maxAnchorY;
        }
    }

    if (dataList != nullptr) {
        float spacing = InterItemSpacingToNorm(menu->menuStyle->interItemSpace);
        drawInfo->anchorY = drawInfo->maxAnchorY + spacing;
        dataList->Draw(drawInfo);
    }

    return true;
}

// Retail: 0x004f42e0 | PDB: 0x004f5b50
void UIMenu::StartAnim(int animType, bool recursive)
{
    UIAnimSet* set = (menuStyle->animGroup != nullptr)
                         ? menuStyle->animGroup->FindAnim(static_cast<int16_t>(animType))
                         : nullptr;

    if (((menuFlags >> 15) & 1u) != 0) {
        if (set != nullptr && closedItems != nullptr) {
            closedItems->fnTable->startAnimFn(closedItems, animType);
        }
        return;
    }

    if (set != nullptr) {
        runMenu->animRun.StartAnimSet(set);
        if (animType == 3) {
            runMenu->state = 1;
        } else if (animType == 4) {
            runMenu->state = 4;
        }
    } else {
        runMenu->animRun.ClearAnimation();
    }

    if (recursive) {
        if (runMenu != nullptr && runMenu->selectedIndex >= 0 && selector != nullptr) {
            selector->fnTable->startAnimFn(selector, animType);
        }
        if (backgroundItems != nullptr) {
            backgroundItems->fnTable->startAnimFn(backgroundItems, animType);
        }
        UIMenuItem** items = GetMenuItems();
        for (int32_t i = 0; i < menuItemCount; ++i) {
            if ((items[i]->flags & 0x80000000u) == 0) {
                items[i]->StartAnim(animType);
            }
        }
    }
}

// Retail: 0x004f43e0 | PDB: 0x004f5c50
void UIMenu::StartPressAnim()
{
    if (selector != nullptr) {
        selector->fnTable->startAnimFn(selector, 9);
    }
    UIMenuItem* item = GetSelectedItem();
    if (item != nullptr) {
        if (item->textItem != nullptr) {
            item->textItem->fnTable->startAnimFn(item->textItem, 9);
        }
        if (item->textSelector != nullptr) {
            item->textSelector->fnTable->startAnimFn(item->textSelector, 9);
        }
        if (item->drawItems != nullptr) {
            item->drawItems->fnTable->startAnimFn(item->drawItems, 9);
        }
        if ((item->flags & 1u) != 0 && item->selectedItems != nullptr) {
            item->selectedItems->fnTable->startAnimFn(item->selectedItems, 9);
        }
    }
}

// Retail: 0x004f4470 | PDB: 0x004f5ce0
void UIMenu::CancelPressAnim()
{
    if (selector != nullptr) {
        selector->fnTable->replaceAnimFn(selector, 9, 0);
    }
    UIMenuItem* item = GetSelectedItem();
    if (item != nullptr) {
        item->ReplaceAnim(9, 0);
    }
}

// Retail: 0x004f44b0 | PDB: 0x004f5d20
void UIMenu::Draw(UIDrawInfo* drawInfo)
{
    bool isOpen = (runMenu != nullptr && runMenu->isOpen);
    runMenu->animRun.StackAnimation(reinterpret_cast<UIAnimStack*>(drawInfo), true);

    if (closedItems != nullptr && !isOpen) {
        closedItems->fnTable->drawFn(closedItems, drawInfo);
        drawInfo->anchorY = drawInfo->maxAnchorY + InterItemSpacingToNorm(menuStyle->interItemSpace);
        runMenu->animRun.PopAnimation(reinterpret_cast<UIAnimStack*>(drawInfo));
        return;
    }

    if (((menuFlags >> 15) & 1u) != 0 && !isOpen) {
        runMenu->animRun.PopAnimation(reinterpret_cast<UIAnimStack*>(drawInfo));
        return;
    }

    UIDrawInfo localInfo = *drawInfo;
    float ax = anchorX;
    float ay = anchorY;
    if (Retail_RND_IsWidescreen() && (menuFlags & 0x0800u) != 0) {
        ax = (ax - 0.5f) / (*reinterpret_cast<float*>(kGlobalWidescreenScaleXAddr)) + 0.5f;
        ay = (ay - 0.5f) / (*reinterpret_cast<float*>(kGlobalWidescreenScaleYAddr)) + 0.5f;
    }

    if (ax != 0.0f || ay != 0.0f) {
        localInfo.anchorX = ax;
        localInfo.anchorY = ay;
        localInfo.maxAnchorY = ay;
    }

    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->drawFn(backgroundItems, &localInfo);
        if (localInfo.anchorX != 0.0f && ay != 0.0f) {
            if (anchorX != 0.0f) {
                localInfo.anchorX = ax;
            }
            localInfo.anchorY = ay;
            localInfo.maxAnchorY = ay;
        }
    }

    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        UIMenuItem* item = items[i];
        if (selector != nullptr && (item->flags & 1u) != 0) {
            selector->fnTable->drawFn(selector, &localInfo);
        }
        item->drawAnchorX = localInfo.anchorX;
        item->drawAnchorY = localInfo.anchorY;
        if (item->Draw(this, &localInfo)) {
            localInfo.anchorY = localInfo.maxAnchorY + InterItemSpacingToNorm(menuStyle->interItemSpace);
        }
    }

    if (anchorX == 0.0f && anchorY == 0.0f) {
        *drawInfo = localInfo;
    }
    runMenu->animRun.PopAnimation(reinterpret_cast<UIAnimStack*>(drawInfo));
}

// Retail: 0x004f4770 | PDB: 0x004f5fe0
void UIMenuItem::Select(UIMenu* menu, bool selected)
{
    if (selected) {
        if ((flags & 1u) != 0) {
            return;
        }
        flags |= 1u;
        if (selectedItems != nullptr) {
            selectedItems->fnTable->doFrontFn(selectedItems);
        }
        if ((flags & 0x40000000u) == 0 && menu != nullptr && menu->menuStyle != nullptr) {
            SetColor(menu->menuStyle->selectedColor);
        }
        if ((flags & 0x00400000u) != 0) {
            if (subMenu != nullptr) {
                if (subMenu->runMenu == nullptr || !subMenu->runMenu->isOpen) {
                    subMenu->Open();
                }
            }
            if (dataList != nullptr) {
                if (dataList->runDataList == nullptr || !dataList->runDataList->isOpen) {
                    dataList->Open();
                    if ((dataList->runDataList == nullptr || !dataList->runDataList->isOpen) &&
                        (flags & 0x00200000u) != 0) {
                        menu->Close();
                    }
                }
            }
        }
        if (textItem != nullptr) {
            textItem->fnTable->startAnimFn(textItem, 7);
        }
        if (drawItems != nullptr) {
            drawItems->fnTable->startAnimFn(drawItems, 7);
        }
        if (subMenu != nullptr) {
            subMenu->StartAnim(7, true);
        }
        return;
    }

    if ((flags & 1u) == 0) {
        return;
    }
    flags &= ~1u;
    if (selectedItems != nullptr) {
        selectedItems->fnTable->doBackFn(selectedItems, true);
    }
    if ((flags & 0x40000000u) == 0) {
        ResetColor();
    }
    if (textItem != nullptr) {
        textItem->fnTable->startAnimFn(textItem, 8);
    }
    if (drawItems != nullptr) {
        drawItems->fnTable->startAnimFn(drawItems, 8);
    }
}

// Retail: 0x004f48c0 | PDB: 0x004f6130
void UIMenu::SelectItem(int index, bool playAnim)
{
    float prevX = 0.0f;
    float prevY = 0.0f;
    bool hadPrev = false;

    int32_t oldIdx = runMenu->selectedIndex;
    UIMenuItem** items = GetMenuItems();
    if (oldIdx >= 0 && oldIdx < menuItemCount) {
        prevX = items[oldIdx]->drawAnchorX;
        prevY = items[oldIdx]->drawAnchorY;
        hadPrev = true;
        items[oldIdx]->Select(this, false);
    }

    runMenu->selectedIndex = index;
    if (index < 0 || index >= menuItemCount) {
        return;
    }

    UIMenuItem* newItem = items[index];
    float dx = prevX - newItem->drawAnchorX;
    float dy = prevY - newItem->drawAnchorY;
    newItem->Select(this, true);

    if (hadPrev && selector != nullptr && playAnim) {
        UIAnimGroupSets* groups = selector->fnTable->getAnimGroupSetsFn(selector);
        if (groups != nullptr && groups->SetTransAnimData(10, 0, dx, dy, 0.0f)) {
            UIAnimRun* animRun = selector->fnTable->getAnimRunFn(selector);
            if (animRun != nullptr) {
                UIAnimSet* set = groups->FindAnim(10);
                animRun->StartAnimSet(set);
            }
        }
    }
}

// Retail: 0x004f49c0 | PDB: 0x004f6230
void UIMenu::FinishClose()
{
    if (runMenu == nullptr || !runMenu->isOpen) {
        return;
    }

    int32_t idx = runMenu->selectedIndex;
    UIMenuItem** items = GetMenuItems();
    if (idx >= 0 && idx < menuItemCount) {
        UIMenuItem* item = items[idx];
        if (item != nullptr) {
            if (item->dataList != nullptr && item->dataList->runDataList != nullptr &&
                item->dataList->runDataList->isOpen) {
                item->dataList->Close();
            }
            if (item->subMenu != nullptr && item->subMenu->runMenu != nullptr &&
                item->subMenu->runMenu->isOpen) {
                item->subMenu->Close();
            }
        }
    }

    idx = runMenu->selectedIndex;
    if (idx >= 0 && idx < menuItemCount) {
        items[idx]->Select(this, false);
    }

    runMenu->selectedIndex = -1;
    runMenu->isOpen = false;
    if (runMenu->state != 0) {
        runMenu->animRun.ClearAnimation();
        runMenu->state = 0;
    }
}

// Retail: 0x004f4a70 | PDB: 0x004f62e0
void UIMenu::Close()
{
    *reinterpret_cast<uint32_t*>(kGlobalLastPushTimeAddr) = Retail_WIN_TimeMS();
    if (runMenu == nullptr || !runMenu->isOpen || runMenu->state == 4) {
        return;
    }

    Retail_DYNSFX_StartSfx(menuStyle->closeSoundID);
    if (menuStyle->animGroup != nullptr) {
        UIAnimSet* set = menuStyle->animGroup->FindAnim(4);
        if (set != nullptr) {
            runMenu->animRun.StartAnimSet(set);
            runMenu->state = 4;
            return;
        }
        runMenu->animRun.ClearAnimation();
    }
    FinishClose();
}

// Retail: 0x004f4ae0 | PDB: 0x004f6350
void UIMenu::ProcessItems(bool allowSelectFirst)
{
    uint32_t disabledColor = menuStyle->disabledColor;
    UIMenuItem** items = GetMenuItems();

    for (int32_t i = 0; i < menuItemCount; ++i) {
        UIMenuItem* item = items[i];
        int disableFnId = item->disableFnID;
        RetailDisableFn disableFn = Retail_LookupDisableFn(disableFnId);
        bool wasDisabled = (item->flags & 0x40000000u) != 0;
        bool isDisabled = wasDisabled;

        if (disableFn != nullptr) {
            int param = item->disableParam;
            switch (disableFnId) {
            case 33:
            case 34:
            case 35:
                param = item->disableFnGameValue;
                break;
            case 45:
                param = item->disableFnTextID;
                break;
            case 46:
                param = item->disableFnGameTextID;
                break;
            default:
                break;
            }
            isDisabled = disableFn(param);
            if ((item->flags & 0x01000000u) != 0) {
                isDisabled = !isDisabled;
            }
        }

        if (isDisabled) {
            if (!wasDisabled) {
                item->SetColor(disabledColor);
            }
        } else if (wasDisabled) {
            item->ResetColor();
        }

        bool isHidden = false;
        if (item->hideFnID != 0) {
            bool invert = ((item->flags >> 25) & 1u) != 0;
            isHidden = UIApplyHideFunction(item->hideFnID, item->hideFnGameValue, item->hideParam,
                                           invert, item->hideFnTextID, item->hideFnGameTextID);
        } else {
            isHidden = (item->flags & 0x80000000u) != 0;
        }

        if (isDisabled) {
            item->flags |= 0x40000000u;
        } else {
            item->flags &= ~0x40000000u;
        }
        if (isHidden) {
            item->flags |= 0x80000000u;
        } else {
            item->flags &= ~0x80000000u;
        }
    }

    UIMenuItem* selItem = GetSelectedItem();
    if (selItem == nullptr) {
        if (!allowSelectFirst) {
            return;
        }
        for (int32_t i = 0; i < menuItemCount; ++i) {
            if (items[i]->CanSelect()) {
                SelectItem(i, true);
                return;
            }
        }
        return;
    }

    if (selItem->CanSelect() || menuItemCount == 0 || ((menuFlags >> 12) & 1u) != 0) {
        return;
    }

    int32_t idx = runMenu->selectedIndex;
    bool wrapped = false;
    while (!selItem->CanSelect()) {
        ++idx;
        if (idx >= menuItemCount) {
            idx = 0;
            if (wrapped) {
                return;
            }
            wrapped = true;
        }
        if (idx == runMenu->selectedIndex) {
            return;
        }
        selItem = items[idx];
        if (selItem->CanSelect()) {
            SelectItem(idx, true);
        }
    }
}

// Retail: 0x004f4df0 | PDB: 0x004f6660
bool UIMenu::HandleStateChange()
{
    switch (runMenu->state) {
    case 1:
        if (runMenu->animRun.IsAnimDone(3)) {
            runMenu->state = 0;
            UIAnimSet* idleSet = (menuStyle->animGroup != nullptr)
                                     ? menuStyle->animGroup->FindAnim(0)
                                     : nullptr;
            if (idleSet != nullptr) {
                runMenu->animRun.StartAnimSet(idleSet);
            } else {
                runMenu->animRun.ClearAnimation();
            }
        }
        break;
    case 2:
    case 3:
        runMenu->state = 0;
        break;
    case 4:
        if (runMenu->animRun.IsAnimDone(4)) {
            FinishClose();
            return false;
        }
        break;
    default:
        break;
    }
    return runMenu->state == 0;
}

// Retail: 0x004f4eb0 | PDB: 0x004f6720
int UIMenuItem::Process(UIMenu* menu, menu_ctrl_t ctrl)
{
    if (!CanSelect() && (flags & 0x00100000u) == 0) {
        return 0;
    }

    if (subMenu != nullptr && subMenu->runMenu != nullptr && subMenu->runMenu->isOpen) {
        int res = subMenu->SubProcess(menu, ctrl);
        if (res != 0) {
            return res;
        }
        if (!subMenu->IsSelectedItemOpen() && ctrl == menu_ctrl_cancel) {
            subMenu->PlayCancelSound();
            subMenu->Close();
            if (menu != nullptr && (flags & 0x00200000u) != 0) {
                menu->Close();
            }
            return menu_ctrl_cancel;
        }
    } else if (dataList != nullptr) {
        if (dataList->runDataList != nullptr && dataList->runDataList->isOpen) {
            int res = dataList->Process(menu, this, ctrl);
            if (res != 0) {
                return res;
            }
        } else {
            bool engageOpen = (ctrl == menu_ctrl_engage) ||
                              ((flags & 0x00800000u) != 0 && ctrl == menu_ctrl_start);
            if (engageOpen) {
                if (menu->menuStyle != nullptr) {
                    Retail_DYNSFX_StartSfx(menu->menuStyle->acceptSoundID);
                }
                dataList->Open();
                if ((dataList->runDataList == nullptr || !dataList->runDataList->isOpen) &&
                    (flags & 0x00200000u) != 0) {
                    menu->Close();
                }
                return ctrl;
            }
            if (dataList->runDataList->refreshFn != nullptr) {
                int res = dataList->Process(menu, this, ctrl);
                if ((flags & 0x00400000u) != 0 && dataList->runDataList->dataItemCount != 0) {
                    dataList->Open();
                }
                if (res != 0) {
                    return res;
                }
            }
        }
    }

    if ((flags & 1u) != 0 && selectedItems != nullptr) {
        selectedItems->fnTable->procFn(selectedItems, menu, 0);
    }

    if (textSelector != nullptr) {
        int res = textSelector->fnTable->procFn(textSelector, menu, ctrl);
        if (res != 0) {
            return res;
        }
    } else if (drawItems != nullptr) {
        int res = drawItems->fnTable->procFn(drawItems, menu, ctrl);
        if (res != 0) {
            return res;
        }
    }

    RetailMenuCommandFn cmdFn = Retail_LookupMenuCommand(commandFnID);
    if (cmdFn != nullptr) {
        int effectiveCtrl = ctrl;
        if (effectiveCtrl == menu_ctrl_cancel && (flags & 0x08000000u) != 0) {
            effectiveCtrl = menu_ctrl_engage;
        }
        if ((flags & 0x00800000u) != 0 && effectiveCtrl == menu_ctrl_start) {
            effectiveCtrl = menu_ctrl_engage;
        }
        return cmdFn(menu, this, commandParm, commandTextParm, effectiveCtrl);
    }

    return 0;
}

// Retail: 0x004f50c0 | PDB: 0x004f6930
bool UIMenu::Init(UIInitInfo* initInfo)
{
    *reinterpret_cast<uint32_t*>(kGlobalLastPushTimeAddr) = Retail_WIN_TimeMS();
    int maxSounds = (menuStyle != nullptr && menuStyle->animGroup != nullptr)
                        ? menuStyle->animGroup->MaxPlayedSounds()
                        : 0;

    runMenu = static_cast<UIMenuRun*>(UIMemoryManager::Alloc(maxSounds * 4 + 0x1c, 2));
    if (runMenu == nullptr) {
        return false;
    }

    runMenu->menuHandlerFn = LookupUIMenuHandler(handlerFnID);
    runMenu->selectedIndex = -1;
    runMenu->animRun.soundCount = maxSounds;
    runMenu->animRun.ClearAnimation();
    runMenu->state = 0;
    runMenu->isOpen = false;

    if (runMenu->menuHandlerFn == nullptr || menuStyle == nullptr) {
        return false;
    }

    uint32_t disabledColor = menuStyle->disabledColor;
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        initInfo->menu = this;
        if (!items[i]->Init(initInfo)) {
            return false;
        }
        if ((items[i]->flags & 0x40000000u) != 0) {
            items[i]->SetColor(disabledColor);
        }
    }

    ProcessItems(false);
    initInfo->subData = 0;

    if (selector != nullptr && !selector->fnTable->initFn(selector, initInfo)) {
        return false;
    }
    if (closedItems != nullptr && !closedItems->fnTable->initFn(closedItems, initInfo)) {
        return false;
    }
    if (backgroundItems != nullptr && !backgroundItems->fnTable->initFn(backgroundItems, initInfo)) {
        return false;
    }
    return true;
}

// Retail: 0x004f5210 | PDB: 0x004f6a80
void UIMenu::Destroy()
{
    Close();
    UIMenuItem** items = GetMenuItems();
    for (int32_t i = 0; i < menuItemCount; ++i) {
        items[i]->Destroy();
    }
    if (selector != nullptr) {
        selector->fnTable->destroyFn(selector);
    }
    if (closedItems != nullptr) {
        closedItems->fnTable->destroyFn(closedItems);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->destroyFn(backgroundItems);
    }
    runMenu = nullptr;
}

// Retail: 0x004f5280 | PDB: 0x004f6af0
int UIMenu::SubProcess(UIMenu* /*parent*/, menu_ctrl_t ctrl)
{
    if (runMenu == nullptr) {
        return 0;
    }
    if (!HandleStateChange()) {
        ctrl = menu_ctrl_none;
    }

    if (closedItems != nullptr) {
        closedItems->fnTable->procFn(closedItems, this, ctrl);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->procFn(backgroundItems, this, 0);
    }
    if (selector != nullptr) {
        selector->fnTable->procFn(selector, this, 0);
    }

    ProcessItems(true);
    bool childOpen = IsSelectedItemOpen();
    if (!childOpen) {
        UIMenuItem* sel = GetSelectedItem();
        CancelPressAnim();
        if (sel != nullptr && sel->subMenu != nullptr) {
            sel->subMenu->ProcessItems(false);
        }
        if (runMenu->menuHandlerFn(this, ctrl) != 0) {
            return 0;
        }
    }

    UIMenuItem* target = GetSelectedItem();
    bool checkCancel = !childOpen;
    if (childOpen && target != nullptr && (target->flags & 0x00200000u) != 0) {
        checkCancel = true;
    }

    if (checkCancel) {
        bool isCancel = (ctrl == menu_ctrl_cancel) ||
                        (ctrl == menu_ctrl_start && ((menuFlags >> 13) & 1u) != 0);
        if (isCancel) {
            UIMenuItem* cancelItem = GetCancelItem();
            if (cancelItem != nullptr) {
                target = cancelItem;
            }
        }
    }

    UIScreenProcessFn procFn = nullptr;
    if (target != nullptr && target->processFnID != 0) {
        procFn = Retail_LookupProcessFn(target->processFnID);
    }

    if (target != nullptr) {
        int32_t param = target->commandParm;
        int res = target->Process(this, ctrl);
        if (res != 0) {
            if (procFn != nullptr) {
                UIScreenManager::SetProcessFunction(procFn, param);
            }
            return res;
        }
    }

    return 0;
}

// Retail: 0x004f53f0 (SecuROM-wrapped) | PDB: 0x004f6c60
void UIMenu::Process(bool ignoreInput)
{
    menu_ctrl_t ctrl = ignoreInput ? menu_ctrl_none : menu_get_ctrl();
    SubProcess(nullptr, ctrl);
}
