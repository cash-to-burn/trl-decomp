#include "detour.h"
#include "log.h"

#include <cstring>
#include <windows.h>

namespace {

constexpr size_t kJmpRel32Size = 5;
constexpr size_t kTrampolineSlotSize = 32;
constexpr size_t kTrampolinePoolBytes = 4096;

uint8_t* g_trampolinePool = nullptr;
size_t g_trampolineOffset = 0;

uint8_t* AllocTrampolineSlot()
{
    if (g_trampolinePool == nullptr || g_trampolineOffset + kTrampolineSlotSize > kTrampolinePoolBytes) {
        g_trampolinePool = static_cast<uint8_t*>(
            VirtualAlloc(nullptr, kTrampolinePoolBytes, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        g_trampolineOffset = 0;
        if (g_trampolinePool == nullptr) {
            return nullptr;
        }
    }

    uint8_t* slot = g_trampolinePool + g_trampolineOffset;
    g_trampolineOffset += kTrampolineSlotSize;
    std::memset(slot, 0xCC, kTrampolineSlotSize);
    return slot;
}

void WriteJmpRel32(uint8_t* at, uintptr_t destination)
{
    const uintptr_t nextIp = reinterpret_cast<uintptr_t>(at) + kJmpRel32Size;
    const int32_t rel = static_cast<int32_t>(destination - nextIp);
    at[0] = 0xE9;
    std::memcpy(at + 1, &rel, sizeof(rel));
}

} // namespace

bool Detour_Install(
    InlineDetour* outDetour,
    const char* name,
    uintptr_t targetVA,
    void* detourFunc,
    const uint8_t* expectedPrologue,
    size_t stealLen)
{
    if (outDetour == nullptr || name == nullptr || detourFunc == nullptr) {
        return false;
    }

    std::memset(outDetour, 0, sizeof(*outDetour));
    outDetour->name = name;
    outDetour->targetVA = targetVA;
    outDetour->detourFunc = detourFunc;
    outDetour->stealLen = stealLen;

    if (stealLen < kJmpRel32Size || stealLen > sizeof(outDetour->originalBytes)) {
        HookLog("ERROR [%s]: invalid stealLen=%u (must be 5..16)", name, static_cast<unsigned>(stealLen));
        return false;
    }

    uint8_t* target = reinterpret_cast<uint8_t*>(targetVA);

    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(target, &mbi, sizeof(mbi)) == 0 || mbi.State != MEM_COMMIT) {
        HookLog("ERROR [%s]: target 0x%08lX is not committed memory", name, static_cast<unsigned long>(targetVA));
        return false;
    }

    std::memcpy(outDetour->originalBytes, target, stealLen);

    if (expectedPrologue != nullptr && std::memcmp(outDetour->originalBytes, expectedPrologue, stealLen) != 0) {
        HookLog("ERROR [%s]: prologue mismatch at 0x%08lX (got %02X %02X %02X %02X %02X, expected %02X %02X %02X %02X %02X)",
                name,
                static_cast<unsigned long>(targetVA),
                outDetour->originalBytes[0], outDetour->originalBytes[1], outDetour->originalBytes[2],
                outDetour->originalBytes[3], outDetour->originalBytes[4],
                expectedPrologue[0], expectedPrologue[1], expectedPrologue[2],
                expectedPrologue[3], expectedPrologue[4]);
        return false;
    }

    uint8_t* trampoline = AllocTrampolineSlot();
    if (trampoline == nullptr) {
        HookLog("ERROR [%s]: VirtualAlloc failed for trampoline", name);
        return false;
    }

    std::memcpy(trampoline, outDetour->originalBytes, stealLen);

    // Relocate a leading 5-byte relative CALL (E8) or JMP (E9) if present at offset 0.
    if (stealLen == kJmpRel32Size && (trampoline[0] == 0xE8 || trampoline[0] == 0xE9)) {
        int32_t origRel = 0;
        std::memcpy(&origRel, outDetour->originalBytes + 1, sizeof(origRel));
        const uintptr_t origDest = targetVA + kJmpRel32Size + static_cast<uintptr_t>(origRel);
        const int32_t newRel = static_cast<int32_t>(origDest - (reinterpret_cast<uintptr_t>(trampoline) + kJmpRel32Size));
        std::memcpy(trampoline + 1, &newRel, sizeof(newRel));
    }

    WriteJmpRel32(trampoline + stealLen, targetVA + stealLen);
    FlushInstructionCache(GetCurrentProcess(), trampoline, stealLen + kJmpRel32Size);

    DWORD oldProtect = 0;
    if (!VirtualProtect(target, stealLen, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        HookLog("ERROR [%s]: VirtualProtect(RWX) failed (err=%lu)", name, static_cast<unsigned long>(GetLastError()));
        return false;
    }

    WriteJmpRel32(target, reinterpret_cast<uintptr_t>(detourFunc));
    for (size_t i = kJmpRel32Size; i < stealLen; ++i) {
        target[i] = 0x90; // NOP
    }

    DWORD dummyProtect = 0;
    VirtualProtect(target, stealLen, oldProtect, &dummyProtect);
    FlushInstructionCache(GetCurrentProcess(), target, stealLen);

    outDetour->trampoline = trampoline;
    outDetour->installed = true;

    HookLog("HOOKED  %-26s @ 0x%08lX -> 0x%08lX (trampoline=0x%08lX, stolen=%u bytes)",
            name,
            static_cast<unsigned long>(targetVA),
            static_cast<unsigned long>(reinterpret_cast<uintptr_t>(detourFunc)),
            static_cast<unsigned long>(reinterpret_cast<uintptr_t>(trampoline)),
            static_cast<unsigned>(stealLen));
    return true;
}

bool Detour_Remove(InlineDetour* detour)
{
    if (detour == nullptr || !detour->installed) {
        return false;
    }

    uint8_t* target = reinterpret_cast<uint8_t*>(detour->targetVA);
    DWORD oldProtect = 0;
    if (!VirtualProtect(target, detour->stealLen, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return false;
    }

    std::memcpy(target, detour->originalBytes, detour->stealLen);

    DWORD dummyProtect = 0;
    VirtualProtect(target, detour->stealLen, oldProtect, &dummyProtect);
    FlushInstructionCache(GetCurrentProcess(), target, detour->stealLen);

    detour->installed = false;
    HookLog("UNHOOK  %-26s @ 0x%08lX restored",
            detour->name,
            static_cast<unsigned long>(detour->targetVA));
    return true;
}
