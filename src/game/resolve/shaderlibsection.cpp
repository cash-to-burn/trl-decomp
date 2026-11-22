#include "game/resolve/shaderlibsection.h"

#include "cdc/cdcSys/Allocator.h"
#include <algorithm>
#include <cstring>

// RenderDevice retrieved via 0x00418730 (g_pRenderDevice at 0x0100270c)
extern void* GetRenderDevice(); // 0x00418730

namespace {

// Prime bucket sizes used by ShaderLibDB::resize (retail 0x00f061d8..0x00f06248)
constexpr unsigned int kHashPrimes[28] = {
    53u, 97u, 193u, 389u, 769u, 1543u, 3079u, 6151u, 12289u, 24593u,
    49157u, 98317u, 196613u, 393241u, 786433u, 1572869u, 3145739u,
    6291469u, 12582917u, 25165843u, 50331653u, 100663319u, 201326611u,
    402653189u, 805306457u, 1610612741u, 3221225473u, 4294967291u
};

void* RenderDevice_CreateShaderLib(unsigned int size)
{
    void* dev = GetRenderDevice();
    void* const* vt = *reinterpret_cast<void* const**>(dev);
    using CreateFn = void*(__thiscall*)(void*, unsigned int, int, const char*);
    CreateFn fn = reinterpret_cast<CreateFn>(vt[0xa8 / sizeof(void*)]);
    return fn(dev, size, 4, "");
}

void RenderDevice_CancelShaderLib(void* shaderLibData)
{
    void* dev = GetRenderDevice();
    void* const* vt = *reinterpret_cast<void* const**>(dev);
    using CancelFn = void(__thiscall*)(void*, void*);
    CancelFn fn = reinterpret_cast<CancelFn>(vt[0xac / sizeof(void*)]);
    fn(dev, shaderLibData);
}

cdc::IShaderLib* RenderDevice_CommitShaderLib(void* shaderLibData)
{
    void* dev = GetRenderDevice();
    void* const* vt = *reinterpret_cast<void* const**>(dev);
    using CommitFn = cdc::IShaderLib*(__thiscall*)(void*, void*);
    CommitFn fn = reinterpret_cast<CommitFn>(vt[0xb4 / sizeof(void*)]);
    return fn(dev, shaderLibData);
}

void ShaderLib_Release(cdc::IShaderLib* lib)
{
    void* const* vt = *reinterpret_cast<void* const**>(lib);
    using ReleaseFn = void(__thiscall*)(cdc::IShaderLib*);
    ReleaseFn fn = reinterpret_cast<ReleaseFn>(vt[0x08 / sizeof(void*)]);
    fn(lib);
}

struct ShaderDBNode {
    /* 0x00 */ ShaderDBNode* next;
    /* 0x04 */ unsigned int key;
    /* 0x08 */ ShaderDBEntry value;
};
static_assert(sizeof(ShaderDBNode) == 0x18, "ShaderDBNode size mismatch");

class ShaderLibHashMap {
public:
    /* 0x00 */ unsigned int m_numBuckets;
    /* 0x04 */ unsigned int m_arraySize;
    /* 0x08 */ ShaderDBNode** m_buckets;
    /* 0x0c */ unsigned int m_count;

    ShaderLibHashMap() : m_numBuckets(0), m_arraySize(0), m_buckets(nullptr), m_count(0)
    {
        Init(kHashPrimes[0]);
    }

    ~ShaderLibHashMap()
    {
        Clear();
        if (m_buckets != nullptr) {
            cdc::Alloc::Default()->Free(m_buckets);
            m_buckets = nullptr;
        }
    }

    // 0x005bb360? (PDB: 0x005bdca0 / HashTable::Init)
    void Init(unsigned int bucketCount)
    {
        m_numBuckets = bucketCount;
        m_arraySize = bucketCount;
        m_buckets = static_cast<ShaderDBNode**>(
            cdc::Alloc::Default()->Alloc(bucketCount * sizeof(ShaderDBNode*), cdc::kMemTagDefault));
        for (unsigned int i = 0; i < m_numBuckets; ++i) {
            m_buckets[i] = nullptr;
        }
        m_count = 0;
    }

