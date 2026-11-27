#include "game/menu/UIScreen.h"

#include "game/menu/UIItemImage.h"
#include "game/menu/UIMemoryManager.h"
#include "game/menu/UIMouse.h"
#include "game/menu/UISystem.h"
#include "game/menu/menu.h"

#include <cstdint>
#include <cstring>

struct UIInitInfo {
    uint32_t reserved[3];
};
static_assert(sizeof(UIInitInfo) == 0x0c, "UIInitInfo size mismatch");

namespace {

// Retail globals
constexpr uintptr_t kGlobalMainMenuAddr          = 0x010e52b0; // menu_t*
constexpr uintptr_t kGlobalPlayerInstanceAddr    = 0x010e52bc; // Instance*
constexpr uintptr_t kGlobalGameStateByteAddr     = 0x010e5390; // uint8_t
constexpr uintptr_t kGlobalCurStreamUnitIdAddr   = 0x010e5398; // int32_t
constexpr uintptr_t kGlobalFrameTimeAddr         = 0x010e53d8; // float
constexpr uintptr_t kGlobalCinematicHandlerAddr  = 0x010e56dc; // void*
constexpr uintptr_t kGlobalPauseFlagAddr         = 0x010e57b8; // int32_t
constexpr uintptr_t kGlobalForceFlagAddr         = 0x010e57dc; // uint8_t
constexpr uintptr_t kGlobalScreenStackTopAddr    = 0x00f16dd0; // int32_t (init -1)
constexpr uintptr_t kGlobalLastPushTimeAddr      = 0x01113868; // uint32_t
constexpr uintptr_t kGlobalScreenStackAddr       = 0x01116098; // UIScreen*[6]
constexpr uintptr_t kGlobalRegisteredDataAddr    = 0x011160b0; // void*[24]
constexpr uintptr_t kGlobalOKDialogMsgAddr       = 0x011160f4; // const char* (registered slot 17)
constexpr uintptr_t kGlobalYesNoTitleAddr        = 0x011160f8; // const char* (registered slot 18)
constexpr uintptr_t kGlobalYesNoMsgAddr          = 0x011160fc; // const char* (registered slot 19)
constexpr uintptr_t kGlobalDynYesTextAddr        = 0x01116100; // const char* (registered slot 20)
constexpr uintptr_t kGlobalDynNoTextAddr         = 0x01116104; // const char* (registered slot 21)
constexpr uintptr_t kGlobalHudScreensAddr        = 0x01116110; // UIScreen*[3]
constexpr uintptr_t kGlobalLoadingScreenIdAddr   = 0x0111611c; // int32_t
constexpr uintptr_t kGlobalBgScreenAddr          = 0x01116120; // UIScreen*
constexpr uintptr_t kGlobalProcessFnAddr         = 0x01116124; // UIScreenProcessFn
constexpr uintptr_t kGlobalProcessParamAddr      = 0x01116128; // int32_t
constexpr uintptr_t kGlobalHideScreensAddr       = 0x0111612c; // bool
constexpr uintptr_t kGlobalTopClosingAddr        = 0x0111612d; // bool
constexpr uintptr_t kGlobalIgnoreInputAddr       = 0x0111612e; // bool
constexpr uintptr_t kGlobalZOffsetAddr           = 0x01116130; // float
constexpr uintptr_t kGlobalNoCtrlCheckAddr       = 0x01116134; // bool
constexpr uintptr_t kGlobalHudScreenCountAddr    = 0x01116138; // int32_t
constexpr uintptr_t kGlobalUISystemPtrAddr       = 0x01116140; // UISystem*

using RetailMenuCommandFn = int(__cdecl*)(UIMenu*, UIMenuItem*, int, char*, int);

// Retail functions
uint32_t Retail_WIN_TimeMS()
{
    using Fn = uint32_t(__cdecl*)();
    return reinterpret_cast<Fn>(0x004025f0)();
}

void Retail_SETUP_UpdateDisplay()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00405470)();
}

void Retail_CHRONICLE_SlideShow(const char* name, UIScreen* screen)
{
    using Fn = void(__cdecl*)(const char*, UIScreen*);
    reinterpret_cast<Fn>(0x004207b0)(name, screen);
}

void Retail_DEBUG_OnAllScreensClosed()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00426220)();
}

void Retail_GAMEVALUE_Reset()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00452620)();
}

int Retail_INSTANCE_Query(void* inst, int queryId)
{
    using Fn = int(__cdecl*)(void*, int);
    return reinterpret_cast<Fn>(0x00455130)(inst, queryId);
}

void Retail_MEMPACK_SetStream(const char* name)
{
    using Fn = void(__cdecl*)(const char*);
    reinterpret_cast<Fn>(0x0045bfc0)(name);
}

