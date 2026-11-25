#ifndef GAME_MENU_MENUCOMMANDFE_H
#define GAME_MENU_MENUCOMMANDFE_H

#include "game/menu/menucommand.h"

MenuCommandFn LookupFrontEndMenuCommandFn(int commandID);
int MenuCommandFE_StartNewGame(UIMenu* menu, UIMenuItem* item, int param);
int MenuCommandFE_ContinueGame(UIMenu* menu, UIMenuItem* item, int param);
int MenuCommandFE_QuitGame(UIMenu* menu, UIMenuItem* item, int param);

#endif // GAME_MENU_MENUCOMMANDFE_H
