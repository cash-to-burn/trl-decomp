#ifndef GAME_MENU_UIMENUHANDLER_H
#define GAME_MENU_UIMENUHANDLER_H

#include "game/menu/UIMenu.h"

int UIButtonConfigHandler(UIMenu* menu, menu_ctrl_t ctrl); // PDB: 0x004f7330
UIMenuHandlerFn LookupUIMenuHandler(int handlerID);        // PDB: 0x004f7550

#endif // GAME_MENU_UIMENUHANDLER_H
