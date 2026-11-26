#ifndef GAME_MENU_UISYSTEM_H
#define GAME_MENU_UISYSTEM_H

#include <cstddef>
#include <cstdint>

struct UIScreen;
struct UIMenu;

// UI object data header stored in Object::data (+0x44)
struct UIObjectData {
    int32_t numScreens; // 0x00
    UIScreen** screens; // 0x04
    int32_t numMenus;   // 0x08
    UIMenu** menus;     // 0x0c
};
static_assert(sizeof(UIObjectData) == 0x10, "UIObjectData size mismatch");

// PDB TI: 0x9a3b / size: 0x0c (12 bytes)
struct UISystem {
    UIObjectData* m_inGame;   // 0x04
    UIObjectData* m_frontEnd; // 0x08

    static void Init(UISystem* sys);                   // 0x004f83b0 (PDB: 0x004f9ee0)
    static void Destroy();                             // 0x004f83c0 (PDB: 0x004f9ef0)

    UISystem();                                        // 0x004f83e0 (PDB: 0x004f9f10)
    virtual ~UISystem();                               // 0x004f8400 (PDB: 0x004f9f30)

    virtual void InitInGameUI(int memSize);            // 0x004f8410 (PDB: 0x004f9f40)
    virtual void InitFrontEndUI(int memSize);          // 0x004f8490 (PDB: 0x004f9fc0)
    virtual void MarkFrontEndDump(bool dump);          // 0x004f8540 (PDB: 0x004fa070)
    virtual UIScreen* GetScreen(short screenID);       // 0x004f8740 (PDB: 0x004fa270)
    virtual UIMenu* GetMenu(short menuID);             // 0x004f8780 (PDB: 0x004fa2b0)

    UIScreen* GetSystemScreen(short screenID) const;   // 0x004f8580 (PDB: 0x004fa0b0)
    UIScreen* GetFrontEndScreen(short screenID) const; // 0x004f85c0 (PDB: 0x004fa0f0)
    UIScreen* GetInGameScreen(short screenID) const;   // 0x004f8600 (PDB: 0x004fa130)
    UIScreen* GetSharedScreen(short screenID) const;   // 0x004f8600 (PDB: 0x004fa130)

    UIMenu* GetSystemMenu(short menuID) const;         // 0x004f8640 (PDB: 0x004fa170)
    UIMenu* GetFrontEndMenu(short menuID) const;       // 0x004f8680 (PDB: 0x004fa1b0)
    UIMenu* GetInGameMenu(short menuID) const;         // 0x004f86c0 (PDB: 0x004fa1f0)
    UIMenu* GetSharedMenu(short menuID) const;         // 0x004f86c0 (PDB: 0x004fa1f0)
};
static_assert(sizeof(UISystem) == 0x0c, "UISystem size mismatch");

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UISystem, m_inGame) == 0x04, "UISystem::m_inGame offset mismatch");
static_assert(offsetof(UISystem, m_frontEnd) == 0x08, "UISystem::m_frontEnd offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

extern UISystem* g_UISystem;

#endif // GAME_MENU_UISYSTEM_H