void Retail_Draw_FlushState()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004dee60)();
}

void Retail_INPUT_ResetState()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004e03e0)();
}

RetailMenuCommandFn Retail_LookupMenuCommand(int commandId)
{
    using Fn = RetailMenuCommandFn(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e5ce0)(commandId);
}

UIScreenProcessFn Retail_LookupProcessFn(int processFnId)
{
    using Fn = UIScreenProcessFn(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e5cf0)(processFnId);
}

UIMenu* Retail_UIMenu_Lookup(int menuId)
{
    using Fn = UIMenu*(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004f36b0)(menuId);
}

void Retail_UIMenu_SetVirtualTables(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f39c0)(menu);
}

bool Retail_UIMenu_IsAnimDone(UIMenu* menu, int animType, bool recursive)
{
    using Fn = bool(__thiscall*)(UIMenu*, int, bool);
    return reinterpret_cast<Fn>(0x004f3a70)(menu, animType, recursive);
}

void Retail_UIMenu_DoFront(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3d30)(menu);
}

void Retail_UIMenu_DoBack(UIMenu* menu, bool isPushing)
{
    using Fn = void(__thiscall*)(UIMenu*, bool);
    reinterpret_cast<Fn>(0x004f3de0)(menu, isPushing);
}

void Retail_UIMenu_OnOpenDone(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3e40)(menu);
}

void Retail_UIMenu_StartAnim(UIMenu* menu, int animType, bool recursive)
{
    using Fn = void(__thiscall*)(UIMenu*, int, bool);
    reinterpret_cast<Fn>(0x004f42e0)(menu, animType, recursive);
}

void Retail_UIMenu_Draw(UIMenu* menu, UIDrawInfo* drawInfo)
{
    using Fn = void(__thiscall*)(UIMenu*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004f44b0)(menu, drawInfo);
}

bool Retail_UIMenu_Init(UIMenu* menu, UIInitInfo* initData)
{
    using Fn = bool(__thiscall*)(UIMenu*, UIInitInfo*);
    return reinterpret_cast<Fn>(0x004f50c0)(menu, initData);
}

void Retail_UIMenu_Destroy(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f5210)(menu);
}

void Retail_UIMenu_Process(UIMenu* menu, bool ignoreInput)
{
    using Fn = void(__thiscall*)(UIMenu*, bool);
    reinterpret_cast<Fn>(0x004f53f0)(menu, ignoreInput);
}

int Retail_stricmp(const char* a, const char* b)
{
    using Fn = int(__cdecl*)(const char*, const char*);
    return reinterpret_cast<Fn>(0x00ef442e)(a, b);
}

} // namespace

// Retail: ICF 0x00edeba0 | PDB: 0x00edeba0
bool UIDynMenuNoSetupFn()
{
    return true;
}

// Retail: 0x004f6de0 | PDB: 0x004f8900
void UIScreen::Destroy()
{
    if ((screenFlags & 0x00200000u) != 0) {
        UICommandManager::PopCommand();
    }
    if (mainMenu != nullptr) {
        Retail_UIMenu_DoBack(mainMenu, true);
        Retail_UIMenu_Destroy(mainMenu);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->doBackFn(backgroundItems, true);
        backgroundItems->fnTable->destroyFn(backgroundItems);
    }
    if (((screenFlags >> 18) & 1u) != 0) {
        Retail_MEMPACK_SetStream(nullptr);
    }
    screenFlags &= ~3u;
    screenRun = nullptr;
}

// Retail: 0x004f6e50 | PDB: 0x004f8970
void UIScreen::StartAnim(int animType, bool recursive)
{
    if (screenRun != nullptr) {
        UIAnimSet* set = animGroup->FindAnim(static_cast<int16_t>(animType));
        if (set != nullptr) {
            screenRun->StartAnimSet(set);
        }
    }
    if (recursive) {
        if (mainMenu != nullptr) {
            Retail_UIMenu_StartAnim(mainMenu, animType, true);
        }
        if (backgroundItems != nullptr) {
            backgroundItems->fnTable->startAnimFn(backgroundItems, animType);
        }
    }
}

// Retail: 0x004f6eb0 | PDB: 0x004f89d0
bool UIScreen::IsAnimDone(int animType, bool recursive)
{
    if (screenRun != nullptr && !screenRun->IsAnimDone(static_cast<int16_t>(animType))) {
        return false;
    }
    if (recursive) {
        if (mainMenu != nullptr && !Retail_UIMenu_IsAnimDone(mainMenu, animType, true)) {
            return false;
        }
        if (backgroundItems != nullptr) {
            return backgroundItems->fnTable->isAnimDoneFn(backgroundItems, animType);
        }
    }
    return true;
}

