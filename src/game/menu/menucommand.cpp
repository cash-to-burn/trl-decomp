#include "game/menu/menucommand.h"

#include "game/GameValue.h"
#include "game/menu/UIMenu.h"
#include "game/menu/menucommandfe.h"

int MenuCommand_CloseMenu(UIMenu* menu, UIMenuItem* item, int param)
{
    (void)item;
    (void)param;
    if (menu) {
        menu->Close();
    }
    return 1;
}

int MenuCommand_ResumeGame(UIMenu* menu, UIMenuItem* item, int param)
{
    return MenuCommand_CloseMenu(menu, item, param);
}

int MenuCommand_SaveOptions(UIMenu* menu, UIMenuItem* item, int param)
{
    (void)menu;
    (void)item;
    (void)param;
    SaveOptions();
    return 1;
}

int MenuCommand_RevertOptions(UIMenu* menu, UIMenuItem* item, int param)
{
    (void)menu;
    (void)item;
    (void)param;
    RevertOptions();
    return 1;
}

MenuCommandFn LookupMenuCommandFn(int commandID)
{
    switch (commandID) {
    case 1:
        return MenuCommand_CloseMenu;
    case 2:
        return MenuCommand_ResumeGame;
    case 3:
        return MenuCommand_SaveOptions;
    case 4:
        return MenuCommand_RevertOptions;
    default:
        return LookupFrontEndMenuCommandFn(commandID);
    }
}
