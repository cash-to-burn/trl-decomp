// Retail trl.exe range: 0x004e4160..0x004e661f (102 PDB live + 3 PC patch + 22 ICF = 127 functions)
// PDB module: output\win32_final\game\menu\menucommand.obj (7,774 B, 124 procs)

#include "game/menu/menucommand.h"

#include "game/GameValue.h"
#include "game/Save/SaveInfo.h"
#include "game/menu/UIButtonConfig.h"
#include "game/menu/UICommandManager.h"
#include "game/menu/UIDataList.h"
#include "game/menu/UIFadeGroup.h"
#include "game/menu/UIMenu.h"
#include "game/menu/UIMenuHandler.h"
#include "game/menu/UIScreen.h"
#include "game/menu/menucommandfe.h"
#include "game/menu/menuutil.h"

#include <cstdio>
#include <cstring>

namespace {

// ============================================================================
// Retail Global Addresses
// ============================================================================
static inline uint32_t& GlobalU32(uintptr_t addr) { return *reinterpret_cast<uint32_t*>(addr); }
static inline int32_t&  GlobalI32(uintptr_t addr) { return *reinterpret_cast<int32_t*>(addr); }
static inline uint16_t& GlobalU16(uintptr_t addr) { return *reinterpret_cast<uint16_t*>(addr); }
static inline uint8_t&  GlobalU8(uintptr_t addr)  { return *reinterpret_cast<uint8_t*>(addr); }
static inline float&    GlobalF32(uintptr_t addr) { return *reinterpret_cast<float*>(addr); }
static inline void*&    GlobalPtr(uintptr_t addr) { return *reinterpret_cast<void**>(addr); }
static inline char*     GlobalStr(uintptr_t addr) { return reinterpret_cast<char*>(addr); }

// Retail globals in gameTrackerX (base 0x010e52b0)
constexpr uintptr_t kGameTrackerBase       = 0x010e52b0;
constexpr uintptr_t kGtPendingObject       = 0x010e52b4;
constexpr uintptr_t kGtPlayerInstance      = 0x010e52bc;
constexpr uintptr_t kGtDebugFlags          = 0x010e52d0;
constexpr uintptr_t kGtFadeAmount          = 0x010e5340;
constexpr uintptr_t kGtGameFlags           = 0x010e5370;
constexpr uintptr_t kGtGameFlags2          = 0x010e5374;
constexpr uintptr_t kGtBaseAreaName        = 0x010e537c;
constexpr uintptr_t kGtGameMode            = 0x010e5390;
constexpr uintptr_t kGtPrevGameMode        = 0x010e5393;
constexpr uintptr_t kGtIsSavingGame        = 0x010e5395;
constexpr uintptr_t kGtSaveSlotId          = 0x010e5396;
constexpr uintptr_t kGtStreamUnitId        = 0x010e5398;
constexpr uintptr_t kGtActiveCine          = 0x010e56dc;
constexpr uintptr_t kGtPendingCostumeId    = 0x010e56e4;
constexpr uintptr_t kGtActiveCostumeId     = 0x010e56e8;
constexpr uintptr_t kGtCineNameTarget      = 0x010e570c;
constexpr uintptr_t kGtIsChronicleCine     = 0x010e574c;
constexpr uintptr_t kGtCineParam           = 0x010e5750;
constexpr uintptr_t kGtMusicTrackName      = 0x010e5768;
constexpr uintptr_t kGtCurrentGameMode     = 0x010e57a8;
constexpr uintptr_t kGtMemCardNoCardAnswer = 0x010e57c1;
constexpr uintptr_t kGtMemCardFullAnswer   = 0x010e57c2;
constexpr uintptr_t kGtIsE3Build           = 0x010e57dc;

// Retail globals outside gameTrackerX
constexpr uintptr_t kGlobalInfoPtr         = 0x010c0998;
constexpr uintptr_t kGlobalSavePtr         = 0x0113f794;
constexpr uintptr_t kPlayerPtr             = 0x0111707c;
constexpr uintptr_t kInputSystemPtr        = 0x011015c0;
constexpr uintptr_t kScreenManagerPtr      = 0x01116140;
constexpr uintptr_t kHintManagerAddr       = 0x00f150bc;
constexpr uintptr_t kDisplayTestStartTime  = 0x00f40564;
constexpr uintptr_t kPcDeviceManagerPtr    = 0x01392d58;
constexpr uintptr_t kCurrentDisplayConfig  = 0x00f11f48;
constexpr uintptr_t kCurrentGamepadGuidStr = 0x00f11cc4;
constexpr uintptr_t kGlobalEventCountsPtr  = 0x010769a8;
constexpr uintptr_t kAudioMgrPtr           = 0x0115073c;
constexpr uintptr_t kResolveMgrInitFlag    = 0x01159cf4;
constexpr uintptr_t kResolveMgrPtr         = 0x01159cfc;

// Module statics (retail addresses)
constexpr uintptr_t kPlayMusicFilename     = 0x01111e30; // char[32] (PDB: playMusicFilename)
constexpr uintptr_t kCineNameBuf           = 0x01111e50; // char[32] (PDB: s_cineName)
constexpr uintptr_t kAxesComboList         = 0x01111e70; // GamepadAxesCombo[64]
constexpr uintptr_t kPlayMusicStream       = 0x01113070; // MultiplexStream* (PDB: playMusicStream)
constexpr uintptr_t kAxesComboCount        = 0x01113074; // uint32_t
constexpr uintptr_t kAxesComboSelected     = 0x01113078; // uint32_t
constexpr uintptr_t kGamepadSelected       = 0x0111307c; // uint32_t
constexpr uintptr_t kSwitchCostumeState    = 0x01113080; // int (PDB: sSwitchCostumeState)
constexpr uintptr_t kFeObjectIndex         = 0x0111308c; // int

// ============================================================================
// Retail Engine Call Wrappers
// ============================================================================
static inline UIMenu* UIMenuLookup_Retail(int menuID)
{
    return reinterpret_cast<UIMenu* (*)(int)>(0x004f36b0)(menuID);
}

static inline void UIMenu_Open_Retail(UIMenu* m)
{
    reinterpret_cast<void (__thiscall*)(UIMenu*)>(0x004f3e40)(m);
}

static inline void UIMenu_PlaySelectSound_Retail(UIMenu* m)
{
    reinterpret_cast<void (__thiscall*)(UIMenu*)>(0x004f3f70)(m);
}

static inline void UIMenu_PlayCancelSound_Retail(UIMenu* m)
{
    reinterpret_cast<void (__thiscall*)(UIMenu*)>(0x004f4010)(m);
}

static inline void UIMenu_StartPressAnim_Retail(UIMenu* m)
{
    reinterpret_cast<void (__thiscall*)(UIMenu*)>(0x004f43e0)(m);
}

static inline void UIMenu_Close_Retail(UIMenu* m)
{
    reinterpret_cast<void (__thiscall*)(UIMenu*)>(0x004f4a70)(m);
}

static inline void UIScreenManager_PushScreen_Retail(int screenID, bool flag)
{
    reinterpret_cast<void (*)(int, bool)>(0x004f79d0)(screenID, flag);
}

static inline void UIScreenManager_PopScreen_Retail()
{
    reinterpret_cast<void (*)()>(0x004f71a0)();
}

static inline void UIScreenManager_CloseTopScreen_Retail()
{
    reinterpret_cast<void (*)()>(0x004f7b10)();
}

static inline void UIScreenManager_CloseAllScreens_Retail()
{
    reinterpret_cast<void (*)()>(0x004f7b90)();
}

static inline int UIScreenManager_GetTopScreenID_Retail()
{
    return reinterpret_cast<int (*)()>(0x004f7140)();
}

static inline bool UIScreenManager_HasScreen_Retail(int screenID)
{
    return reinterpret_cast<bool (*)(int)>(0x004f7050)(screenID);
}

static inline bool UIScreenManager_IsScreenActive_Retail()
{
    return reinterpret_cast<bool (*)()>(0x004f7040)();
}

static inline bool UIScreenManager_IsTopScreenClosing_Retail()
{
    return reinterpret_cast<bool (*)()>(0x004f70a0)();
}

static inline bool UIScreenManager_CanPopTopScreen_Retail()
{
    return reinterpret_cast<bool (*)()>(0x004f7950)();
}

static inline void UIScreenManager_SetPauseFlag_Retail(int flag)
{
    reinterpret_cast<void (*)(int)>(0x004f7160)(flag);
}

static inline void UIScreenManager_SetProcessFn_Retail(MenuProcessFn fn, int param)
{
    reinterpret_cast<void (*)(MenuProcessFn, int)>(0x004f7170)(fn, param);
}

static inline void UIScreenManager_SetDynamicText_Retail(int slot, const char* text)
{
    reinterpret_cast<void (*)(int, const char*)>(0x004f7570)(slot, text);
}

static inline void UIScreenManager_PopScreenByID_Retail(int screenID)
{
    reinterpret_cast<void (*)(int)>(0x004f7970)(screenID);
}

static inline void UIScreenManager_PushDialog_Retail(
    int a0, const char* msg, void (*yesFn)(void*), void* yesData,
    void (*noFn)(void*), void* noData, void* a6, void* a7, void* a8)
{
    reinterpret_cast<void (*)(int, const char*, void (*)(void*), void*, void (*)(void*), void*, void*, void*, void*)>(
        0x004f7f10)(a0, msg, yesFn, yesData, noFn, noData, a6, a7, a8);
}

static inline const char* PCLOCALS_GetFixedIDLocal_Retail(int textID)
{
    return reinterpret_cast<const char* (*)(int)>(0x004e4050)(textID);
}

static inline void SetGameValue_Retail(int type, float value, bool notify)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(type, value, notify);
}

static inline float GetGameValue_Retail(int type)
{
    return reinterpret_cast<float (*)(int)>(0x004525b0)(type);
}

static inline int16_t GetGameTextID_Retail(int type)
{
    return reinterpret_cast<int16_t (*)(int)>(0x004525e0)(type);
}

static inline void SaveOptions_Retail()
{
    reinterpret_cast<void (*)()>(0x00452620)();
}

static inline void RevertOptions_Retail()
{
    reinterpret_cast<void (*)()>(0x00452650)();
}

static inline bool HasOptionChanged_Retail(int type)
{
    return reinterpret_cast<bool (*)(int)>(0x00452700)(type);
}

static inline void SetCompletedGameValues_Retail()
{
    reinterpret_cast<void (*)()>(0x00452740)();
}

static inline void* MSSave_GetInstance_Retail()
{
    return reinterpret_cast<void* (*)()>(0x005bb5c0)();
}

static inline int SAVE_GetCurrentChapter_Retail()
{
    return reinterpret_cast<int (*)()>(0x005bd990)();
}

static inline bool CDCCine_IsPlaying_Retail()
{
    return reinterpret_cast<bool (*)()>(0x0041e4c0)();
}

