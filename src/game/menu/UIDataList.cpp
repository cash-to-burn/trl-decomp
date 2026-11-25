#include "game/menu/UIDataList.h"

#include "game/menu/UIMemoryManager.h"
#include "game/menu/menuutil.h"

#include <cstring>

// PDB: 0x004eb270
void UIDataList::Init()
{
    AllocateRunData();
    if (selector) {
        selector->Init();
    }
    if (closedItems) {
        closedItems->Init();
    }
    if (backgroundItems) {
        backgroundItems->Init();
    }
    RefreshItems();
    SelectFirst();
}

// PDB: 0x004eb3a0
void UIDataList::DestroyDynItems()
{
    if (!runDataList) {
        return;
    }
    runDataList->dynItemCount = 0;
    runDataList->selectedIndex = 0;
    runDataList->firstVisibleIndex = 0;
}

// PDB: 0x004eb460
void UIDataList::AllocateRunData()
{
    if (!runDataList) {
        runDataList = static_cast<UIDataListRun*>(UIMemoryManager::Alloc(sizeof(UIDataListRun)));
        if (runDataList) {
            std::memset(runDataList, 0, sizeof(UIDataListRun));
            runDataList->dynItemCapacity = 64;
            runDataList->dynItems = static_cast<UIDataItem**>(
                UIMemoryManager::Alloc(sizeof(UIDataItem*) * static_cast<size_t>(runDataList->dynItemCapacity)));
            if (runDataList->dynItems) {
                std::memset(runDataList->dynItems, 0, sizeof(UIDataItem*) * static_cast<size_t>(runDataList->dynItemCapacity));
            }
            runDataList->isOpen = true;
        }
    }
}

// PDB: 0x004eb520
UIDataItem* UIDataList::AddItem()
{
    if (!runDataList || !runDataList->dynItems || runDataList->dynItemCount >= runDataList->dynItemCapacity) {
        return nullptr;
    }
    UIDataItem* item = static_cast<UIDataItem*>(UIMemoryManager::Alloc(sizeof(UIDataItem)));
    if (!item) {
        return nullptr;
    }
    std::memset(item, 0, sizeof(UIDataItem));
    item->screenOffsetY = static_cast<float>(runDataList->dynItemCount * interItemSpace);
    runDataList->dynItems[runDataList->dynItemCount++] = item;
    return item;
}

// PDB: 0x004eb5f0
UIDataItem* UIDataList::AddDataDefnItem(UIDataDefn* defn)
{
    if (!defn) {
        return nullptr;
    }
    UIDataItem* item = AddItem();
    if (!item) {
        return nullptr;
    }
    item->runDataItem = static_cast<UIDataItemRun*>(UIMemoryManager::Alloc(sizeof(UIDataItemRun)));
    if (item->runDataItem) {
        item->runDataItem->index = runDataList->dynItemCount - 1;
        item->runDataItem->isEnabled = (defn->isEnabled != 0);
        item->runDataItem->isSelected = (defn->isSelected != 0);
        item->runDataItem->commandParam = defn->commandParam;
    }
    return item;
}

// PDB: 0x004eb6b0
void UIDataList::StartAnim(int animID)
{
    (void)animID;
}

// PDB: 0x004eb740
void UIDataList::SelectItem(int index)
{
    if (!runDataList || runDataList->dynItemCount <= 0) {
        return;
    }
    if (index < 0) {
        index = 0;
    }
    if (index >= runDataList->dynItemCount) {
        index = runDataList->dynItemCount - 1;
    }
    runDataList->selectedIndex = index;

    int maxVis = (maxDisplayedItems > 0) ? static_cast<int>(maxDisplayedItems) : runDataList->dynItemCount;
    if (runDataList->selectedIndex < runDataList->firstVisibleIndex) {
        runDataList->firstVisibleIndex = runDataList->selectedIndex;
    } else if (runDataList->selectedIndex >= runDataList->firstVisibleIndex + maxVis) {
        runDataList->firstVisibleIndex = runDataList->selectedIndex - maxVis + 1;
    }
}

// PDB: 0x004eb960
void UIDataList::RefreshItems()
{
    DestroyDynItems();
    UIDataDefn** defns = GetDataDefns();
    for (int i = 0; i < dataDefnCount; ++i) {
        if (defns[i]) {
            AddDataDefnItem(defns[i]);
        }
    }
}

// PDB: 0x004eba50
void UIDataList::Draw(float offX, float offY)
{
    if (!runDataList) {
        return;
    }
    if (!runDataList->isOpen) {
        if (closedItems) {
            closedItems->Draw(anchorX + offX, anchorY + offY);
        }
        return;
    }
    if (backgroundItems) {
        backgroundItems->Draw(anchorX + offX, anchorY + offY);
    }

    int maxVis = (maxDisplayedItems > 0) ? static_cast<int>(maxDisplayedItems) : runDataList->dynItemCount;
    for (int i = 0; i < maxVis && (runDataList->firstVisibleIndex + i) < runDataList->dynItemCount; ++i) {
        int idx = runDataList->firstVisibleIndex + i;
        float itemY = anchorY + offY + static_cast<float>(i * interItemSpace);
        if (idx == runDataList->selectedIndex && selector) {
            selector->Draw(anchorX + offX, itemY);
        }
    }

    if (scrollbar && runDataList->dynItemCount > maxVis && maxVis > 0) {
        float scrollFrac = static_cast<float>(runDataList->firstVisibleIndex) /
                           static_cast<float>(runDataList->dynItemCount - maxVis);
        float thumbFrac = static_cast<float>(maxVis) / static_cast<float>(runDataList->dynItemCount);
        scrollbar->Draw(scrollFrac, thumbFrac);
    }
}

// PDB: 0x004ebdc0
void UIDataList::Destroy()
{
    DestroyDynItems();
    if (selector) {
        selector->Destroy();
    }
    if (closedItems) {
        closedItems->Destroy();
    }
    if (backgroundItems) {
        backgroundItems->Destroy();
    }
}

// PDB: 0x004ebe50
void UIDataList::Close()
{
    if (runDataList) {
        runDataList->isOpen = false;
    }
}

// PDB: 0x004ebe80
void UIDataList::SelectFirst()
{
    if (!runDataList) {
        return;
    }
    runDataList->firstVisibleIndex = 0;
    SelectItem(0);
}

// PDB: 0x004ebf00
void UIDataList::Process(int ctrl)
{
    if (!runDataList || !runDataList->isOpen || runDataList->dynItemCount <= 0) {
        return;
    }
    if (ctrl == menu_ctrl_up) {
        SelectItem(runDataList->selectedIndex - 1);
    } else if (ctrl == menu_ctrl_down) {
        SelectItem(runDataList->selectedIndex + 1);
    }
}

// PDB: 0x004ec180
void UIDataList::Open()
{
    if (runDataList) {
        runDataList->isOpen = true;
    }
}
