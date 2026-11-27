#include "game/menu/UIMenu.h"

#include "game/GameValue.h"
#include "game/menu/UIMemoryManager.h"
#include "game/menu/UIMenuHandler.h"
#include "game/menu/menucommand.h"

#include <cstring>

// PDB: 0x004f5230
void UIMenu::SetVirtualTable()
{
    if (selector) {
        selector->SetVirtualTable();
    }
    if (closedItems) {
        closedItems->SetVirtualTable();
    }
    if (backgroundItems) {
        backgroundItems->SetVirtualTable();
    }
    UIMenuItem** items = GetMenuItems();
    for (int i = 0; i < menuItemCount; ++i) {
        if (!items[i]) {
            continue;
        }
        if (items[i]->textItem) {
            items[i]->textItem->SetVirtualTable();
        }
        if (items[i]->drawItems) {
            items[i]->drawItems->SetVirtualTable();
        }
        if (items[i]->selectedItems) {
            items[i]->selectedItems->SetVirtualTable();
        }
        if (items[i]->textSelector) {
            items[i]->textSelector->SetVirtualTable();
        }
    }
}

// PDB: 0x004f52e0
bool UIMenu::IsAnimDone() const
{
    if (!runMenu) {
        return true;
    }
    return runMenu->animRun.IsAnimDone();
}

// PDB: 0x004f53c0
UIMenuItem* UIMenu::GetCancelItem() const
{
    const UIMenuItem* const* items = GetMenuItems();
    for (int i = 0; i < menuItemCount; ++i) {
        if (items[i] && (items[i]->flags & 0x04u)) {
            return const_cast<UIMenuItem*>(items[i]);
        }
    }
    return nullptr;
}

// PDB: 0x004f5420
UIMenuItem* UIMenu::GetSelectedItem() const
{
    if (!runMenu || runMenu->selectedIndex < 0 || runMenu->selectedIndex >= menuItemCount) {
        return nullptr;
    }
    return const_cast<UIMenuItem*>(GetMenuItems()[runMenu->selectedIndex]);
}

// PDB: 0x004f5440
int UIMenu::GetSelectedIndex() const
{
    return runMenu ? runMenu->selectedIndex : 0;
}

// PDB: 0x004f5460
void UIMenu::SelectFirst()
{
    if (!runMenu) {
        return;
    }
    runMenu->selectedIndex = 0;
    SelectItem(0);
}

// PDB: 0x004f5520
void UIMenu::SelectFromGameValue()
{
    if (selectGameValue == 0) {
        SelectFirst();
        return;
    }
    int idx = static_cast<int>(GetGameValue(static_cast<GameValueType>(selectGameValue)));
    SelectItem(idx);
}

// PDB: 0x004f55a0
void UIMenu::DoFront()
{
    Open();
}

// PDB: 0x004f5650
void UIMenu::DoBack()
{
    Close();
}

// PDB: 0x004f56b0
void UIMenu::Open()
{
    if (runMenu) {
        runMenu->isOpen = true;
    }
}

// PDB: 0x004f5750
bool UIMenu::IsSelectedItemOpen() const
{
    UIMenuItem* item = GetSelectedItem();
    if (!item) {
        return false;
    }
    if (item->subMenu && item->subMenu->runMenu && item->subMenu->runMenu->isOpen) {
        return true;
    }
    if (item->dataList && item->dataList->runDataList && item->dataList->runDataList->isOpen) {
        return true;
    }
    return false;
}

// PDB: 0x004f57a0
unsigned int UIMenu::GetSelectionColor() const
{
    return menuStyle ? menuStyle->selectedColor : 0xFFFFFFFFu;
}

// PDB: 0x004f57c0
unsigned int UIMenu::GetDisabledColor() const
{
    return menuStyle ? menuStyle->disabledColor : 0x80808080u;
}

// PDB: 0x004f57e0
void UIMenu::PlayAcceptSound() const
{
}

// PDB: 0x004f5800
void UIMenu::PlayMoveSound() const
{
}