static inline bool IsAnyBlockingCineHelper()
{
    if (GlobalU8(kGtIsChronicleCine) != 0) {
        return true;
    }
    void* activeCine = GlobalPtr(kGtActiveCine);
    if (activeCine != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(activeCine);
        if (reinterpret_cast<bool (__thiscall*)(void*)>(vtbl[0x2c / 4])(activeCine)) {
            return true;
        }
    }
    return CDCCine_IsPlaying_Retail();
}

// Retail PC patch helper at 0x004e5040 (76 B)
static void FormatGuidString(char* dst, const uint8_t* guid)
{
    const uint32_t d0 = *reinterpret_cast<const uint32_t*>(guid + 0x00);
    const uint16_t d1 = *reinterpret_cast<const uint16_t*>(guid + 0x04);
    const uint16_t d2 = *reinterpret_cast<const uint16_t*>(guid + 0x06);
    // Retail format string at 0x00efdb8c is "%0.8x-%0.4x-%0.4x-%0.2x%0.2x-%x%x%x%x%x%x"
    // ('0' flag is ignored when precision is present; "%.8x..." produces identical output).
    std::sprintf(
        dst, "%.8x-%.4x-%.4x-%.2x%.2x-%x%x%x%x%x%x",
        d0, d1, d2,
        static_cast<unsigned>(guid[0x08]), static_cast<unsigned>(guid[0x09]),
        static_cast<unsigned>(guid[0x0a]), static_cast<unsigned>(guid[0x0b]),
        static_cast<unsigned>(guid[0x0c]), static_cast<unsigned>(guid[0x0d]),
        static_cast<unsigned>(guid[0x0e]), static_cast<unsigned>(guid[0x0f]));
}

// ============================================================================
// File-local (static) Menu Commands
// ============================================================================

// Retail: 0x004e49a0 | PDB: 0x004e6320 (32 B)
static int MENUMEMCARD_NoCardAnswer(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)textParam;
    if (ctrl == menu_ctrl_engage) {
        GlobalU8(kGtMemCardNoCardAnswer) = (param == 0) ? 1 : 0;
        return menu_ctrl_engage;
    }
    return 0;
}

// Retail: 0x004e49c0 | PDB: 0x004e6340 (32 B)
static int MENUMEMCARD_FullCardAnswer(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)textParam;
    if (ctrl == menu_ctrl_engage) {
        GlobalU8(kGtMemCardFullAnswer) = (param == 0) ? 1 : 0;
        return menu_ctrl_engage;
    }
    return 0;
}

// Retail: 0x004e49e0 | PDB: 0x004e6360 (178 B)
static int menucommand_PlayMovie(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    if (ctrl != menu_ctrl_engage || textParam == nullptr || textParam[0] == '\0') {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
    }

    char savedMusic[32];
    std::strcpy(savedMusic, GlobalStr(kGtMusicTrackName));

    reinterpret_cast<void (*)(const char*)>(0x0045bfc0)(nullptr);
    reinterpret_cast<void (*)()>(0x005c95f0)();
    reinterpret_cast<void (*)()>(0x00401ab0)();

    if (reinterpret_cast<int (*)()>(0x0040f810)() != 0) {
        UIScreenManager_SetPauseFlag_Retail(1);
        reinterpret_cast<void (*)()>(0x004dee60)();
        reinterpret_cast<int (*)(const char*)>(0x00416470)(textParam);
        reinterpret_cast<void (*)()>(0x004dee60)();
        reinterpret_cast<void (*)()>(0x004dee60)();
        UIScreenManager_SetPauseFlag_Retail(0);
    }

    reinterpret_cast<void (*)()>(0x005c9600)();
    if (savedMusic[0] != '\0') {
        reinterpret_cast<void (*)(const char*)>(0x0045bfc0)(savedMusic);
    }
    return menu_ctrl_engage;
}

// Retail: 0x004e4aa0 | PDB: 0x004e6420 (77 B)
static int menucommand_RevertOptionsClose(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    RevertOptions_Retail();
    if (menu != nullptr) {
        UIMenu_PlayCancelSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
        SaveOptions_Retail();
        if (param == 0) {
            UIMenu_Close_Retail(menu);
        } else {
            UIScreenManager_CloseTopScreen_Retail();
        }
    }
    return menu_ctrl_engage;
}

// Retail: 0x004e4af0 | PDB: 0x004e6470 (41 B)
static int menucommand_SaveNewGameSlot(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl == menu_ctrl_engage && param > 0) {
        if (menu != nullptr) {
            UIMenu_PlaySelectSound_Retail(menu);
        }
        UIScreenManager_PopScreen_Retail();
        reinterpret_cast<void (*)()>(0x005be6f0)();
    }
    return 0;
}

// Retail: 0x004e4b20 | PDB: 0x004e64a0 (31 B)
static int menucommand_OverwriteGameSlot(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl == menu_ctrl_engage && param > 0 && menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
    }
    return 0;
}

// Retail: 0x004e4b40 | PDB: 0x004e64c0 (73 B)
static int menucommand_OverwriteSaveFile(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
    }
    while (UIScreenManager_HasScreen_Retail(0x0faf)) {
        UIScreenManager_PopScreen_Retail();
    }
    reinterpret_cast<void (*)()>(0x005be6f0)();
    return menu_ctrl_engage;
}

// Retail: 0x004e4b90 | PDB: 0x004e6510 (37 B)
static int menucommand_ExitSaveGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl == menu_ctrl_engage) {
        if (menu != nullptr && GlobalU8(kGtPrevGameMode) != 6) {
            UIMenu_PlaySelectSound_Retail(menu);
        }
        UIScreenManager_PopScreen_Retail();
    }
    return 0;
}

// Retail: 0x004e4bc0 | PDB: 0x004e6540 (36 B)
static int menucommand_LoadGameSlot(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl == menu_ctrl_engage && param > 0) {
        if (menu != nullptr) {
            UIMenu_PlaySelectSound_Retail(menu);
        }
        UIScreenManager_PopScreen_Retail();
    }
    return 0;
}

// Retail: 0x004e4bf0 | PDB: 0x004e6570 (45 B)
static int menucommand_CancelLoadGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl == menu_ctrl_engage) {
        if (menu != nullptr && (GlobalU8(kGtPrevGameMode) != 6 || param != 0)) {
            UIMenu_PlayCancelSound_Retail(menu);
        }
        UIScreenManager_PopScreen_Retail();
    }
    return 0;
}

// Retail: 0x004e5d10 | PDB: 0x004e7610 (131 B)
static void DumpUnusedFrontEndObjects()
{
    if (GlobalI32(kGtCurrentGameMode) != 6) {
        return;
    }

    uint8_t* globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    uint8_t* feList     = *reinterpret_cast<uint8_t**>(globalInfo + 0x40);
    uint8_t* entries    = *reinterpret_cast<uint8_t**>(feList + 0x18);
    int      idx        = GlobalI32(kFeObjectIndex);

    const char* name = reinterpret_cast<const char*>(entries + idx * 0x78 + 0x0c);
    void*       unit = reinterpret_cast<void* (*)(const char*)>(0x005d4440)(name);
    if (unit == nullptr) {
        int fallbackIdx = (idx != 0) ? (idx - 1) : 0;
        globalInfo      = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        feList          = *reinterpret_cast<uint8_t**>(globalInfo + 0x40);
        entries         = *reinterpret_cast<uint8_t**>(feList + 0x18);
        name            = reinterpret_cast<const char*>(entries + fallbackIdx * 0x78 + 0x0c);
        unit            = reinterpret_cast<void* (*)(const char*)>(0x005d4440)(name);
        if (unit == nullptr) {
            return;
        }
    }

    void*  scrMgr = GlobalPtr(kScreenManagerPtr);
    void** vtbl   = *reinterpret_cast<void***>(scrMgr);
    reinterpret_cast<void (__thiscall*)(void*, int)>(vtbl[0x14 / 4])(scrMgr, 0);
    reinterpret_cast<void (*)(void*)>(0x005d4050)(unit);
    scrMgr = GlobalPtr(kScreenManagerPtr);
    vtbl   = *reinterpret_cast<void***>(scrMgr);
    reinterpret_cast<void (__thiscall*)(void*, int)>(vtbl[0x14 / 4])(scrMgr, 1);
}

// Retail: 0x004e5da0 | PDB: 0x004e76a0 (152 B)
static int menucommand_SwitchPlayerCostume(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if ((ctrl != menu_ctrl_engage && ctrl != menu_ctrl_cancel) || param < 100) {
        return 0;
    }

    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
    }

    DumpUnusedFrontEndObjects();

    if (GlobalI32(kGtCurrentGameMode) != 6) {
        int streamId = GlobalI32(kGtStreamUnitId);
        if (streamId > 0) {
            void* unit = reinterpret_cast<void* (*)(int)>(0x005d4400)(streamId);
            if (unit != nullptr) {
                reinterpret_cast<void (*)(void*)>(0x005d4050)(unit);
            }
        }
    }

    float fParam = static_cast<float>(param);
    SetGameValue_Retail(0x27, fParam, true);
    if (ctrl == menu_ctrl_engage) {
        SetGameValue_Retail(0x28, fParam, true);
        if (GlobalI32(kGtCurrentGameMode) != 6) {
            UIScreenManager_CloseTopScreen_Retail();
        }
    }
    return ctrl;
}

// Retail: 0x004e5e40 | PDB: 0x004e7740 (150 B)
static int menucommand_SaveOptionsClose(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }

    bool option11Changed = HasOptionChanged_Retail(0x11);
    SaveOptions_Retail();

    if (XboxPcCanSave(0) && GlobalU8(kGtIsChronicleCine) == 0) {
        void* saveMgr = MSSave_GetInstance_Retail();
        reinterpret_cast<void (__thiscall*)(void*)>(0x005bbee0)(saveMgr);
    }

    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
        if (param == 0) {
            UIMenu_Close_Retail(menu);
            return menu_ctrl_engage;
        }
        UIScreenManager_CloseTopScreen_Retail();
        if (option11Changed && param == 0x13) {
            MenuProcessFn proc = LookupMenuItemProcess(3);
            UIScreenManager_SetProcessFn_Retail(proc, param);
        }
    }
    return menu_ctrl_engage;
}

// ============================================================================
// Dispatch Tables (Retail 0x00f16600, 0x00f166dc, 0x00f16718)
// ============================================================================

