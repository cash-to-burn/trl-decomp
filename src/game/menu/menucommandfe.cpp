#include "game/menu/menucommandfe.h"

#include "game/menu/menu.h"

#include <cstdint>
#include <cstring>

namespace {

using RetailMenuCommandFn = int(__cdecl*)(UIMenu*, UIMenuItem*, int, char*, int);

// Retail globals
constexpr uintptr_t kGlobalGameDBAddr       = 0x010c0998; // GameDB*
constexpr uintptr_t kGlobalMainMenuAddr     = 0x010e52b0; // menu_t*
constexpr uintptr_t kGlobalMainMenuSfxAddr  = 0x010e52b4; // void* (sound handle)
constexpr uintptr_t kGlobalGameFlagsAddr    = 0x010e5374; // uint32_t (bit 24 = 0x01000000)
constexpr uintptr_t kGlobalBaseAreaNameAddr = 0x010e537c; // char[]
constexpr uintptr_t kGlobalLoadingFlagAddr  = 0x010e57c3; // uint8_t
constexpr uintptr_t kGlobalForceFlagAddr    = 0x010e57dc; // uint8_t
constexpr uintptr_t kGlobalTitleIndexAddr   = 0x0111308c; // int32_t
constexpr uintptr_t kGlobalSaveBufferAddr   = 0x0113f794; // GlobalSave*
constexpr uintptr_t kGlobalSoundInitAddr    = 0x01159cf4; // uint8_t
constexpr uintptr_t kGlobalSoundMgrAddr     = 0x01159cfc; // void*

// Retail functions
float Retail_GAMEVALUE_GetValue(int id)
{
    using Fn = float(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004525b0)(id);
}

void Retail_GAMEVALUE_SetValue(int id, float value, int notify)
{
    using Fn = void(__cdecl*)(int, float, int);
    reinterpret_cast<Fn>(0x00452570)(id, value, notify);
}

void Retail_GAMEVALUE_Reset()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00452620)();
}

void Retail_GAMEVALUE_PostReset()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00452650)();
}

void Retail_GAMEVALUE_InitForLevel(int levelIdx)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x00452940)(levelIdx);
}

RetailMenuCommandFn Retail_LookupMenuCommand(int commandId)
{
    using Fn = RetailMenuCommandFn(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e5ce0)(commandId);
}

void Retail_UIMenu_OnClose(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3f70)(menu);
}

void Retail_UIMenu_OnDeactivate(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f43e0)(menu);
}

void Retail_UIScreen_ClearAll()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004f7b90)();
}

void Retail_UIScreen_Push(int screenId, int param)
{
    using Fn = void(__cdecl*)(int, int);
    reinterpret_cast<Fn>(0x004f79d0)(screenId, param);
}

void* Retail_MSSavePtr()
{
    using Fn = void*(__cdecl*)();
    return reinterpret_cast<Fn>(0x005bb5c0)();
}

void Retail_MSSave_LoadMostRecent(void* saveMgr)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x005bc3c0)(saveMgr);
}

void Retail_MSSave_OpenLoadMenu(void* saveMgr)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x005bbe60)(saveMgr);
}

void Retail_MSSave_NewGameConfirm(void* saveMgr, UIMenu* menu, UIMenuItem* item, int param, char* textParam, int ctrl)
{
    using Fn = void(__thiscall*)(void*, UIMenu*, UIMenuItem*, int, char*, int);
    reinterpret_cast<Fn>(0x005bcb70)(saveMgr, menu, item, param, textParam, ctrl);
}

void Retail_SAVE_ResetProgress(int flags)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x005bd9b0)(flags);
}

bool Retail_SAVE_IsLevelReplay(int levelIdx)
{
    using Fn = bool(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x005be850)(levelIdx);
}

void Retail_SAVE_SetLevelState(int levelIdx, int flag)
{
    using Fn = void(__cdecl*)(int, int);
    reinterpret_cast<Fn>(0x005becf0)(levelIdx, flag);
}

void Retail_SAVE_PrepareMansionLoad()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005bf400)();
}

void Retail_SetCurrentLevel(int levelIdx, int flags)
{
    using Fn = void(__cdecl*)(int, int);
    reinterpret_cast<Fn>(0x00420e60)(levelIdx, flags);
}

void Retail_SetMansionLevel(int levelIdx)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x00420bf0)(levelIdx);
}

void Retail_InitMansionState()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004208d0)();
}

void Retail_GAMELOOP_RequestLevelChange(int flag)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x0044fdf0)(flag);
}

void Retail_SoundMgr_Init()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005d9a00)();
}

