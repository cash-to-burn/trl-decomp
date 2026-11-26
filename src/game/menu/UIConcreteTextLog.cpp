// ============================================================================
// game/menu/UIConcreteTextLog.cpp — Retail-verified decompilation of
// game/menu/UIConcreteTextLog.obj
// Retail trl.exe range: 0x004e96a0..0x004e96d1 (1 function, 50 B)
// PDB module: game/menu/UIConcreteTextLog.obj (tr7.pdb stream 305, delta -0x14f0)
// ============================================================================

#include "game/menu/UIConcreteTextLog.h"

namespace {

// 0x005bfca0 (PDB: 0x005c2420 / SAVE_GetDialogueCount)
inline int Call_SAVE_GetDialogueCount()
{
    return reinterpret_cast<int (*)()>(0x005bfca0)();
}

// 0x005bfc60 (PDB: 0x005c23e0 / SAVE_GetDialogueText)
inline const char* Call_SAVE_GetDialogueText(int index)
{
    return reinterpret_cast<const char* (*)(int)>(0x005bfc60)(index);
}

// 0x004f2ac0 (UIItemTextLog::AddText)
inline void Call_UIItemTextLog_AddText(UIItemTextLog* textLog, const char* text, bool flag)
{
    using Fn = void (__thiscall*)(UIItemTextLog*, const char*, bool);
    reinterpret_cast<Fn>(0x004f2ac0)(textLog, text, flag);
}

} // anonymous namespace

// 0x004e96a0 (PDB: 0x004eab90)
bool UILevelDialogueTextLogFill(UIItemTextLog* textLog)
{
    int count = Call_SAVE_GetDialogueCount();
    for (int i = 0; i < count; ++i) {
        const char* text = Call_SAVE_GetDialogueText(i);
        Call_UIItemTextLog_AddText(textLog, text, false);
    }
    return true;
}
