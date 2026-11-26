// ============================================================================
// game/menu/menu.cpp — Retail-verified decompilation of game/menu/menu.obj
// Retail trl.exe range: 0x004e7600..0x004e7675 (2 functions, 104 B)
// PDB module: game/menu/menu.obj (tr7.pdb stream 313, delta -0x1580)
// ============================================================================

#include "game/menu/menu.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_MemMgrInitialized = 0x01159cf4;
constexpr uintptr_t kAddr_MemMgrInstance    = 0x01159cfc;

inline void Call_MemMgr_Init()
{
    reinterpret_cast<void (*)()>(0x005d9a00)();
}

inline void* Call_MemMgr_Alloc(uint32_t size, int tag)
{
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using AllocFn = void* (__thiscall*)(void*, uint32_t, int);
    return reinterpret_cast<AllocFn>(vtable[0x34 / 4])(mgr, size, tag);
}

} // anonymous namespace

// 0x004e7600 (PDB: 0x004e8b80)
void menu_finish_pop(menu_t* menu)
{
    if (menu->pop != 0) {
        menu->stack[menu->nmenus - 1].fn = nullptr;
        --menu->nmenus;
        menu->pop = 0;
    }
}

// 0x004e7630 (PDB: 0x004e8bb0)
void MENU_Init(menu_t** pMenu)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitialized) == 0) {
        Call_MemMgr_Init();
    }
    menu_t* menu = static_cast<menu_t*>(Call_MemMgr_Alloc(sizeof(menu_t), 0));
    std::memset(menu, 0, sizeof(menu_t));
    menu->nmenus = -1;
    menu->lastscrollpos = -1;
    *pMenu = menu;
}
