#ifndef GAME_MENU_UIITEMINVENTORY_H
#define GAME_MENU_UIITEMINVENTORY_H

#include "game/menu/UIItem.h"

struct UIItemInventory : public UIItem {
    float anchorX;     // 0x08
    float anchorY;     // 0x0c
    int selectedSlot;  // 0x10
    int slotCount;     // 0x14

    void SetVirtualTable();
    void DrawInventory(float offX, float offY);
    void ProcessInventory(int ctrl);
};

#endif // GAME_MENU_UIITEMINVENTORY_H