void Retail_StopMainMenuSound()
{
    void* handle = *reinterpret_cast<void**>(kGlobalMainMenuSfxAddr);
    if (handle != nullptr) {
        if (*reinterpret_cast<uint8_t*>(kGlobalSoundInitAddr) == 0) {
            Retail_SoundMgr_Init();
        }
        void* mgr = *reinterpret_cast<void**>(kGlobalSoundMgrAddr);
        void** vtable = *reinterpret_cast<void***>(mgr);
        using StopFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<StopFn>(vtable[0x38 / 4])(mgr, handle);
        *reinterpret_cast<void**>(kGlobalMainMenuSfxAddr) = nullptr;
    }
}

void* Retail_STREAM_GetStreamUnitWithName(const char* name)
{
    using Fn = void*(__cdecl*)(const char*);
    return reinterpret_cast<Fn>(0x005d4440)(name);
}

void Retail_StreamUnit_TriggerTitleLara(void* unit, const char* name, int param)
{
    using Fn = void(__cdecl*)(void*, const char*, int);
    reinterpret_cast<Fn>(0x00462aa0)(unit, name, param);
}

int Retail_stricmp(const char* a, const char* b)
{
    using Fn = int(__cdecl*)(const char*, const char*);
    return reinterpret_cast<Fn>(0x00ef442e)(a, b);
}

} // namespace

// Retail: 0x004e7680 | PDB: 0x004e8c00
int menucommand_FEStartGame(UIMenu* menu, UIMenuItem* menuItem, int /*param*/, char* /*textParam*/, int ctrl)
{
    if (ctrl != 8 && ctrl != 5) {
        return 0;
    }

    if (Retail_GAMEVALUE_GetValue(0xf7) == 0.0f) {
        RetailMenuCommandFn fn = Retail_LookupMenuCommand(0x1b);
        return fn(menu, menuItem, 0x3ec, nullptr, ctrl);
    }

    *reinterpret_cast<uint8_t*>(kGlobalLoadingFlagAddr) = 1;
    if (menu != nullptr) {
        Retail_UIMenu_OnClose(menu);
        Retail_UIMenu_OnDeactivate(menu);
    }
    Retail_MSSave_LoadMostRecent(Retail_MSSavePtr());
    return ctrl;
}

// Retail: 0x004e7700 | PDB: 0x004e8c80
int menucommand_FENewGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    Retail_GAMEVALUE_Reset();
    float savedDifficulty = Retail_GAMEVALUE_GetValue(0x22);
    Retail_SAVE_ResetProgress(1);
    Retail_GAMEVALUE_SetValue(0x22, savedDifficulty, 1);
    Retail_GAMEVALUE_PostReset();

    char* passText = textParam;
    if (textParam != nullptr && std::strcmp(textParam, "saveoptions") == 0) {
        Retail_GAMEVALUE_Reset();
        passText = nullptr;
    }

    if (param != 0) {
        if (menu != nullptr) {
            Retail_UIMenu_OnClose(menu);
        }
        Retail_UIScreen_ClearAll();
        menu_finish_pop(*reinterpret_cast<menu_t**>(kGlobalMainMenuAddr));
    } else {
        Retail_UIScreen_ClearAll();
        menu_finish_pop(*reinterpret_cast<menu_t**>(kGlobalMainMenuAddr));
    }

    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
    if (param >= *reinterpret_cast<int32_t*>(gameDB + 0x1c)) {
        return 0;
    }

    int levelOffset = param * 0x68;
    uint8_t* levelInfo = *reinterpret_cast<uint8_t**>(gameDB + 0x20) + levelOffset;
    if (levelInfo == nullptr) {
        return 0;
    }

    std::strcpy(reinterpret_cast<char*>(kGlobalBaseAreaNameAddr),
                reinterpret_cast<const char*>(levelInfo + 0x20));

    Retail_StopMainMenuSound();
    gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);

    *reinterpret_cast<uint8_t*>(kGlobalLoadingFlagAddr) = 0;

    uint8_t* saveBuf = *reinterpret_cast<uint8_t**>(kGlobalSaveBufferAddr);
    const uint32_t* srcVec = reinterpret_cast<const uint32_t*>(
        *reinterpret_cast<uint8_t**>(gameDB + 0x20) + levelOffset + 0x5c);
    uint32_t* dstVec = reinterpret_cast<uint32_t*>(saveBuf + 0x510);
    dstVec[0] = srcVec[0];
    dstVec[1] = srcVec[1];
    dstVec[2] = srcVec[2];

    Retail_SetCurrentLevel(param, 0);
    *reinterpret_cast<uint32_t*>(kGlobalGameFlagsAddr) |= 0x01000000u;
    Retail_GAMELOOP_RequestLevelChange(1);
    Retail_GAMEVALUE_SetValue(0x49, 0.0f, 1);
    Retail_GAMEVALUE_SetValue(0x4a, static_cast<float>(*reinterpret_cast<int32_t*>(levelInfo + 0x48)), 1);

    RetailMenuCommandFn fn = Retail_LookupMenuCommand(0x11);
    if (fn != nullptr) {
        return fn(param != 0 ? nullptr : menu, menuItem, param, passText, 5);
    }
    return 5;
}