// PDB: 0x004f5d20
void UIMenu::Draw(float offX, float offY)
{
    if (!runMenu) {
        return;
    }
    if (!runMenu->isOpen) {
        if (closedItems) {
            closedItems->Draw(anchorX + offX, anchorY + offY);
        }
        return;
    }

    if (backgroundItems) {
        backgroundItems->Draw(anchorX + offX, anchorY + offY);
    }

    UIMenuItem** items = GetMenuItems();
    float stepY = menuStyle ? static_cast<float>(menuStyle->interItemSpace) : 24.0f;
    for (int i = 0; i < menuItemCount; ++i) {
        UIMenuItem* item = items[i];
        if (!item) {
            continue;
        }
        float ix = anchorX + offX + item->drawAnchorX;
        float iy = anchorY + offY + item->drawAnchorY + static_cast<float>(i) * stepY;
        if (i == runMenu->selectedIndex) {
            if (selector) {
                selector->Draw(ix, iy);
            }
            if (item->selectedItems) {
                item->selectedItems->Draw(ix, iy);
            }
        }
        if (item->drawItems) {
            item->drawItems->Draw(ix, iy);
        }
        if (item->textItem) {
            item->textItem->DrawTextA(nullptr);
        }
        if (item->textSelector) {
            item->textSelector->DrawTextA(nullptr);
        }
        if (item->dataList) {
            item->dataList->Draw(nullptr);
        }
    }
}

// PDB: 0x004f6130
void UIMenu::SelectItem(int index)
{
    if (!runMenu || menuItemCount <= 0) {
        return;
    }
    if (index < 0) {
        index = menuItemCount - 1;
    } else if (index >= menuItemCount) {
        index = 0;
    }
    runMenu->selectedIndex = index;
}

// PDB: 0x004f62e0
void UIMenu::Close()
{
    if (runMenu) {
        runMenu->isOpen = false;
    }
}

// PDB: 0x004f6350
int UIMenu::ProcessItems(menu_ctrl_t ctrl)
{
    if (!runMenu || !runMenu->isOpen) {
        return 0;
    }
    if (ctrl == menu_ctrl_up) {
        SelectItem(runMenu->selectedIndex - 1);
        PlayMoveSound();
        return 1;
    }
    if (ctrl == menu_ctrl_down) {
        SelectItem(runMenu->selectedIndex + 1);
        PlayMoveSound();
        return 1;
    }
    UIMenuItem* sel = GetSelectedItem();
    if (!sel) {
        return 0;
    }
    if (ctrl == menu_ctrl_engage) {
        PlayAcceptSound();
        MenuCommandFn fn = LookupMenuCommandFn(sel->commandFnID);
        if (fn) {
            return fn(this, sel, sel->commandParm);
        }
        if (sel->subMenu) {
            sel->subMenu->Open();
            return 1;
        }
    }
    if (sel->dataList) {
        sel->dataList->Process(this, sel, static_cast<int>(ctrl));
    }
    if (sel->textSelector) {
        sel->textSelector->ProcessText(this, static_cast<int>(ctrl));
    }
    return 0;
}

// PDB: 0x004f6930
void UIMenu::Init()
{
    if (!runMenu) {
        runMenu = static_cast<UIMenuRun*>(UIMemoryManager::Alloc(sizeof(UIMenuRun)));
        if (runMenu) {
            runMenu->menuHandlerFn = LookupUIMenuHandler(handlerFnID);
            runMenu->selectedIndex = 0;
            runMenu->state = 0;
            runMenu->isOpen = true;
            runMenu->animRun.ClearAnimation();
        }
    }
    SetVirtualTable();
    SelectFromGameValue();
}

// PDB: 0x004f6a80
void UIMenu::Destroy()
{
    if (selector) {
        selector->Destroy();
    }
    if (closedItems) {
        closedItems->Destroy();
    }
    if (backgroundItems) {
        backgroundItems->Destroy();
    }
    UIMenuItem** items = GetMenuItems();
    for (int i = 0; i < menuItemCount; ++i) {
        if (items[i] && items[i]->dataList) {
            items[i]->dataList->Destroy();
        }
    }
}

// PDB: 0x004f6c60
int UIMenu::Process(menu_ctrl_t ctrl)
{
    if (!runMenu) {
        return 0;
    }
    if (runMenu->menuHandlerFn) {
        return runMenu->menuHandlerFn(this, ctrl);
    }
    return ProcessItems(ctrl);
}
