#include "game/resolve/resolve.h"

#include "cdc/cdcSys/Allocator.h"
#include <cstring>

namespace cdc {
// 0x005d9c30 (PDB: 0x005dc770 / ?FatalError@cdc@@YAXPBDZZ)
extern void FatalError(const char* fmt, ...);
} // namespace cdc

// 0x0045c390 (returns global cdc::MSFileSystem* interface)
extern void* GetResolveFileSystem();

namespace {

constexpr int kResolveHeaderVersion = 0xe;

// Retail MSFileSystem wrapper calls (at 0x0045c390)
cdc::FileRequest* FileSystem_RequestRead(cdc::FileReceiver* receiver, const char* fileName, unsigned int offset)
{
    void* fs = GetResolveFileSystem();
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using RequestFn = cdc::FileRequest*(__thiscall*)(void*, cdc::FileReceiver*, const char*, unsigned int);
    RequestFn fn = reinterpret_cast<RequestFn>(vt[0x00 / sizeof(void*)]);
    return fn(fs, receiver, fileName, offset);
}

unsigned int FileSystem_GetSpecialisationMask()
{
    void* fs = GetResolveFileSystem();
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using SpecFn = unsigned int(__thiscall*)(void*);
    SpecFn fn = reinterpret_cast<SpecFn>(vt[0x14 / sizeof(void*)]);
    return fn(fs);
}

struct ResolveFileHeader {
    int version;
    int numSections;
    SectionInfo sections[1];
};

struct SpecIndexPair {
    uint16_t rawIndex;
    uint16_t mappedIndex;
};

} // namespace

ResolveObject* ResolveObject::s_pLastObject = nullptr; // 0x01138808

namespace Resolve {

cdc::HeapAllocator* s_resolveHeap = nullptr; // 0x0113880c
static bool s_initResolve = true;            // 0x00f177d0
extern cdc::HeapAllocator* s_heapAllocator;  // 0x01159d00 (cdc::Alloc::s_heapAllocator)

} // namespace Resolve

// 0x005b9b60 (PDB: 0x005bc4d0 / ??0ResolveObject@@QAE@PBD@Z)
ResolveObject::ResolveObject(const char* fileName)
    : m_pRequest(nullptr)
    , m_pRecord(nullptr)
    , m_pNext(s_pLastObject)
    , m_compositeSpecMask(0)
    , m_pFileName(nullptr)
{
    s_pLastObject = this;
    const size_t nameLen = std::strlen(fileName) + 1;
    m_pFileName = static_cast<char*>(cdc::Alloc::Default()->Alloc(nameLen, cdc::kMemTagDefault));
    std::memcpy(m_pFileName, fileName, nameLen);
}

// 0x005b9c10 (PDB: 0x005bc580 / ??1ResolveObject@@UAE@XZ)
ResolveObject::~ResolveObject()
{
    cdc::Alloc::Default()->Free(m_pFileName);
    if (s_pLastObject == this) {
        s_pLastObject = m_pNext;
        return;
    }
    for (ResolveObject* cur = s_pLastObject; cur != nullptr; cur = cur->m_pNext) {
        if (cur->m_pNext == this) {
            cur->m_pNext = m_pNext;
            return;
        }
    }
}

// 0x005b9ae0 (PDB: 0x005bc450 / ?InMemory@ResolveObject@@QBE_NH@Z)
bool ResolveObject::InMemory(int pointerVal) const
{
    if (m_pRecord == nullptr) {
        return false;
    }
    for (int i = 0; i < m_pRecord->m_numEntries; ++i) {
        const SectionRecordEntry& rec = m_pRecord->m_entries[i];
        if (rec.handle == 0xffffffffu) {
            continue;
        }
        ResolveSection* section = ResolveSection::s_pSection[rec.type];
        const int base = reinterpret_cast<int>(section->GetBasePointer(rec.handle));
        if (base == 0) {
            continue;
        }
        const int size = static_cast<int>(section->GetSize(rec.handle));
        if (pointerVal >= base && pointerVal < base + size) {
            return true;
        }
    }
    return false;
}

// 0x005ba920 (PDB: 0x005bd290 / ?Release@SectionRecord@@QAEXXZ)
void SectionRecord::Release()
{
    for (int i = 0; i < m_numEntries; ++i) {
        const SectionRecordEntry& rec = m_entries[i];
        if (rec.type != SECTION_EMPTY && rec.handle != 0xffffffffu) {
            ResolveSection::s_pSection[rec.type]->ReleaseResource(rec.handle);
        }
    }
    delete[] m_entries;
    cdc::Alloc::Default()->Free(this);
}

