#ifndef GAME_MENU_UISCREEN_H
#define GAME_MENU_UISCREEN_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UICommandManager.h"
#include "game/menu/UIItem.h"
#include "game/menu/UIMenu.h"
#include "game/menu/menuutil.h"

#include <cstddef>
#include <cstdint>

struct UIDynMenuScreenData;

// PDB layout derived from UIScreen::DoFront (0x004f6f10) & UIScreen::Process (0x004f7790)
struct UIExtraScreenData {
    int16_t processFnID;        // +0x00
    int16_t timeoutCommandFnID; // +0x02
    float   timeoutSeconds;     // +0x04
    int32_t timeoutParam;       // +0x08
    int32_t timeoutForceParam;  // +0x0c
    float   timeoutTimer;       // +0x10
    char    streamName[32];     // +0x14
    char    slideShowName[32];  // +0x34
};
static_assert(offsetof(UIExtraScreenData, processFnID)        == 0x00, "UIExtraScreenData::processFnID offset mismatch");
static_assert(offsetof(UIExtraScreenData, timeoutCommandFnID) == 0x02, "UIExtraScreenData::timeoutCommandFnID offset mismatch");
static_assert(offsetof(UIExtraScreenData, timeoutSeconds)     == 0x04, "UIExtraScreenData::timeoutSeconds offset mismatch");
static_assert(offsetof(UIExtraScreenData, timeoutParam)       == 0x08, "UIExtraScreenData::timeoutParam offset mismatch");
static_assert(offsetof(UIExtraScreenData, timeoutForceParam)  == 0x0c, "UIExtraScreenData::timeoutForceParam offset mismatch");
static_assert(offsetof(UIExtraScreenData, timeoutTimer)       == 0x10, "UIExtraScreenData::timeoutTimer offset mismatch");
static_assert(offsetof(UIExtraScreenData, streamName)         == 0x14, "UIExtraScreenData::streamName offset mismatch");
static_assert(offsetof(UIExtraScreenData, slideShowName)      == 0x34, "UIExtraScreenData::slideShowName offset mismatch");

// PDB TI: 0x83df / size: 0x20 (32 bytes)
struct UIScreen {
    int16_t              screenID;        // +0x00
    int16_t              mainMenuID;      // +0x02
    uint32_t             screenFlags;     // +0x04
    UIMenu*              mainMenu;        // +0x08
    UIItemGroup*         backgroundItems; // +0x0c
    UIExtraScreenData*   extraData;       // +0x10
    UIDynMenuScreenData* dynMenuData;     // +0x14
    UIAnimRun*           screenRun;       // +0x18
    UIAnimGroupSets*     animGroup;       // +0x1c

    void Destroy();                                 // Retail: 0x004f6de0 | PDB: 0x004f8900
    void StartAnim(int animType, bool recursive);   // Retail: 0x004f6e50 | PDB: 0x004f8970
    bool IsAnimDone(int animType, bool recursive);  // Retail: 0x004f6eb0 | PDB: 0x004f89d0
    void DoFront();                                 // Retail: 0x004f6f10 | PDB: 0x004f8a30
    void DoBack(bool isPushing);                    // Retail: 0x004f6f90 | PDB: 0x004f8ab0
    void Draw();                                    // Retail: 0x004f6fc0 | PDB: 0x004f8ae0
    bool Init();                                    // Retail: 0x004f75d0 | PDB: 0x004f9100
    void Close();                                   // Retail: 0x004f76f0 | PDB: 0x004f9220
    bool IsCloseDone();                             // Retail: 0x004f7740 | PDB: 0x004f9270
    void Process(bool allowInput);                  // Retail: 0x004f7790 | PDB: 0x004f92c0
};

static_assert(sizeof(UIScreen) == 0x20, "UIScreen size mismatch");
static_assert(offsetof(UIScreen, screenID)        == 0x00, "UIScreen::screenID offset mismatch");
static_assert(offsetof(UIScreen, mainMenuID)      == 0x02, "UIScreen::mainMenuID offset mismatch");
static_assert(offsetof(UIScreen, screenFlags)     == 0x04, "UIScreen::screenFlags offset mismatch");
static_assert(offsetof(UIScreen, mainMenu)        == 0x08, "UIScreen::mainMenu offset mismatch");
static_assert(offsetof(UIScreen, backgroundItems) == 0x0c, "UIScreen::backgroundItems offset mismatch");
static_assert(offsetof(UIScreen, extraData)       == 0x10, "UIScreen::extraData offset mismatch");
static_assert(offsetof(UIScreen, dynMenuData)     == 0x14, "UIScreen::dynMenuData offset mismatch");
static_assert(offsetof(UIScreen, screenRun)       == 0x18, "UIScreen::screenRun offset mismatch");
static_assert(offsetof(UIScreen, animGroup)       == 0x1c, "UIScreen::animGroup offset mismatch");

