#include "game/menu/UIMenuHandler.h"

#include "game/menu/UIButtonConfig.h"
#include "game/menu/UICommandManager.h"

#include <cstdint>

namespace {

// Retail globals
constexpr uintptr_t kGlobalFrameTimeAddr         = 0x010e53d8; // float
constexpr uintptr_t kGlobalHudInvPrevItemAddr    = 0x00f16d94; // int32_t (init -1)
constexpr uintptr_t kGlobalHudInvTimerAddr       = 0x00f16d98; // float (init -1.0f)
constexpr uintptr_t kGlobalTestModeStartTimeAddr = 0x00f40564; // uint32_t
constexpr uintptr_t kGlobalInputSysAddr          = 0x011015c0; // InputSystem*
constexpr uintptr_t kGlobalOrderedModeCountAddr  = 0x01113870; // uint32_t
constexpr uintptr_t kGlobalOrderedModesAddr      = 0x01113878; // cdc::PCDisplayModeEntry[]
constexpr uintptr_t kGlobalPlayerAddr            = 0x0111707c; // Player*
constexpr uintptr_t kGlobalDeviceMgrAddr         = 0x01392d58; // PCDeviceManager*

// Retail functions
uint32_t Retail_WIN_TimeMS()
{
    using Fn = uint32_t(__cdecl*)();
    return reinterpret_cast<Fn>(0x004025f0)();
}

void Retail_SETUP_ApplyDisplaySettings()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00404ff0)();
}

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

void Retail_UIFadeGroup_Trigger(int groupType)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x004eae60)(groupType);
}

bool Retail_UIMenuItem_IsSelectable(void* menuItem)
{
    using Fn = bool(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004f3910)(menuItem);
}

void* Retail_UIMenu_GetSelectedItem(UIMenu* menu)
{
    using Fn = void*(__thiscall*)(UIMenu*);
    return reinterpret_cast<Fn>(0x004f3bb0)(menu);
}

int Retail_UIMenu_GetSelectedIndex(UIMenu* menu)
{
    using Fn = int(__thiscall*)(UIMenu*);
    return reinterpret_cast<Fn>(0x004f3bd0)(menu);
}

void Retail_UIMenu_OnClose(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3f70)(menu);
}

void Retail_UIMenu_PlayMoveSound(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3f90)(menu);
}

void Retail_UIMenu_OnCancel(UIMenu* menu)
{
    using Fn = void(__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3ff0)(menu);
}

void Retail_UIMenu_SelectItem(UIMenu* menu, int index, bool playAnim)
{
    using Fn = void(__thiscall*)(UIMenu*, int, bool);
    reinterpret_cast<Fn>(0x004f48c0)(menu, index, playAnim);
}

void Retail_UIScreen_Pop()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004f7b10)();
}

void Retail_DYNSFX_StartSfx(int sfxId)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x005c5530)(sfxId);
}

bool Retail_InputSys_HasEvent(void* inputSys, uint32_t mask)
{
    using Fn = bool(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x004e3b80)(inputSys, mask);
}

uint8_t Retail_InputSys_GetKeyState(void* inputSys, uint32_t key)
{
    using Fn = uint8_t(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x004e3bf0)(inputSys, key);
}

void* Retail_InputMgr_GetBinding(void* inputMgr, uint32_t actionId, int slot)
{
    using Fn = void*(__thiscall*)(void*, uint32_t, int);
    return reinterpret_cast<Fn>(0x004e1110)(inputMgr, actionId, slot);
}

bool Retail_InputMgr_Bind(void* inputMgr, uint32_t actionId, uint32_t key, bool isMouseOrPad, int flag)
{
    using Fn = bool(__thiscall*)(void*, uint32_t, uint32_t, bool, int);
    return reinterpret_cast<Fn>(0x004e1150)(inputMgr, actionId, key, isMouseOrPad, flag);
}

void Retail_InputMgr_Unbind(void* inputMgr, uint32_t actionId, uint32_t key)
{
    using Fn = void(__thiscall*)(void*, uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x004e11d0)(inputMgr, actionId, key);
}