// Retail: 0x00f16600 (55 entries)
static const MenuCommandFn s_menuCommandTable[55] = {
    /*  0 */ menucommand_none,
    /*  1 */ menucommand_CloseMenu,
    /*  2 */ menucommand_OpenMenu,
    /*  3 */ menucommand_PopScreen,
    /*  4 */ menucommand_CloseScreen,
    /*  5 */ menucommand_PushScreen,
    /*  6 */ menucommand_DumpAndPushScreen,
    /*  7 */ menucommand_DialogYes,
    /*  8 */ menucommand_DialogNo,
    /*  9 */ menucommand_QuitGame,
    /* 10 */ menucommand_QuitToMansion,
    /* 11 */ menucommand_ExitGame,
    /* 12 */ menucommand_SlideShow,
    /* 13 */ menucommand_PlayCinematic,
    /* 14 */ menucommand_SkipCinematic,
    /* 15 */ menucommand_PlayMusic,
    /* 16 */ menucommand_StopMusicCloseScreen,
    /* 17 */ menuCommand_ContinueLoadLevel,
    /* 18 */ menuCommand_SetGameDifficulty,
    /* 19 */ menucommand_SwitchPlayerCostume,
    /* 20 */ menucommand_FEStartGame,
    /* 21 */ menucommand_XboxPcFENewGame,
    /* 22 */ menucommand_FELoadGame,
    /* 23 */ menucommand_FELoadLevel,
    /* 24 */ menucommand_FELoadRecentMansionLevelCommand,
    /* 25 */ menucommand_none,
    /* 26 */ menucommand_FESelectGamePushScreen,
    /* 27 */ menucommand_FELoadMRGamePushScreen,
    /* 28 */ MENUMEMCARD_NoCardAnswer,
    /* 29 */ MENUMEMCARD_FullCardAnswer,
    /* 30 */ menucommand_SaveGame,
    /* 31 */ menucommand_LoadGame,
    /* 32 */ menucommand_LoadLevel,
    /* 33 */ menucommand_PlayMovie,
    /* 34 */ menucommand_LoadNextLevel,
    /* 35 */ menucommand_RevertOptionsClose,
    /* 36 */ menucommand_SaveOptionsClose,
    /* 37 */ menucommand_SaveNewGameSlot,
    /* 38 */ menucommand_OverwriteGameSlot,
    /* 39 */ menucommand_OverwriteSaveFile,
    /* 40 */ menucommand_ExitSaveGame,
    /* 41 */ menucommand_LoadGameSlot,
    /* 42 */ menucommand_CancelLoadGame,
    /* 43 */ menucommand_none,
    /* 44 */ menucommand_none,
    /* 45 */ menucommand_PopScreenAndUnpause,
    /* 46 */ menucommand_XboxPcStartup,
    /* 47 */ menucommand_PcTestDisplayMode,
    /* 48 */ menucommand_PcUndoDisplayMode,
    /* 49 */ menucommand_PcRestoreDefaultControls,
    /* 50 */ menucommand_PcCycleDisplayModeOption,
    /* 51 */ menucommand_PcCycleGamepadAxes,
    /* 52 */ menucommand_PcCycleGamepad,
    /* 53 */ menucommand_PcSwitchNextgenContent,
    /* 54 */ menucommand_none,
};

// Retail: 0x00f166dc (15 entries)
static const MenuProcessFn s_menuProcessTable[15] = {
    /*  0 */ nullptr,
    /*  1 */ WaitQuitGameProcess,
    /*  2 */ QuitToMansionProcess,
    /*  3 */ WaitCloseScreenThenPushScreen,
    /*  4 */ WaitCloseScreenSwitchCostume,
    /*  5 */ WaitCloseScreenRefreshSaveGames,
    /*  6 */ WaitCloseScreenDumpObjects,
    /*  7 */ WaitPlayCinematicProcess,
    /*  8 */ nullptr,
    /*  9 */ nullptr,
    /* 10 */ nullptr,
    /* 11 */ nullptr,
    /* 12 */ nullptr,
    /* 13 */ nullptr,
    /* 14 */ UpdateDisplayProcess,
};

// Retail: 0x00f16718 (70 entries)
static const MenuBooleanFn s_booleanFunctionTable[70] = {
    /*  0 */ nullptr,
    /*  1 */ AreDebugMenusEnabled,
    /*  2 */ IsPlatformXbox,
    /*  3 */ IsPlatformPS2,
    /*  4 */ IsPlatformPC,
    /*  5 */ IsNotNorthAmericanSKU,
    /*  6 */ IsNotEuropeanSKU,
    /*  7 */ IsControllerPresent,
    /*  8 */ IsMenuOpen,
    /*  9 */ CanSaveGame,
    /* 10 */ CanLoadGame,
    /* 11 */ IsSaveRewards,
    /* 12 */ IsChronicleCinePlaying,
    /* 13 */ IsSkippableCinePlaying,
    /* 14 */ IsAnyBlockingCinePlaying,
    /* 15 */ IsMissionLessEqual1,
    /* 16 */ IsMissionGreaterThan,
    /* 17 */ IsE3Build,
    /* 18 */ IsDemoBuild,
    /* 19 */ IsFrontEnd,
    /* 20 */ IsMansionLevel,
    /* 21 */ IsMansionRestricted,
    /* 22 */ IsMansionSaveSlotEnabled,
    /* 23 */ IsSavingGame,
    /* 24 */ IsChapterPlayed,
    /* 25 */ SAVE_WasChapterCompleted,
    /* 26 */ SAVE_WasChapterCompletedOnHard,
    /* 27 */ SAVE_WasChapterTimeTrialCompleted,
    /* 28 */ SAVE_WasGameCompleted,
    /* 29 */ IsPlayerGearSwitchable,
    /* 30 */ IsPlayerPLSPresent,
    /* 31 */ IsPlayerGrapplePresent,
    /* 32 */ IsPlayerBinocsPresent,
    /* 33 */ IsGearGameValueFull,
    /* 34 */ IsGameValueZero,
    /* 35 */ IsGameValueLessThan100,
    /* 36 */ IsFadeGroupZero,
    /* 37 */ HaveOptionsChanged,
    /* 38 */ IsGameFinished,
    /* 39 */ CanLoadGameSlot,
    /* 40 */ IsSaveGameSlotCompleted,
    /* 41 */ IsSaveGameSlotFilled,
    /* 42 */ IsSaveGameSlotEmpty,
    /* 43 */ IsSaveGameCorrupt,
    /* 44 */ IsNewSavePossible,
    /* 45 */ IsUnlockedByTextID,
    /* 46 */ IsGameTextIDSet,
    /* 47 */ IsGoalCompleted,
    /* 48 */ IsVehicleDirForward,
    /* 49 */ IsVehicleUnit,
    /* 50 */ InBinocAnalyzeMode,
    /* 51 */ IsSignedIntoXboxLive,
    /* 52 */ FriendIsOnline,
    /* 53 */ FriendHasVoiceMessage,
    /* 54 */ FriendIsInvited,
    /* 55 */ MenuGameInvite,
    /* 56 */ MenuFriendRequest,
    /* 57 */ IngameGameInvite,
    /* 58 */ IngameFriendRequest,
    /* 59 */ XboxPcCanSave,
    /* 60 */ XboxPcCanLoad,
    /* 61 */ XboxPcAutosaveValid,
    /* 62 */ XboxPcAutosaveNotCompleted,
    /* 63 */ XboxPcAutosaveCompleted,
    /* 64 */ XboxPcIsTimeTrial,
    /* 65 */ XboxPcNormalPlay,
    /* 66 */ PcIsValidDisplaySetting,
    /* 67 */ PcHasRumble,
    /* 68 */ PcGamepadAxesEnabled,
    /* 69 */ IsPlatformXbox, // Retail ICF 0x0042ef30 (false)
};

} // namespace

// ============================================================================
// UIMenu::IsOpen (defined in menucommand.obj)
// ============================================================================

// Retail: 0x004e4160 | PDB: 0x004e5ae0 (23 B)
bool UIMenu::IsOpen() const
{
    if (runMenu != nullptr && runMenu->isOpen != 0) {
        return true;
    }
    return false;
}

// ============================================================================
// Lookup Dispatchers
// ============================================================================

// Retail: 0x004e5ce0 (SecuROM-wrapped) | PDB: 0x004e75e0 (12 B)
MenuCommandFn LookupMenuItemCommand(int commandID)
{
    return s_menuCommandTable[commandID];
}

// Retail: 0x004e5cf0 | PDB: 0x004e75f0 (12 B)
MenuProcessFn LookupMenuItemProcess(int processID)
{
    return s_menuProcessTable[processID];
}

// Retail: 0x004e5d00 | PDB: 0x004e7600 (12 B)
MenuBooleanFn LookupBooleanFunction(int boolID)
{
    return s_booleanFunctionTable[boolID];
}

// ============================================================================
// Global Menu Commands
// ============================================================================

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80 (3 B)
int menucommand_none(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)param;
    (void)textParam;
    (void)ctrl;
    return 0;
}

// Retail: 0x004e4180 | PDB: 0x004e5b00 (79 B)
int menucommand_CloseMenu(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    UIMenu* target = UIMenuLookup_Retail(param);
    if (target == nullptr) {
        return 0;
    }
    if (target->IsOpen()) {
        if (menu != nullptr) {
            UIMenu_StartPressAnim_Retail(menu);
        }
        UIMenu_PlaySelectSound_Retail(target);
        UIMenu_Close_Retail(target);
    }
    return menu_ctrl_engage;
}

// Retail: 0x004e41d0 | PDB: 0x004e5b50 (79 B)
int menucommand_OpenMenu(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    UIMenu* target = UIMenuLookup_Retail(param);
    if (target == nullptr) {
        return 0;
    }
    if (!target->IsOpen()) {
        UIMenu_PlaySelectSound_Retail(target);
        if (menu != nullptr) {
            UIMenu_StartPressAnim_Retail(menu);
        }
        UIMenu_Open_Retail(target);
    }
    return menu_ctrl_engage;
}

// Retail: 0x004e4220 | PDB: 0x004e5ba0 (55 B)
int menucommand_PushScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    UIScreenManager_PushScreen_Retail(param, false);
    return menu_ctrl_engage;
}

// Retail: 0x004e4260 | PDB: 0x004e5be0 (125 B)
void DoDumpAllLevelsAndInstances()
{
    reinterpret_cast<void (*)(int)>(0x0040c6c0)(0);
    reinterpret_cast<void (*)(float, uint32_t)>(0x004274d0)(16.0f, 0x80000000u);
    reinterpret_cast<void (*)(int)>(0x0040c840)(0);
    reinterpret_cast<void (*)(int, int)>(0x005d4b00)(0, 0);
    reinterpret_cast<void (*)(void*)>(0x005d4050)(nullptr);
    GlobalI32(kGtStreamUnitId) = 0;
    reinterpret_cast<void (*)(void*, int)>(0x004382e0)(nullptr, -1);
    reinterpret_cast<void (*)()>(0x00437b70)();
    reinterpret_cast<void (*)()>(0x004475c0)();

    for (int i = 0; i < 5; ++i) {
        reinterpret_cast<void (*)(int)>(0x0040c6c0)(0);
        reinterpret_cast<void (*)()>(0x00432220)();
        reinterpret_cast<void (*)(float, uint32_t)>(0x004274d0)(16.0f, 0x80000000u);
        reinterpret_cast<void (*)(int)>(0x0040c840)(0);
    }
}

// Retail: 0x004e42e0 | PDB: 0x004e5c60 (60 B)
int menucommand_DumpAndPushScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    DoDumpAllLevelsAndInstances();
    UIScreenManager_PushScreen_Retail(param, false);
    return menu_ctrl_engage;
}

// Retail: 0x004e4320 | PDB: 0x004e5ca0 (63 B)
int menucommand_PopScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage && ctrl != menu_ctrl_cancel) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlayCancelSound_Retail(menu);
    }
    if (param >= 0) {
        for (int i = 0; i <= param; ++i) {
            UIScreenManager_PopScreen_Retail();
        }
    }
    return 1;
}

