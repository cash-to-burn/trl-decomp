#ifndef GAME_MENU_MENU_H
#define GAME_MENU_MENU_H

#include <cstddef>
#include <cstdint>

struct MenuFormat {
    int xpos;     // 0x00
    int ypos;     // 0x04
    int lineskip; // 0x08
    int itemskip; // 0x0c
};
static_assert(sizeof(MenuFormat) == 0x10, "MenuFormat size mismatch");

// PDB TI: 0x9c24
enum menu_sound_t : int {
    menu_sound_none = 0,
    menu_sound_default = 1,
    menu_sound_select = 2,
    menu_sound_adjust = 3,
    menu_sound_engage = 4,
    menu_sound_pop = 5
};

// PDB TI: 0x9a72 / size: 0x18 (24 bytes)
struct menu_stack_t {
    int (*fn)(void*, int); // 0x00
    int index;             // 0x04
    MenuFormat format;     // 0x08
};
static_assert(sizeof(menu_stack_t) == 0x18, "menu_stack_t size mismatch");
static_assert(offsetof(menu_stack_t, fn) == 0x00, "menu_stack_t::fn offset mismatch");
static_assert(offsetof(menu_stack_t, index) == 0x04, "menu_stack_t::index offset mismatch");
static_assert(offsetof(menu_stack_t, format) == 0x08, "menu_stack_t::format offset mismatch");

// PDB TI: 0x9a6e / size: 0x14 (20 bytes)
struct menu_item_t {
    const char* text;             // 0x00
    int (*fn)(void*, int);        // 0x04
    int (*waitFunction)(void*, int); // 0x08
    int parameter;                // 0x0c
    int flags;                    // 0x10
};
static_assert(sizeof(menu_item_t) == 0x14, "menu_item_t size mismatch");
static_assert(offsetof(menu_item_t, text) == 0x00, "menu_item_t::text offset mismatch");
static_assert(offsetof(menu_item_t, fn) == 0x04, "menu_item_t::fn offset mismatch");
static_assert(offsetof(menu_item_t, waitFunction) == 0x08, "menu_item_t::waitFunction offset mismatch");
static_assert(offsetof(menu_item_t, parameter) == 0x0c, "menu_item_t::parameter offset mismatch");
static_assert(offsetof(menu_item_t, flags) == 0x10, "menu_item_t::flags offset mismatch");

// PDB TI: 0x9a8a / size: 0x11b8 (4536 bytes)
struct menu_t {
    int nmenus;               // 0x000
    int nitems;               // 0x004
    int nbytes;               // 0x008
    menu_stack_t stack[4];    // 0x00c (96 bytes)
    menu_item_t items[15];    // 0x06c (300 bytes)
    short bytes[2048];        // 0x198 (4096 bytes)
    void* inputHandlerFn;     // 0x1198
    void* cancelFunction;     // 0x119c
    int cancelParameter;      // 0x11a0
    void* waitFunction;       // 0x11a4
    int waitParameter;        // 0x11a8
    int lastscrollpos;        // 0x11ac
    int push;                 // 0x11b0
    int pop;                  // 0x11b4
};
static_assert(sizeof(menu_t) == 0x11b8, "menu_t size mismatch");
static_assert(offsetof(menu_t, nmenus) == 0x0000, "menu_t::nmenus offset mismatch");
static_assert(offsetof(menu_t, stack) == 0x000c, "menu_t::stack offset mismatch");
static_assert(offsetof(menu_t, items) == 0x006c, "menu_t::items offset mismatch");
static_assert(offsetof(menu_t, bytes) == 0x0198, "menu_t::bytes offset mismatch");
static_assert(offsetof(menu_t, lastscrollpos) == 0x11ac, "menu_t::lastscrollpos offset mismatch");
static_assert(offsetof(menu_t, push) == 0x11b0, "menu_t::push offset mismatch");
static_assert(offsetof(menu_t, pop) == 0x11b4, "menu_t::pop offset mismatch");

void menu_finish_pop(menu_t* menu); // 0x004e7600 (PDB: 0x004e8b80)
void MENU_Init(menu_t** pMenu);     // 0x004e7630 (PDB: 0x004e8bb0)

#endif // GAME_MENU_MENU_H
