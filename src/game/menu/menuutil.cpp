#include "game/menu/menuutil.h"

#include "game/menu/UIMouse.h"

// PDB: 0x004e92f0
menu_ctrl_t menu_get_ctrl()
{
    if (UIMouse::LeftArrowClicked()) {
        return menu_ctrl_left;
    }
    if (UIMouse::RightArrowClicked()) {
        return menu_ctrl_right;
    }
    if (UIMouse::LeftClickSuperSpecialUltraDeluxe()) {
        return menu_ctrl_engage;
    }
    return menu_ctrl_none;
}
