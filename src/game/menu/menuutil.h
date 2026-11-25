#ifndef GAME_MENU_MENUUTIL_H
#define GAME_MENU_MENUUTIL_H

#ifndef GAME_MENU_CTRL_T_DEFINED
#define GAME_MENU_CTRL_T_DEFINED
enum menu_ctrl_t {
    menu_ctrl_none = 0,
    menu_ctrl_up,
    menu_ctrl_down,
    menu_ctrl_left,
    menu_ctrl_right,
    menu_ctrl_engage,
    menu_ctrl_cancel,
    menu_ctrl_start,
    menu_ctrl_l1,
    menu_ctrl_r1,
    menu_ctrl_l2,
    menu_ctrl_r2,
    menu_ctrl_triangle,
    menu_ctrl_square
};
#endif

menu_ctrl_t menu_get_ctrl(); // PDB: 0x004e92f0

#endif // GAME_MENU_MENUUTIL_H
