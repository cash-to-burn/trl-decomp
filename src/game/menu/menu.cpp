#include "game/menu/menu.h"

#include "game/menu/UICommandManager.h"
#include "game/menu/UIFadeGroup.h"
#include "game/menu/UISystem.h"

#include <cstring>

static menu_t s_legacyMenu;

// PDB: 0x004e8b80
void menu_finish_pop(menu_t* menu)
{
    if (!menu) {
        return;
    }
    if (menu->nmenus > 0) {
        --menu->nmenus;
    }
    menu->pop = 0;
}

// PDB: 0x004e8bb0
void MENU_Init(GameTracker* gt)
{
    (void)gt;
    std::memset(&s_legacyMenu, 0, sizeof(s_legacyMenu));
    UISystem::Init();
    UIFadeGroupInit();
    UICommandManager::Init();
}
