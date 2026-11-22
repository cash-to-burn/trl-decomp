#include "game/resolve/dtpdatasection.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/resolve/resolve.h"
#include <cstring>

namespace cdc {
// 0x005d9c30 (PDB: 0x005dc770 / ?FatalError@cdc@@YAXPBDZZ)
extern void FatalError(const char* fmt, ...);
} // namespace cdc

DTPData* DTPDataSection::s_dtpData[MAX_DTP_DATA_IDS] = {};

// 0x005b9a20 (PDB: 0x005bc390 / ??0DTPDataSection@@QAE@XZ)
DTPDataSection::DTPDataSection()
{
    std::memset(s_dtpData, 0, sizeof(s_dtpData));
}

// 0x005b9a40 (PDB: 0x005bc3b0 / ??_GDTPDataSection@@UAEPAXI@Z)
DTPDataSection::~DTPDataSection()
{
}

// 0x005b9860 (PDB: 0x005bc1d0 / ?StartResource@DTPDataSection@@UAEIHGIAA_N@Z)
unsigned int DTPDataSection::StartResource(int id, unsigned short type, unsigned int size, bool& loaded)
{
    if (static_cast<unsigned int>(id) >= static_cast<unsigned int>(MAX_DTP_DATA_IDS) || id <= 0) {
        cdc::FatalError("Out of range DTPData ID!");
    }

    DTPData* entry = s_dtpData[id];
    if (entry == nullptr) {
        cdc::Allocator* heap = reinterpret_cast<cdc::Allocator*>(Resolve::s_resolveHeap);
        entry = static_cast<DTPData*>(heap->Alloc(size + sizeof(DTPData), cdc::kMemTagDefault));
        s_dtpData[id] = entry;
        entry->type = type;
        entry->refCount = 1;
        entry->awaitingData = 1;
        loaded = false;
        return static_cast<unsigned int>(id);
    }

    ++entry->refCount;
    loaded = true;
    return static_cast<unsigned int>(id);
}

// 0x005b98f0 (PDB: 0x005bc2a0 / ?HandleResourceData@DTPDataSection@@UAEHIPBDII@Z)
unsigned int DTPDataSection::HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset)
{
    uint8_t* dst = reinterpret_cast<uint8_t*>(s_dtpData[handle] + 1) + offset;
    std::memcpy(dst, pData, dataSize);
    return dataSize;
}

// 0x004693a0 (PDB: 0x0055d060 / ?HandleResourceEnd@DTPDataSection@@UAEXIABUSectionInfo@@@Z)
void DTPDataSection::HandleResourceEnd(unsigned int handle, const SectionInfo& info)
{
    (void)handle;
    (void)info;
}

// 0x005b9930 (PDB: 0x005bc2e0 / ?HandleResourceReady@DTPDataSection@@UAEXIABUSectionInfo@@@Z)
void DTPDataSection::HandleResourceReady(unsigned int handle, const SectionInfo& info)
{
    (void)info;
    s_dtpData[handle]->awaitingData = 0;
}

// 0x005b9950 (PDB: 0x005bc260 / ?ReleaseResource@DTPDataSection@@UAEXI@Z)
void DTPDataSection::ReleaseResource(unsigned int handle)
{
    DTPData* entry = s_dtpData[handle];
    --entry->refCount;
    if (entry->refCount == 0) {
        cdc::Allocator* heap = reinterpret_cast<cdc::Allocator*>(Resolve::s_resolveHeap);
        heap->Free(s_dtpData[handle]);
        s_dtpData[handle] = nullptr;
    }
}

// 0x005b9950 (PDB: 0x005bc260 / ?HandleResourceCancel@DTPDataSection@@UAEXI@Z)
void DTPDataSection::HandleResourceCancel(unsigned int handle)
{
    ReleaseResource(handle);
}

// 0x005b9990 (PDB: 0x005bc300 / ?GetSize@DTPDataSection@@UAEII@Z)
unsigned int DTPDataSection::GetSize(unsigned int handle)
{
    DTPData* entry = s_dtpData[handle];
    if (entry == nullptr) {
        return 0;
    }
    cdc::Allocator* heap = reinterpret_cast<cdc::Allocator*>(Resolve::s_resolveHeap);
    return heap->PtrSize(entry);
}

// 0x005b99c0 (PDB: 0x005bc330 / ?GetBasePointer@DTPDataSection@@UAEPAXI@Z)
void* DTPDataSection::GetBasePointer(unsigned int handle)
{
    return s_dtpData[handle] + 1;
}

// 0x005b99e0 (PDB: 0x005bc350 / ?GetPointer@DTPDataSection@@SAPAXI@Z)
void* DTPDataSection::GetPointer(unsigned int handle)
{
    DTPData* entry = s_dtpData[handle];
    if (entry != nullptr && entry->awaitingData == 0) {
        return entry + 1;
    }
    return nullptr;
}

// 0x005b9a00 (PDB: 0x005bc370 / ?GetRefCount@DTPDataSection@@UAEII@Z)
unsigned int DTPDataSection::GetRefCount(unsigned int handle)
{
    DTPData* entry = s_dtpData[handle];
    if (entry != nullptr) {
        return static_cast<unsigned int>(entry->refCount);
    }
    return 0;
}

// 0x0044efa0 (PDB: 0x004502c0 / ?FindResourceA@DTPDataSection@@UAEIH@Z)
unsigned int DTPDataSection::FindResourceA(int id)
{
    return static_cast<unsigned int>(id);
}
