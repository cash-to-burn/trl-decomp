#include "game/menu/UIMenuHandler.h"

#include "game/menu/UIButtonConfig.h"

static int DefaultMenuHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    return menu ? menu->ProcessItems(ctrl) : 0;
}

// PDB: 0x004f7330
int UIButtonConfigHandler(UIMenu* menu, menu_ctrl_t ctrl)
{
    if (!menu) {
        return 0;
    }
    UIButtonConfig::InitButtons();
    if (ctrl == menu_ctrl_up && UIButtonConfig::m_SelectedButtonIndex > 0) {
        UIButtonConfig::SetSelectedButtonIndex(UIButtonConfig::m_SelectedButtonIndex - 1);
        return 1;
    }
    if (ctrl == menu_ctrl_down && UIButtonConfig::m_SelectedButtonIndex + 1 < UIButtonConfig::GetNumButtons()) {
        UIButtonConfig::SetSelectedButtonIndex(UIButtonConfig::m_SelectedButtonIndex + 1);
        return 1;
    }
    return menu->ProcessItems(ctrl);
}

// PDB: 0x004f7550
UIMenuHandlerFn LookupUIMenuHandler(int handlerID)
{
    if (handlerID == 1) {
        return UIButtonConfigHandler;
    }
    return DefaultMenuHandler;
}
