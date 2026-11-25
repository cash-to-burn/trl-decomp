#ifndef GAME_MENU_MAINMENU_H
#define GAME_MENU_MAINMENU_H

void MAINMENU_SetTitleUnitForChapter(int chapter); // PDB: 0x004e7ba0
void MAINMENU_WaitForLoadCompletion();             // PDB: 0x004e7d30
void MAINMENU_PollUnitSwitch();                    // PDB: 0x004e7d70
void MAINMENU_LoadBgUnit(const char* unitName);    // PDB: 0x004e7f90
bool MAINMENU_IsBgUnitLoaded();                    // PDB: 0x004e7fd0
void MAINMENU_SetupTitleCamera();                  // PDB: 0x004e7fe0
void MAINMENU_Draw();                              // PDB: 0x004e80f0
int MAINMENU_Run();                                // PDB: 0x004e82c0

#endif // GAME_MENU_MAINMENU_H