    // 0x005baf20 (PDB: 0x005bd890 / HashTable::NewNode)
    ShaderDBNode* NewNode(ShaderDBNode* nextNode, unsigned int key, const ShaderDBEntry& val)
    {
        ShaderDBNode* node = static_cast<ShaderDBNode*>(
            cdc::Alloc::Default()->Alloc(sizeof(ShaderDBNode), cdc::kMemTagDefault));
        if (node != nullptr) {
            node->next = nextNode;
            node->key = key;
            node->value = val;
        }
        return node;
    }

    ShaderDBNode* FindNode(unsigned int key) const
    {
        if (m_numBuckets == 0 || m_buckets == nullptr) {
            return nullptr;
        }
        const unsigned int bucket = key % m_numBuckets;
        for (ShaderDBNode* node = m_buckets[bucket]; node != nullptr; node = node->next) {
            if (node->key == key) {
                return node;
            }
        }
        return nullptr;
    }

    // 0x005bb0c0 (PDB: 0x005bda30 / HashTable::resize)
    void Resize(unsigned int minBuckets)
    {
        if (minBuckets <= m_numBuckets) {
            return;
        }
        const unsigned int* found = std::lower_bound(kHashPrimes, kHashPrimes + 28, minBuckets);
        const unsigned int newCount = (found == kHashPrimes + 28) ? 0xfffffffbu : *found;
        if (newCount <= m_numBuckets) {
            return;
        }

        ShaderDBNode** newBuckets = static_cast<ShaderDBNode**>(
            cdc::Alloc::Default()->Alloc(newCount * sizeof(ShaderDBNode*), cdc::kMemTagDefault));
        for (unsigned int i = 0; i < newCount; ++i) {
            newBuckets[i] = nullptr;
        }

        ShaderDBNode** oldBuckets = m_buckets;
        const unsigned int oldCount = m_numBuckets;
        m_numBuckets = newCount;
        m_arraySize = newCount;
        m_buckets = newBuckets;

        for (unsigned int i = 0; i < oldCount; ++i) {
            while (oldBuckets[i] != nullptr) {
                ShaderDBNode* node = oldBuckets[i];
                oldBuckets[i] = node->next;
                const unsigned int b = node->key % newCount;
                node->next = newBuckets[b];
                newBuckets[b] = node;
            }
        }

        if (oldBuckets != nullptr) {
            cdc::Alloc::Default()->Free(oldBuckets);
        }
    }

    // 0x005bb450 (PDB: 0x005bddc0 / HashMap::operator[])
    ShaderDBEntry& GetOrInsert(unsigned int key)
    {
        ShaderDBNode* existing = FindNode(key);
        if (existing != nullptr) {
            return existing->value;
        }
        if (m_count + 1 > m_numBuckets) {
            Resize(m_count + 1);
        }
        const unsigned int bucket = key % m_numBuckets;
        ShaderDBEntry empty{};
        ShaderDBNode* node = NewNode(m_buckets[bucket], key, empty);
        m_buckets[bucket] = node;
        ++m_count;
        return node->value;
    }

    // 0x005bafd0 (PDB: 0x005bd940 / HashTable::erase)
    void Erase(ShaderDBNode* target)
    {
        if (target == nullptr || m_numBuckets == 0) {
            return;
        }
        const unsigned int bucket = target->key % m_numBuckets;
        ShaderDBNode* head = m_buckets[bucket];
        if (head == target) {
            m_buckets[bucket] = head->next;
            cdc::Alloc::Default()->Free(head);
            --m_count;
            return;
        }
        ShaderDBNode* prev = head;
        while (prev != nullptr && prev->next != nullptr) {
            if (prev->next == target) {
                prev->next = target->next;
                cdc::Alloc::Default()->Free(target);
                --m_count;
                return;
            }
            prev = prev->next;
        }
    }

    // 0x005bb060 (PDB: 0x005bd9d0 / HashTable::clear)
    void Clear()
    {
        for (unsigned int i = 0; i < m_numBuckets; ++i) {
            ShaderDBNode* node = m_buckets[i];
            while (node != nullptr) {
                ShaderDBNode* next = node->next;
                cdc::Alloc::Default()->Free(node);
                node = next;
            }
            m_buckets[i] = nullptr;
        }
        m_count = 0;
    }
};

static unsigned int s_sizeLoaded = 0; // 0x01138838
static ShaderLibHashMap s_ShaderLibDB; // 0x0113883c

} // namespace