uint32_t Retail_InputMgr_GetKeyCount(void* inputMgr)
{
    using Fn = uint32_t(__thiscall*)(void*);
    void** vtable = *reinterpret_cast<void***>(inputMgr);
    return reinterpret_cast<Fn>(vtable[0x10 / 4])(inputMgr);
}

void Retail_RefreshRateArray_Assign(cdc::PCDisplayModeRefreshRateArray* dst,
                                    const cdc::PCDisplayModeRefreshRateArray* src)
{
    using Fn = void(__thiscall*)(cdc::PCDisplayModeRefreshRateArray*, const cdc::PCDisplayModeRefreshRateArray*);
    reinterpret_cast<Fn>(0x00ed2310)(dst, src);
}

// Retail table at 0x00f16d50 (14 entries)
UIMenuHandlerFn g_uiMenuHandlers[14] = {
    UIMenuDefaultInputHandler,      // 0
    UIHUDInventoryMenuHandler,      // 1
    UINoMovementMenuHandler,        // 2
    UICancelCloseMenuHandler,       // 3
    UIOKMessageMenuHandler,         // 4
    UIActionBtnMenuHandler,         // 5
    UIXboxLiveSigninHandler,        // 6
    UIXboxLivePasscodeHandler,      // 7
    UIXboxLiveVoiceMessageHandler,  // 8
    UIXboxLiveDownloadHandler,      // 9
    UIDisplayModeHandler,           // 10
    UITestDisplayModeHandler,       // 11
    UIButtonConfigHandler,          // 12
    UIApplyDisplaySettingsHandler,  // 13
};

} // namespace

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int UINoMovementMenuHandler(UIMenu* /*menu*/, menu_ctrl_t /*ctrl*/)
{
    return 0;
}

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int UIXboxLiveSigninHandler(UIMenu* /*menu*/, menu_ctrl_t /*ctrl*/)
{
    return 0;
}

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int UIXboxLivePasscodeHandler(UIMenu* /*menu*/, menu_ctrl_t /*ctrl*/)
{
    return 0;
}

// Retail: 0x004f5450 | PDB: 0x004f6cc0
int UIMenuDefaultInputHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    uint8_t* rawMenu = reinterpret_cast<uint8_t*>(menu);
    int itemCount = *reinterpret_cast<int32_t*>(rawMenu + 0x24);
    if (itemCount <= 1) {
        return 0;
    }

    uint8_t* runMenu = *reinterpret_cast<uint8_t**>(rawMenu + 0x14);
    if (runMenu == nullptr) {
        return 0;
    }

    int curIndex = *reinterpret_cast<int32_t*>(runMenu + 0x04);
    if (curIndex < 0) {
        return 0;
    }

    uint8_t** items = reinterpret_cast<uint8_t**>(rawMenu + 0x28);
    uint16_t menuFlags = *reinterpret_cast<uint16_t*>(rawMenu + 0x04);

    if (ctrl == menu_ctrl_up) {
        bool wrapped = false;
        bool passedSpecial = false;
        int idx = curIndex;
        for (;;) {
            --idx;
            if (idx < 0) {
                idx = *reinterpret_cast<int32_t*>(rawMenu + 0x24) - 1;
                wrapped = true;
            }
            if (!passedSpecial) {
                uint32_t itemFlags = *reinterpret_cast<uint32_t*>(items[idx] + 0x44);
                if ((itemFlags & 0x40000000u) != 0 && (itemFlags & 0x80000000u) == 0) {
                    passedSpecial = true;
                }
            }
            if (idx == curIndex) {
                return menu_ctrl_up;
            }
            if (Retail_UIMenuItem_IsSelectable(items[idx])) {
                if (!wrapped || ((menuFlags >> 14) & 1) == 0) {
                    bool playAnim = !wrapped && !passedSpecial;
                    Retail_UIMenu_SelectItem(menu, idx, playAnim);
                }
                Retail_UIMenu_PlayMoveSound(menu);
                return menu_ctrl_up;
            }
        }
    }

    if (ctrl == menu_ctrl_down) {
        bool wrapped = false;
        bool passedSpecial = false;
        int idx = curIndex;
        for (;;) {
            ++idx;
            if (idx >= *reinterpret_cast<int32_t*>(rawMenu + 0x24)) {
                idx = 0;
                wrapped = true;
            }
            if (!passedSpecial) {
                uint32_t itemFlags = *reinterpret_cast<uint32_t*>(items[idx] + 0x44);
                if ((itemFlags & 0x40000000u) != 0 && (itemFlags & 0x80000000u) == 0) {
                    passedSpecial = true;
                }
            }
            if (idx == curIndex) {
                return menu_ctrl_down;
            }
            if (Retail_UIMenuItem_IsSelectable(items[idx])) {
                if (!wrapped || ((menuFlags >> 14) & 1) == 0) {
                    bool playAnim = !wrapped && !passedSpecial;
                    Retail_UIMenu_SelectItem(menu, idx, playAnim);
                }
                Retail_UIMenu_PlayMoveSound(menu);
                return menu_ctrl_down;
            }
        }
    }

    return 0;
}

