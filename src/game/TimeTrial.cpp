#include "game/TimeTrial.h"
#include "game/GameValue.h"
#include "game/Save/SaveInfo.h"
#include "game/chronicle.h"
#include "game/gameloop.h"
#include "game/globalinfo.h"
#include "game/main.h"

namespace {

using MenuCommandFn = void (*)(void*, void*, int, void*, int);

MenuCommandFn GetMenuCommand(int commandId) {
    return reinterpret_cast<MenuCommandFn (*)(int)>(0x004e5ce0)(commandId);
}

const char* LocalStrGet(int textID) {
    return reinterpret_cast<const char* (*)(int)>(0x004e4050)(textID);
}

void PushOKDialog(const char* text, void (*okCallback)(void*), void* param, bool flag) {
    reinterpret_cast<void (*)(const char*, void (*)(void*), void*, bool)>(0x004f7e90)(text, okCallback, param, flag);
}

} // namespace

// 0x0046e090 (PDB: 0x0046f9f0)
void TimeTrial_OKDialog(void* /*param*/) {
    const int chapter = SAVE_GetCurrentChapter();
    ChapterSpec* spec = (chapter < globalInfo->chapterCount) ? &globalInfo->chapterList[chapter] : nullptr;

    // UIScreenManager::PopScreen() (0x004f71a0)
    reinterpret_cast<void (*)()>(0x004f71a0)();
    // QuickTimer_Set(0, 0, 0, 0) (0x0054fb10)
    reinterpret_cast<void (*)(int, int, int, int)>(0x0054fb10)(0, 0, 0, 0);

    if (spec != nullptr) {
        std::strcpy(g_gameTracker.baseAreaName, spec->unit);
        GlobalSave->playerSaveData.inventory = spec->inventory;
        SetGameValue(kChapterMaxLoadedAmount, static_cast<float>(spec->loadAmount), true);
    }

    CHRONICLE_SetChapterInfo(chapter, false);
    GAMELOOP_SetLoadingDisplay(1);
    SetGameValue(kChapterLoadedAmount, 0.0f, true);

    // Clear active audio, transient allocations, fades, multibody world, active cinematic, and game states
    reinterpret_cast<void (*)()>(0x005c9610)();
    reinterpret_cast<void (*)()>(0x0044ff60)();
    reinterpret_cast<void (*)()>(0x004e4260)();
    reinterpret_cast<void (*)()>(0x00552f00)();

    // Active cinematic/host reset via singleton at 0x0045c390 vtable+0x20
    struct HostVTable {
        void* slots[8];
        void (__thiscall* Reset)(void*);
    };
    struct Host {
        HostVTable* vtbl;
    };
    Host* host = reinterpret_cast<Host* (*)()>(0x0045c390)();
    host->vtbl->Reset(host);

    GAMELOOP_ResetGameStates();
    SAVE_ClearChapterForReplay(chapter, false);
    g_gameTracker.gameMode = 0;

    MenuCommandFn loadCmd = GetMenuCommand(0x11);
    if (loadCmd != nullptr) {
        loadCmd(nullptr, nullptr, chapter, nullptr, 5);
    }
}

// 0x0046e180 (PDB: 0x0046fae0)
void TimeTrial_DoFail() {
    g_gameTracker.gameMode = 10;
    const char* msg = LocalStrGet(globalInfo->menuItems->dialogTimeTrialFailText);
    PushOKDialog(msg, &TimeTrial_OKDialog, nullptr, false);
}