// Retail: 0x004f6f10 | PDB: 0x004f8a30
void UIScreen::DoFront()
{
    if (((screenFlags >> 30) & 1u) != 0) {
        Retail_MEMPACK_SetStream(nullptr);
    }
    if (extraData != nullptr) {
        if (extraData->streamName[0] != '\0') {
            Retail_MEMPACK_SetStream(extraData->streamName);
        }
        if (extraData->timeoutSeconds > 0.0f) {
            extraData->timeoutTimer = extraData->timeoutSeconds * 30.0f;
        }
    }
    if (mainMenu != nullptr) {
        Retail_UIMenu_DoFront(mainMenu);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->doFrontFn(backgroundItems);
    }
}

// Retail: 0x004f6f90 | PDB: 0x004f8ab0
void UIScreen::DoBack(bool isPushing)
{
    if (mainMenu != nullptr) {
        Retail_UIMenu_DoBack(mainMenu, isPushing);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->doBackFn(backgroundItems, isPushing);
    }
}

// Retail: 0x004f6fc0 | PDB: 0x004f8ae0
void UIScreen::Draw()
{
    UIDrawInfo drawInfo;
    drawInfo.Clear();
    if (screenRun != nullptr) {
        screenRun->StackAnimation(reinterpret_cast<UIAnimStack*>(&drawInfo), true);
    }
    if (backgroundItems != nullptr) {
        UIDrawInfo bgInfo = drawInfo;
        backgroundItems->fnTable->drawFn(backgroundItems, &bgInfo);
    }
    if (mainMenu != nullptr) {
        Retail_UIMenu_Draw(mainMenu, &drawInfo);
    }
}

// Retail: 0x004f75d0 | PDB: 0x004f9100
bool UIScreen::Init()
{
    UIInitInfo initData{};
    mainMenu = Retail_UIMenu_Lookup(mainMenuID);
    if (mainMenu != nullptr) {
        Retail_UIMenu_SetVirtualTables(mainMenu);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->SetVirtualTable();
    }
    bool ok = true;
    if ((screenFlags & 0x04000000u) != 0) {
        Retail_GAMEVALUE_Reset();
    }
    if (mainMenu != nullptr) {
        ok = Retail_UIMenu_Init(mainMenu, &initData);
        if (!ok) {
            screenRun = nullptr;
            return false;
        }
    }
    if (backgroundItems != nullptr) {
        UIInitInfo bgInitData{};
        ok = backgroundItems->fnTable->initFn(backgroundItems, &bgInitData);
    }
    if (ok && animGroup != nullptr) {
        int32_t maxSounds = animGroup->MaxPlayedSounds();
        screenRun = static_cast<UIAnimRun*>(
            UIMemoryManager::Alloc(maxSounds * 4 + 12, 2));
        if (screenRun == nullptr) {
            return false;
        }
        screenRun->soundCount = maxSounds;
        screenRun->ClearAnimation();
    } else {
        screenRun = nullptr;
    }

    if (ok) {
        if (screenRun != nullptr) {
            UIAnimSet* set = animGroup->FindAnim(1);
            if (set != nullptr) {
                screenRun->StartAnimSet(set);
            }
        }
        if (mainMenu != nullptr) {
            Retail_UIMenu_StartAnim(mainMenu, 1, true);
        }
        if (backgroundItems != nullptr) {
            backgroundItems->fnTable->startAnimFn(backgroundItems, 1);
        }
        screenFlags |= 2u;
    }
    return ok;
}

// Retail: 0x004f76f0 | PDB: 0x004f9220
void UIScreen::Close()
{
    screenFlags |= 1u;
    if (screenRun != nullptr) {
        UIAnimSet* set = animGroup->FindAnim(2);
        if (set != nullptr) {
            screenRun->StartAnimSet(set);
        }
    }
    if (mainMenu != nullptr) {
        Retail_UIMenu_StartAnim(mainMenu, 2, true);
    }
    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->startAnimFn(backgroundItems, 2);
    }
}

// Retail: 0x004f7740 | PDB: 0x004f9270
bool UIScreen::IsCloseDone()
{
    if (screenRun != nullptr && !screenRun->IsAnimDone(2)) {
        return false;
    }
    if (mainMenu != nullptr && !Retail_UIMenu_IsAnimDone(mainMenu, 2, true)) {
        return false;
    }
    if (backgroundItems != nullptr) {
        return backgroundItems->fnTable->isAnimDoneFn(backgroundItems, 2);
    }
    return true;
}