// Retail: 0x004f55a0 | PDB: 0x004f6e10
int UIHUDInventoryMenuHandler(UIMenu* menu, menu_ctrl_t /*ctrl*/)
{
    float& timer = *reinterpret_cast<float*>(kGlobalHudInvTimerAddr);
    int32_t& prevItem = *reinterpret_cast<int32_t*>(kGlobalHudInvPrevItemAddr);

    if (timer >= 0.0f) {
        timer -= *reinterpret_cast<float*>(kGlobalFrameTimeAddr);
        if (timer <= 0.0f) {
            uint8_t* sel = static_cast<uint8_t*>(Retail_UIMenu_GetSelectedItem(menu));
            if (sel != nullptr && (*reinterpret_cast<uint32_t*>(sel + 0x44) & 0x40000000u) != 0) {
                Retail_UIMenu_SelectItem(menu, prevItem, false);
            }
        }
    }

    uint8_t* player = *reinterpret_cast<uint8_t**>(kGlobalPlayerAddr);
    if (*reinterpret_cast<float*>(player + 0x5a0) > 0.0f) {
        return 0;
    }

    uint8_t* inputSys = *reinterpret_cast<uint8_t**>(kGlobalInputSysAddr);
    uint8_t* inputState = **reinterpret_cast<uint8_t***>(inputSys + 0x18);
    uint8_t* rawMenu = reinterpret_cast<uint8_t*>(menu);

    auto handleQuickSlot = [&](int targetIdx, int retVal) -> int {
        if (*reinterpret_cast<int32_t*>(rawMenu + 0x24) >= targetIdx) {
            uint8_t** items = reinterpret_cast<uint8_t**>(rawMenu + 0x28);
            uint8_t* item = items[targetIdx];
            if ((*reinterpret_cast<uint32_t*>(item + 0x44) & 0x40000000u) == 0) {
                Retail_UIMenu_PlayMoveSound(menu);
            } else {
                if (timer <= 0.0f || prevItem == -1) {
                    prevItem = Retail_UIMenu_GetSelectedIndex(menu);
                }
                uint8_t* style = *reinterpret_cast<uint8_t**>(rawMenu + 0x10);
                int sfxId = *reinterpret_cast<int32_t*>(style + 0x1c);
                timer = 30.0f;
                Retail_DYNSFX_StartSfx(sfxId);
            }
            Retail_UIMenu_SelectItem(menu, targetIdx, false);
            Retail_UIFadeGroup_Trigger(5);
        }
        return retVal;
    };

    if ((inputState[0x14e8] & 0x10) != 0) {
        return handleQuickSlot(2, 1);
    }
    if ((inputState[0x08e8] & 0x10) != 0) {
        return handleQuickSlot(4, 2);
    }
    if ((inputState[0x1500] & 0x10) != 0) {
        return handleQuickSlot(1, 3);
    }
    if ((inputState[0x1530] & 0x10) != 0) {
        return handleQuickSlot(3, 4);
    }

    return 0;
}

// Retail: 0x004f5830 | PDB: 0x004f70a0
int UICancelCloseMenuHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    if (ctrl == menu_ctrl_cancel) {
        Retail_UIScreen_Pop();
        return menu_ctrl_cancel;
    }
    return UIMenuDefaultInputHandler(menu, ctrl);
}

