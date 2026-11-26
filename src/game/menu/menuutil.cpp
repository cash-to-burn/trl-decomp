// ============================================================================
// game/menu/menuutil.cpp — Retail-verified decompilation of game/menu/menuutil.obj
// Retail trl.exe range: 0x004e7d70..0x004e7f8b (1 function, 540 B)
// PDB module: game/menu/menuutil.obj (tr7.pdb stream 310, delta -0x1580)
// ============================================================================

#include "game/menu/menuutil.h"

#include <cstdint>

namespace {

constexpr uintptr_t kAddr_MenuInputEnabled = 0x00f16860; // uint8_t
constexpr uintptr_t kAddr_GameMode         = 0x010e5393; // uint8_t (gameTrackerX + 0xe3)
constexpr uintptr_t kAddr_InputControllers = 0x011015c0; // InputController*[]

inline uint32_t Call_PCMOUSE_GetButtonState(int mode)
{
    return reinterpret_cast<uint32_t (*)(int)>(0x00405450)(mode);
}

inline void Call_PCMOUSE_HideCursor()
{
    reinterpret_cast<void (*)()>(0x004052a0)();
}

inline bool Call_UIMouse_LeftClickSuperSpecialUltraDeluxe()
{
    return reinterpret_cast<bool (*)()>(0x004f6ce0)();
}

inline bool Call_UIMouse_LeftArrowClicked()
{
    return reinterpret_cast<bool (*)()>(0x004f6ca0)();
}

inline bool Call_UIMouse_RightArrowClicked()
{
    return reinterpret_cast<bool (*)()>(0x004f6cc0)();
}

inline uint8_t* GetController0Actions()
{
    uint8_t* ctrl0 = *reinterpret_cast<uint8_t**>(kAddr_InputControllers);
    uint8_t** actionTablePtr = *reinterpret_cast<uint8_t***>(ctrl0 + 0x18);
    return *actionTablePtr;
}

} // anonymous namespace

// 0x004e7d70 (PDB: 0x004e92f0)
menu_ctrl_t menu_get_ctrl()
{
    bool rightClick = ((Call_PCMOUSE_GetButtonState(1) >> 1) & 1u) != 0;
    bool leftClick  = Call_UIMouse_LeftClickSuperSpecialUltraDeluxe();
    bool leftArrow  = Call_UIMouse_LeftArrowClicked();
    bool rightArrow = Call_UIMouse_RightArrowClicked();

    if (*reinterpret_cast<uint8_t*>(kAddr_MenuInputEnabled) == 0) {
        return menu_ctrl_none;
    }

    menu_ctrl_t result = menu_ctrl_none;
    uint8_t* actions = GetController0Actions();

    if (*reinterpret_cast<uint8_t*>(kAddr_GameMode) != 6) {
        if (actions[0x480] & 0x10) {
            result = menu_ctrl_up;
        } else if (actions[0x498] & 0x10) {
            result = menu_ctrl_down;
        } else if (actions[0x4b0] & 0x10) {
            result = menu_ctrl_left;
        } else if (actions[0x4c8] & 0x10) {
            result = menu_ctrl_right;
        } else if (actions[0x540] & 0x10) {
            result = menu_ctrl_altengage;
        } else if ((actions[0x528] & 0x10) || (actions[0x5a0] & 0x10)) {
            result = menu_ctrl_engage;
        } else if (actions[0x588] & 0x10) {
            result = menu_ctrl_cancel;
        } else if (actions[0x618] & 0x10) {
            result = menu_ctrl_delete;
        } else if (actions[0x600] & 0x10) {
            result = menu_ctrl_clear;
        } else if (rightClick) {
            result = menu_ctrl_cancel;
        } else if (leftArrow) {
            result = menu_ctrl_left;
        } else if (rightArrow) {
            result = menu_ctrl_right;
        } else if (leftClick) {
            result = menu_ctrl_engage;
        }
    } else {
        if (actions[0x480] & 0x10) {
            result = menu_ctrl_up;
        } else if (actions[0x498] & 0x10) {
            result = menu_ctrl_down;
        } else if (actions[0x4b0] & 0x10) {
            result = menu_ctrl_left;
        } else if (actions[0x4c8] & 0x10) {
            result = menu_ctrl_right;
        } else if (actions[0x540] & 0x10) {
            result = menu_ctrl_altengage;
        } else if (actions[0x528] & 0x10) {
            result = menu_ctrl_engage;
        } else if (actions[0x588] & 0x10) {
            result = menu_ctrl_cancel;
        } else if (actions[0x618] & 0x10) {
            result = menu_ctrl_delete;
        } else if (actions[0x600] & 0x10) {
            result = menu_ctrl_clear;
        } else if (rightClick) {
            result = menu_ctrl_cancel;
        } else if (leftClick) {
            result = menu_ctrl_engage;
        } else if (actions[0x5a0] & 0x10) {
            result = menu_ctrl_start;
        }
    }

    if (result != menu_ctrl_none && !rightClick && !leftArrow && !rightArrow && !leftClick) {
        Call_PCMOUSE_HideCursor();
    }

    return result;
}
