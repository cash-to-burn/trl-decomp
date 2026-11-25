#ifndef GAME_MENU_UISYSTEM_H
#define GAME_MENU_UISYSTEM_H

#include <cstddef>
#include <cstdint>

struct UIScreen;
struct UIMenu;

// PDB TI: 0x9a3b / size: 0x0c (12 bytes)
struct UISystem {
    void* m_systemUnit;   // 0x04
    void* m_sharedUnit;   // 0x08

    static void Init();                                 // PDB: 0x004f9ee0
    static void Destroy();                              // PDB: 0x004f9ef0

    UISystem();                                         // PDB: 0x004f9f10
    virtual ~UISystem();                                // PDB: 0x004f9f30

    virtual void InitInGameUI(int levelIndex);          // PDB: 0x004f9f40
    virtual void InitFrontEndUI(int mode);              // PDB: 0x004f9fc0
    virtual void MarkFrontEndDump(bool dump);           // PDB: 0x004fa070
    virtual UIScreen* GetScreen(short screenID);        // PDB: 0x004fa270
    virtual UIMenu* GetMenu(short menuID);              // PDB: 0x004fa2b0

    UIScreen* GetSystemScreen(short screenID) const;    // PDB: 0x004fa0b0
    UIScreen* GetFrontEndScreen(short screenID) const;  // PDB: 0x004fa0f0
    UIScreen* GetInGameScreen(short screenID) const;    // PDB: 0x004fa130
    UIScreen* GetSharedScreen(short screenID) const;    // PDB: 0x004fa130

    UIMenu* GetSystemMenu(short menuID) const;          // PDB: 0x004fa170
    UIMenu* GetFrontEndMenu(short menuID) const;        // PDB: 0x004fa1b0
    UIMenu* GetInGameMenu(short menuID) const;          // PDB: 0x004fa1f0
    UIMenu* GetSharedMenu(short menuID) const;          // PDB: 0x004fa1f0
};
static_assert(sizeof(UISystem) == 0x0c, "UISystem size mismatch");

extern UISystem* g_UISystem;

#endif // GAME_MENU_UISYSTEM_H