// Retail: 0x004f5850 | PDB: 0x004f70c0
int UIOKMessageMenuHandler(UIMenu* /*menu*/, menu_ctrl_t ctrl)
{
    if (ctrl == menu_ctrl_engage) {
        Retail_UIScreen_Pop();
        return menu_ctrl_engage;
    }
    return 0;
}

// Retail: 0x004f5870 | PDB: 0x004f70e0
int UIActionBtnMenuHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    if (ctrl == menu_ctrl_engage) {
        if (menu != nullptr) {
            Retail_UIMenu_OnClose(menu);
        }
        UICommandManager::ExecuteTopYesFn();
        return menu_ctrl_engage;
    }
    if (ctrl == menu_ctrl_cancel) {
        if (menu != nullptr) {
            Retail_UIMenu_OnCancel(menu);
        }
        UICommandManager::ExecuteTopNoFn();
        return menu_ctrl_cancel;
    }
    return 0;
}

// Retail: 0x004f58c0 | PDB: 0x004f7130
int UIXboxLiveVoiceMessageHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    return UIMenuDefaultInputHandler(menu, ctrl);
}

// Retail: 0x004f58c0 | PDB: 0x004f7130
int UIXboxLiveDownloadHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    return UIMenuDefaultInputHandler(menu, ctrl);
}

// Retail: 0x004f58d0 (SecuROM-wrapped) | PDB: 0x004f7140
int GetCurrentDisplayModeIndex()
{
    uint16_t curW = static_cast<uint16_t>(static_cast<int>(Retail_GAMEVALUE_GetValue(0x1d)));
    uint16_t curH = static_cast<uint16_t>(static_cast<int>(Retail_GAMEVALUE_GetValue(0x1e)));
    uint32_t count = *reinterpret_cast<uint32_t*>(kGlobalOrderedModeCountAddr);
    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    for (uint32_t i = 0; i < count; ++i) {
        if (modes[i].width == curW && modes[i].height == curH) {
            return static_cast<int>(i);
        }
    }
    return 0;
}

// Retail: 0x004f5920 (SecuROM-wrapped) | PDB: 0x004f7190
int GetPrevWidthModeIndex(int modeIndex)
{
    uint32_t count = *reinterpret_cast<uint32_t*>(kGlobalOrderedModeCountAddr);
    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    uint16_t curW = modes[modeIndex].width;
    for (int i = modeIndex - 1; i >= 0; --i) {
        if (modes[i].width < curW) {
            return i;
        }
    }
    return static_cast<int>(count) - 1;
}

// Retail: 0x004f5960 (SecuROM-wrapped) | PDB: 0x004f71d0
int GetNextWidthModeIndex(int modeIndex)
{
    uint32_t count = *reinterpret_cast<uint32_t*>(kGlobalOrderedModeCountAddr);
    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    uint16_t curW = modes[modeIndex].width;
    for (uint32_t i = static_cast<uint32_t>(modeIndex) + 1; i < count; ++i) {
        if (modes[i].width > curW) {
            return static_cast<int>(i);
        }
    }
    return 0;
}

// Retail: 0x004f59a0 | PDB: 0x004f7210
int GetPrevHeightModeIndex(int modeIndex)
{
    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    uint16_t curW = modes[modeIndex].width;
    if (modeIndex > 0 && modes[modeIndex - 1].width == curW) {
        return modeIndex - 1;
    }
    uint32_t count = *reinterpret_cast<uint32_t*>(kGlobalOrderedModeCountAddr);
    uint32_t i = static_cast<uint32_t>(modeIndex);
    while (i < count) {
        if (modes[i].width > curW) {
            return static_cast<int>(i) - 1;
        }
        ++i;
    }
    return static_cast<int>(count) - 1;
}

// Retail: 0x004f59f0 | PDB: 0x004f7260
int GetNextHeightModeIndex(int modeIndex)
{
    uint32_t count = *reinterpret_cast<uint32_t*>(kGlobalOrderedModeCountAddr);
    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    uint16_t curW = modes[modeIndex].width;
    if (static_cast<uint32_t>(modeIndex) < count - 1 && modes[modeIndex + 1].width == curW) {
        return modeIndex + 1;
    }
    int i = modeIndex;
    while (i >= 0) {
        if (modes[i].width < curW) {
            return i + 1;
        }
        --i;
    }
    return 0;
}