// Retail: 0x004e78c0 | PDB: 0x004e8e40
int menucommand_FELoadGame(UIMenu* menu, UIMenuItem* /*menuItem*/, int /*param*/, char* /*textParam*/, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    if (menu != nullptr) {
        Retail_UIMenu_OnClose(menu);
        Retail_UIMenu_OnDeactivate(menu);
    }
    *reinterpret_cast<uint8_t*>(kGlobalLoadingFlagAddr) = 1;
    Retail_MSSave_OpenLoadMenu(Retail_MSSavePtr());
    return 1;
}

// Retail: 0x004e7900 | PDB: 0x004e8e80
int menucommand_FELoadLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
    uint8_t* levelInfo = nullptr;
    if (param < *reinterpret_cast<int32_t*>(gameDB + 0x1c)) {
        levelInfo = *reinterpret_cast<uint8_t**>(gameDB + 0x20) + param * 0x68;
    }

    if (levelInfo == nullptr && (textParam == nullptr || textParam[0] == '\0')) {
        return 0;
    }

    if (textParam != nullptr && textParam[0] != '\0' && Retail_stricmp(textParam, "debug") != 0) {
        std::strcpy(reinterpret_cast<char*>(kGlobalBaseAreaNameAddr), textParam);
    } else {
        if (textParam != nullptr && Retail_stricmp(textParam, "debug") == 0) {
            Retail_SAVE_ResetProgress(1);
        }

        std::strcpy(reinterpret_cast<char*>(kGlobalBaseAreaNameAddr),
                    reinterpret_cast<const char*>(levelInfo + 0x20));

        bool isReplay = Retail_SAVE_IsLevelReplay(param);
        if (isReplay) {
            uint8_t* saveBuf = *reinterpret_cast<uint8_t**>(kGlobalSaveBufferAddr);
            *reinterpret_cast<int16_t*>(saveBuf + 0x0e) = static_cast<int16_t>(param);
            *reinterpret_cast<uint32_t*>(saveBuf + 0x3c) = 0;
            *reinterpret_cast<uint8_t*>(saveBuf + 0x28) = 0;
            Retail_GAMEVALUE_SetValue(0x26, static_cast<float>(param), 1);
            Retail_SAVE_SetLevelState(param, 1);
            Retail_GAMEVALUE_InitForLevel(param);
        }

        if (levelInfo != nullptr) {
            uint8_t* saveBuf = *reinterpret_cast<uint8_t**>(kGlobalSaveBufferAddr);
            const uint32_t* srcVec = reinterpret_cast<const uint32_t*>(levelInfo + 0x5c);
            uint32_t* dstVec = reinterpret_cast<uint32_t*>(saveBuf + (isReplay ? 0x51c : 0x510));
            dstVec[0] = srcVec[0];
            dstVec[1] = srcVec[1];
            dstVec[2] = srcVec[2];
        }

        Retail_SetCurrentLevel(param, 0);
    }

    Retail_UIScreen_ClearAll();
    menu_finish_pop(*reinterpret_cast<menu_t**>(kGlobalMainMenuAddr));
    Retail_StopMainMenuSound();

    if (*reinterpret_cast<uint8_t*>(kGlobalForceFlagAddr) != 0 || (param == 1 && textParam == nullptr)) {
        *reinterpret_cast<uint32_t*>(kGlobalGameFlagsAddr) |= 0x01000000u;
    } else {
        *reinterpret_cast<uint32_t*>(kGlobalGameFlagsAddr) &= ~0x01000000u;
    }

    Retail_GAMELOOP_RequestLevelChange(1);
    Retail_GAMEVALUE_SetValue(0x49, 0.0f, 1);
    Retail_GAMEVALUE_SetValue(0x4a, static_cast<float>(*reinterpret_cast<int32_t*>(levelInfo + 0x48)), 1);

    if (menu == nullptr) {
        RetailMenuCommandFn fn = Retail_LookupMenuCommand(0x11);
        if (fn != nullptr) {
            return fn(nullptr, menuItem, param, textParam, 5);
        }
    }

    auto getTitleUnitName = [](int idx) -> const char* {
        uint8_t* db = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
        uint8_t* chapterData = *reinterpret_cast<uint8_t**>(db + 0x40);
        uint8_t* units = *reinterpret_cast<uint8_t**>(chapterData + 0x18);
        return reinterpret_cast<const char*>(units + idx * 0x78 + 0x0c);
    };

    int titleIdx = *reinterpret_cast<int32_t*>(kGlobalTitleIndexAddr);
    void* unit = Retail_STREAM_GetStreamUnitWithName(getTitleUnitName(titleIdx));
    if (unit == nullptr) {
        int prevIdx = *reinterpret_cast<int32_t*>(kGlobalTitleIndexAddr);
        prevIdx = (prevIdx != 0) ? (prevIdx - 1) : 0;
        unit = Retail_STREAM_GetStreamUnitWithName(getTitleUnitName(prevIdx));
    }
    if (unit != nullptr) {
        Retail_StreamUnit_TriggerTitleLara(unit, "title_lara", 0);
    }

    uint8_t* saveBuf = *reinterpret_cast<uint8_t**>(kGlobalSaveBufferAddr);
    if (*reinterpret_cast<int16_t*>(saveBuf + 0x0e) != 0) {
        int16_t diff = *reinterpret_cast<int16_t*>(saveBuf + 0x74);
        Retail_GAMEVALUE_SetValue(0x22, static_cast<float>(diff), 1);
    }

    Retail_UIScreen_Push(0xbb9, 0);
    return 5;
}