// 0x005bb4f0 (PDB: 0x005bde60 / ?StartResource@ShaderLibSection@@UAEIHGIAA_N@Z)
unsigned int ShaderLibSection::StartResource(int id, unsigned short type, unsigned int size, bool& loaded)
{
    (void)type;
    const unsigned int key = static_cast<unsigned int>(id);
    ShaderDBNode* existing = s_ShaderLibDB.FindNode(key);
    if (existing != nullptr) {
        ++existing->value.refCount;
        loaded = true;
        return key;
    }

    void* shaderLibData = RenderDevice_CreateShaderLib(size);
    ShaderDBEntry& entry = s_ShaderLibDB.GetOrInsert(key);
    entry.pShaderLib = static_cast<cdc::IShaderLib*>(shaderLibData);
    entry.refCount = 1;
    entry.size = size;
    entry.isPending = true;

    loaded = false;
    return key;
}

// 0x005bb1b0 (PDB: 0x005bdb20 / ?HandleResourceData@ShaderLibSection@@UAEHIPBDII@Z)
unsigned int ShaderLibSection::HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset)
{
    (void)offset;
    ShaderDBNode* node = s_ShaderLibDB.FindNode(handle);
    uint8_t* dst = reinterpret_cast<uint8_t*>(node->value.pShaderLibData) + s_sizeLoaded;
    std::memcpy(dst, pData, dataSize);
    s_sizeLoaded += dataSize;
    return dataSize;
}

// 0x005bb210 (PDB: 0x005bdb80 / ?HandleResourceEnd@ShaderLibSection@@UAEXIABUSectionInfo@@@Z)
void ShaderLibSection::HandleResourceEnd(unsigned int handle, const SectionInfo& info)
{
    (void)info;
    ShaderDBNode* node = s_ShaderLibDB.FindNode(handle);
    node->value.pShaderLib = RenderDevice_CommitShaderLib(node->value.pShaderLibData);
    node->value.isPending = false;
    s_sizeLoaded = 0;
}

// 0x005bb3a0 (PDB: 0x005bdd10 / ?ReleaseResource@ShaderLibSection@@UAEXI@Z)
void ShaderLibSection::ReleaseResource(unsigned int handle)
{
    ShaderDBNode* node = s_ShaderLibDB.FindNode(handle);
    --node->value.refCount;
    if (node->value.refCount == 0) {
        ShaderLib_Release(node->value.pShaderLib);
        s_ShaderLibDB.Erase(node);
    }
}

// 0x005bb3f0 (PDB: 0x005bdd60 / ?HandleResourceCancel@ShaderLibSection@@UAEXI@Z)
void ShaderLibSection::HandleResourceCancel(unsigned int handle)
{
    ShaderDBNode* node = s_ShaderLibDB.FindNode(handle);
    RenderDevice_CancelShaderLib(node->value.pShaderLibData);
    s_ShaderLibDB.Erase(node);
    s_sizeLoaded = 0;
}

// 0x005bb270 (PDB: 0x005bdbe0 / ?GetBasePointer@ShaderLibSection@@UAEPAXI@Z)
void* ShaderLibSection::GetBasePointer(unsigned int handle)
{
    return s_ShaderLibDB.FindNode(handle)->value.pShaderLib;
}

// 0x005bb2b0 (PDB: 0x005bdc20 / ?GetSize@ShaderLibSection@@UAEII@Z)
unsigned int ShaderLibSection::GetSize(unsigned int handle)
{
    return s_ShaderLibDB.FindNode(handle)->value.size;
}

// 0x005bb2f0 (PDB: 0x005bdc60 / ?GetRefCount@ShaderLibSection@@UAEII@Z)
unsigned int ShaderLibSection::GetRefCount(unsigned int handle)
{
    return s_ShaderLibDB.FindNode(handle)->value.refCount;
}

// 0x0044efa0 (PDB: 0x004502c0 / ?FindResourceA@ShaderLibSection@@UAEIH@Z)
unsigned int ShaderLibSection::FindResourceA(int id)
{
    return static_cast<unsigned int>(id);
}
