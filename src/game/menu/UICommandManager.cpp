// ============================================================================
// game/menu/UICommandManager.cpp — Retail-verified decompilation of
// game/menu/UICommandManager.obj
// Retail trl.exe range: 0x004e8d90..0x004e9069 (9 functions, 697 B)
// PDB module: game/menu/UICommandManager.obj (tr7.pdb stream 307, delta -0x1560)
// ============================================================================

#include "game/menu/UICommandManager.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_CommandStack      = 0x011136e8; // cdc::Array<UICommandData>
constexpr uintptr_t kAddr_MemTrackSrc0      = 0x01159cec;
constexpr uintptr_t kAddr_MemTrackSrc1      = 0x01159cf0;
constexpr uintptr_t kAddr_MemTrackDst0      = 0x01159ce4;
constexpr uintptr_t kAddr_MemTrackDst1      = 0x01159ce8;
constexpr uintptr_t kAddr_MemMgrInitialized = 0x01159cf4;
constexpr uintptr_t kAddr_MemMgrInstance    = 0x01159cfc;

// PDB TI: 0x9c11 / size: 0x0c (12 bytes)
struct CommandArray {
    uint32_t m_size; // 0x00
    uint32_t m_cap;  // 0x04
    union {
        uint32_t m_tag;                          // 0x08 (when m_cap == 0)
        UICommandManager::UICommandData* m_data; // 0x08 (when m_cap != 0)
    };
};
static_assert(sizeof(CommandArray) == 0x0c, "CommandArray size mismatch");

inline CommandArray& GetCommandStack()
{
    return *reinterpret_cast<CommandArray*>(kAddr_CommandStack);
}

inline void Call_MemMgr_Init()
{
    reinterpret_cast<void (*)()>(0x005d9a00)();
}

inline void* Call_MemMgr_Alloc(uint32_t bytes, uint32_t tag)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitialized) == 0) {
        Call_MemMgr_Init();
    }
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using AllocFn = void* (__thiscall*)(void*, uint32_t, uint32_t);
    return reinterpret_cast<AllocFn>(vtable[0x34 / 4])(mgr, bytes, tag);
}

inline void Call_MemMgr_Free(void* ptr)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitialized) == 0) {
        Call_MemMgr_Init();
    }
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using FreeFn = void (__thiscall*)(void*, void*);
    reinterpret_cast<FreeFn>(vtable[0x38 / 4])(mgr, ptr);
}

inline void Call_UIScreen_CloseTo(void* userData)
{
    reinterpret_cast<void (*)(void*)>(0x004f71a0)(userData);
}

inline void Call_UIScreen_CloseCurrent()
{
    reinterpret_cast<void (*)()>(0x004f7b10)();
}

inline void Call_UI_SetDynamicText(int slot, void* text)
{
    reinterpret_cast<void (*)(int, void*)>(0x004f7570)(slot, text);
}

inline void* Call_UI_GetDynamicText(int slot)
{
    return reinterpret_cast<void* (*)(int)>(0x004f7590)(slot);
}

// 0x004e8db0 (PDB: 0x004ea310) — cdc::ArrayImpl<UICommandData>::_ucopy
static void CommandArray_UCopy(
    UICommandManager::UICommandData* dst,
    const UICommandManager::UICommandData* first,
    const UICommandManager::UICommandData* last)
{
    while (first != last) {
        if (dst != nullptr) {
            *dst = *first;
        }
        ++dst;
        ++first;
    }
}

