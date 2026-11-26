// ============================================================================
// game/menu/UISystem.cpp — Retail-verified decompilation of
// game/menu/UISystem.obj
// Retail trl.exe range: 0x004f83b0..0x004f87bb (18 functions, 1,058 B)
// PDB module: game/menu/UISystem.obj (tr7.pdb stream 281, delta -0x1b30)
// ============================================================================

#include "game/menu/UISystem.h"

#include <cstdint>

UISystem* g_UISystem = nullptr;

namespace {

constexpr uintptr_t kAddr_UISystemPtr = 0x01116140; // UISystem*

inline uint8_t* Call_STREAM_GetObjectTracker(const char* name, int param)
{
    return reinterpret_cast<uint8_t* (*)(const char*, int)>(0x005d3e00)(name, param);
}

inline bool Call_STREAM_PollLoadQueue()
{
    return reinterpret_cast<bool (*)()>(0x005d4d50)();
}

inline void Call_FileSystem_Synchronize()
{
    void* fs = reinterpret_cast<void* (*)()>(0x0045c390)();
    void** vtable = *reinterpret_cast<void***>(fs);
    using SyncFn = void (__thiscall*)(void*);
    reinterpret_cast<SyncFn>(vtable[0x20 / 4])(fs);
}

inline int Call_UIMemoryManager_MemoryTotal()
{
    return reinterpret_cast<int (*)()>(0x004f3670)();
}

inline void Call_UIMemoryManager_Destroy()
{
    reinterpret_cast<void (*)()>(0x004f3310)();
}

inline void Call_UIMemoryManager_Init(int memSize)
{
    reinterpret_cast<void (*)(int)>(0x004f3270)(memSize);
}

inline void Call_UIMemoryManager_PopAllMarks()
{
    reinterpret_cast<void (*)()>(0x004f34c0)();
}

static UIScreen* FindScreen(const UIObjectData* data, short screenID)
{
    if (!data) {
        return nullptr;
    }
    for (int32_t i = 0; i < data->numScreens; ++i) {
        UIScreen* scr = data->screens[i];
        if (*reinterpret_cast<const int16_t*>(scr) == screenID) {
            return scr;
        }
    }
    return nullptr;
}

static UIMenu* FindMenu(const UIObjectData* data, short menuID)
{
    if (!data || menuID == 0) {
        return nullptr;
    }
    for (int32_t i = 0; i < data->numMenus; ++i) {
        UIMenu* menu = data->menus[i];
        if (*reinterpret_cast<const int16_t*>(menu) == menuID) {
            return menu;
        }
    }
    return nullptr;
}

} // anonymous namespace

// 0x004f83b0 (PDB: 0x004f9ee0)
void UISystem::Init(UISystem* sys)
{
    *reinterpret_cast<UISystem**>(kAddr_UISystemPtr) = sys;
}

// 0x004f83c0 (PDB: 0x004f9ef0)
void UISystem::Destroy()
{
    UISystem*& inst = *reinterpret_cast<UISystem**>(kAddr_UISystemPtr);
    if (inst != nullptr) {
        delete inst;
    }
    inst = nullptr;
}

// 0x004f83e0 (PDB: 0x004f9f10)
UISystem::UISystem()
    : m_inGame(nullptr)
    , m_frontEnd(nullptr)
{
}

// 0x004f8400 (PDB: 0x004f9f30)
UISystem::~UISystem()
{
    m_inGame = nullptr;
    m_frontEnd = nullptr;
}

// 0x004f8410 (PDB: 0x004f9f40)
void UISystem::InitInGameUI(int memSize)
{
    uint8_t* ot = Call_STREAM_GetObjectTracker("uigeneral", -1);
    if (Call_UIMemoryManager_MemoryTotal() != memSize) {
        Call_UIMemoryManager_Destroy();
        Call_UIMemoryManager_Init(memSize);
    } else {
        Call_UIMemoryManager_PopAllMarks();
    }

    while (*reinterpret_cast<int16_t*>(ot + 0x0e) != 2 && Call_STREAM_PollLoadQueue()) {
    }
    Call_FileSystem_Synchronize();

    uint8_t* obj = *reinterpret_cast<uint8_t**>(ot + 0x08);
    m_inGame = *reinterpret_cast<UIObjectData**>(obj + 0x44);
    m_frontEnd = nullptr;
}