// Retail: 0x004e7bc0 | PDB: 0x004e9140
int menucommand_FELoadRecentMansionLevelCommand(UIMenu* /*menu*/, UIMenuItem* menuItem, int /*param*/, char* /*textParam*/, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    *reinterpret_cast<uint8_t*>(kGlobalLoadingFlagAddr) = 0;
    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
    if (*reinterpret_cast<int32_t*>(gameDB + 0x1c) <= 1) {
        return 0;
    }

    Retail_GAMEVALUE_SetValue(0x49, 0.0f, 1);
    uint8_t* levels = *reinterpret_cast<uint8_t**>((*reinterpret_cast<uint8_t**>(kGlobalGameDBAddr)) + 0x20);
    Retail_GAMEVALUE_SetValue(0x4a, static_cast<float>(*reinterpret_cast<int32_t*>(levels + 0x118)), 1);

    levels = *reinterpret_cast<uint8_t**>((*reinterpret_cast<uint8_t**>(kGlobalGameDBAddr)) + 0x20);
    std::strcpy(reinterpret_cast<char*>(kGlobalBaseAreaNameAddr),
                reinterpret_cast<const char*>(levels + 0xf0));

    uint8_t* saveBuf = *reinterpret_cast<uint8_t**>(kGlobalSaveBufferAddr);
    if (saveBuf[0x40] != '\0') {
        std::strcpy(reinterpret_cast<char*>(kGlobalBaseAreaNameAddr),
                    reinterpret_cast<const char*>(saveBuf + 0x40));
    }

    Retail_SetMansionLevel(2);
    Retail_InitMansionState();
    Retail_SAVE_PrepareMansionLoad();

    levels = *reinterpret_cast<uint8_t**>((*reinterpret_cast<uint8_t**>(kGlobalGameDBAddr)) + 0x20);
    return menucommand_FELoadLevel(nullptr, menuItem, 2, reinterpret_cast<char*>(levels + 0xf0), 5);
}

// Retail: 0x004e7ca0 | PDB: 0x004e9220
int menucommand_FESelectGamePushScreen(UIMenu* menu, UIMenuItem* /*menuItem*/, int /*param*/, char* /*textParam*/, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    if (menu != nullptr) {
        Retail_UIMenu_OnClose(menu);
        Retail_UIMenu_OnDeactivate(menu);
    }
    *reinterpret_cast<uint8_t*>(kGlobalLoadingFlagAddr) = 0;
    Retail_MSSave_OpenLoadMenu(Retail_MSSavePtr());
    return 1;
}

// Retail: 0x004e7ce0 | PDB: 0x004e9260
int menucommand_FELoadMRGamePushScreen(UIMenu* menu, UIMenuItem* /*menuItem*/, int /*param*/, char* /*textParam*/, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    if (menu != nullptr) {
        Retail_UIMenu_OnClose(menu);
        Retail_UIMenu_OnDeactivate(menu);
    }
    Retail_MSSave_LoadMostRecent(Retail_MSSavePtr());
    return 1;
}

// Retail: 0x004e7d20 | PDB: 0x004e92a0
int menucommand_XboxPcFENewGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl)
{
    if (ctrl != 5) {
        return 0;
    }

    if (param == 0) {
        return menucommand_FENewGame(menu, menuItem, 0, textParam, 5);
    }

    Retail_MSSave_NewGameConfirm(Retail_MSSavePtr(), menu, menuItem, param, textParam, 5);
    return 0;
}
