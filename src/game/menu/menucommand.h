#ifndef GAME_MENU_MENUCOMMAND_H
#define GAME_MENU_MENUCOMMAND_H

struct UIMenu;
struct UIMenuItem;

typedef int (*MenuCommandFn)(UIMenu*, UIMenuItem*, int);

MenuCommandFn LookupMenuCommandFn(int commandID);
int MenuCommand_CloseMenu(UIMenu* menu, UIMenuItem* item, int param);
int MenuCommand_ResumeGame(UIMenu* menu, UIMenuItem* item, int param);
int MenuCommand_SaveOptions(UIMenu* menu, UIMenuItem* item, int param);
int MenuCommand_RevertOptions(UIMenu* menu, UIMenuItem* item, int param);

#endif // GAME_MENU_MENUCOMMAND_H
