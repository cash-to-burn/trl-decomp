// ============================================================================
// game/menu/UIMemoryManager.cpp — Retail-verified decompilation of
// game/menu/UIMemoryManager.obj
// Retail trl.exe range: 0x004f3220..0x004f36ad (13 live functions + 2 /OPT:REF)
// PDB module: game/menu/UIMemoryManager.obj (tr7.pdb stream 288, delta -0x1810)
// ============================================================================

#include "game/menu/UIMemoryManager.h"

namespace UIMemoryManager {

namespace {

constexpr uintptr_t kAddr_UseMainPool       = 0x00f16cec; // uint8_t
constexpr uintptr_t kAddr_UseLinearAlloc    = 0x00f16ced; // uint8_t
constexpr uintptr_t kAddr_MainPool          = 0x00f16cf4; // LinearMemoryManager
constexpr uintptr_t kAddr_HudPool           = 0x00f16d20; // LinearMemoryManager
constexpr uintptr_t kAddr_MemMgrInitialized = 0x01159cf4; // uint8_t
constexpr uintptr_t kAddr_MemMgrInstance    = 0x01159cfc; // Allocator*
constexpr uintptr_t kAddr_AlignedMemMgr     = 0x01159d00; // AlignedAllocator*

inline LinearMemoryManager& MainPool()
{
    return *reinterpret_cast<LinearMemoryManager*>(kAddr_MainPool);
}

inline LinearMemoryManager& HudPool()
{
    return *reinterpret_cast<LinearMemoryManager*>(kAddr_HudPool);
}

inline LinearMemoryManager& ActivePool()
{
    return (*reinterpret_cast<uint8_t*>(kAddr_UseMainPool) != 0) ? MainPool() : HudPool();
}

inline void EnsureMemMgrInit()
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitialized) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00)();
    }
}

inline void* Call_MemMgr_Alloc(int size, int tag)
{
    EnsureMemMgrInit();
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using AllocFn = void* (__thiscall*)(void*, int, int);
    return reinterpret_cast<AllocFn>(vtable[0x34 / 4])(mgr, size, tag);
}

inline void* Call_AlignedMemMgr_Alloc(int align, int size, int tag)
{
    EnsureMemMgrInit();
    void* mgr = *reinterpret_cast<void**>(kAddr_AlignedMemMgr);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using AllocFn = void* (__thiscall*)(void*, int, int, int);
    return reinterpret_cast<AllocFn>(vtable[0x5c / 4])(mgr, align, size, tag);
}

inline void Call_MemMgr_Free(void* ptr)
{
    EnsureMemMgrInit();
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using FreeFn = void (__thiscall*)(void*, void*);
    reinterpret_cast<FreeFn>(vtable[0x38 / 4])(mgr, ptr);
}

} // anonymous namespace

// 0x004f3220 (PDB: 0x004f4a30)
void* LinearMemoryManager::Alloc(int size, int alignMode)
{
    uintptr_t alignMask = 0;
    if (alignMode == 1) {
        alignMask = 0x01u;
    } else if (alignMode == 2) {
        alignMask = 0x03u;
    } else if (alignMode == 3) {
        alignMask = 0x3fu;
    }

    uint8_t* ptr = currentFree;
    while ((reinterpret_cast<uintptr_t>(ptr) & alignMask) != 0) {
        ++size;
        ++ptr;
    }

    int avail = static_cast<int>(endMark - currentFree);
    if (size > avail) {
        return nullptr;
    }

    currentFree = ptr + size;
    return ptr;
}

// 0x004f3270 (PDB: 0x004f4a80)
void Init(int totalBytes)
{
    uint8_t* base = static_cast<uint8_t*>(Call_MemMgr_Alloc(totalBytes, 0));
    LinearMemoryManager& pool = MainPool();
    pool.markStack[0] = base;
    if (base != nullptr) {
        pool.currentFree = base;
        pool.topIndex = 0;
        pool.endMark = base + totalBytes;
    }
}

// 0x004f32c0 (PDB: 0x004f4ad0)
void InitHUD(int totalBytes)
{
    uint8_t* base = static_cast<uint8_t*>(Call_MemMgr_Alloc(totalBytes, 0));
    LinearMemoryManager& pool = HudPool();
    pool.markStack[0] = base;
    if (base != nullptr) {
        pool.currentFree = base;
        pool.topIndex = 0;
        pool.endMark = base + totalBytes;
    }
}