// Retail: 0x004f7790 | PDB: 0x004f92c0
void UIScreen::Process(bool allowInput)
{
    if ((screenFlags & 1u) != 0) {
        return;
    }

    if (allowInput && extraData != nullptr && extraData->timeoutSeconds > 0.0f) {
        extraData->timeoutTimer -= *reinterpret_cast<float*>(kGlobalFrameTimeAddr);
        if (extraData->timeoutTimer <= 0.0f) {
            extraData->timeoutTimer = extraData->timeoutSeconds * 30.0f;
            RetailMenuCommandFn cmdFn = Retail_LookupMenuCommand(extraData->timeoutCommandFnID);
            if (cmdFn != nullptr) {
                int param = (*reinterpret_cast<uint8_t*>(kGlobalForceFlagAddr) != 0)
                                ? extraData->timeoutForceParam
                                : extraData->timeoutParam;
                if (cmdFn(nullptr, nullptr, param, nullptr, 5) != 0) {
                    UIScreenProcessFn procFn = Retail_LookupProcessFn(extraData->processFnID);
                    if (procFn != nullptr) {
                        UIScreenManager::SetProcessFunction(procFn, param);
                    }
                }
            }
        }
    }

    if (((screenFlags >> 1) & 1u) != 0) {
        if (screenRun != nullptr && !screenRun->IsAnimDone(1)) {
            return;
        }
        if (mainMenu != nullptr && !Retail_UIMenu_IsAnimDone(mainMenu, 1, true)) {
            return;
        }
        if (backgroundItems != nullptr && !backgroundItems->fnTable->isAnimDoneFn(backgroundItems, 1)) {
            return;
        }
        screenFlags &= ~2u;
    }

    if (allowInput && (screenFlags & 0x00200000u) != 0) {
        UICommandManager::Process();
    }

    if (backgroundItems != nullptr) {
        backgroundItems->fnTable->procFn(backgroundItems, nullptr, 0);
    }

    if (mainMenu != nullptr) {
        uint8_t* rawMenu = reinterpret_cast<uint8_t*>(mainMenu);
        uint8_t* runMenu = *reinterpret_cast<uint8_t**>(rawMenu + 0x14);
        if (runMenu == nullptr || runMenu[0x0c] == 0) {
            if (IsAnimDone(1, true)) {
                Retail_UIMenu_OnOpenDone(mainMenu);
            }
        }
        Retail_UIMenu_Process(mainMenu, !allowInput);
    }

    if (extraData != nullptr && extraData->slideShowName[0] != '\0' &&
        Retail_stricmp(extraData->slideShowName, "NULL") != 0) {
        Retail_CHRONICLE_SlideShow(extraData->slideShowName, this);
    }
}

namespace UIScreenManager {

// Retail: 0x004f7030 | PDB: 0x004f8b50
float GetZOffset()
{
    return *reinterpret_cast<float*>(kGlobalZOffsetAddr);
}

// Retail: 0x004f7040 | PDB: 0x004f8b60
bool IsScreenUp()
{
    return *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr) >= 0;
}

// Retail: 0x004f7050 (SecuROM-wrapped) | PDB: 0x004f8b70
bool HasStackedScreen(int16_t screenID)
{
    int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    for (int32_t i = 0; i <= top; ++i) {
        if (stack[i] != nullptr && stack[i]->screenID == screenID) {
            return true;
        }
    }
    return false;
}

// Retail: 0x004f7080 (SecuROM-wrapped) | PDB: 0x004f8ba0
bool HasTopScreenInput()
{
    int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return false;
    }
    if (*reinterpret_cast<bool*>(kGlobalTopClosingAddr) ||
        *reinterpret_cast<bool*>(kGlobalIgnoreInputAddr)) {
        return false;
    }
    return true;
}

// Retail: 0x004f70a0 | PDB: 0x004f8bc0
bool IsTopScreenClosing()
{
    return *reinterpret_cast<bool*>(kGlobalTopClosingAddr);
}

// Retail: 0x004f70b0 | PDB: 0x004f8bd0
bool WantsRenderScene()
{
    if (*reinterpret_cast<int32_t*>(kGlobalCurStreamUnitIdAddr) <= 0) {
        return false;
    }
    UIScreen* bg = *reinterpret_cast<UIScreen**>(kGlobalBgScreenAddr);
    int32_t idx = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (bg != nullptr && ((bg->screenFlags >> 27) & 1u) != 0) {
        return false;
    }
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    while (idx >= 0) {
        uint32_t flags = stack[idx]->screenFlags;
        if (((flags >> 27) & 1u) != 0) {
            return false;
        }
        if (((flags >> 28) & 1u) == 0) {
            return true;
        }
        --idx;
    }
    return *reinterpret_cast<uint8_t*>(kGlobalGameStateByteAddr) != 7;
}

