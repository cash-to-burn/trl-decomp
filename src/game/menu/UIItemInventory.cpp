#include "game/menu/UIItemInventory.h"

#include "game/menu/menuutil.h"

static void InventoryDrawThunk(UIItem* item, float ox, float oy) { static_cast<UIItemInventory*>(item)->DrawInventory(ox, oy); }
static void InventoryProcThunk(UIItem* item, int ctrl) { static_cast<UIItemInventory*>(item)->ProcessInventory(ctrl); }

static UIItemFnTable s_inventoryFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    InventoryDrawThunk, InventoryProcThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

void UIItemInventory::SetVirtualTable()
{
    fnTable = &s_inventoryFnTable;
}

void UIItemInventory::DrawInventory(float offX, float offY)
{
    (void)offX;
    (void)offY;
}

void UIItemInventory::ProcessInventory(int ctrl)
{
    if (slotCount <= 0) {
        return;
    }
    if (ctrl == menu_ctrl_left) {
        selectedSlot = (selectedSlot + slotCount - 1) % slotCount;
    } else if (ctrl == menu_ctrl_right) {
        selectedSlot = (selectedSlot + 1) % slotCount;
    }
}
