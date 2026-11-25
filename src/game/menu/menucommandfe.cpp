#include "game/menu/menucommandfe.h"

#include "game/menu/UIMenu.h"

int MenuCommandFE_StartNewGame(UIMenu* menu, UIMenuItem* item, int param)
{
    (void)item;
    (void)param;
    if (menu) {
        menu->Close();
    }
    return 1;
}

int MenuCommandFE_ContinueGame(UIMenu* menu, UIMenuItem* item, int param)
{
    (void)item;
    (void)param;
    if (menu) {
        menu->Close();
    }
    return 1;
}

int MenuCommandFE_QuitGame(UIMenu* menu, UIMenuItem* item, int param)
{
    (void)item;
    (void)param;
    if (menu) {
        menu->Close();
    }
    return 1;
}

MenuCommandFn LookupFrontEndMenuCommandFn(int commandID)
{
    switch (commandID) {
    case 100:
        return MenuCommandFE_StartNewGame;
    case 101:
        return MenuCommandFE_ContinueGame;
    case 102:
        return MenuCommandFE_QuitGame;
    default:
        return nullptr;
    }
}
