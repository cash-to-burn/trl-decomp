#ifndef TRL_HOOK_DETOUR_H
#define TRL_HOOK_DETOUR_H

#include <cstddef>
#include <cstdint>

struct InlineDetour {
    const char* name;
    uintptr_t targetVA;
    void* detourFunc;
    void* trampoline;
    uint8_t originalBytes[16];
    size_t stealLen;
    bool installed;
};

// Installs a 5-byte relative JMP (E9 rel32) inline detour at targetVA.
// Verifies expectedPrologue bytes match memory before patching, builds an
// executable trampoline containing the stolen bytes + jump back, and fills
// outDetour->trampoline.
bool Detour_Install(
    InlineDetour* outDetour,
    const char* name,
    uintptr_t targetVA,
    void* detourFunc,
    const uint8_t* expectedPrologue,
    size_t stealLen);

// Restores original stolen bytes at targetVA.
bool Detour_Remove(InlineDetour* detour);

#endif // TRL_HOOK_DETOUR_H