// 0x004f3310 (PDB: 0x004f4b20)
void Destroy()
{
    LinearMemoryManager& pool = MainPool();
    if (pool.topIndex == -1) {
        return;
    }
    pool.topIndex = -1;
    pool.currentFree = nullptr;
    pool.endMark = nullptr;
    Call_MemMgr_Free(pool.markStack[0]);
    pool.markStack[0] = nullptr;
}

// 0x004f3370 (PDB: 0x004f4b80)
void DestroyHUD()
{
    LinearMemoryManager& pool = HudPool();
    while (pool.topIndex > 0) {
        pool.currentFree = pool.markStack[pool.topIndex];
        --pool.topIndex;
    }
    if (pool.topIndex != -1) {
        pool.currentFree = nullptr;
        pool.endMark = nullptr;
        pool.topIndex = -1;
        Call_MemMgr_Free(pool.markStack[0]);
        pool.markStack[0] = nullptr;
    }
}

// 0x004f33f0 (PDB: 0x004f4c00)
void SetMemoryMode(int mode)
{
    *reinterpret_cast<uint8_t*>(kAddr_UseMainPool) = (mode == 1) ? 1 : 0;
}

// 0x004f3400 (PDB: 0x004f4c10)
void SetHeapAlloc(bool useHeap)
{
    *reinterpret_cast<uint8_t*>(kAddr_UseLinearAlloc) = useHeap ? 0 : 1;
}

// 0x004f3410 (PDB: 0x004f4c20)
void PushMark()
{
    LinearMemoryManager& pool = ActivePool();
    if (pool.topIndex < 7) {
        ++pool.topIndex;
        pool.markStack[pool.topIndex] = pool.currentFree;
    }
}

// 0x004f3460 (PDB: 0x004f4c70)
void PopMark()
{
    LinearMemoryManager& pool = ActivePool();
    if (pool.topIndex > 0) {
        pool.currentFree = pool.markStack[pool.topIndex];
        --pool.topIndex;
    } else {
        pool.currentFree = pool.markStack[0];
    }
}

// 0x004f34c0 (PDB: 0x004f4cd0)
void PopAllMarks()
{
    LinearMemoryManager& pool = ActivePool();
    while (pool.topIndex > 0) {
        pool.currentFree = pool.markStack[pool.topIndex];
        --pool.topIndex;
    }
}

// 0x004f3520 (PDB: 0x004f4d30)
void* Alloc(int size, int alignMode)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_UseLinearAlloc) != 0) {
        return ActivePool().Alloc(size, alignMode);
    }

    switch (alignMode) {
        case 0:
            return Call_MemMgr_Alloc(size, 0);
        case 1:
            return Call_AlignedMemMgr_Alloc(2, size, 0);
        case 2:
        case 3:
            return Call_AlignedMemMgr_Alloc(4, size, 0);
        default:
            return nullptr;
    }
}

// 0x004f35f0 (PDB: 0x004f4e00)
bool IsHeapAlloced(const void* ptr)
{
    if (ptr == nullptr) {
        return false;
    }
    const LinearMemoryManager& pool = ActivePool();
    const uint8_t* p = static_cast<const uint8_t*>(ptr);
    bool inPool = (pool.topIndex >= 0 && p >= pool.markStack[0] && p < pool.endMark);
    return !inPool;
}

// PDB: 0x004f4e80 (/OPT:REF stripped in retail trl.exe)
int MemoryUsed()
{
    const LinearMemoryManager& pool = ActivePool();
    if (pool.topIndex >= 0 && pool.currentFree != nullptr) {
        return static_cast<int>(pool.currentFree - pool.markStack[0]);
    }
    return 0;
}

// PDB: 0x004f4eb0 (/OPT:REF stripped in retail trl.exe)
int MemoryFree()
{
    const LinearMemoryManager& pool = ActivePool();
    if (pool.topIndex >= 0 && pool.endMark != nullptr && pool.currentFree != nullptr) {
        return static_cast<int>(pool.endMark - pool.currentFree);
    }
    return 0;
}

// 0x004f3670 (PDB: 0x004f4ee0)
int MemoryTotal()
{
    const LinearMemoryManager& pool = ActivePool();
    if (pool.topIndex >= 0 && pool.endMark != nullptr) {
        return static_cast<int>(pool.endMark - pool.markStack[0]);
    }
    return 0;
}

} // namespace UIMemoryManager