// 0x004693a0 (PDB: 0x0055d060 / ?ReceiveStarted@ResolveReceiver@@UAEXPAVFileRequest@cdc@@I@Z)
void ResolveReceiver::ReceiveStarted(cdc::FileRequest* request, unsigned int size)
{
    (void)request;
    (void)size;
}

// 0x005ba670 (PDB: 0x005bcfe0 / ?ReceiveDone@ResolveReceiver@@UAEXPAVFileRequest@cdc@@@Z)
void ResolveReceiver::ReceiveDone(cdc::FileRequest* request)
{
    m_pObject->m_pRecord = m_pReleaseRecord;

    for (int i = 0; i < m_numSections; ++i) {
        if ((m_section[i].flags & 1u) == 0) {
            ResolveSection::s_pSection[m_section[i].type]->HandleResourceReady(m_rtrID[i], m_section[i]);
        }
    }

    if (!m_reload && m_retFunc != nullptr) {
        ResolveSection* rootSec = ResolveSection::s_pSection[m_section[0].type];
        void* basePtr = rootSec->GetBasePointer(m_rtrID[0]);
        m_retFunc(basePtr, m_retData, m_retData2, m_pObject);
    }

    request->Release();
    m_pObject->m_pRequest = nullptr;
    delete this;
}

// 0x005ba720 (PDB: 0x005bd090 / ?ReceiveCancelled@ResolveReceiver@@UAEXPAVFileRequest@cdc@@@Z)
void ResolveReceiver::ReceiveCancelled(cdc::FileRequest* request)
{
    if (m_state != 0) {
        if (m_resolveList != nullptr) {
            delete[] reinterpret_cast<uint8_t*>(m_resolveList);
        }
        for (int i = 0; i < m_numSections; ++i) {
            const unsigned int handle = m_rtrID[i];
            if (handle == 0xffffffffu) {
                continue;
            }
            ResolveSection* section = ResolveSection::s_pSection[m_section[i].type];
            if (i >= m_sectionIndex && (m_section[i].flags & 1u) == 0) {
                section->HandleResourceCancel(handle);
            } else {
                section->ReleaseResource(handle);
            }
        }
        if (m_pReleaseRecord != nullptr) {
            delete[] m_pReleaseRecord->m_entries;
            cdc::Alloc::Default()->Free(m_pReleaseRecord);
        }
    }
    request->Release();
    delete this;
}

// 0x005ba990 (PDB: 0x005bd300 / ??_GResolveReceiver@@UAEPAXI@Z)
ResolveReceiver::~ResolveReceiver()
{
    cdc::Alloc::Default()->Free(m_section);
    cdc::Alloc::Default()->Free(m_rtrID);
}

