#ifndef GAME_MENU_UISYSTEMGAME_H
#define GAME_MENU_UISYSTEMGAME_H

#include "game/menu/UISystem.h"

// PDB TI: 0x9a4c / size: 0x10 (16 bytes)
struct UISystemGame : public UISystem {
    void* m_mansionUnit; // 0x0c

    UISystemGame();                                     // PDB: 0x004fa2f0
    ~UISystemGame() override = default;

    void LoadMansionUI(bool load);                      // PDB: 0x004fa310
    void InitInGameUI(int levelIndex) override;         // PDB: 0x004fa3b0
    void InitFrontEndUI(int mode) override;             // PDB: 0x004fa460
    UIScreen* GetScreen(short screenID) override;       // PDB: 0x004fa4c0
    UIMenu* GetMenu(short menuID) override;             // PDB: 0x004fa4f0
};
static_assert(sizeof(UISystemGame) == 0x10, "UISystemGame size mismatch");

#endif // GAME_MENU_UISYSTEMGAME_H