// Retail: 0x004e4360 | PDB: 0x004e5ce0 (52 B)
int menucommand_CloseScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage && ctrl != menu_ctrl_cancel) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlayCancelSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    UIScreenManager_CloseTopScreen_Retail();
    return 1;
}

// Retail: 0x004e43a0 | PDB: 0x004e5d20 (45 B)
int menucommand_DialogYes(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)()>(0x004e8e50)();
    return 1;
}

// Retail: 0x004e43d0 | PDB: 0x004e5d50 (45 B)
int menucommand_DialogNo(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)()>(0x004e8e80)();
    return 1;
}

// Retail: 0x004e4400 | PDB: 0x004e5d80 (110 B)
int menucommand_SaveGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    if (UIScreenManager_GetTopScreenID_Retail() == 8) {
        UIScreenManager_PopScreen_Retail();
    }
    if (textParam != nullptr && std::strcmp(textParam, "popall") == 0) {
        UIScreenManager_CloseAllScreens_Retail();
    }
    GlobalU16(kGtSaveSlotId) = static_cast<uint16_t>(param);
    void* saveMgr            = MSSave_GetInstance_Retail();
    reinterpret_cast<void (__thiscall*)(void*)>(0x005bc430)(saveMgr);
    return 1;
}

// Retail: 0x004e4470 | PDB: 0x004e5df0 (52 B)
int menucommand_LoadGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    void* saveMgr = MSSave_GetInstance_Retail();
    reinterpret_cast<void (__thiscall*)(void*)>(0x005bbe60)(saveMgr);
    return 1;
}

// Retail: 0x004e44b0 | PDB: 0x004e5e30 (94 B)
int menucommand_QuitGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)(int, int, int)>(0x00450040)(9, 100, 10);
    GlobalU32(kGtGameFlags2) &= ~0x00000004u;
    GlobalU32(kGtGameFlags)  |= 0x20000000u;
    reinterpret_cast<void (__thiscall*)(void*)>(0x00453780)(reinterpret_cast<void*>(kHintManagerAddr));
    return 1;
}

// Retail: 0x004e4510 | PDB: 0x004e5e90 (79 B)
int menucommand_QuitToMansion(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)(int, int, int)>(0x00450040)(9, 100, 10);
    GlobalU32(kGtGameFlags) |= 0x20000000u;
    reinterpret_cast<void (__thiscall*)(void*)>(0x00453780)(reinterpret_cast<void*>(kHintManagerAddr));
    return 1;
}

// Retail: 0x004e4560 | PDB: 0x004e5ee0 (30 B)
int menucommand_ExitGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl == menu_ctrl_engage) {
        reinterpret_cast<void (*)()>(0x00404650)();
        reinterpret_cast<void (*)()>(0x00404e00)();
        GlobalI32(kGtCurrentGameMode) = 8;
    }
    return 0;
}

// Retail: 0x004e4580 | PDB: 0x004e5f00 (79 B)
int menucommand_SlideShow(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    if ((ctrl != menu_ctrl_engage && ctrl != menu_ctrl_left && ctrl != menu_ctrl_right) ||
        textParam == nullptr || textParam[0] == '\0') {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)(const char*, int)>(0x004207b0)(textParam, 0);
    return 1;
}

// Retail: 0x004e45d0 | PDB: 0x004e5f50 (91 B)
int menucommand_PlayCinematic(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    char* dst = GlobalStr(kCineNameBuf);
    dst[0]    = '\0';
    if (textParam != nullptr && std::strlen(textParam) < 32) {
        std::strcpy(dst, textParam);
    }
    return 1;
}

// Retail: 0x004e4630 | PDB: 0x004e5fb0 (55 B)
int menucommand_SkipCinematic(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)()>(0x00426230)();
    reinterpret_cast<void (*)()>(0x004e0380)();
    reinterpret_cast<void (*)()>(0x004e0320)();
    return 1;
}

// Retail: 0x004e4670 | PDB: 0x004e5ff0 (177 B)
int menucommand_PlayMusic(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }

    void* stream = GlobalPtr(kPlayMusicStream);
    if (stream != nullptr) {
        if (textParam != nullptr && textParam[0] != '\0') {
            return menu_ctrl_engage;
        }
        reinterpret_cast<void (*)(void*)>(0x00416a00)(stream);
        GlobalPtr(kPlayMusicStream)         = nullptr;
        GlobalStr(kPlayMusicFilename)[0]    = '\0';
    }

    if (textParam != nullptr && textParam[0] != '\0') {
        void* newStream             = reinterpret_cast<void* (*)(const char*, int, int)>(0x00417cb0)(textParam, 0x50, -1);
        GlobalPtr(kPlayMusicStream) = newStream;
        if (newStream != nullptr) {
            uint8_t* audioMgr = static_cast<uint8_t*>(GlobalPtr(kAudioMgrPtr));
            uint8_t* sub      = *reinterpret_cast<uint8_t**>(audioMgr + 0x1c);
            uint32_t handle   = *reinterpret_cast<uint32_t*>(sub + 0x0c);
            reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(0x00416a70)(newStream, handle);

            void*  cur  = GlobalPtr(kPlayMusicStream);
            void** vtbl = *reinterpret_cast<void***>(cur);
            reinterpret_cast<void (__thiscall*)(void*)>(vtbl[0x10 / 4])(cur);

            std::strncpy(GlobalStr(kPlayMusicFilename), textParam, 31);
            GlobalStr(kPlayMusicFilename)[31] = '\0';
        }
    }
    return menu_ctrl_engage;
}

// Retail: 0x004e4730 | PDB: 0x004e60b0 (54 B)
int menucommand_StopMusicCloseScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage && ctrl != menu_ctrl_cancel) {
        return 0;
    }
    reinterpret_cast<void (*)(void*)>(0x00416a00)(GlobalPtr(kPlayMusicStream));
    GlobalPtr(kPlayMusicStream)      = nullptr;
    GlobalStr(kPlayMusicFilename)[0] = '\0';
    UIScreenManager_CloseTopScreen_Retail();
    return ctrl;
}

// Retail: 0x004e4770 | PDB: 0x004e60f0 (54 B)
int menuCommand_ContinueLoadLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
    }
    UIScreenManager_CloseAllScreens_Retail();
    GlobalU32(kGtGameFlags)       |= 0x20000000u;
    GlobalI32(kGtCurrentGameMode)  = 2;
    return menu_ctrl_engage;
}

// Retail: 0x004e47b0 | PDB: 0x004e6130 (272 B)
int menucommand_LoadLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }

    uint8_t* globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    int      numEntries = *reinterpret_cast<int*>(globalInfo + 0x1c);
    uint8_t* entry      = nullptr;
    if (param < numEntries) {
        uint8_t* table = *reinterpret_cast<uint8_t**>(globalInfo + 0x20);
        entry          = table + param * 0x68;
    }

    if (entry == nullptr && (textParam == nullptr || textParam[0] == '\0')) {
        return 0;
    }

    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }

    if (textParam != nullptr && textParam[0] != '\0') {
        std::strcpy(GlobalStr(kGtBaseAreaName), textParam);
    } else {
        std::strcpy(GlobalStr(kGtBaseAreaName), reinterpret_cast<const char*>(entry + 0x20));
    }

    reinterpret_cast<void (*)(int)>(0x00420bf0)(param);

    if (GlobalU8(kGtIsE3Build) != 0 || (param == 1 && textParam == nullptr)) {
        GlobalU32(kGtGameFlags2) |= 0x01000000u;
    } else {
        GlobalU32(kGtGameFlags2) &= ~0x01000000u;
    }

    SetGameValue_Retail(0x49, 0.0f, true);
    SetGameValue_Retail(0x4a, static_cast<float>(*reinterpret_cast<int32_t*>(entry + 0x48)), true);

    DoDumpAllLevelsAndInstances();
    reinterpret_cast<void (*)(int)>(0x0044fdf0)(1);
    reinterpret_cast<void (*)(const char*, void*, int)>(0x004515e0)(
        GlobalStr(kGtBaseAreaName), reinterpret_cast<void*>(kGameTrackerBase), 10);
    return 1;
}

// Retail: 0x004e48c0 | PDB: 0x004e6240 (67 B)
int menuCommand_SetGameDifficulty(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
        UIMenu_Close_Retail(menu);
    }
    SetGameValue_Retail(0x22, static_cast<float>(param), true);
    return menu_ctrl_engage;
}

// Retail: 0x004e4910 | PDB: 0x004e6290 (136 B)
int menucommand_LoadNextLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
    }
    UIScreenManager_CloseAllScreens_Retail();

    uint8_t* globalSave = static_cast<uint8_t*>(GlobalPtr(kGlobalSavePtr));
    int      nextIdx    = *reinterpret_cast<int16_t*>(globalSave + 0x60);
    uint8_t* globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    uint8_t* entry      = nullptr;
    if (nextIdx < *reinterpret_cast<int*>(globalInfo + 0x1c)) {
        uint8_t* table = *reinterpret_cast<uint8_t**>(globalInfo + 0x20);
        entry          = table + nextIdx * 0x68;
    }

    SetGameValue_Retail(0x49, 0.0f, true);
    float val4a = (entry != nullptr) ? static_cast<float>(*reinterpret_cast<int32_t*>(entry + 0x48)) : 1.0f;
    SetGameValue_Retail(0x4a, val4a, true);

    GlobalU8(kGtGameMode)     = 7;
    GlobalU8(kGtPrevGameMode) = 0;
    return menu_ctrl_engage;
}

// Retail: 0x004e4c20 | PDB: 0x004e65a0 (83 B)
int menucommand_PopScreenAndUnpause(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage && ctrl != menu_ctrl_cancel) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlayCancelSound_Retail(menu);
    }
    if (param >= 0) {
        for (int i = 0; i <= param; ++i) {
            uint32_t flags = GlobalU32(kGtGameFlags);
            flags          = (flags & ~0x20000000u) | 0x40000000u;
            GlobalU32(kGtGameFlags) = flags;
            UIScreenManager_PopScreen_Retail();
        }
    }
    return 1;
}

// Retail: 0x004e4c80 | PDB: 0x004e6600 (64 B)
int menucommand_XboxPcStartup(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage && ctrl != menu_ctrl_cancel) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlayCancelSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    UIScreenManager_CloseTopScreen_Retail();
    void* saveMgr = MSSave_GetInstance_Retail();
    reinterpret_cast<void (__thiscall*)(void*)>(0x005bbe40)(saveMgr);
    return 1;
}

// Retail: 0x004e4cc0 | PDB: 0x004e6640 (87 B)
int menucommand_PcTestDisplayMode(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
    }
    reinterpret_cast<void (*)()>(0x00404ff0)();
    GlobalU32(kDisplayTestStartTime) = reinterpret_cast<uint32_t (*)()>(0x004025f0)();
    SetGameValue_Retail(0x122, 10.0f, true);
    UIScreenManager_PushScreen_Retail(param, false);
    return menu_ctrl_engage;
}

