#ifndef GAME_MENU_MENU_H
#define GAME_MENU_MENU_H

#include <cstddef>
#include <cstdint>

struct GameTracker;

struct MenuFormat {
    int xpos;        // 0x00
    int ypos;        // 0x04
    int lineskip;    // 0x08
    int itemskip;    // 0x0c
};
static_assert(sizeof(MenuFormat) == 0x10, "MenuFormat size mismatch");

// PDB TI: 0x9a72 / size: 0x18 (24 bytes)
struct menu_stack_t {
    int (*fn)(void*, int);  // 0x00
    int index;              // 0x04
    MenuFormat format;      // 0x08
};
static_assert(sizeof(menu_stack_t) == 0x18, "menu_stack_t size mismatch");

struct menu_item_t {
    void* text;             // 0x00
    int (*fn)(void*, int);  // 0x04
    int parameter;          // 0x08
    int flags;              // 0x0c
    int value;              // 0x10
};
static_assert(sizeof(menu_item_t) == 0x14, "menu_item_t size mismatch");

// PDB TI: 0x9a8a / size: 0x11b8 (4536 bytes)
struct menu_t {
    int nmenus;                     // 0x000
    int nitems;                     // 0x004
    int nbytes;                     // 0x008
    menu_stack_t stack[4];          // 0x00c (96 bytes)
    menu_item_t items[15];          // 0x06c (300 bytes)
    short bytes[2048];              // 0x198 (4096 bytes)
    void* inputHandlerFn;           // 0x1198
    void* cancelFunction;           // 0x119c
    int cancelParameter;            // 0x11a0
    void* waitFunction;             // 0x11a4
    int waitParameter;              // 0x11a8
    int lastscrollpos;              // 0x11ac
    int push;                       // 0x11b0
    int pop;                        // 0x11b4
};
static_assert(sizeof(menu_t) == 0x11b8, "menu_t size mismatch");

void menu_finish_pop(menu_t* menu);    // PDB: 0x004e8b80
void MENU_Init(GameTracker* gt);       // PDB: 0x004e8bb0

#endif // GAME_MENU_MENU_H
