#include "game/menu/UISystem.h"

#include "game/menu/UIMemoryManager.h"

UISystem* g_UISystem = nullptr;

static bool s_frontEndMarkedForDump = false;

// PDB: 0x004f9ee0
void UISystem::Init()
{
    UIMemoryManager::Init(512 * 1024);
}

// PDB: 0x004f9ef0
void UISystem::Destroy()
{
    if (g_UISystem) {
        delete g_UISystem;
        g_UISystem = nullptr;
    }
    UIMemoryManager::Destroy();
}

// PDB: 0x004f9f10
UISystem::UISystem()
    : m_systemUnit(nullptr)
    , m_sharedUnit(nullptr)
{
}

// PDB: 0x004f9f30
UISystem::~UISystem()
{
    m_systemUnit = nullptr;
    m_sharedUnit = nullptr;
}

// PDB: 0x004f9f40
void UISystem::InitInGameUI(int levelIndex)
{
    (void)levelIndex;
    UIMemoryManager::SetMemoryMode(1);
}

// PDB: 0x004f9fc0
void UISystem::InitFrontEndUI(int mode)
{
    (void)mode;
    UIMemoryManager::SetMemoryMode(0);
    s_frontEndMarkedForDump = false;
}

// PDB: 0x004fa070
void UISystem::MarkFrontEndDump(bool dump)
{
    s_frontEndMarkedForDump = dump;
}

// PDB: 0x004fa0b0
UIScreen* UISystem::GetSystemScreen(short screenID) const
{
    (void)screenID;
    return nullptr;
}

// PDB: 0x004fa0f0
UIScreen* UISystem::GetFrontEndScreen(short screenID) const
{
    (void)screenID;
    return nullptr;
}

// PDB: 0x004fa130
UIScreen* UISystem::GetInGameScreen(short screenID) const
{
    (void)screenID;
    return nullptr;
}

// PDB: 0x004fa130
UIScreen* UISystem::GetSharedScreen(short screenID) const
{
    (void)screenID;
    return nullptr;
}

// PDB: 0x004fa170
UIMenu* UISystem::GetSystemMenu(short menuID) const
{
    (void)menuID;
    return nullptr;
}

// PDB: 0x004fa1b0
UIMenu* UISystem::GetFrontEndMenu(short menuID) const
{
    (void)menuID;
    return nullptr;
}

// PDB: 0x004fa1f0
UIMenu* UISystem::GetInGameMenu(short menuID) const
{
    (void)menuID;
    return nullptr;
}

// PDB: 0x004fa1f0
UIMenu* UISystem::GetSharedMenu(short menuID) const
{
    (void)menuID;
    return nullptr;
}

// PDB: 0x004fa270
UIScreen* UISystem::GetScreen(short screenID)
{
    UIScreen* scr = GetSystemScreen(screenID);
    if (!scr) {
        scr = GetFrontEndScreen(screenID);
    }
    if (!scr) {
        scr = GetInGameScreen(screenID);
    }
    if (!scr) {
        scr = GetSharedScreen(screenID);
    }
    return scr;
}

// PDB: 0x004fa2b0
UIMenu* UISystem::GetMenu(short menuID)
{
    UIMenu* menu = GetSystemMenu(menuID);
    if (!menu) {
        menu = GetFrontEndMenu(menuID);
    }
    if (!menu) {
        menu = GetInGameMenu(menuID);
    }
    if (!menu) {
        menu = GetSharedMenu(menuID);
    }
    return menu;
}