// Retail: 0x004e4d20 | PDB: 0x004e66a0 (29 B)
int menucommand_PcCycleDisplayModeOption(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)param;
    (void)textParam;
    int effectiveCtrl = (ctrl == menu_ctrl_engage) ? menu_ctrl_right : ctrl;
    return reinterpret_cast<int (*)(UIMenu*, int)>(0x004f5ea0)(menu, effectiveCtrl);
}

// Retail: 0x004e4d40 | PDB: 0x004e66c0 (82 B)
int menucommand_PcUndoDisplayMode(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menuItem;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }
    RevertOptions_Retail();
    reinterpret_cast<void (*)()>(0x00404ff0)();
    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);
        SaveOptions_Retail();
        if (param == 0) {
            UIMenu_Close_Retail(menu);
        } else {
            UIScreenManager_CloseTopScreen_Retail();
        }
    }
    return menu_ctrl_engage;
}

// Retail: 0x004e4da0 | PDB: 0x004e6720 (168 B)
int menucommand_PcRestoreDefaultControls(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage) {
        return 0;
    }

    uint8_t* inputSys    = static_cast<uint8_t*>(GlobalPtr(kInputSystemPtr));
    void*    remapDevice = *reinterpret_cast<void**>(inputSys + 0x08);
    reinterpret_cast<void (__thiscall*)(void*)>(0x004e1070)(remapDevice);
    reinterpret_cast<void (__thiscall*)(void*)>(0x004e20d0)(remapDevice);

    SetGameValue_Retail(0x10, 0.0f, true);
    SetGameValue_Retail(0x11, 0.0f, true);
    SetGameValue_Retail(0x124, 10.0f, true);
    ApplySelectedAxesCombo();
    reinterpret_cast<void (*)(bool)>(0x004e8d70)(true);

    if (menu != nullptr) {
        UIMenu_PlaySelectSound_Retail(menu);
        UIMenu_StartPressAnim_Retail(menu);

        uint8_t* itemBytes = reinterpret_cast<uint8_t*>(menuItem);
        uint8_t* parent    = *reinterpret_cast<uint8_t**>(itemBytes + 0x60);
        if (parent != nullptr) {
            uint8_t* screen = *reinterpret_cast<uint8_t**>(parent + 0x28);
            if (screen != nullptr) {
                UIDataList* dl = *reinterpret_cast<UIDataList**>(screen + 0x64);
                reinterpret_cast<void (__thiscall*)(UIDataList*)>(0x004eac90)(dl);
                parent = *reinterpret_cast<uint8_t**>(itemBytes + 0x60);
                screen = *reinterpret_cast<uint8_t**>(parent + 0x28);
                dl     = *reinterpret_cast<UIDataList**>(screen + 0x64);
                reinterpret_cast<void (__thiscall*)(UIDataList*)>(0x004ea470)(dl);
                parent = *reinterpret_cast<uint8_t**>(itemBytes + 0x60);
                screen = *reinterpret_cast<uint8_t**>(parent + 0x28);
                dl     = *reinterpret_cast<UIDataList**>(screen + 0x64);
                reinterpret_cast<void (__thiscall*)(UIDataList*)>(0x004ea960)(dl);
            }
        }
    }
    return 0;
}

// Retail: 0x004e4e50 | PDB: 0x004e67d0 (180 B)
void SetCurrentAxesCombo()
{
    uint8_t* inputSys    = static_cast<uint8_t*>(GlobalPtr(kInputSystemPtr));
    void*    remapDevice = *reinterpret_cast<void**>(inputSys + 0x08);

    GlobalU32(kAxesComboSelected) = 0;
    uint32_t curX = reinterpret_cast<uint32_t (__thiscall*)(void*, int)>(0x004e1310)(remapDevice, 2);
    uint32_t curY = reinterpret_cast<uint32_t (__thiscall*)(void*, int)>(0x004e1310)(remapDevice, 3);

    uint32_t          count  = GlobalU32(kAxesComboCount);
    GamepadAxesCombo* combos = reinterpret_cast<GamepadAxesCombo*>(kAxesComboList);
    for (uint32_t i = 0; i < count; ++i) {
        if (combos[i].axisX == curX && combos[i].axisY == curY) {
            GlobalU32(kAxesComboSelected) = i;
            break;
        }
    }

    bool invX = reinterpret_cast<bool (__thiscall*)(void*, int)>(0x004e1300)(remapDevice, 2);
    SetGameValue_Retail(0x125, static_cast<float>(invX ? 1 : 0), false);
    bool invY = reinterpret_cast<bool (__thiscall*)(void*, int)>(0x004e1300)(remapDevice, 3);
    SetGameValue_Retail(0x126, static_cast<float>(invY ? 1 : 0), false);

    uint32_t sel = GlobalU32(kAxesComboSelected);
    UIScreenManager_SetDynamicText_Retail(0x10, combos[sel].name);
}

// Retail: 0x004e4f20 | PDB: 0x004e6890 (281 B)
void ApplySelectedAxesCombo()
{
    uint8_t* inputSys    = static_cast<uint8_t*>(GlobalPtr(kInputSystemPtr));
    void*    remapDevice = *reinterpret_cast<void**>(inputSys + 0x08);

    uint32_t curX = reinterpret_cast<uint32_t (__thiscall*)(void*, int)>(0x004e1310)(remapDevice, 2);
    uint32_t curY = reinterpret_cast<uint32_t (__thiscall*)(void*, int)>(0x004e1310)(remapDevice, 3);

    uint32_t          count  = GlobalU32(kAxesComboCount);
    GamepadAxesCombo* combos = reinterpret_cast<GamepadAxesCombo*>(kAxesComboList);
    for (uint32_t i = 0; i < count; ++i) {
        if (combos[i].axisX == curX && combos[i].axisY == curY) {
            reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1340)(remapDevice, 2, combos[i].axisX);
            reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1340)(remapDevice, 3, combos[i].axisY);
            break;
        }
    }

    uint32_t sel = GlobalU32(kAxesComboSelected);
    if (sel > 0) {
        reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1280)(remapDevice, 2, combos[sel].axisX);
        sel = GlobalU32(kAxesComboSelected);
        reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1280)(remapDevice, 3, combos[sel].axisY);

        bool invX = (GetGameValue_Retail(0x125) != 0.0f);
        reinterpret_cast<void (__thiscall*)(void*, int, bool)>(0x004e12e0)(remapDevice, 2, invX);
        bool invY = (GetGameValue_Retail(0x126) != 0.0f);
        reinterpret_cast<void (__thiscall*)(void*, int, bool)>(0x004e12e0)(remapDevice, 3, invY);
        sel = GlobalU32(kAxesComboSelected);
    }

    UIScreenManager_SetDynamicText_Retail(0x10, combos[sel].name);
}

// Retail: 0x004e5090 | PDB: 0x004e69b0 (302 B)
int menucommand_PcCycleGamepadAxes(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)param;
    (void)textParam;

    uint8_t* inputSys    = static_cast<uint8_t*>(GlobalPtr(kInputSystemPtr));
    void*    remapDevice = *reinterpret_cast<void**>(inputSys + 0x08);
    uint32_t prevSel     = GlobalU32(kAxesComboSelected);
    uint32_t newSel      = prevSel;

    if (ctrl == menu_ctrl_left) {
        if (newSel == 0) {
            newSel = GlobalU32(kAxesComboCount);
        }
        --newSel;
    } else if (ctrl == menu_ctrl_right || ctrl == menu_ctrl_engage) {
        uint32_t maxIdx = GlobalU32(kAxesComboCount) - 1;
        if (newSel >= maxIdx) {
            newSel = 0;
        } else {
            ++newSel;
        }
    } else {
        return 0;
    }

    if (newSel == prevSel) {
        return 0;
    }

    GamepadAxesCombo* combos = reinterpret_cast<GamepadAxesCombo*>(kAxesComboList);
    reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1340)(remapDevice, 2, combos[prevSel].axisX);
    reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1340)(
        remapDevice, 3, combos[GlobalU32(kAxesComboSelected)].axisY);

    GlobalU32(kAxesComboSelected) = newSel;
    if (newSel > 0) {
        reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1280)(remapDevice, 2, combos[newSel].axisX);
        reinterpret_cast<void (__thiscall*)(void*, int, uint32_t)>(0x004e1280)(
            remapDevice, 3, combos[GlobalU32(kAxesComboSelected)].axisY);

        bool invX = (GetGameValue_Retail(0x125) != 0.0f);
        reinterpret_cast<void (__thiscall*)(void*, int, bool)>(0x004e12e0)(remapDevice, 2, invX);
        bool invY = (GetGameValue_Retail(0x126) != 0.0f);
        reinterpret_cast<void (__thiscall*)(void*, int, bool)>(0x004e12e0)(remapDevice, 3, invY);
        newSel = GlobalU32(kAxesComboSelected);
    }

    UIScreenManager_SetDynamicText_Retail(0x10, combos[newSel].name);
    return 0;
}

// Retail: 0x004e51c0 | PDB: 0x004e6ae0 (35 B)
void SwitchToNextGenContent(void* userData)
{
    (void)userData;
    SetGameValue_Retail(0x16, 1.0f, true);
    UIScreenManager_PopScreen_Retail();
    UIScreenManager_PushScreen_Retail(0x125c, false);
}

// Retail: 0x004e51f0 | PDB: 0x004e6b10 (131 B)
int menucommand_PcSwitchNextgenContent(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)param;
    (void)textParam;
    if (ctrl != menu_ctrl_engage && ctrl != menu_ctrl_left && ctrl != menu_ctrl_right) {
        return 0;
    }

    if (GetGameValue_Retail(0x16) != 0.0f) {
        SetGameValue_Retail(0x16, 0.0f, true);
        UIScreenManager_PushScreen_Retail(0x125c, false);
        return 0;
    }

    uint8_t*    globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    uint8_t*    textTable  = *reinterpret_cast<uint8_t**>(globalInfo + 0x10);
    int         textID     = *reinterpret_cast<int16_t*>(textTable + 0x23e);
    const char* msg        = PCLOCALS_GetFixedIDLocal_Retail(textID);

    UIScreenManager_PushDialog_Retail(
        0, msg, SwitchToNextGenContent, nullptr,
        reinterpret_cast<void (*)(void*)>(0x004e8d90), nullptr, nullptr, nullptr, nullptr);
    return 0;
}

