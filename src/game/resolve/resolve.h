#pragma once

#ifndef GAME_RESOLVE_RESOLVE_H
#define GAME_RESOLVE_RESOLVE_H

#include "cdc/cdcFile/FileSystem.h"
#include "game/resolve/resolvesection.h"
#include <cstddef>
#include <cstdint>

namespace cdc {
struct HeapAllocator;
} // namespace cdc

// PDB TI: 0x8622 / size: 0x08
struct Relocation {
    /* 0x00 */ uint16_t typeAndSectionInfo; // bits 0..2: relocation type, bits 3..15: section/type index
    /* 0x02 */ uint16_t typeSpecific;
    /* 0x04 */ unsigned int offset;
};
static_assert(sizeof(Relocation) == 0x08, "Relocation size mismatch");
static_assert(offsetof(Relocation, offset) == 0x04, "Relocation::offset offset mismatch");

// PDB TI: 0x8626 / size: 0x04 (plus numRelocations entries)
struct SectionResolveList {
    /* 0x00 */ int numRelocations;
    /* 0x04 */ Relocation relocation[1];
};
static_assert(offsetof(SectionResolveList, relocation) == 0x04, "SectionResolveList::relocation offset mismatch");

struct SectionRecordEntry {
    /* 0x00 */ unsigned int handle;
    /* 0x04 */ uint16_t type;
    /* 0x06 */ uint16_t pad06;
};
static_assert(sizeof(SectionRecordEntry) == 0x08, "SectionRecordEntry size mismatch");

// PDB TI: 0x85de / size: 0x08
struct SectionRecord {
    /* 0x00 */ SectionRecordEntry* m_entries;
    /* 0x04 */ int m_numEntries;

    // 0x005ba920 (PDB: 0x005bd290 / ?Release@SectionRecord@@QAEXXZ)
    void Release();
};
static_assert(sizeof(SectionRecord) == 0x08, "SectionRecord size mismatch");

// PDB TI: 0x8605 / size: 0x18 / vtable: 0x00f06088
class ResolveObject {
public:
    // 0x005b9b60 (PDB: 0x005bc4d0 / ??0ResolveObject@@QAE@PBD@Z)
    explicit ResolveObject(const char* fileName);
    // 0x005b9be0 (PDB: 0x005bc550) & 0x005b9c10 (PDB: 0x005bc580)
    virtual ~ResolveObject();

    // 0x005b9ae0 (PDB: 0x005bc450 / ?InMemory@ResolveObject@@QBE_NH@Z)
    bool InMemory(int pointerVal) const;

    static ResolveObject* s_pLastObject; // 0x01138808 (PDB seg 3:0x00229a68)

    /* 0x04 */ cdc::FileRequest* m_pRequest;
    /* 0x08 */ SectionRecord* m_pRecord;
    /* 0x0c */ ResolveObject* m_pNext;
    /* 0x10 */ unsigned int m_compositeSpecMask;
    /* 0x14 */ char* m_pFileName;
};
static_assert(sizeof(ResolveObject) == 0x18, "ResolveObject size mismatch");

// PDB TI: 0x861c / size: 0x44 / vtable: 0x00f060c4
class ResolveReceiver : public cdc::FileReceiver {
public:
    unsigned int ReceiveData(const char* data, unsigned int dataSize, unsigned int offset) override; // 0x005b9c70 (PDB: 0x005bc5e0)
    void ReceiveStarted(cdc::FileRequest* request, unsigned int size) override;                       // 0x004693a0 (PDB: 0x0055d060)
    void ReceiveDone(cdc::FileRequest* request) override;                                             // 0x005ba670 (PDB: 0x005bcfe0)
    void ReceiveCancelled(cdc::FileRequest* request) override;                                        // 0x005ba720 (PDB: 0x005bd090)
    ~ResolveReceiver() override;                                                                      // 0x005ba990 (PDB: 0x005bd300)

    /* 0x04 */ ResolveObject* m_pObject;
    /* 0x08 */ SectionRecord* m_pReleaseRecord;
    /* 0x0c */ bool m_reload;
    /* 0x0d */ uint8_t pad0d[3];
    /* 0x10 */ int m_state;
    /* 0x14 */ int m_numSections;
    /* 0x18 */ SectionInfo* m_section;
    /* 0x1c */ unsigned int* m_rtrID;
    /* 0x20 */ int m_sectionIndex;
    /* 0x24 */ int m_bodyLen;
    /* 0x28 */ int m_resolveLen;
    /* 0x2c */ char* m_resolvePtr;
    /* 0x30 */ SectionResolveList* m_resolveList;
    union {
        struct {
            /* 0x34 */ SectionRecord* m_pPreviousRecord;
            /* 0x38 */ unsigned int m_previousSpecMask;
        };
        struct {
            /* 0x34 */ void (*m_retFunc)(void*, void*, void*, ResolveObject*);
            /* 0x38 */ void* m_retData;
            /* 0x3c */ void* m_retData2;
            /* 0x40 */ void** m_retPointer;
        };
    };
};
static_assert(sizeof(ResolveReceiver) == 0x44, "ResolveReceiver size mismatch");

// PDB TI: 0x6f89
namespace Resolve {

extern cdc::HeapAllocator* s_resolveHeap; // 0x0113880c (PDB seg 3:0x00229a6c)

// 0x005baa00 (PDB: 0x005bd370 / ?Load@Resolve@@YAPAVResolveObject@@PBDP6AXPAX11PAV2@@Z11PAPAX@Z)
ResolveObject* Load(
    const char* fileName,
    void (*retFunc)(void*, void*, void*, ResolveObject*),
    void* retData,
    void* retData2,
    void** retPointer);

// 0x005baaf0 (PDB: 0x005bd460 / ?Release@Resolve@@YAXPAPAVResolveObject@@@Z)
void Release(ResolveObject** ppObject);

// 0x005ba7f0 (PDB: 0x005bd160 / ?Cancel@Resolve@@YAXPAPAVResolveObject@@@Z)
void Cancel(ResolveObject** ppObject);

// 0x005ba820 (PDB: 0x005bd190 / ?InMemory@Resolve@@YA_NPAVResolveObject@@H@Z)
bool InMemory(ResolveObject* pObject, int pointerVal);

// 0x005ba840 (PDB: 0x005bd1b0 / ?IsLoaded@Resolve@@YA_NPAVResolveObject@@@Z)
bool IsLoaded(ResolveObject* pObject);

// 0x005ba860 (PDB: 0x005bd1d0 / ?ChangeSpecialisation@Resolve@@YAXII@Z)
void ChangeSpecialisation(unsigned int oldSpecMask, unsigned int newSpecMask);

} // namespace Resolve

#endif // GAME_RESOLVE_RESOLVE_H
