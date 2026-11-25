#include "game/menu/UIMemoryManager.h"

#include <cstring>

#include "cdc/cdcSys/Allocator.h"

namespace UIMemoryManager {

namespace {

static LinearMemoryManager s_mainMem = {};
static LinearMemoryManager s_hudMem = {};
static int s_memoryMode = 0; // 0=main, 1=HUD
static bool s_heapAlloc = false;

static LinearMemoryManager& ActivePool()
{
    return (s_memoryMode == 1) ? s_hudMem : s_mainMem;
}

} // anonymous namespace

// PDB: 0x004f4a30
void* LinearMemoryManager::Alloc(size_t size, size_t align)
{
    if (!m_base || size == 0) {
        return nullptr;
    }
    if (align < 4) {
        align = 4;
    }
    size_t aligned = (m_offset + (align - 1)) & ~(align - 1);
    if (aligned + size > m_totalSize) {
        return nullptr;
    }
    void* ptr = m_base + aligned;
    m_offset = aligned + size;
    return ptr;
}

// PDB: 0x004f4a80
void Init(size_t totalBytes)
{
    Destroy();
    if (totalBytes > 0) {
        s_mainMem.m_base = static_cast<uint8_t*>(cdc::Alloc::Default()->Alloc(totalBytes, cdc::kMemTagDefault));
        s_mainMem.m_totalSize = s_mainMem.m_base ? totalBytes : 0;
        s_mainMem.m_offset = 0;
        s_mainMem.m_markCount = 0;
    }
}

// PDB: 0x004f4ad0
void InitHUD(size_t totalBytes)
{
    DestroyHUD();
    if (totalBytes > 0) {
        s_hudMem.m_base = static_cast<uint8_t*>(cdc::Alloc::Default()->Alloc(totalBytes, cdc::kMemTagDefault));
        s_hudMem.m_totalSize = s_hudMem.m_base ? totalBytes : 0;
        s_hudMem.m_offset = 0;
        s_hudMem.m_markCount = 0;
    }
}

// PDB: 0x004f4b20
void Destroy()
{
    if (s_mainMem.m_base) {
        cdc::Alloc::Default()->Free(s_mainMem.m_base);
        s_mainMem.m_base = nullptr;
    }
    s_mainMem.m_totalSize = 0;
    s_mainMem.m_offset = 0;
    s_mainMem.m_markCount = 0;
}

// PDB: 0x004f4b80
void DestroyHUD()
{
    if (s_hudMem.m_base) {
        cdc::Alloc::Default()->Free(s_hudMem.m_base);
        s_hudMem.m_base = nullptr;
    }
    s_hudMem.m_totalSize = 0;
    s_hudMem.m_offset = 0;
    s_hudMem.m_markCount = 0;
}

// PDB: 0x004f4c00
void SetMemoryMode(int mode)
{
    s_memoryMode = mode;
}

// PDB: 0x004f4c10
void SetHeapAlloc(bool useHeap)
{
    s_heapAlloc = useHeap;
}

// PDB: 0x004f4c20
void PushMark()
{
    LinearMemoryManager& pool = ActivePool();
    if (pool.m_markCount < 8) {
        pool.m_marks[pool.m_markCount++] = pool.m_offset;
    }
}

// PDB: 0x004f4c70
void PopMark()
{
    LinearMemoryManager& pool = ActivePool();
    if (pool.m_markCount > 0) {
        pool.m_offset = pool.m_marks[--pool.m_markCount];
    }
}

// PDB: 0x004f4cd0
void PopAllMarks()
{
    LinearMemoryManager& pool = ActivePool();
    pool.m_markCount = 0;
    pool.m_offset = 0;
}

// PDB: 0x004f4d30
void* Alloc(size_t size)
{
    if (s_heapAlloc) {
        return cdc::Alloc::Default()->Alloc(size, cdc::kMemTagDefault);
    }
    void* p = ActivePool().Alloc(size, 16);
    if (!p) {
        p = cdc::Alloc::Default()->Alloc(size, cdc::kMemTagDefault);
    }
    return p;
}

// PDB: 0x004f4e00
bool IsHeapAlloced(const void* ptr)
{
    if (!ptr) {
        return false;
    }
    const uint8_t* p = static_cast<const uint8_t*>(ptr);
    if (s_mainMem.m_base && p >= s_mainMem.m_base && p < s_mainMem.m_base + s_mainMem.m_totalSize) {
        return false;
    }
    if (s_hudMem.m_base && p >= s_hudMem.m_base && p < s_hudMem.m_base + s_hudMem.m_totalSize) {
        return false;
    }
    return true;
}

// PDB: 0x004f4e80
size_t MemoryUsed()
{
    return ActivePool().m_offset;
}

// PDB: 0x004f4eb0
size_t MemoryFree()
{
    const LinearMemoryManager& pool = ActivePool();
    return (pool.m_totalSize >= pool.m_offset) ? (pool.m_totalSize - pool.m_offset) : 0;
}

// PDB: 0x004f4ee0
size_t MemoryTotal()
{
    return ActivePool().m_totalSize;
}

} // namespace UIMemoryManager