// Retail: 0x004f7120 | PDB: 0x004f8c40
bool WantsNormalFading()
{
    int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return true;
    }
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    return ((stack[top]->screenFlags >> 20) & 1u) == 0;
}

// Retail: 0x004f7140 (SecuROM-wrapped) | PDB: 0x004f8c60
int16_t GetTopScreenID()
{
    int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return 0;
    }
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    return stack[top]->screenID;
}

// Retail: 0x004f7160 | PDB: 0x004f8c80
bool SetHideScreens(bool hide)
{
    bool prev = *reinterpret_cast<bool*>(kGlobalHideScreensAddr);
    *reinterpret_cast<bool*>(kGlobalHideScreensAddr) = hide;
    return prev;
}

// Retail: 0x004f7170 | PDB: 0x004f8c90
void SetProcessFunction(UIScreenProcessFn fn, int param)
{
    auto& curFn = *reinterpret_cast<UIScreenProcessFn*>(kGlobalProcessFnAddr);
    auto& curParam = *reinterpret_cast<int32_t*>(kGlobalProcessParamAddr);
    if (fn != curFn || param != curParam) {
        curFn = fn;
        curParam = param;
    }
}

// Retail: 0x004f71a0 | PDB: 0x004f8cc0
void PopScreen()
{
    int32_t& top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return;
    }
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    UIScreen* topScreen = stack[top];
    uint32_t flags = topScreen->screenFlags;
    bool transparent = ((flags >> 28) & 1u) != 0;
    bool wasClosing = *reinterpret_cast<bool*>(kGlobalTopClosingAddr);
    bool notifyDebug = ((flags >> 29) & 1u) != 0;
    int16_t id = topScreen->screenID;
    bool resetInput = (id == 0xbb8 || id == 0xbba || id == 0xbbb);

    topScreen->Destroy();
    UIMemoryManager::PopMark();
    --top;

    if (resetInput) {
        Retail_INPUT_ResetState();
    }

    *reinterpret_cast<bool*>(kGlobalTopClosingAddr) = false;
    *reinterpret_cast<bool*>(kGlobalIgnoreInputAddr) = false;

    if (top < 0) {
        if (notifyDebug) {
            Retail_DEBUG_OnAllScreensClosed();
        }
        int32_t hudCount = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
        auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
        for (int32_t i = 0; i < hudCount; ++i) {
            hudScreens[i]->DoFront();
        }
        return;
    }

    if (!wasClosing && transparent) {
        stack[top]->StartAnim(12, true);
    } else {
        stack[top]->DoFront();
    }
}

// Retail: 0x004f72a0 | PDB: 0x004f8dc0
void Draw()
{
    Retail_Draw_FlushState();
    Retail_SETUP_UpdateDisplay();
    UIMouse::StartGetRegions();

    int32_t idx = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (idx < 0 || *reinterpret_cast<bool*>(kGlobalHideScreensAddr)) {
        return;
    }

    float& zOffset = *reinterpret_cast<float*>(kGlobalZOffsetAddr);
    zOffset = 0.0f;

    UIScreen* bg = *reinterpret_cast<UIScreen**>(kGlobalBgScreenAddr);
    if (bg != nullptr) {
        bg->Draw();
    }

    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    do {
        if (idx != *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr)) {
            UIMouse::EndGetRegions();
        }
        stack[idx]->Draw();
        zOffset += 50.0f;
        bool transparent = ((stack[idx]->screenFlags >> 28) & 1u) != 0;
        --idx;
        if (!transparent) {
            break;
        }
    } while (idx >= 0);

    UIMouse::EndGetRegions();
    zOffset = 0.0f;
}

// Retail: 0x004f7340 | PDB: 0x004f8e70
bool IsShowingHUD(int screenID)
{
    int32_t count = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
    auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
    for (int32_t i = 0; i < count; ++i) {
        if (hudScreens[i]->screenID == screenID) {
            return true;
        }
    }
    return false;
}

// Retail: 0x004f7370 | PDB: 0x004f8ea0
void RemoveHUDScreen(int screenID)
{
    UIMemoryManager::SetMemoryMode(0);
    int32_t& count = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
    if (count != 0) {
        auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
        UIScreen* last = hudScreens[count - 1];
        if (last->screenID == screenID) {
            last->Destroy();
            hudScreens[count - 1] = nullptr;
            --count;
            UIMemoryManager::PopMark();
        }
    }
    UIMemoryManager::SetMemoryMode(1);
}

