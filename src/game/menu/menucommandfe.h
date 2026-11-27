#ifndef GAME_MENU_MENUCOMMANDFE_H
#define GAME_MENU_MENUCOMMANDFE_H

struct UIMenu;
struct UIMenuItem;

// Retail: 0x004e7680 | PDB: 0x004e8c00
int menucommand_FEStartGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e7700 | PDB: 0x004e8c80
int menucommand_FENewGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e78c0 | PDB: 0x004e8e40
int menucommand_FELoadGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e7900 | PDB: 0x004e8e80
int menucommand_FELoadLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e7bc0 | PDB: 0x004e9140
int menucommand_FELoadRecentMansionLevelCommand(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e7ca0 | PDB: 0x004e9220
int menucommand_FESelectGamePushScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e7ce0 | PDB: 0x004e9260
int menucommand_FELoadMRGamePushScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

// Retail: 0x004e7d20 | PDB: 0x004e92a0
int menucommand_XboxPcFENewGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);

#endif // GAME_MENU_MENUCOMMANDFE_H