// Retail: 0x004f5a50 | PDB: 0x004f72c0
int UITestDisplayModeHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    uint32_t now = Retail_WIN_TimeMS();
    int32_t remaining = (*reinterpret_cast<int32_t*>(kGlobalTestModeStartTimeAddr) - static_cast<int32_t>(now)) + 10000;
    Retail_GAMEVALUE_SetValue(0x122, static_cast<float>(remaining - 10) * 0.001f, 1);
    if (remaining <= 500) {
        Retail_GAMEVALUE_PostReset();
        Retail_GAMEVALUE_Reset();
        Retail_SETUP_ApplyDisplaySettings();
        Retail_UIScreen_Pop();
    }
    return UIMenuDefaultInputHandler(menu, ctrl);
}

// Retail: 0x004f5ab0 | PDB: 0x004f7320
int UIApplyDisplaySettingsHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    Retail_SETUP_ApplyDisplaySettings();
    Retail_UIScreen_Pop();
    return UIMenuDefaultInputHandler(menu, ctrl);
}

// Retail: 0x004f5ac0 | PDB: 0x004f7330
int UIButtonConfigHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    void* inputSys = *reinterpret_cast<void**>(kGlobalInputSysAddr);
    if (Retail_InputSys_HasEvent(inputSys, 0x10)) {
        uint8_t* rawInputSys = *reinterpret_cast<uint8_t**>(kGlobalInputSysAddr);
        void* inputMgr = *reinterpret_cast<void**>(rawInputSys + 0x08);
        for (uint32_t key = 0x40; key < Retail_InputMgr_GetKeyCount(inputMgr); ++key) {
            UIButtonConfig::Button& selectedBtn = UIButtonConfig::GetSelectedButton();
            void* curInputSys = *reinterpret_cast<void**>(kGlobalInputSysAddr);
            if ((Retail_InputSys_GetKeyState(curInputSys, key) & 0x10) == 0) {
                continue;
            }

            switch (key) {
            case 0x81:  // Escape
            case 0x8e:  // Backspace
            case 0x9c:  // Enter
            case 0x148: // Up
            case 0x14b: // Left
            case 0x14d: // Right
            case 0x150: // Down
                if (key == 0x81) {
                    Retail_UIScreen_Pop();
                }
                return UIMenuDefaultInputHandler(menu, ctrl);
            default:
                break;
            }

            Retail_UIScreen_Pop();
            for (unsigned int i = 0; i < UIButtonConfig::GetNumButtons(); ++i) {
                Retail_InputMgr_Unbind(inputMgr, i, key);
            }

            bool isMouseOrPad = (key >= 0x40 && key < 0x60);
            if (!Retail_InputMgr_Bind(inputMgr, selectedBtn.m_MappedButtonId, key, isMouseOrPad, 0)) {
                for (int slot = 0; slot < 3; ++slot) {
                    uint8_t* binding = static_cast<uint8_t*>(
                        Retail_InputMgr_GetBinding(inputMgr, selectedBtn.m_MappedButtonId, slot));
                    if (binding != nullptr && binding[2] == 0) {
                        uint16_t oldKey = *reinterpret_cast<uint16_t*>(binding);
                        Retail_InputMgr_Unbind(inputMgr, selectedBtn.m_MappedButtonId, oldKey);
                        Retail_InputMgr_Bind(inputMgr, selectedBtn.m_MappedButtonId, key, isMouseOrPad, 0);
                        break;
                    }
                }
            }
            UIButtonConfig::SetUpdated(true);
        }
    }
    return UIMenuDefaultInputHandler(menu, ctrl);
}

// Retail: 0x004f5ce0 | PDB: 0x004f7550
UIMenuHandlerFn LookupUIMenuHandler(int handlerID)
{
    return g_uiMenuHandlers[handlerID];
}

// Retail: 0x004f5d30 (SecuROM-wrapped) | PDB: 0x004f7560
int GetCurrentRefreshRateIndex(int modeIndex)
{
    uint8_t curRate = static_cast<uint8_t>(static_cast<int>(Retail_GAMEVALUE_GetValue(0x1f)));
    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    const cdc::PCDisplayModeRefreshRateArray& rates = modes[modeIndex].refreshRates;
    for (uint32_t i = 0; i < rates.count; ++i) {
        if (rates.data[i].refreshRate == curRate) {
            return static_cast<int>(i);
        }
    }
    return 0;
}