// 0x005b9c70 (PDB: 0x005bc5e0 / ?ReceiveData@ResolveReceiver@@UAEIPBDII@Z)
unsigned int ResolveReceiver::ReceiveData(const char* data, unsigned int dataSize, unsigned int offset)
{
    (void)offset;
    unsigned int remaining = dataSize;
    const char* cursor = data;

    while (remaining != 0) {
        unsigned int consumed = 0;

        switch (m_state) {
        case 0: {
            const ResolveFileHeader* hdr = reinterpret_cast<const ResolveFileHeader*>(cursor);
            if (hdr->version != kResolveHeaderVersion) {
                cdc::FatalError("Wrong mkloadob version data %x, code %x\nrebuild needed\n", hdr->version, kResolveHeaderVersion);
            }

            m_numSections = hdr->numSections;
            m_section = static_cast<SectionInfo*>(
                cdc::Alloc::Default()->Alloc(m_numSections * sizeof(SectionInfo), cdc::kMemTagDefault));
            m_rtrID = static_cast<unsigned int*>(
                cdc::Alloc::Default()->Alloc(m_numSections * sizeof(unsigned int), cdc::kMemTagDefault));
            std::memcpy(m_section, hdr->sections, m_numSections * sizeof(SectionInfo));
            m_rtrID[0] = 0xffffffffu;

            const unsigned int specMask = FileSystem_GetSpecialisationMask();
            SpecIndexPair* prevMap = nullptr;
            SpecIndexPair* nextMap = nullptr;
            int numPrevMapped = 0;
            int numNextMapped = 0;
            int numMatched = 0;
            int prevSectionIdx = 0;

            if (m_reload) {
                prevMap = reinterpret_cast<SpecIndexPair*>(new uint8_t[m_numSections * sizeof(SpecIndexPair)]);
                nextMap = reinterpret_cast<SpecIndexPair*>(new uint8_t[m_numSections * sizeof(SpecIndexPair)]);
            }

            unsigned int compositeMask = 0xffffffffu;
            for (int i = 0; i < m_numSections; ++i) {
                compositeMask &= m_section[i].specMask;
                if ((m_section[i].specMask & specMask) == specMask) {
                    if (m_reload) {
                        if ((m_section[i].specMask & m_previousSpecMask) == m_previousSpecMask) {
                            ++prevSectionIdx;
                        } else {
                            nextMap[numNextMapped].rawIndex = static_cast<uint16_t>(numMatched);
                            nextMap[numNextMapped].mappedIndex = static_cast<uint16_t>(i);
                            ++numNextMapped;
                        }
                    }
                    m_rtrID[i] = 0xffffffffu;
                    ++numMatched;
                } else {
                    m_rtrID[i] = 0u;
                    m_section[i].flags |= 1u;
                    if (m_reload && (m_section[i].specMask & m_previousSpecMask) == m_previousSpecMask) {
                        if (ResolveSection::s_pSection[m_section[i].type]->CanUpdate()) {
                            prevMap[numPrevMapped].rawIndex = static_cast<uint16_t>(prevSectionIdx);
                            prevMap[numPrevMapped].mappedIndex = static_cast<uint16_t>(i);
                            ++numPrevMapped;
                        } else {
                            const SectionRecordEntry& prevRec = m_pPreviousRecord->m_entries[prevSectionIdx];
                            if (prevRec.type != SECTION_EMPTY && prevRec.handle != 0xffffffffu) {
                                ResolveSection::s_pSection[prevRec.type]->ReleaseResource(prevRec.handle);
                            }
                        }
                        ++prevSectionIdx;
                    }
                }
            }

            m_pObject->m_compositeSpecMask = compositeMask;

            SectionRecord* record = static_cast<SectionRecord*>(
                cdc::Alloc::Default()->Alloc(sizeof(SectionRecord), cdc::kMemTagDefault));
            if (record != nullptr) {
                record->m_numEntries = numMatched;
                record->m_entries = reinterpret_cast<SectionRecordEntry*>(
                    new uint8_t[numMatched * sizeof(SectionRecordEntry)]);
            }
            m_pReleaseRecord = record;

            for (int i = 0; i < numPrevMapped; ++i) {
                const SectionInfo& prevSec = m_section[prevMap[i].mappedIndex];
                int j = 0;
                for (; j < numNextMapped; ++j) {
                    const SectionInfo& nextSec = m_section[nextMap[j].mappedIndex];
                    if (prevSec.id == nextSec.id && prevSec.type == nextSec.type) {
                        ResolveSection* secHandler = ResolveSection::s_pSection[nextSec.type];
                        const uint16_t nextIdx = nextMap[j].mappedIndex;
                        const unsigned int reusedHandle = m_pPreviousRecord->m_entries[prevMap[i].rawIndex].handle;
                        secHandler->UpdateResourceA(reusedHandle, m_section[nextIdx].id, static_cast<unsigned int>(m_section[nextIdx].size));
                        m_rtrID[nextIdx] = reusedHandle;
                        m_section[nextIdx].flags &= static_cast<uint8_t>(~1u);
                        break;
                    }
                }
                if (j == numNextMapped) {
                    const SectionRecordEntry& prevRec = m_pPreviousRecord->m_entries[prevMap[i].rawIndex];
                    if (prevRec.type != SECTION_EMPTY && prevRec.handle != 0xffffffffu) {
                        ResolveSection::s_pSection[prevRec.type]->ReleaseResource(prevRec.handle);
                    }
                }
            }

            if (m_reload) {
                delete[] reinterpret_cast<uint8_t*>(prevMap);
                delete[] reinterpret_cast<uint8_t*>(nextMap);
            }

            int recordWriteIdx = 0;
            int prevReadIdx = 0;
            for (int i = 0; i < m_numSections; ++i) {
                ResolveSection* secHandler = ResolveSection::s_pSection[m_section[i].type];
                if (m_rtrID[i] == 0xffffffffu) {
                    if (m_reload && (m_section[i].specMask & m_previousSpecMask) == m_previousSpecMask) {
                        m_rtrID[i] = m_pPreviousRecord->m_entries[prevReadIdx++].handle;
                        m_section[i].flags |= 1u;
                    } else {
                        bool alreadyLoaded = false;
                        m_rtrID[i] = secHandler->StartResource(
                            m_section[i].id,
                            m_section[i].versionID,
                            static_cast<unsigned int>(m_section[i].size),
                            alreadyLoaded);
                        m_section[i].flags = static_cast<uint8_t>((m_section[i].flags & ~1u) | (alreadyLoaded ? 1u : 0u));
                    }
                    m_pReleaseRecord->m_entries[recordWriteIdx].type = m_section[i].type;
                    m_pReleaseRecord->m_entries[recordWriteIdx].handle = m_rtrID[i];
                    ++recordWriteIdx;
                } else {
                    if ((m_section[i].specMask & specMask) == specMask) {
                        m_pReleaseRecord->m_entries[recordWriteIdx].type = m_section[i].type;
                        m_pReleaseRecord->m_entries[recordWriteIdx].handle = m_rtrID[i];
                        ++recordWriteIdx;
                    } else {
                        m_rtrID[i] = 0xffffffffu;
                    }
                    if (m_reload && (m_section[i].specMask & m_previousSpecMask) == m_previousSpecMask) {
                        ++prevReadIdx;
                    }
                }
            }

            consumed = 8u + static_cast<unsigned int>(m_numSections) * sizeof(SectionInfo);
            m_state = 1;
            m_sectionIndex = 0;
            m_resolvePtr = nullptr;

            if (m_reload) {
                if (m_pPreviousRecord != nullptr) {
                    delete[] reinterpret_cast<uint8_t*>(m_pPreviousRecord->m_entries);
                    cdc::Alloc::Default()->Free(m_pPreviousRecord);
                }
            } else if (m_retPointer != nullptr) {
                ResolveSection* rootSec = ResolveSection::s_pSection[m_section[0].type];
                *m_retPointer = rootSec->GetBasePointer(m_rtrID[0]);
            }
            break;
        }

        case 1: {
            m_state = 2;
            unsigned int skipBytes = 0;
            while (m_sectionIndex < m_numSections && (m_section[m_sectionIndex].flags & 1u) != 0) {
                const SectionInfo& sec = m_section[m_sectionIndex];
                skipBytes += static_cast<unsigned int>(sec.size) + ((sec.packedLen >> 8) * sizeof(Relocation));
                ++m_sectionIndex;
            }
            if (m_sectionIndex == m_numSections) {
                m_state = 7;
            }
            if (skipBytes > remaining) {
                return dataSize + (skipBytes - remaining);
            }
            consumed = skipBytes;
            break;
        }

        case 2: {
            m_resolveLen = static_cast<int>(m_section[m_sectionIndex].packedLen >> 8);
            m_state = 3;
            break;
        }

        case 3: {
            if (m_resolvePtr == nullptr) {
                if (m_resolveLen != 0) {
                    m_resolveList = static_cast<SectionResolveList*>(
                        cdc::Alloc::Default()->Alloc(4u + static_cast<unsigned int>(m_resolveLen) * sizeof(Relocation),
                                                       cdc::kMemTagDefault));
                    m_resolveList->numRelocations = m_resolveLen;
                    m_resolveLen *= static_cast<int>(sizeof(Relocation));
                    m_resolvePtr = reinterpret_cast<char*>(m_resolveList->relocation);
                } else {
                    m_resolveList = nullptr;
                }
            }

            if (static_cast<unsigned int>(m_resolveLen) > remaining) {
                std::memcpy(m_resolvePtr, cursor, remaining);
                m_resolveLen -= static_cast<int>(remaining);
                m_resolvePtr += remaining;
                consumed = remaining;
            } else {
                const unsigned int remReloc = static_cast<unsigned int>(m_resolveLen);
                std::memcpy(m_resolvePtr, cursor, remReloc);
                consumed = remReloc;
                m_state = 5;
                m_bodyLen = m_section[m_sectionIndex].size;
                if (m_bodyLen == 0) {
                    ++m_sectionIndex;
                    if (m_resolveList != nullptr) {
                        cdc::Alloc::Default()->Free(m_resolveList);
                    }
                    m_resolveList = nullptr;
                    m_resolvePtr = nullptr;
                    m_state = (m_sectionIndex < m_numSections) ? 1 : 7;
                }
            }
            break;
        }

        case 4: {
            if (m_resolvePtr == nullptr) {
                m_resolveLen *= static_cast<int>(sizeof(Relocation));
                m_resolvePtr = reinterpret_cast<char*>(&m_state);
            }
            if (static_cast<unsigned int>(m_resolveLen) > remaining) {
                m_resolveLen -= static_cast<int>(remaining);
                consumed = remaining;
            } else {
                consumed = static_cast<unsigned int>(m_resolveLen);
                m_state = 6;
                m_bodyLen = m_section[m_sectionIndex].size;
                if (m_bodyLen == 0) {
                    ++m_sectionIndex;
                    if (m_sectionIndex < m_numSections) {
                        m_resolvePtr = nullptr;
                        m_state = 1;
                    } else {
                        m_state = 7;
                    }
                }
            }
            break;
        }

        case 5: {
            const SectionInfo& secInfo = m_section[m_sectionIndex];
            ResolveSection* secHandler = ResolveSection::s_pSection[secInfo.type];
            const unsigned int toRead = (remaining > static_cast<unsigned int>(m_bodyLen))
                ? static_cast<unsigned int>(m_bodyLen)
                : remaining;
            const unsigned int secOffset = static_cast<unsigned int>(secInfo.size - m_bodyLen);
            consumed = secHandler->HandleResourceData(m_rtrID[m_sectionIndex], cursor, toRead, secOffset);
            m_bodyLen -= static_cast<int>(consumed);

            if (consumed < toRead) {
                return static_cast<unsigned int>(cursor - data) + consumed;
            }

            if (m_bodyLen == 0) {
                const uint32_t sectionBase = reinterpret_cast<uint32_t>(secHandler->GetBasePointer(m_rtrID[m_sectionIndex]));
                if (m_resolveList != nullptr && m_resolveList->numRelocations != 0) {
                    for (int i = 0; i < m_resolveList->numRelocations; ++i) {
                        const Relocation& rel = m_resolveList->relocation[i];
                        uint32_t* patchPtr = reinterpret_cast<uint32_t*>(sectionBase + rel.offset);
                        const uint16_t relType = rel.typeAndSectionInfo & 7u;
                        const uint16_t relTarget = rel.typeAndSectionInfo >> 3;

                        switch (relType) {
                        case 0: {
                            const SectionInfo& targetSec = m_section[relTarget];
                            const uint32_t targetBase = reinterpret_cast<uint32_t>(
                                ResolveSection::s_pSection[targetSec.type]->GetBasePointer(m_rtrID[relTarget]));
                            *patchPtr += targetBase;
                            break;
                        }
                        case 1: {
                            *patchPtr = ResolveSection::s_pSection[relTarget]->FindResourceA(static_cast<int>(*patchPtr));
                            break;
                        }
                        case 2: {
                            const int key = static_cast<int>((static_cast<uint32_t>(rel.typeSpecific) << 16) | (*patchPtr & 0xffffu));
                            const unsigned int foundId = ResolveSection::s_pSection[relTarget]->FindResourceA(key);
                            *patchPtr = (*patchPtr & 0xffff0000u) | foundId;
                            break;
                        }
                        case 3: {
                            ResolveSection* targetHandler = ResolveSection::s_pSection[relTarget];
                            const unsigned int foundHandle = targetHandler->FindResourceA(static_cast<int>(*patchPtr));
                            *patchPtr = reinterpret_cast<uint32_t>(targetHandler->GetBasePointer(foundHandle));
                            break;
                        }
                        default:
                            break;
                        }
                    }
                }

                secHandler->HandleResourceEnd(m_rtrID[m_sectionIndex], m_section[m_sectionIndex]);
                ++m_sectionIndex;
                cdc::Alloc::Default()->Free(m_resolveList);
                m_resolveList = nullptr;
                m_resolvePtr = nullptr;
                m_state = (m_sectionIndex < m_numSections) ? 1 : 7;
            }
            break;
        }

        case 6: {
            if (static_cast<unsigned int>(m_bodyLen) > remaining) {
                m_bodyLen -= static_cast<int>(remaining);
                consumed = remaining;
            } else {
                consumed = static_cast<unsigned int>(m_bodyLen);
                ++m_sectionIndex;
                if (m_sectionIndex < m_numSections) {
                    m_resolvePtr = nullptr;
                    m_state = 1;
                } else {
                    m_state = 7;
                }
            }
            break;
        }

        default:
            break;
        }

        remaining -= consumed;
        cursor += consumed;
    }

    return dataSize;
}