// Retail: ICF 0x00edeba0 | PDB: 0x00edeba0
bool UIDynMenuNoSetupFn();

using UIScreenProcessFn = int(__cdecl*)(int param);

namespace UIScreenManager {

float   GetZOffset();                                      // Retail: 0x004f7030 | PDB: 0x004f8b50
bool    IsScreenUp();                                      // Retail: 0x004f7040 | PDB: 0x004f8b60
bool    HasStackedScreen(int16_t screenID);                // Retail: 0x004f7050 (SecuROM) | PDB: 0x004f8b70
bool    HasTopScreenInput();                               // Retail: 0x004f7080 (SecuROM) | PDB: 0x004f8ba0
bool    IsTopScreenClosing();                              // Retail: 0x004f70a0 | PDB: 0x004f8bc0
bool    WantsRenderScene();                                // Retail: 0x004f70b0 | PDB: 0x004f8bd0
bool    WantsNormalFading();                               // Retail: 0x004f7120 | PDB: 0x004f8c40
int16_t GetTopScreenID();                                  // Retail: 0x004f7140 (SecuROM) | PDB: 0x004f8c60
bool    SetHideScreens(bool hide);                         // Retail: 0x004f7160 | PDB: 0x004f8c80
void    SetProcessFunction(UIScreenProcessFn fn, int param); // Retail: 0x004f7170 | PDB: 0x004f8c90
void    PopScreen();                                       // Retail: 0x004f71a0 | PDB: 0x004f8cc0
void    Draw();                                            // Retail: 0x004f72a0 | PDB: 0x004f8dc0
bool    IsShowingHUD(int screenID);                        // Retail: 0x004f7340 | PDB: 0x004f8e70
void    RemoveHUDScreen(int screenID);                     // Retail: 0x004f7370 | PDB: 0x004f8ea0
void    RemoveAllHUDScreens();                             // Retail: 0x004f73d0 | PDB: 0x004f8f00
void    DrawHUD();                                         // Retail: 0x004f7490 | PDB: 0x004f8fc0
bool    SetNoControllerRemoveCheck(bool flag);             // Retail: 0x004f7560 (SecuROM) | PDB: 0x004f9090
void    RegisterData(int id, void* data);                  // Retail: 0x004f7570 | PDB: 0x004f90a0
void*   GetRegisteredData(int id);                         // Retail: 0x004f7590 (SecuROM) | PDB: 0x004f90c0
void    DeregisterAllData();                               // Retail: 0x004f75b0 (SecuROM) | PDB: 0x004f90e0
bool    IsTopScreenDoneClosing();                          // Retail: 0x004f7950 | PDB: 0x004f9480
void    SetBackgroundScreen(int16_t screenID);             // Retail: 0x004f7970 | PDB: 0x004f94a0
bool    PushScreen(int16_t screenID, bool ignoreFirstInput); // Retail: 0x004f79d0 | PDB: 0x004f9500
void    CloseScreen();                                     // Retail: 0x004f7b10 | PDB: 0x004f9640
void    PopAllScreens();                                   // Retail: 0x004f7b90 | PDB: 0x004f96c0
void    ProcessControllerCheck();                          // Retail: 0x004f7bd0 (SecuROM) | PDB: 0x004f9700
void    Process();                                         // Retail: 0x004f7c70 | PDB: 0x004f97a0
void    AddHUDScreen(int screenID);                        // Retail: 0x004f7d90 | PDB: 0x004f98c0
void    ProcessHUD();                                      // Retail: 0x004f7e30 | PDB: 0x004f9960
void    PushOKDialog(const char* msg, UICommandCallback okFn, void* okData, bool transparent); // Retail: 0x004f7e90 | PDB: 0x004f99c0
bool    PushYesNoDialog(const char* title, const char* msg,
                        UICommandCallback yesFn, void* yesData,
                        UICommandCallback noFn, void* noData,
                        UICommandProcessFn processFn, int processParam,
                        bool transparent);                 // Retail: 0x004f7f10 | PDB: 0x004f9a40
bool    PushDynYesNoDialog(const char* title, const char* msg,
                           const char* yesText, const char* noText,
                           UICommandCallback yesFn, void* yesData,
                           UICommandCallback noFn, void* noData,
                           UICommandProcessFn processFn, int processParam,
                           bool transparent);              // Retail: 0x004f7fa0 | PDB: 0x004f9ad0

} // namespace UIScreenManager

#endif // GAME_MENU_UISCREEN_H