// Retail: 0x004f5d80 | PDB: 0x004f7670
void OrderDisplayModes()
{
    uint8_t* devMgr = *reinterpret_cast<uint8_t**>(kGlobalDeviceMgrAddr);
    uint8_t* adapter = *reinterpret_cast<uint8_t**>(devMgr + 0x224);
    uint32_t& outCount = *reinterpret_cast<uint32_t*>(kGlobalOrderedModeCountAddr);
    auto* outModes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);

    outCount = 0;
    uint32_t srcCount = *reinterpret_cast<uint32_t*>(adapter + 0x670);
    for (uint32_t srcIdx = 0; srcIdx < srcCount; ++srcIdx) {
        auto* srcModes = *reinterpret_cast<cdc::PCDisplayModeEntry**>(adapter + 0x678);
        const cdc::PCDisplayModeEntry& src = srcModes[srcIdx];

        uint32_t insertPos = 0;
        while (insertPos < outCount) {
            if (src.width < outModes[insertPos].width) {
                break;
            }
            if (src.width == outModes[insertPos].width && src.height < outModes[insertPos].height) {
                break;
            }
            ++insertPos;
        }

        for (uint32_t shift = outCount; shift > insertPos; --shift) {
            outModes[shift].width = outModes[shift - 1].width;
            outModes[shift].height = outModes[shift - 1].height;
            Retail_RefreshRateArray_Assign(&outModes[shift].refreshRates, &outModes[shift - 1].refreshRates);
        }

        outModes[insertPos].width = src.width;
        outModes[insertPos].height = src.height;
        Retail_RefreshRateArray_Assign(&outModes[insertPos].refreshRates, &src.refreshRates);
        Retail_RefreshRateArray_Assign(&outModes[insertPos].refreshRates, &src.refreshRates);
        ++outCount;
    }
}

// Retail: 0x004f5ea0 | PDB: 0x004f7790
int UIDisplayModeHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    OrderDisplayModes();
    (void)Retail_UIMenu_GetSelectedItem(menu);
    int selectedRow = Retail_UIMenu_GetSelectedIndex(menu);
    int modeIdx = GetCurrentDisplayModeIndex();
    int rateIdx = GetCurrentRefreshRateIndex(modeIdx);
    int newModeIdx = modeIdx;

    if (ctrl == menu_ctrl_left) {
        switch (selectedRow) {
        case 0:
            newModeIdx = GetPrevWidthModeIndex(modeIdx);
            break;
        case 1:
            newModeIdx = GetPrevHeightModeIndex(modeIdx);
            break;
        case 2:
            --rateIdx;
            break;
        default:
            break;
        }
    } else if (ctrl == menu_ctrl_right) {
        switch (selectedRow) {
        case 0:
            newModeIdx = GetNextWidthModeIndex(modeIdx);
            break;
        case 1:
            newModeIdx = GetNextHeightModeIndex(modeIdx);
            break;
        case 2:
            ++rateIdx;
            break;
        default:
            break;
        }
    }

    auto* modes = reinterpret_cast<cdc::PCDisplayModeEntry*>(kGlobalOrderedModesAddr);
    if (rateIdx < 0) {
        rateIdx = static_cast<int>(modes[modeIdx].refreshRates.count) - 1;
    } else if (static_cast<uint32_t>(rateIdx) >= modes[modeIdx].refreshRates.count) {
        rateIdx = 0;
    }

    if (newModeIdx != modeIdx) {
        rateIdx = 0;
    }

    Retail_GAMEVALUE_SetValue(0x1d, static_cast<float>(modes[newModeIdx].width), 1);
    Retail_GAMEVALUE_SetValue(0x1e, static_cast<float>(modes[newModeIdx].height), 1);
    uint8_t rate = modes[newModeIdx].refreshRates.data[rateIdx].refreshRate;
    Retail_GAMEVALUE_SetValue(0x1f, static_cast<float>(rate), 1);

    return UIMenuDefaultInputHandler(menu, ctrl);
}