// Retail: 0x004f73d0 | PDB: 0x004f8f00
void RemoveAllHUDScreens()
{
    UIMemoryManager::SetMemoryMode(0);
    int32_t& count = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
    auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
    while (count > 0) {
        hudScreens[count - 1]->Destroy();
        hudScreens[count - 1] = nullptr;
        UIMemoryManager::PopMark();
        --count;
    }
    UIMemoryManager::SetMemoryMode(1);
}

// Retail: 0x004f7490 | PDB: 0x004f8fc0
void DrawHUD()
{
    void* player = *reinterpret_cast<void**>(kGlobalPlayerInstanceAddr);
    bool playerHidden = (player != nullptr) ? (Retail_INSTANCE_Query(player, 0x2c) != 0) : true;

    bool cinActive = false;
    if (!playerHidden) {
        void* cinHandler = *reinterpret_cast<void**>(kGlobalCinematicHandlerAddr);
        if (cinHandler != nullptr) {
            void** vtable = *reinterpret_cast<void***>(cinHandler);
            using IsActiveFn = bool(__thiscall*)(void*);
            cinActive = reinterpret_cast<IsActiveFn>(vtable[0x2c / 4])(cinHandler);
        }
    }

    int32_t count = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
    auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
    bool drewAll = false;

    if (!playerHidden && !cinActive) {
        for (int32_t i = 0; i < count; ++i) {
            hudScreens[i]->Draw();
        }
        drewAll = true;
    } else {
        for (int32_t i = 0; i < count; ++i) {
            if (hudScreens[i]->screenID == 0x1389) {
                for (int32_t j = 0; j < count; ++j) {
                    hudScreens[j]->Draw();
                }
                drewAll = true;
                break;
            }
        }
    }

    if (playerHidden && !drewAll) {
        for (int32_t i = 0; i < count; ++i) {
            if (hudScreens[i]->screenID == 0x138b) {
                hudScreens[i]->Draw();
                break;
            }
        }
    }
}

// Retail: 0x004f7560 (SecuROM-wrapped) | PDB: 0x004f9090
bool SetNoControllerRemoveCheck(bool flag)
{
    bool prev = *reinterpret_cast<bool*>(kGlobalNoCtrlCheckAddr);
    *reinterpret_cast<bool*>(kGlobalNoCtrlCheckAddr) = flag;
    return prev;
}

// Retail: 0x004f7570 | PDB: 0x004f90a0
void RegisterData(int id, void* data)
{
    if (id >= 0 && id < 24) {
        reinterpret_cast<void**>(kGlobalRegisteredDataAddr)[id] = data;
    }
}

// Retail: 0x004f7590 (SecuROM-wrapped) | PDB: 0x004f90c0
void* GetRegisteredData(int id)
{
    if (id >= 0 && id < 24) {
        return reinterpret_cast<void**>(kGlobalRegisteredDataAddr)[id];
    }
    return nullptr;
}

// Retail: 0x004f75b0 (SecuROM-wrapped) | PDB: 0x004f90e0
void DeregisterAllData()
{
    std::memset(reinterpret_cast<void*>(kGlobalRegisteredDataAddr), 0, 24 * sizeof(void*));
}

// Retail: 0x004f7950 | PDB: 0x004f9480
bool IsTopScreenDoneClosing()
{
    int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return true;
    }
    return reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr)[top]->IsCloseDone();
}

// Retail: 0x004f7970 | PDB: 0x004f94a0
void SetBackgroundScreen(int16_t screenID)
{
    UIScreen*& bg = *reinterpret_cast<UIScreen**>(kGlobalBgScreenAddr);
    if (bg != nullptr) {
        if (bg->screenID == screenID) {
            return;
        }
        bg->Destroy();
        bg = nullptr;
    }
    if (screenID == 0) {
        return;
    }
    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    bg = uiSys->GetScreen(screenID);
    UIMemoryManager::PushMark();
    if (bg->Init()) {
        bg->DoFront();
    } else {
        UIMemoryManager::PopMark();
    }
}

