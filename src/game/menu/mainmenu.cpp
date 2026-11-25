#include "game/menu/mainmenu.h"

#include "game/menu/UICommandManager.h"
#include "game/menu/UIDebug.h"
#include "game/menu/UIFadeGroup.h"
#include "game/menu/UIMouse.h"
#include "game/menu/UIScreen.h"
#include "game/menu/UISystem.h"
#include "game/menu/menuutil.h"

#include <cstring>

static char s_titleUnitName[64] = "title1";
static bool s_bgUnitLoaded = false;
static UIScreen* s_activeMainMenuScreen = nullptr;

// PDB: 0x004e7ba0
void MAINMENU_SetTitleUnitForChapter(int chapter)
{
    static const char* const kChapterTitleUnits[] = {
        "title1", "title2", "title3", "title4",
        "title5", "title6", "title7", "title8"
    };
    int idx = chapter;
    if (idx < 0 || idx >= 8) {
        idx = 0;
    }
    std::strncpy(s_titleUnitName, kChapterTitleUnits[idx], sizeof(s_titleUnitName) - 1);
    s_titleUnitName[sizeof(s_titleUnitName) - 1] = '\0';
}

// PDB: 0x004e7d30
void MAINMENU_WaitForLoadCompletion()
{
    s_bgUnitLoaded = true;
}

// PDB: 0x004e7d70
void MAINMENU_PollUnitSwitch()
{
}

// PDB: 0x004e7f90
void MAINMENU_LoadBgUnit(const char* unitName)
{
    if (unitName) {
        std::strncpy(s_titleUnitName, unitName, sizeof(s_titleUnitName) - 1);
        s_titleUnitName[sizeof(s_titleUnitName) - 1] = '\0';
    }
    s_bgUnitLoaded = true;
}

// PDB: 0x004e7fd0
bool MAINMENU_IsBgUnitLoaded()
{
    return s_bgUnitLoaded;
}

// PDB: 0x004e7fe0
void MAINMENU_SetupTitleCamera()
{
}

// PDB: 0x004e80f0
void MAINMENU_Draw()
{
    UIMouse::StartGetRegions();
    if (s_activeMainMenuScreen) {
        s_activeMainMenuScreen->Draw();
    }
    UIMouse::EndGetRegions();
    UIMouse::DrawRegions();
    UIDebug_Draw();
}

// PDB: 0x004e82c0
int MAINMENU_Run()
{
    MAINMENU_PollUnitSwitch();
    UIUpdateFadeGroups();
    UICommandManager::Process();

    menu_ctrl_t ctrl = menu_get_ctrl();
    if (s_activeMainMenuScreen) {
        s_activeMainMenuScreen->Process(ctrl);
    }
    MAINMENU_Draw();
    return 0;
}
