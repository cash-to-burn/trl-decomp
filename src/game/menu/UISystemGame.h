#ifndef GAME_MENU_UISYSTEMGAME_H
#define GAME_MENU_UISYSTEMGAME_H

#include "game/menu/UISystem.h"

// PDB TI: 0x9a4c / size: 0x10 (16 bytes)
struct UISystemGame : public UISystem {
    void* m_mansionUI; // 0x0c

    UISystemGame();                               // 0x004f87c0 (PDB: 0x004fa2f0)
    ~UISystemGame() override;                     // 0x004f89f0 (PDB: 0x004fa520)

    void LoadMansionUI(bool load);                // 0x004f87e0 (PDB: 0x004fa310)
    void InitInGameUI(int levelIndex) override;   // 0x004f8880 (PDB: 0x004fa3b0)
    void InitFrontEndUI(int mode) override;       // 0x004f8930 (PDB: 0x004fa460)
    UIScreen* GetScreen(short screenID) override; // 0x004f8990 (PDB: 0x004fa4c0)
    UIMenu* GetMenu(short menuID) override;       // 0x004f89c0 (PDB: 0x004fa4f0)
};
static_assert(sizeof(UISystemGame) == 0x10, "UISystemGame size mismatch");

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UISystemGame, m_mansionUI) == 0x0c, "UISystemGame::m_mansionUI offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#endif // GAME_MENU_UISYSTEMGAME_H
