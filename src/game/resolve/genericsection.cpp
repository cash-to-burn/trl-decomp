#include "game/resolve/genericsection.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/resolve/resolve.h"
#include <cstring>

// 0x005b9a70 (PDB: 0x005bc3e0 / ?StartResource@GenericSection@@UAEIHGIAA_N@Z)
unsigned int GenericSection::StartResource(int id, unsigned short type, unsigned int size, bool& loaded)
{
    (void)id;
    (void)type;
    loaded = false;
    cdc::Allocator* heap = reinterpret_cast<cdc::Allocator*>(Resolve::s_resolveHeap);
    return reinterpret_cast<unsigned int>(heap->Alloc(size, cdc::kMemTagDefault));
}

// 0x005b9ac0 (PDB: 0x005bc430 / ?ReleaseResource@GenericSection@@UAEXI@Z)
void GenericSection::ReleaseResource(unsigned int handle)
{
    cdc::Allocator* heap = reinterpret_cast<cdc::Allocator*>(Resolve::s_resolveHeap);
    heap->Free(reinterpret_cast<void*>(handle));
}

// 0x005b9a90 (PDB: 0x005bc400 / ?HandleResourceData@GenericSection@@UAEHIPBDII@Z)
unsigned int GenericSection::HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset)
{
    std::memcpy(reinterpret_cast<uint8_t*>(handle) + offset, pData, dataSize);
    return dataSize;
}

// 0x004693a0 (PDB: 0x0055d060 / ?HandleResourceEnd@GenericSection@@UAEXIABUSectionInfo@@@Z)
void GenericSection::HandleResourceEnd(unsigned int handle, const SectionInfo& info)
{
    (void)handle;
    (void)info;
}

// 0x005b9ac0 (PDB: 0x005bc430 / ?HandleResourceCancel@GenericSection@@UAEXI@Z)
void GenericSection::HandleResourceCancel(unsigned int handle)
{
    ReleaseResource(handle);
}

// 0x0044efa0 (PDB: 0x004502c0 / ?GetBasePointer@GenericSection@@UAEPAXI@Z)
void* GenericSection::GetBasePointer(unsigned int handle)
{
    return reinterpret_cast<void*>(handle);
}

// 0x005b9ad0 (PDB: 0x005bc440 / ?GetSize@GenericSection@@UAEII@Z)
unsigned int GenericSection::GetSize(unsigned int handle)
{
    cdc::Allocator* heap = reinterpret_cast<cdc::Allocator*>(Resolve::s_resolveHeap);
    return heap->PtrSize(reinterpret_cast<const void*>(handle));
}

// 0x005bab40 (PDB: 0x005bd4b0 / ?GetRefCount@GenericSection@@UAEII@Z)
unsigned int GenericSection::GetRefCount(unsigned int handle)
{
    (void)handle;
    return 1;
}

// 0x0044efa0 (PDB: 0x004502c0 / ?FindResourceA@GenericSection@@UAEIH@Z)
unsigned int GenericSection::FindResourceA(int id)
{
    return static_cast<unsigned int>(id);
}