// Retail: 0x004e5ee0 | PDB: 0x004e77e0 (479 B)
void InitAxesComboList()
{
    uint8_t*          inputSys    = static_cast<uint8_t*>(GlobalPtr(kInputSystemPtr));
    void*             remapDevice = *reinterpret_cast<void**>(inputSys + 0x08);
    GamepadAxesCombo* combos      = reinterpret_cast<GamepadAxesCombo*>(kAxesComboList);

    for (int i = 0; i < 64; ++i) {
        std::memset(combos[i].name, 0, sizeof(combos[i].name));
    }

    GlobalU32(kAxesComboCount) = 0;
    combos[0].axisX            = 0;
    combos[0].axisY            = 0;

    uint8_t*    globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    uint8_t*    textTable  = *reinterpret_cast<uint8_t**>(globalInfo + 0x10);
    int         noneTextId = *reinterpret_cast<int16_t*>(textTable + 0x16e);
    const char* noneText   = PCLOCALS_GetFixedIDLocal_Retail(noneTextId);

    std::strncpy(combos[GlobalU32(kAxesComboCount)].name, noneText, 64);
    ++GlobalU32(kAxesComboCount);

    for (uint32_t axisA = 10; axisA < 16; ++axisA) {
        void**   vtbl  = *reinterpret_cast<void***>(remapDevice);
        uint8_t* infoA = reinterpret_cast<uint8_t* (__thiscall*)(void*, uint32_t)>(vtbl[0x1c / 4])(remapDevice, axisA);
        if (infoA == nullptr || *reinterpret_cast<uint32_t*>(infoA + 0x04) == 1) {
            continue;
        }

        for (uint32_t axisB = 10; axisB < 16; ++axisB) {
            vtbl           = *reinterpret_cast<void***>(remapDevice);
            uint8_t* infoB = reinterpret_cast<uint8_t* (__thiscall*)(void*, uint32_t)>(vtbl[0x1c / 4])(remapDevice, axisB);
            uint32_t count = GlobalU32(kAxesComboCount);
            if (count >= 64) {
                return;
            }
            if (axisB == axisA || infoB == nullptr || *reinterpret_cast<uint32_t*>(infoB + 0x04) == 1) {
                continue;
            }

            combos[count].axisX = axisA;
            combos[count].axisY = axisB;
            char* dst           = combos[count].name;

            uint32_t lenA = *reinterpret_cast<uint32_t*>(infoA + 0x04);
            if (lenA - 1 < 64) {
                std::strcpy(dst, *reinterpret_cast<const char**>(infoA + 0x0c));
            }
            if (std::strlen(dst) + 3 < 64) {
                std::strcat(dst, " & ");
            }
            uint32_t lenB = *reinterpret_cast<uint32_t*>(infoB + 0x04);
            if (std::strlen(dst) + lenB - 1 < 64) {
                std::strcat(dst, *reinterpret_cast<const char**>(infoB + 0x0c));
            }
            GlobalU32(kAxesComboCount) = count + 1;
        }
    }

    SetCurrentAxesCombo();
}

// Retail: 0x004e60c0 (PC patch, 441 B)
void InitGamepadList()
{
    char* guidStr               = GlobalStr(kCurrentGamepadGuidStr);
    GlobalU32(kGamepadSelected) = 0;

    if (std::strcmp(guidStr, "Disabled") == 0 || reinterpret_cast<uint32_t (*)()>(0x0040f910)() == 0) {
        reinterpret_cast<void (*)(int, void*)>(0x00412500)(0, nullptr);
        uint8_t*    globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        uint8_t*    textTable  = *reinterpret_cast<uint8_t**>(globalInfo + 0x10);
        int         noneTextId = *reinterpret_cast<int16_t*>(textTable + 0x16e);
        const char* noneText   = PCLOCALS_GetFixedIDLocal_Retail(noneTextId);
        UIScreenManager_SetDynamicText_Retail(0x11, noneText);
        return;
    }

    GlobalU32(kGamepadSelected) = 1;
    reinterpret_cast<void (*)(int, void*)>(0x00412500)(1, nullptr);

    uint32_t devCount = reinterpret_cast<uint32_t (*)()>(0x0040f910)();
    for (uint32_t i = 0; i < devCount; ++i) {
        uint8_t* dev = reinterpret_cast<uint8_t* (*)(uint32_t)>(0x0040f920)(i);
        char     formatted[128];
        FormatGuidString(formatted, dev + 0x04);
        if (std::strncmp(guidStr, formatted, 128) == 0) {
            reinterpret_cast<void (*)(int, void*)>(0x00412500)(1, dev + 0x04);
            GlobalU32(kGamepadSelected) = i + 1;
            break;
        }
        devCount = reinterpret_cast<uint32_t (*)()>(0x0040f910)();
    }

    std::memset(guidStr, 0, 128);
    const uint8_t* activeGuid = reinterpret_cast<const uint8_t* (*)()>(0x0040f7f0)();
    if (activeGuid != nullptr) {
        activeGuid = reinterpret_cast<const uint8_t* (*)()>(0x0040f7f0)();
        FormatGuidString(guidStr, activeGuid);
        uint8_t* dev      = reinterpret_cast<uint8_t* (*)(uint32_t)>(0x0040f920)(GlobalU32(kGamepadSelected) - 1);
        uint8_t* nameObj  = *reinterpret_cast<uint8_t**>(dev);
        const char* label = *reinterpret_cast<const char**>(nameObj + 0x0c);
        UIScreenManager_SetDynamicText_Retail(0x11, label);
    } else {
        UIScreenManager_SetDynamicText_Retail(0x11, "");
    }
}

// Retail: 0x004e6280 (PC patch, 297 B)
int menucommand_PcCycleGamepad(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    (void)menu;
    (void)menuItem;
    (void)param;
    (void)textParam;

    uint32_t newSel = GlobalU32(kGamepadSelected);
    if (ctrl == menu_ctrl_left) {
        if (newSel == 0) {
            newSel = reinterpret_cast<uint32_t (*)()>(0x0040f910)();
        } else {
            --newSel;
        }
    } else if (ctrl == menu_ctrl_right || ctrl == menu_ctrl_engage) {
        uint32_t devCount = reinterpret_cast<uint32_t (*)()>(0x0040f910)();
        if (newSel >= devCount) {
            newSel = 0;
        } else {
            ++newSel;
        }
    } else {
        return 0;
    }

    if (newSel == GlobalU32(kGamepadSelected)) {
        return 0;
    }

    reinterpret_cast<void (*)()>(0x00404880)();
    GlobalU32(kGamepadSelected) = newSel;
    char* guidStr               = GlobalStr(kCurrentGamepadGuidStr);

    if (newSel > 0) {
        uint8_t* dev = reinterpret_cast<uint8_t* (*)(uint32_t)>(0x0040f920)(newSel - 1);
        reinterpret_cast<void (*)(int, void*)>(0x00412500)(1, dev + 0x04);
        std::memset(guidStr, 0, 128);
        const uint8_t* activeGuid = reinterpret_cast<const uint8_t* (*)()>(0x0040f7f0)();
        if (activeGuid != nullptr) {
            activeGuid = reinterpret_cast<const uint8_t* (*)()>(0x0040f7f0)();
            FormatGuidString(guidStr, activeGuid);
            uint8_t*    nameObj = *reinterpret_cast<uint8_t**>(dev);
            const char* label   = *reinterpret_cast<const char**>(nameObj + 0x0c);
            UIScreenManager_SetDynamicText_Retail(0x11, label);
        } else {
            UIScreenManager_SetDynamicText_Retail(0x11, "");
        }
    } else {
        reinterpret_cast<void (*)(int, void*)>(0x00412500)(0, nullptr);
        std::memset(guidStr, 0, 128);
        std::sprintf(guidStr, "Disabled");
        uint8_t*    globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        uint8_t*    textTable  = *reinterpret_cast<uint8_t**>(globalInfo + 0x10);
        int         noneTextId = *reinterpret_cast<int16_t*>(textTable + 0x16e);
        const char* noneText   = PCLOCALS_GetFixedIDLocal_Retail(noneTextId);
        UIScreenManager_SetDynamicText_Retail(0x11, noneText);
    }

    reinterpret_cast<void (*)()>(0x004048a0)();
    InitAxesComboList();
    return 0;
}

// ============================================================================
// Menu Process Callbacks
// ============================================================================

// Retail: 0x004e5280 | PDB: 0x004e6ba0 (54 B)
int QuitToMansionProcess(int param)
{
    (void)param;
    if (GlobalF32(kGtFadeAmount) == 100.0f) {
        void* playerInst = GlobalPtr(kGtPlayerInstance);
        reinterpret_cast<void (*)(void*, int, const char*)>(0x00455180)(playerInst, 0x00040011, "hub1");
        return 1;
    }
    return 0;
}

// Retail: 0x004e52c0 | PDB: 0x004e6be0 (40 B)
int WaitQuitGameProcess(int param)
{
    (void)param;
    if (GlobalF32(kGtFadeAmount) == 100.0f) {
        reinterpret_cast<void (*)(int)>(0x004514e0)(2);
        return 1;
    }
    return 0;
}

// Retail: 0x004e52f0 | PDB: 0x004e6c10 (144 B)
int WaitCloseScreenThenPushScreen(int param)
{
    if (UIScreenManager_IsScreenActive_Retail() && UIScreenManager_IsTopScreenClosing_Retail()) {
        if (!UIScreenManager_CanPopTopScreen_Retail()) {
            return 0;
        }
        UIScreenManager_PopScreen_Retail();
    }

    bool unlockedSomething = false;
    if (static_cast<int16_t>(param) == 0x10) {
        uint8_t flag = 0;
        SetCompletedGameValues_Retail();
        reinterpret_cast<void (*)(int)>(0x0046ad40)(1);
        uint8_t* globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        void*    unlocksMgr = *reinterpret_cast<void**>(globalInfo + 0x4c);
        if (unlocksMgr != nullptr) {
            unlockedSomething = reinterpret_cast<bool (__thiscall*)(void*, uint8_t*)>(0x0046e800)(unlocksMgr, &flag);
        } else {
            unlockedSomething = false;
        }
        UIScreenManager_PopScreenByID_Retail(0x15);
    }

    UIScreenManager_PushScreen_Retail(param, false);
    if (unlockedSomething) {
        UIScreenManager_PushScreen_Retail(0x0d, false);
    }
    return 1;
}

// Retail: 0x004e5380 | PDB: 0x004e6ca0 (27 B)
int WaitCloseScreenRefreshSaveGames(int param)
{
    (void)param;
    if (UIScreenManager_IsScreenActive_Retail() && UIScreenManager_IsTopScreenClosing_Retail()) {
        return 0;
    }
    return 1;
}

// Retail: 0x004e53a0 | PDB: 0x004e6cc0 (104 B)
int WaitPlayCinematicProcess(int param)
{
    GlobalI32(kGtCineParam) = param;
    std::strcpy(GlobalStr(kGtCineNameTarget), GlobalStr(kCineNameBuf));

    GlobalI32(kGtCurrentGameMode) = 9;
    void* pendingObj              = GlobalPtr(kGtPendingObject);
    if (pendingObj != nullptr) {
        if (GlobalU8(kResolveMgrInitFlag) == 0) {
            reinterpret_cast<void (*)()>(0x005d9a00)();
        }
        void*  resolveMgr = GlobalPtr(kResolveMgrPtr);
        void** vtbl       = *reinterpret_cast<void***>(resolveMgr);
        reinterpret_cast<void (__thiscall*)(void*, void*)>(vtbl[0x38 / 4])(resolveMgr, GlobalPtr(kGtPendingObject));
        GlobalPtr(kGtPendingObject) = nullptr;
    }
    UIScreenManager_CloseAllScreens_Retail();
    return 1;
}