namespace Resolve {

// 0x005baa00 (PDB: 0x005bd370 / ?Load@Resolve@@YAPAVResolveObject@@PBDP6AXPAX11PAV2@@Z11PAPAX@Z)
ResolveObject* Load(
    const char* fileName,
    void (*retFunc)(void*, void*, void*, ResolveObject*),
    void* retData,
    void* retData2,
    void** retPointer)
{
    if (s_initResolve) {
        if (!cdc::Alloc::s_initialized) {
            cdc::Alloc::Init();
        }
        s_resolveHeap = s_heapAllocator;
        ResolveSection::Init();
        s_initResolve = false;
    }

    ResolveObject* obj = new ResolveObject(fileName);
    ResolveReceiver* receiver = new ResolveReceiver();
    if (receiver != nullptr) {
        std::memset(reinterpret_cast<uint8_t*>(receiver) + sizeof(cdc::FileReceiver), 0,
                    sizeof(ResolveReceiver) - sizeof(cdc::FileReceiver));
        receiver->m_pObject = obj;
        receiver->m_reload = false;
        receiver->m_retFunc = retFunc;
        receiver->m_retData = retData;
        receiver->m_retData2 = retData2;
        receiver->m_retPointer = retPointer;
    }

    obj->m_pRequest = FileSystem_RequestRead(receiver, fileName, 0);
    obj->m_pRequest->AddRef();
    return obj;
}

// 0x005baaf0 (PDB: 0x005bd460 / ?Release@Resolve@@YAXPAPAVResolveObject@@@Z)
void Release(ResolveObject** ppObject)
{
    ResolveObject* obj = *ppObject;
    if (obj != nullptr) {
        if (obj->m_pRecord != nullptr) {
            obj->m_pRecord->Release();
            obj->m_pRecord = nullptr;
        }
        delete obj;
    }
    *ppObject = nullptr;
}

// 0x005ba7f0 (PDB: 0x005bd160 / ?Cancel@Resolve@@YAXPAPAVResolveObject@@@Z)
void Cancel(ResolveObject** ppObject)
{
    ResolveObject* obj = *ppObject;
    if (obj != nullptr) {
        obj->m_pRequest->Cancel();
        obj->m_pRequest->Release();
        obj->m_pRequest = nullptr;
        delete obj;
    }
    *ppObject = nullptr;
}

// 0x005ba820 (PDB: 0x005bd190 / ?InMemory@Resolve@@YA_NPAVResolveObject@@H@Z)
bool InMemory(ResolveObject* pObject, int pointerVal)
{
    return pObject->InMemory(pointerVal);
}

// 0x005ba840 (PDB: 0x005bd1b0 / ?IsLoaded@Resolve@@YA_NPAVResolveObject@@@Z)
bool IsLoaded(ResolveObject* pObject)
{
    return pObject->m_pRequest == nullptr;
}

// 0x005ba860 (PDB: 0x005bd1d0 / ?ChangeSpecialisation@Resolve@@YAXII@Z)
void ChangeSpecialisation(unsigned int oldSpecMask, unsigned int newSpecMask)
{
    if (oldSpecMask == newSpecMask) {
        return;
    }

    const unsigned int changedMask = oldSpecMask ^ newSpecMask;
    for (ResolveObject* obj = ResolveObject::s_pLastObject; obj != nullptr; obj = obj->m_pNext) {
        if ((changedMask & (~obj->m_compositeSpecMask)) == 0) {
            continue;
        }

        ResolveReceiver* receiver = new ResolveReceiver();
        if (receiver != nullptr) {
            std::memset(reinterpret_cast<uint8_t*>(receiver) + sizeof(cdc::FileReceiver), 0,
                        sizeof(ResolveReceiver) - sizeof(cdc::FileReceiver));
            receiver->m_pObject = obj;
            receiver->m_reload = true;
            receiver->m_pPreviousRecord = obj->m_pRecord;
            receiver->m_previousSpecMask = newSpecMask;
        }

        obj->m_pRequest = FileSystem_RequestRead(receiver, obj->m_pFileName, 0);
        obj->m_pRequest->AddRef();
    }
}

} // namespace Resolve
