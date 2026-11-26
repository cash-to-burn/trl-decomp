// ============================================================================
// game/menu/UISystemGame.cpp — Retail-verified decompilation of
// game/menu/UISystemGame.obj
// Retail trl.exe range: 0x004f87c0..0x004f8a2b (7 functions, 563 B)
// PDB module: game/menu/UISystemGame.obj (tr7.pdb stream 280, delta -0x1b30)
// ============================================================================

#include "game/menu/UISystemGame.h"

#include <cstdint>

namespace {

constexpr int16_t kMansionUIIdBase = 7000; // 0x1b58

// 0x005d3e00 (STREAM_GetObjectTracker)
inline uint8_t* Call_STREAM_GetObjectTracker(const char* name, int param)
{
    return reinterpret_cast<uint8_t* (*)(const char*, int)>(0x005d3e00)(name, param);
}

// 0x005d4d50 (STREAM_PollLoadQueue)
inline bool Call_STREAM_PollLoadQueue()
{
    return reinterpret_cast<bool (*)()>(0x005d4d50)();
}

// 0x0045c390 (GetResolveFileSystem) -> vtable +0x20 (Synchronize)
inline void Call_FileSystem_Synchronize()
{
    void* fs = reinterpret_cast<void* (*)()>(0x0045c390)();
    void** vtable = *reinterpret_cast<void***>(fs);
    using SyncFn = void (__thiscall*)(void*);
    reinterpret_cast<SyncFn>(vtable[0x20 / 4])(fs);
}

// 0x005d3f10 (STREAM_DumpObjectTracker)
inline void Call_STREAM_DumpObjectTracker(uint8_t* ot)
{
    reinterpret_cast<void (*)(uint8_t*)>(0x005d3f10)(ot);
}

// 0x004e5d00 (Menu condition dispatch lookup; 0x14 = IsMansionChapter)
inline bool Call_IsMansionChapter()
{
    using CondFn = bool (*)(void*);
    CondFn fn = reinterpret_cast<CondFn (*)(int)>(0x004e5d00)(0x14);
    return fn(nullptr);
}

// 0x004f8580 (UISystem::FindScreenInUI)
inline UIScreen* Call_FindScreenInUI(void* uiData, short screenID, const char* uiName)
{
    using Fn = UIScreen* (__stdcall*)(void*, short, const char*);
    return reinterpret_cast<Fn>(0x004f8580)(uiData, screenID, uiName);
}

// 0x004f8640 (UISystem::FindMenuInUI)
inline UIMenu* Call_FindMenuInUI(void* uiData, short menuID, const char* uiName)
{
    using Fn = UIMenu* (__stdcall*)(void*, short, const char*);
    return reinterpret_cast<Fn>(0x004f8640)(uiData, menuID, uiName);
}

} // anonymous namespace

// 0x004f87c0 (PDB: 0x004fa2f0)
UISystemGame::UISystemGame()
    : UISystem()
    , m_mansionUI(nullptr)
{
}

// 0x004f89f0 (PDB: 0x004fa520)
UISystemGame::~UISystemGame()
{
    m_mansionUI = nullptr;
}

// 0x004f87e0 (PDB: 0x004fa310)
void UISystemGame::LoadMansionUI(bool load)
{
    if (load) {
        if (m_mansionUI == nullptr) {
            uint8_t* ot = Call_STREAM_GetObjectTracker("uimansion", -1);
            while (*reinterpret_cast<int16_t*>(ot + 0x0e) != 2 && Call_STREAM_PollLoadQueue()) {
            }
            Call_FileSystem_Synchronize();

            uint8_t* obj = *reinterpret_cast<uint8_t**>(ot + 0x08);
            m_mansionUI = *reinterpret_cast<void**>(obj + 0x44);
            *reinterpret_cast<uint32_t*>(obj) |= 0x8000u;
        }
    } else if (m_mansionUI != nullptr) {
        uint8_t* ot = Call_STREAM_GetObjectTracker("uimansion", -1);
        if (ot != nullptr) {
            uint8_t* obj = *reinterpret_cast<uint8_t**>(ot + 0x08);
            if (obj != nullptr) {
                *reinterpret_cast<uint32_t*>(obj) &= ~0x8000u;
                Call_STREAM_DumpObjectTracker(ot);
            }
        }
        m_mansionUI = nullptr;
    }
}

// 0x004f8880 (PDB: 0x004fa3b0)
void UISystemGame::InitInGameUI(int levelIndex)
{
    UISystem::InitInGameUI(levelIndex);
    if (Call_IsMansionChapter()) {
        m_mansionUI = nullptr;
        LoadMansionUI(true);
    } else {
        LoadMansionUI(false);
    }
}

// 0x004f8930 (PDB: 0x004fa460)
void UISystemGame::InitFrontEndUI(int mode)
{
    UISystem::InitFrontEndUI(mode);
    LoadMansionUI(true);
}

// 0x004f8990 (PDB: 0x004fa4c0)
UIScreen* UISystemGame::GetScreen(short screenID)
{
    if (screenID >= kMansionUIIdBase) {
        return Call_FindScreenInUI(m_mansionUI, screenID, "UIMansion");
    }
    return UISystem::GetScreen(screenID);
}

// 0x004f89c0 (PDB: 0x004fa4f0)
UIMenu* UISystemGame::GetMenu(short menuID)
{
    if (menuID >= kMansionUIIdBase) {
        return Call_FindMenuInUI(m_mansionUI, menuID, "UIMansion");
    }
    return UISystem::GetMenu(menuID);
}