// Retail: 0x004e5410 | PDB: 0x004e6d30 (21 B)
int UpdateDisplayProcess(int param)
{
    (void)param;
    UIScreenManager_PushScreen_Retail(0x125c, false);
    return 1;
}

// Retail: 0x004e63b0 | PDB: 0x004e79c0 (296 B)
int WaitCloseScreenSwitchCostume(int param)
{
    (void)param;
    if (GlobalI32(kGtCurrentGameMode) == 6) {
        return 1;
    }

    if (UIScreenManager_IsScreenActive_Retail() && UIScreenManager_IsTopScreenClosing_Retail()) {
        GlobalI32(kSwitchCostumeState) = 0;
        return 0;
    }

    switch (GlobalI32(kSwitchCostumeState)) {
    case 0: {
        uint8_t* playerInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstance));
        uint8_t* obj        = *reinterpret_cast<uint8_t**>(playerInst + 0x94);
        uint32_t curObjId   = *reinterpret_cast<uint32_t*>(obj + 0x08);
        if (curObjId == GlobalU32(kGtPendingCostumeId)) {
            return 1;
        }
        reinterpret_cast<void (*)()>(0x005c95f0)();
        reinterpret_cast<void (*)(int, int, int)>(0x00450040)(9, 100, 10);
        GlobalI32(kSwitchCostumeState) = 1;
        return 0;
    }
    case 1:
        if (GlobalF32(kGtFadeAmount) == 100.0f) {
            GlobalI32(kSwitchCostumeState) = 2;
        }
        return 0;
    case 2: {
        GlobalU32(kGtActiveCostumeId) = GlobalU32(kGtPendingCostumeId);
        reinterpret_cast<void (*)()>(0x005a3cf0)();
        reinterpret_cast<void (*)(int, int, int)>(0x00450040)(9, 0, 10);
        GlobalI32(kSwitchCostumeState) = 3;
        uint8_t* globalInfo            = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        if (globalInfo != nullptr) {
            uint16_t eventIdx = *reinterpret_cast<uint16_t*>(globalInfo + 0x50);
            if (eventIdx != 0) {
                uint32_t* counts = static_cast<uint32_t*>(GlobalPtr(kGlobalEventCountsPtr));
                ++counts[eventIdx];
            }
        }
        return 0;
    }
    case 3:
        if (GlobalF32(kGtFadeAmount) == 0.0f) {
            reinterpret_cast<void (*)()>(0x005c9600)();
            GlobalI32(kSwitchCostumeState) = 0;
            return 1;
        }
        return 0;
    default:
        return 0;
    }
}

// Retail: 0x004e64e0 | PDB: 0x004e7af0 (32 B)
int WaitCloseScreenDumpObjects(int param)
{
    (void)param;
    if (UIScreenManager_IsScreenActive_Retail() && UIScreenManager_IsTopScreenClosing_Retail()) {
        return 0;
    }
    DumpUnusedFrontEndObjects();
    return 1;
}

// ============================================================================
// Menu Boolean Predicates
// ============================================================================

// Retail: 0x004e5430 | PDB: 0x004e6d50 (12 B)
bool AreDebugMenusEnabled(int param)
{
    (void)param;
    return ((GlobalU32(kGtDebugFlags) >> 18) & 1u) != 0;
}

// Retail: 0x004e5440 | PDB: 0x004e6d60 (46 B)
bool IsMenuOpen(int param)
{
    void*   scrMgr = GlobalPtr(kScreenManagerPtr);
    void**  vtbl   = *reinterpret_cast<void***>(scrMgr);
    UIMenu* menu   = reinterpret_cast<UIMenu* (__thiscall*)(void*, int)>(vtbl[0x10 / 4])(scrMgr, param);
    if (menu == nullptr) {
        return false;
    }
    return menu->IsOpen();
}

// Retail: 0x004e5470 | PDB: 0x004e6d90 (180 B)
bool CanSaveGame(int param)
{
    (void)param;
    bool blockingCine = IsAnyBlockingCineHelper();

    uint8_t* globalSave     = static_cast<uint8_t*>(GlobalPtr(kGlobalSavePtr));
    bool     hasTimeTrial   = false;
    if (*reinterpret_cast<int16_t*>(globalSave + 0x0e) != 0) {
        hasTimeTrial = (GetGameValue_Retail(0x4b) > 0.0f);
    }

    bool onSaveScreen = UIScreenManager_HasScreen_Retail(8) || UIScreenManager_HasScreen_Retail(0x0f);

    if ((GlobalU8(kGtGameFlags2) & 0x04u) != 0) {
        return false;
    }
    if (blockingCine) {
        return false;
    }
    if (SAVE_GetCurrentChapter_Retail() <= 0) {
        return false;
    }
    if (hasTimeTrial && !onSaveScreen) {
        return false;
    }
    return true;
}

// Retail: 0x004e5530 | PDB: 0x004e6e50 (6 B)
bool IsChronicleCinePlaying(int param)
{
    (void)param;
    return GlobalU8(kGtIsChronicleCine) != 0;
}

// Retail: 0x004e5540 | PDB: 0x004e6e60 (58 B)
bool IsSkippableCinePlaying(int param)
{
    (void)param;
    if (GlobalU8(kGtIsChronicleCine) != 0) {
        return false;
    }
    if ((GlobalU32(kGtGameFlags) & 0x00800000u) == 0) {
        return false;
    }
    void* activeCine = GlobalPtr(kGtActiveCine);
    if (activeCine != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(activeCine);
        if (reinterpret_cast<bool (__thiscall*)(void*)>(vtbl[0x2c / 4])(activeCine)) {
            return true;
        }
    }
    return CDCCine_IsPlaying_Retail();
}

// Retail: 0x004e5580 | PDB: 0x004e6ea0 (46 B)
bool IsAnyBlockingCinePlaying(int param)
{
    (void)param;
    return IsAnyBlockingCineHelper();
}

// Retail: 0x004e55b0 | PDB: 0x004e6ed0 (26 B)
bool IsMissionLessEqual1(int param)
{
    (void)param;
    return static_cast<int>(GetGameValue_Retail(0x23)) <= 1;
}

// Retail: 0x004e55d0 | PDB: 0x004e6ef0 (21 B)
bool IsMissionGreaterThan(int param)
{
    uint8_t* globalSave = static_cast<uint8_t*>(GlobalPtr(kGlobalSavePtr));
    return static_cast<int>(*reinterpret_cast<int16_t*>(globalSave + 0x0c)) > param;
}

// Retail: 0x004e55f0 | PDB: 0x004e6f10 (6 B)
bool IsE3Build(int param)
{
    (void)param;
    return GlobalU8(kGtIsE3Build) != 0;
}

// Retail: 0x004e5600 | PDB: 0x004e6f20 (10 B)
bool IsDemoBuild(int param)
{
    return param != 0;
}

// Retail: 0x004e5610 | PDB: 0x004e6f30 (15 B)
bool IsFrontEnd(int param)
{
    (void)param;
    return GlobalI32(kGtCurrentGameMode) == 6;
}

// Retail: 0x004e5620 | PDB: 0x004e6f40 (124 B)
bool IsMansionLevel(int param)
{
    const char* areaName = GlobalStr(kGtBaseAreaName);
    if (GetGameValue_Retail(0x23) != 0.0f && std::strcmp(areaName, "mansion99") == 0) {
        return false;
    }
    const char* match = std::strstr(areaName, "mansion");
    if (param == 0) {
        return match != nullptr;
    }
    if (match != nullptr && std::strstr(areaName, "mansion99") == nullptr) {
        return true;
    }
    return false;
}

// Retail: 0x004e56a0 | PDB: 0x004e6fc0 (51 B)
bool IsMansionRestricted(int param)
{
    (void)param;
    if (GlobalI32(kGtCurrentGameMode) == 6) {
        uint8_t* globalSave = static_cast<uint8_t*>(GlobalPtr(kGlobalSavePtr));
        return ((~static_cast<int>(*reinterpret_cast<int8_t*>(globalSave)) >> 2) & 1) != 0;
    }
    return std::strstr(GlobalStr(kGtBaseAreaName), "mansion99") != nullptr;
}

// Retail: 0x004e56e0 | PDB: 0x004e7000 (14 B)
bool IsSavingGame(int param)
{
    (void)param;
    return GlobalU8(kGtIsSavingGame) != 0;
}

// Retail: 0x004e56f0 | PDB: 0x004e7010 (47 B)
bool IsChapterPlayed(int param)
{
    int chapter = param;
    if (chapter < 0) {
        chapter = SAVE_GetCurrentChapter_Retail();
    }
    if (chapter >= 0x12) {
        return false;
    }
    uint8_t* globalSave = static_cast<uint8_t*>(GlobalPtr(kGlobalSavePtr));
    return globalSave[chapter * 24 + 0x543] != 0;
}

// Retail: 0x004e5720 | PDB: 0x004e7040 (28 B)
bool IsPlayerGearSwitchable(int param)
{
    (void)param;
    uint8_t* player = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
    if (player != nullptr && *reinterpret_cast<uint32_t*>(player + 0xd04) == 0) {
        return true;
    }
    return false;
}

// Retail: 0x004e5740 | PDB: 0x004e7060 (49 B)
bool IsPlayerPLSPresent(int param)
{
    (void)param;
    uint8_t* player = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
    if (*reinterpret_cast<void**>(player + 0x428) != nullptr && GetGameValue_Retail(0x40) == 0.0f) {
        return true;
    }
    return false;
}

// Retail: 0x004e5780 | PDB: 0x004e70a0 (20 B)
bool IsPlayerGrapplePresent(int param)
{
    (void)param;
    uint8_t* player = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
    return *reinterpret_cast<void**>(player + 0x3f8) != nullptr;
}

// Retail: 0x004e57a0 | PDB: 0x004e70c0 (20 B)
bool IsPlayerBinocsPresent(int param)
{
    (void)param;
    uint8_t* player = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
    return *reinterpret_cast<void**>(player + 0x430) != nullptr;
}

// Retail: 0x004e57c0 | PDB: 0x004e70e0 (92 B)
bool IsGearGameValueFull(int param)
{
    uint8_t* player = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
    if (player == nullptr || (param != 0x3e && param != 0x3f)) {
        return false;
    }
    int      slot = (param == 0x3e) ? 3 : 0;
    uint8_t* gear = *reinterpret_cast<uint8_t**>(player + 0x400 + slot * 8);
    if (gear == nullptr) {
        return false;
    }
    uint8_t* extra = *reinterpret_cast<uint8_t**>(gear + 0x23c);
    uint8_t* data  = *reinterpret_cast<uint8_t**>(gear + 0x1c0);
    if (extra == nullptr || data == nullptr) {
        return false;
    }
    return *reinterpret_cast<int16_t*>(extra + 0x54) >= *reinterpret_cast<int16_t*>(data + 0x7c);
}

// Retail: 0x004e5820 | PDB: 0x004e7140 (37 B)
bool IsGameValueZero(int param)
{
    return GetGameValue_Retail(param) == 0.0f;
}

