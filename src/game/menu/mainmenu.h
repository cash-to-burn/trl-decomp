#ifndef GAME_MENU_MAINMENU_H
#define GAME_MENU_MAINMENU_H

struct StreamUnit;
struct TitleUnitInfo;

// Retail: ICF 0x004702f0 | PDB: 0x004702f0
void ReserveMovieMemory();
void ReleaseMovieMemory();
void PAUSEMENU_Init();
void PAUSEMENU_Close();

// Retail: 0x004e6620 | PDB: 0x004e7ba0
void MAINMENU_SetTitleUnitForChapter(int chapter);

// Retail: 0x004e67b0 | PDB: 0x004e7d30
void MAINMENU_WaitForLoadCompletion();

// Retail: 0x004e67f0 | PDB: 0x004e7d70
void MAINMENU_PollUnitSwitch();

// Retail: 0x004e6a10 | PDB: 0x004e7f90
bool MAINMENU_LoadBgUnit();

// Retail: 0x004e6a50 | PDB: 0x004e7fd0
bool MAINMENU_IsBgUnitLoaded();

// Retail: 0x004e6a60 | PDB: 0x004e7fe0
void MAINMENU_SetupTitleCamera(TitleUnitInfo* unitInfo, StreamUnit* streamUnit, float farPlane);

// Retail: 0x004e6b70 | PDB: 0x004e80f0
void MAINMENU_Draw(StreamUnit* streamUnit);

// Retail: 0x004e6d40 | PDB: 0x004e82c0
void MAINMENU_Run();

#endif // GAME_MENU_MAINMENU_H