// 0x004e8ef0 (PDB: 0x004ea450) — cdc::ArrayImpl<UICommandData>::reserve
static void CommandArray_Reserve(CommandArray& arr, uint32_t newCap)
{
    if (newCap <= arr.m_cap) {
        return;
    }

    uint32_t tag = (arr.m_cap == 0) ? arr.m_tag : 0u;
    uint32_t track0 = *reinterpret_cast<uint32_t*>(kAddr_MemTrackSrc0);
    if (track0 != 0) {
        *reinterpret_cast<uint32_t*>(kAddr_MemTrackDst0) = track0;
        *reinterpret_cast<uint32_t*>(kAddr_MemTrackDst1) = *reinterpret_cast<uint32_t*>(kAddr_MemTrackSrc1);
    }

    auto* newBuf = static_cast<UICommandManager::UICommandData*>(
        Call_MemMgr_Alloc(newCap * sizeof(UICommandManager::UICommandData), tag));

    CommandArray_UCopy(newBuf, arr.m_data, arr.m_data + arr.m_size);

    if (arr.m_cap != 0) {
        Call_MemMgr_Free(arr.m_data);
    }

    arr.m_data = newBuf;
    arr.m_cap = newCap;
}

} // anonymous namespace

// 0x004e8d90 (PDB: 0x004ea2f0)
void UICommandCloseScreenFn(void* userData)
{
    if (userData != nullptr) {
        Call_UIScreen_CloseTo(userData);
    } else {
        Call_UIScreen_CloseCurrent();
    }
}

namespace UICommandManager {

// 0x004e8df0 (PDB: 0x004ea350)
void PopCommand()
{
    CommandArray& stack = GetCommandStack();
    if (stack.m_size == 0) {
        return;
    }

    UICommandData& top = stack.m_data[stack.m_size - 1];
    Call_UI_SetDynamicText(0x12, top.titleText);
    Call_UI_SetDynamicText(0x13, top.bodyText);
    Call_UI_SetDynamicText(0x14, top.yesText);
    Call_UI_SetDynamicText(0x15, top.noText);

    if (stack.m_size > 0) {
        --stack.m_size;
    }
}

// 0x004e8e50 (PDB: 0x004ea3b0)
void ExecuteTopYesFn()
{
    CommandArray& stack = GetCommandStack();
    if (stack.m_size == 0) {
        return;
    }
    UICommandData& top = stack.m_data[stack.m_size - 1];
    if (top.yesFn != nullptr) {
        top.yesFn(top.yesData);
    }
}

// 0x004e8e80 (PDB: 0x004ea3e0)
void ExecuteTopNoFn()
{
    CommandArray& stack = GetCommandStack();
    if (stack.m_size == 0) {
        return;
    }
    UICommandData& top = stack.m_data[stack.m_size - 1];
    if (top.noFn != nullptr) {
        top.noFn(top.noData);
    }
}

// 0x004e8eb0 (PDB: 0x004ea410)
void Process()
{
    CommandArray& stack = GetCommandStack();
    if (stack.m_size == 0) {
        return;
    }
    UICommandData& top = stack.m_data[stack.m_size - 1];
    if (top.processFn != nullptr) {
        if (top.processFn(top.processParam) != 0) {
            top.processFn = nullptr;
        }
    }
}

// 0x004e8fa0 (PDB: 0x004ea500)
void Init()
{
    CommandArray_Reserve(GetCommandStack(), 8);
}

// 0x004e8fb0 (PDB: 0x004ea510)
void PushCommand(
    UICommandCallback yesFn,
    void* yesData,
    UICommandCallback noFn,
    void* noData,
    UICommandProcessFn processFn,
    int processParam)
{
    UICommandData cmd;
    cmd.yesFn        = yesFn;
    cmd.yesData      = yesData;
    cmd.noFn         = noFn;
    cmd.noData       = noData;
    cmd.processFn    = processFn;
    cmd.processParam = processParam;
    cmd.titleText    = Call_UI_GetDynamicText(0x12);
    cmd.bodyText     = Call_UI_GetDynamicText(0x13);
    cmd.yesText      = Call_UI_GetDynamicText(0x14);
    cmd.noText       = Call_UI_GetDynamicText(0x15);

    CommandArray& stack = GetCommandStack();
    if (stack.m_size == stack.m_cap) {
        uint32_t nextCap = (stack.m_cap > 0) ? (stack.m_cap * 2) : 1u;
        CommandArray_Reserve(stack, nextCap);
    }

    UICommandData* slot = &stack.m_data[stack.m_size];
    if (slot != nullptr) {
        *slot = cmd;
    }
    ++stack.m_size;
}

} // namespace UICommandManager
