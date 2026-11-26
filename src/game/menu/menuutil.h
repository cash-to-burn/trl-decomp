#ifndef GAME_MENU_MENUUTIL_H
#define GAME_MENU_MENUUTIL_H

// PDB TI: 0x8339
#ifndef GAME_MENU_CTRL_T_DEFINED
#define GAME_MENU_CTRL_T_DEFINED
enum menu_ctrl_t : int {
    menu_ctrl_none = 0,
    menu_ctrl_up = 1,
    menu_ctrl_down = 2,
    menu_ctrl_left = 3,
    menu_ctrl_right = 4,
    menu_ctrl_engage = 5,
    menu_ctrl_altengage = 6,
    menu_ctrl_cancel = 7,
    menu_ctrl_start = 8,
    menu_ctrl_clear = 9,
    menu_ctrl_delete = 10,
    menu_ctrl_num_items = 11
};
#endif

menu_ctrl_t menu_get_ctrl(); // 0x004e7d70 (PDB: 0x004e92f0)

#endif // GAME_MENU_MENUUTIL_H