// 0x004f8490 (PDB: 0x004f9fc0)
void UISystem::InitFrontEndUI(int memSize)
{
    uint8_t* genOt = Call_STREAM_GetObjectTracker("uigeneral", -1);
    while (*reinterpret_cast<int16_t*>(genOt + 0x0e) != 2 && Call_STREAM_PollLoadQueue()) {
    }
    Call_FileSystem_Synchronize();

    uint8_t* genObj = *reinterpret_cast<uint8_t**>(genOt + 0x08);
    m_inGame = *reinterpret_cast<UIObjectData**>(genObj + 0x44);

    uint8_t* feOt = Call_STREAM_GetObjectTracker("uifrontend", -1);
    if (Call_UIMemoryManager_MemoryTotal() != memSize) {
        Call_UIMemoryManager_Destroy();
        Call_UIMemoryManager_Init(memSize);
    } else {
        Call_UIMemoryManager_PopAllMarks();
    }

    while (*reinterpret_cast<int16_t*>(feOt + 0x0e) != 2 && Call_STREAM_PollLoadQueue()) {
    }
    Call_FileSystem_Synchronize();

    uint8_t* feObj = *reinterpret_cast<uint8_t**>(feOt + 0x08);
    m_frontEnd = *reinterpret_cast<UIObjectData**>(feObj + 0x44);
}

// 0x004f8540 (PDB: 0x004fa070)
void UISystem::MarkFrontEndDump(bool dump)
{
    if (m_frontEnd == nullptr) {
        return;
    }
    uint8_t* ot = Call_STREAM_GetObjectTracker("uifrontend", -1);
    if (ot == nullptr) {
        return;
    }
    uint8_t* obj = *reinterpret_cast<uint8_t**>(ot + 0x08);
    if (dump) {
        *reinterpret_cast<uint32_t*>(obj) &= ~0x8000u;
    } else {
        *reinterpret_cast<uint32_t*>(obj) |= 0x8000u;
    }
}

// 0x004f8580 (PDB: 0x004fa0b0)
UIScreen* UISystem::GetSystemScreen(short screenID) const
{
    return FindScreen(m_inGame, screenID);
}

// 0x004f85c0 (PDB: 0x004fa0f0)
UIScreen* UISystem::GetFrontEndScreen(short screenID) const
{
    return FindScreen(m_frontEnd, screenID);
}

// 0x004f8600 (PDB: 0x004fa130)
UIScreen* UISystem::GetInGameScreen(short screenID) const
{
    return FindScreen(m_inGame, screenID);
}

// 0x004f8600 (PDB: 0x004fa130 — ICF with GetInGameScreen)
UIScreen* UISystem::GetSharedScreen(short screenID) const
{
    return FindScreen(m_inGame, screenID);
}

// 0x004f8640 (PDB: 0x004fa170)
UIMenu* UISystem::GetSystemMenu(short menuID) const
{
    return FindMenu(m_inGame, menuID);
}

// 0x004f8680 (PDB: 0x004fa1b0)
UIMenu* UISystem::GetFrontEndMenu(short menuID) const
{
    return FindMenu(m_frontEnd, menuID);
}

// 0x004f86c0 (PDB: 0x004fa1f0)
UIMenu* UISystem::GetInGameMenu(short menuID) const
{
    return FindMenu(m_inGame, menuID);
}

// 0x004f86c0 (PDB: 0x004fa1f0 — ICF with GetInGameMenu)
UIMenu* UISystem::GetSharedMenu(short menuID) const
{
    return FindMenu(m_inGame, menuID);
}

// 0x004f8740 (PDB: 0x004fa270)
UIScreen* UISystem::GetScreen(short screenID)
{
    if (screenID >= 1000 && screenID < 2000) {
        return GetFrontEndScreen(screenID);
    }
    if (screenID >= 2000 && screenID < 5000) {
        return GetInGameScreen(screenID);
    }
    return GetSharedScreen(screenID);
}

// 0x004f8780 (PDB: 0x004fa2b0)
UIMenu* UISystem::GetMenu(short menuID)
{
    if (menuID == 0) {
        return nullptr;
    }
    if (menuID >= 1000 && menuID < 2000) {
        return GetFrontEndMenu(menuID);
    }
    if (menuID >= 2000 && menuID < 4000) {
        return GetInGameMenu(menuID);
    }
    return GetSharedMenu(menuID);
}
