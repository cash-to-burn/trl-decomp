#include "game/menu/UISystemGame.h"

// PDB: 0x004fa2f0
UISystemGame::UISystemGame()
    : UISystem()
    , m_mansionUnit(nullptr)
{
}

// PDB: 0x004fa310
void UISystemGame::LoadMansionUI(bool load)
{
    if (!load) {
        m_mansionUnit = nullptr;
    }
}

// PDB: 0x004fa3b0
void UISystemGame::InitInGameUI(int levelIndex)
{
    UISystem::InitInGameUI(levelIndex);
}

// PDB: 0x004fa460
void UISystemGame::InitFrontEndUI(int mode)
{
    UISystem::InitFrontEndUI(mode);
}

// PDB: 0x004fa4c0
UIScreen* UISystemGame::GetScreen(short screenID)
{
    return UISystem::GetScreen(screenID);
}

// PDB: 0x004fa4f0
UIMenu* UISystemGame::GetMenu(short menuID)
{
    return UISystem::GetMenu(menuID);
}