// Retail: 0x004e5850 | PDB: 0x004e7170 (35 B)
bool IsGameValueLessThan100(int param)
{
    return GetGameValue_Retail(param) < 100.0f;
}

// Retail: 0x004e5880 | PDB: 0x004e71a0 (25 B)
bool IsFadeGroupZero(int param)
{
    if (param > 0 && param < 0x12) {
        return reinterpret_cast<bool (*)(int)>(0x004eae30)(param);
    }
    return true;
}

// Retail: 0x004e58a0 | PDB: 0x004e71c0 (22 B)
bool IsGameFinished(int param)
{
    (void)param;
    uint8_t mode = GlobalU8(kGtGameMode);
    return (mode == 3 || mode == 12);
}

// Retail: 0x004e58c0 | PDB: 0x004e71e0 (26 B)
bool IsUnlockedByTextID(int param)
{
    uint8_t* globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    if (globalInfo == nullptr) {
        return false;
    }
    void* unlocksMgr = *reinterpret_cast<void**>(globalInfo + 0x4c);
    return reinterpret_cast<bool (__thiscall*)(void*, int)>(0x0046e700)(unlocksMgr, param);
}

// Retail: 0x004e58e0 | PDB: 0x004e7200 (33 B)
bool IsGameTextIDSet(int param)
{
    if (param > 0 && param < 0x0b) {
        return GetGameTextID_Retail(param) != 0;
    }
    return false;
}

// Retail: 0x004e5910 | PDB: 0x004e7230 (56 B)
bool IsGoalCompleted(int param)
{
    if (param < 0 || param >= 16) {
        return false;
    }
    int      chapter     = SAVE_GetCurrentChapter_Retail();
    uint8_t* chapterInfo = reinterpret_cast<uint8_t* (*)(int)>(0x005bedb0)(chapter);
    int16_t  flags       = *reinterpret_cast<int16_t*>(chapterInfo + 0x14);
    return (flags & (1 << param)) != 0;
}

// Retail: 0x004e5950 | PDB: 0x004e7270 (26 B)
bool IsVehicleDirForward(int param)
{
    (void)param;
    if (reinterpret_cast<bool (*)()>(0x005d72d0)() && GlobalPtr(kPlayerPtr) != nullptr) {
        return reinterpret_cast<bool (*)()>(0x005d71e0)();
    }
    return true;
}

// Retail: 0x004e5970 | PDB: 0x004e7290 (81 B)
bool IsVehicleUnit(int param)
{
    (void)param;
    uint8_t* globalSave = static_cast<uint8_t*>(GlobalPtr(kGlobalSavePtr));
    if (globalSave == nullptr) {
        return false;
    }
    int16_t unitType = *reinterpret_cast<int16_t*>(globalSave + 0x64);
    if (unitType == 0x10 || unitType == 0x11) {
        return true;
    }
    uint8_t* playerInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstance));
    if (playerInst == nullptr) {
        return false;
    }
    int      streamId = *reinterpret_cast<int16_t*>(playerInst + 0xb2);
    uint8_t* level    = reinterpret_cast<uint8_t* (*)(int)>(0x005d43c0)(streamId);
    if (level != nullptr && (*reinterpret_cast<uint32_t*>(level + 0x8c) & 0x00100000u) != 0) {
        return true;
    }
    return false;
}

// Retail: 0x004e59d0 | PDB: 0x004e72f0 (9 B)
bool InBinocAnalyzeMode(int param)
{
    (void)param;
    return (GlobalU32(kGtGameFlags) >> 31) != 0;
}

// Retail: 0x004e59e0 | PDB: 0x004e7300 (32 B)
bool XboxPcCanSave(int param)
{
    if (!CanSaveGame(param)) {
        return false;
    }
    void* saveMgr = MSSave_GetInstance_Retail();
    return reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbf70)(saveMgr);
}

// Retail: 0x004e5a00 | PDB: 0x004e7320 (48 B)
bool XboxPcCanLoad(int param)
{
    (void)param;
    if (IsAnyBlockingCineHelper()) {
        return false;
    }
    void* saveMgr = MSSave_GetInstance_Retail();
    return reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbf50)(saveMgr);
}

// Retail: 0x004e5a40 | PDB: 0x004e7330 (12 B)
bool XboxPcAutosaveValid(int param)
{
    (void)param;
    void* saveMgr = MSSave_GetInstance_Retail();
    return reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbef0)(saveMgr);
}

// Retail: 0x004e5a50 | PDB: 0x004e7340 (41 B)
bool XboxPcAutosaveNotCompleted(int param)
{
    (void)param;
    void* saveMgr = MSSave_GetInstance_Retail();
    if (!reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbef0)(saveMgr)) {
        return false;
    }
    saveMgr = MSSave_GetInstance_Retail();
    return !reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbf20)(saveMgr);
}

// Retail: 0x004e5a80 | PDB: 0x004e7370 (41 B)
bool XboxPcAutosaveCompleted(int param)
{
    (void)param;
    void* saveMgr = MSSave_GetInstance_Retail();
    if (!reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbef0)(saveMgr)) {
        return false;
    }
    saveMgr = MSSave_GetInstance_Retail();
    return reinterpret_cast<bool (__thiscall*)(void*)>(0x005bbf20)(saveMgr);
}

// Retail: 0x004e5ab0 | PDB: 0x004e73a0 (127 B)
bool XboxPcIsTimeTrial(int param)
{
    if (IsMansionLevel(param)) {
        return false;
    }
    if (IsMansionRestricted(0)) {
        return false;
    }
    return IsChapterPlayed(param);
}

// Retail: 0x004e5b30 | PDB: 0x004e7420 (127 B)
bool XboxPcNormalPlay(int param)
{
    if (IsMansionLevel(param)) {
        return false;
    }
    if (IsMansionRestricted(0)) {
        return false;
    }
    return !IsChapterPlayed(param);
}

// Retail: 0x004e5bb0 | PDB: 0x004e74a0 (256 B)
bool PcIsValidDisplaySetting(int param)
{
    uint8_t cfg[0x40];
    std::memcpy(cfg, reinterpret_cast<const void*>(kCurrentDisplayConfig), sizeof(cfg));

    switch (param) {
    case 0:
        cfg[0x28] = 1;
        cfg[0x29] = 1;
        break;
    case 1:
        cfg[0x0b] = 1;
        break;
    case 2:
        if (cfg[0x0b] == 0) {
            return false;
        }
        cfg[0x0c] = 1;
        break;
    case 3:
        cfg[0x0a] = 1;
        break;
    case 4:
        cfg[0x0e] = 1;
        break;
    case 5:
        cfg[0x2a] = 1;
        break;
    case 6:
        cfg[0x2b] = 1;
        break;
    default:
        break;
    }

    void* devMgr = GlobalPtr(kPcDeviceManagerPtr);
    return reinterpret_cast<bool (__thiscall*)(void*, const uint8_t*)>(0x00ec5e60)(devMgr, cfg);
}

// Retail: 0x004e5cc0 | PDB: 0x004e75a0 (27 B)
bool PcHasRumble(int param)
{
    (void)param;
    void*  dev  = reinterpret_cast<void* (*)(int)>(0x0040f800)(0);
    void** vtbl = *reinterpret_cast<void***>(dev);
    return reinterpret_cast<int (__thiscall*)(void*)>(vtbl[0x24 / 4])(dev) > 0;
}

// Retail: 0x004e6500 | PDB: 0x004e7b10 (43 B)
bool CanLoadGame(int param)
{
    (void)param;
    return !IsAnyBlockingCineHelper();
}

// Retail: 0x004e6530 | PDB: 0x004e7b40 (85 B)
bool IsSaveRewards(int param)
{
    const char* areaName = GlobalStr(kGtBaseAreaName);
    if (GetGameValue_Retail(0x23) != 0.0f && std::strcmp(areaName, "mansion99") == 0) {
        return SAVE_WasChapterCompleted(param);
    }
    if (std::strstr(areaName, "mansion") != nullptr) {
        return true;
    }
    return SAVE_WasChapterCompleted(param);
}

// Retail: 0x004e6590 | PDB: 0x004e75c0 (Retail expanded to 144 B)
bool PcGamepadAxesEnabled(int param)
{
    (void)param;
    if (GlobalU32(kGamepadSelected) == 0) {
        uint8_t*    globalInfo = static_cast<uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        uint8_t*    textTable  = *reinterpret_cast<uint8_t**>(globalInfo + 0x10);
        int         noneTextId = *reinterpret_cast<int16_t*>(textTable + 0x16e);
        const char* noneText   = PCLOCALS_GetFixedIDLocal_Retail(noneTextId);
        UIScreenManager_SetDynamicText_Retail(0x11, noneText);
    } else if (reinterpret_cast<const uint8_t* (*)()>(0x0040f7f0)() != nullptr) {
        uint8_t*    dev     = reinterpret_cast<uint8_t* (*)(uint32_t)>(0x0040f920)(GlobalU32(kGamepadSelected) - 1);
        uint8_t*    nameObj = *reinterpret_cast<uint8_t**>(dev);
        const char* label   = *reinterpret_cast<const char**>(nameObj + 0x0c);
        UIScreenManager_SetDynamicText_Retail(0x11, label);
    } else {
        UIScreenManager_SetDynamicText_Retail(0x11, "");
    }
    return GlobalU32(kAxesComboCount) > 1;
}

// ============================================================================
// ICF Constant-Return Predicates
// ============================================================================

// Retail: ICF 0x0042ef30 | PDB: 0x00450380 (3 B)
bool IsPlatformXbox(int param)           { (void)param; return false; }
bool IsPlatformPS2(int param)            { (void)param; return false; }
bool IsNotNorthAmericanSKU(int param)    { (void)param; return false; }
bool IsMansionSaveSlotEnabled(int param) { (void)param; return false; }
bool IsSaveGameSlotCompleted(int param)  { (void)param; return false; }
bool IsSaveGameSlotFilled(int param)     { (void)param; return false; }
bool IsSaveGameSlotEmpty(int param)      { (void)param; return false; }
bool IsSaveGameCorrupt(int param)        { (void)param; return false; }
bool IsNewSavePossible(int param)        { (void)param; return false; }
bool IsSignedIntoXboxLive(int param)     { (void)param; return false; }
bool FriendIsOnline(int param)           { (void)param; return false; }
bool FriendHasVoiceMessage(int param)    { (void)param; return false; }
bool FriendIsInvited(int param)          { (void)param; return false; }
bool MenuGameInvite(int param)           { (void)param; return false; }
bool MenuFriendRequest(int param)        { (void)param; return false; }
bool IngameGameInvite(int param)         { (void)param; return false; }
bool IngameFriendRequest(int param)      { (void)param; return false; }

// Retail: ICF 0x0040fb80 | PDB: 0x0061c550 (3 B)
bool IsControllerPresent(int param)      { (void)param; return true; }
bool IsPlatformPC(int param)             { (void)param; return true; }
bool IsNotEuropeanSKU(int param)         { (void)param; return true; }
bool CanLoadGameSlot(int param)          { (void)param; return true; }