// Retail: 0x004f79d0 | PDB: 0x004f9500
bool PushScreen(int16_t screenID, bool ignoreFirstInput)
{
    *reinterpret_cast<uint32_t*>(kGlobalLastPushTimeAddr) = Retail_WIN_TimeMS();
    menu_finish_pop(*reinterpret_cast<menu_t**>(kGlobalMainMenuAddr));

    int32_t& top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top + 1 >= 6) {
        *reinterpret_cast<int32_t*>(kGlobalLoadingScreenIdAddr) = 0;
        return false;
    }

    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    UIScreen* screen = uiSys->GetScreen(screenID);
    *reinterpret_cast<int32_t*>(kGlobalLoadingScreenIdAddr) = screenID;
    if (screenID == 0x3e9 || screenID == 0x3eb) {
        *reinterpret_cast<int32_t*>(kGlobalPauseFlagAddr) = 0;
    }

    UIMemoryManager::PushMark();
    if (screen == nullptr || !screen->Init()) {
        UIMemoryManager::PopMark();
        *reinterpret_cast<int32_t*>(kGlobalLoadingScreenIdAddr) = 0;
        return false;
    }

    *reinterpret_cast<bool*>(kGlobalIgnoreInputAddr) = ignoreFirstInput;
    bool transparent = ((screen->screenFlags >> 28) & 1u) != 0;
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);

    if (top >= 0) {
        stack[top]->DoBack(true);
    } else {
        int32_t hudCount = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
        auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
        for (int32_t i = 0; i < hudCount; ++i) {
            hudScreens[i]->DoBack(true);
        }
    }

    ++top;
    stack[top] = screen;
    screen->DoFront();
    *reinterpret_cast<int32_t*>(kGlobalLoadingScreenIdAddr) = 0;

    if (transparent && top > 0) {
        stack[top - 1]->StartAnim(11, true);
    }
    return true;
}

// Retail: 0x004f7b10 | PDB: 0x004f9640
void CloseScreen()
{
    int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return;
    }
    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    bool transparent = ((stack[top]->screenFlags >> 28) & 1u) != 0;
    *reinterpret_cast<bool*>(kGlobalTopClosingAddr) = true;
    stack[top]->Close();
    if (transparent && top > 0) {
        stack[top - 1]->StartAnim(12, true);
    }
}

// Retail: 0x004f7b90 | PDB: 0x004f96c0
void PopAllScreens()
{
    while (*reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr) >= 0) {
        PopScreen();
    }
    UIScreen*& bg = *reinterpret_cast<UIScreen**>(kGlobalBgScreenAddr);
    if (bg != nullptr && bg->screenID != 0) {
        bg->Destroy();
        bg = nullptr;
    }
}

// Retail: 0x004f7bd0 (SecuROM-wrapped prologue) | PDB: 0x004f9700
void ProcessControllerCheck()
{
    // PC build: controller-removed popup disabled; clears any stale pending flags
}

// Retail: 0x004f7c70 | PDB: 0x004f97a0
void Process()
{
    UIImageManager::Process();
    UIMouse::ProcessHit();

    auto& procFn = *reinterpret_cast<UIScreenProcessFn*>(kGlobalProcessFnAddr);
    if (procFn != nullptr) {
        if (procFn(*reinterpret_cast<int32_t*>(kGlobalProcessParamAddr)) != 0) {
            procFn = nullptr;
            return;
        }
        if (*reinterpret_cast<bool*>(kGlobalTopClosingAddr)) {
            int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
            auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
            if (stack[top]->IsCloseDone()) {
                PopScreen();
                return;
            }
        }
        int32_t top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
        if (top >= 0) {
            auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
            if (stack[top]->dynMenuData != nullptr) {
                stack[top]->Process(!(*reinterpret_cast<bool*>(kGlobalIgnoreInputAddr)));
                *reinterpret_cast<bool*>(kGlobalIgnoreInputAddr) = false;
            }
        }
        return;
    }

    int32_t& top = *reinterpret_cast<int32_t*>(kGlobalScreenStackTopAddr);
    if (top < 0) {
        return;
    }

    ProcessControllerCheck();
    int32_t idx = top;
    if (idx < 0) {
        return;
    }

    auto** stack = reinterpret_cast<UIScreen**>(kGlobalScreenStackAddr);
    int32_t curTop = idx;
    if (*reinterpret_cast<bool*>(kGlobalTopClosingAddr) && stack[idx]->IsCloseDone()) {
        PopScreen();
        idx = top;
        if (idx < 0) {
            return;
        }
        curTop = idx;
    }

    do {
        bool allowInput = !(*reinterpret_cast<bool*>(kGlobalIgnoreInputAddr)) &&
                          (idx == curTop) &&
                          !(*reinterpret_cast<bool*>(kGlobalTopClosingAddr));
        stack[idx]->Process(allowInput);
        bool transparent = ((stack[idx]->screenFlags >> 28) & 1u) != 0;
        --idx;
        if (!transparent) {
            break;
        }
    } while (idx >= 0);

    *reinterpret_cast<bool*>(kGlobalIgnoreInputAddr) = false;
}

// Retail: 0x004f7d90 | PDB: 0x004f98c0
void AddHUDScreen(int screenID)
{
    int32_t& count = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
    if (count >= 3) {
        return;
    }
    auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
    for (int32_t i = 0; i < count; ++i) {
        if (hudScreens[i]->screenID == screenID) {
            return;
        }
    }

    UIMemoryManager::SetMemoryMode(0);
    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    UIScreen* screen = uiSys->GetScreen(static_cast<int16_t>(screenID));
    *reinterpret_cast<int32_t*>(kGlobalLoadingScreenIdAddr) = screenID;
    UIMemoryManager::PushMark();

    if (screen != nullptr && screen->Init()) {
        hudScreens[count] = screen;
        ++count;
    } else {
        UIMemoryManager::PopMark();
    }

    *reinterpret_cast<int32_t*>(kGlobalLoadingScreenIdAddr) = 0;
    UIMemoryManager::SetMemoryMode(1);
}

// Retail: 0x004f7e30 | PDB: 0x004f9960
void ProcessHUD()
{
    void* player = *reinterpret_cast<void**>(kGlobalPlayerInstanceAddr);
    if (player == nullptr || Retail_INSTANCE_Query(player, 0x2c) != 0) {
        return;
    }
    void* cinHandler = *reinterpret_cast<void**>(kGlobalCinematicHandlerAddr);
    if (cinHandler != nullptr) {
        void** vtable = *reinterpret_cast<void***>(cinHandler);
        using IsActiveFn = bool(__thiscall*)(void*);
        if (reinterpret_cast<IsActiveFn>(vtable[0x2c / 4])(cinHandler)) {
            return;
        }
    }
    int32_t count = *reinterpret_cast<int32_t*>(kGlobalHudScreenCountAddr);
    auto** hudScreens = reinterpret_cast<UIScreen**>(kGlobalHudScreensAddr);
    for (int32_t i = 0; i < count; ++i) {
        hudScreens[i]->Process(true);
    }
}

// Retail: 0x004f7e90 | PDB: 0x004f99c0
void PushOKDialog(const char* msg, UICommandCallback okFn, void* okData, bool transparent)
{
    UICommandManager::PushCommand(okFn, okData, nullptr, nullptr, nullptr, 0);
    *reinterpret_cast<const char**>(kGlobalOKDialogMsgAddr) = msg;
    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    UIScreen* screen = uiSys->GetScreen(0x1770);
    if (screen != nullptr) {
        if (transparent) {
            screen->screenFlags |= 0x10000000u;
        } else {
            screen->screenFlags &= ~0x10000000u;
        }
    }
    PushScreen(0x1770, false);
}

// Retail: 0x004f7f10 | PDB: 0x004f9a40
bool PushYesNoDialog(const char* title, const char* msg,
                     UICommandCallback yesFn, void* yesData,
                     UICommandCallback noFn, void* noData,
                     UICommandProcessFn processFn, int processParam,
                     bool transparent)
{
    UICommandManager::PushCommand(yesFn, yesData, noFn, noData, processFn, processParam);
    *reinterpret_cast<const char**>(kGlobalYesNoTitleAddr) = title;
    *reinterpret_cast<const char**>(kGlobalYesNoMsgAddr) = msg;
    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    UIScreen* screen = uiSys->GetScreen(0x1785);
    if (screen != nullptr) {
        if (transparent) {
            screen->screenFlags |= 0x10000000u;
        } else {
            screen->screenFlags &= ~0x10000000u;
        }
    }
    if (!PushScreen(0x1785, false)) {
        UICommandManager::PopCommand();
        return false;
    }
    return true;
}

// Retail: 0x004f7fa0 | PDB: 0x004f9ad0
bool PushDynYesNoDialog(const char* title, const char* msg,
                        const char* yesText, const char* noText,
                        UICommandCallback yesFn, void* yesData,
                        UICommandCallback noFn, void* noData,
                        UICommandProcessFn processFn, int processParam,
                        bool transparent)
{
    UICommandManager::PushCommand(yesFn, yesData, noFn, noData, processFn, processParam);
    *reinterpret_cast<const char**>(kGlobalYesNoTitleAddr) = title;
    *reinterpret_cast<const char**>(kGlobalYesNoMsgAddr) = msg;
    *reinterpret_cast<const char**>(kGlobalDynYesTextAddr) = yesText;
    *reinterpret_cast<const char**>(kGlobalDynNoTextAddr) = noText;
    UISystem* uiSys = *reinterpret_cast<UISystem**>(kGlobalUISystemPtrAddr);
    UIScreen* screen = uiSys->GetScreen(0x1786);
    if (screen != nullptr) {
        if (transparent) {
            screen->screenFlags |= 0x10000000u;
        } else {
            screen->screenFlags &= ~0x10000000u;
        }
    }
    if (!PushScreen(0x1786, false)) {
        UICommandManager::PopCommand();
        return false;
    }
    return true;
}

} // namespace UIScreenManager
