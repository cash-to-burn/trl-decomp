#pragma once

#ifndef GAME_RESOLVE_DTPDATASECTION_H
#define GAME_RESOLVE_DTPDATASECTION_H

#include "game/resolve/resolvesection.h"
#include <cstddef>
#include <cstdint>

constexpr int MAX_DTP_DATA_IDS = 0x8000;

// Header layout verified in retail 0x005b9860..0x005b9a3a (size: 0x10 before payload)
struct DTPData {
    /* 0x00 */ int16_t refCount;
    /* 0x02 */ uint16_t type;
    /* 0x04 */ uint8_t awaitingData;
    /* 0x05 */ uint8_t pad05[11];
};
static_assert(sizeof(DTPData) == 0x10, "DTPData header size mismatch");
static_assert(offsetof(DTPData, awaitingData) == 0x04, "DTPData::awaitingData offset mismatch");

// PDB TI: 0x7f5a / size: 0x04 / vtable: 0x00f06010 (??_7DTPDataSection@@6B@)
class DTPDataSection : public ResolveSection {
public:
    DTPDataSection();                                                                                         // 0x005b9a20 (PDB: 0x005bc390)
    virtual ~DTPDataSection();                                                                                // 0x005b9a40 (PDB: 0x005bc3b0)

    unsigned int StartResource(int id, unsigned short type, unsigned int size, bool& loaded) override;          // 0x005b9860 (PDB: 0x005bc1d0)
    void ReleaseResource(unsigned int handle) override;                                                         // 0x005b9950 (PDB: 0x005bc260)
    unsigned int HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset) override; // 0x005b98f0 (PDB: 0x005bc2a0)
    void HandleResourceEnd(unsigned int handle, const SectionInfo& info) override;                              // 0x004693a0 (PDB: 0x0055d060)
    void HandleResourceCancel(unsigned int handle) override;                                                    // 0x005b9950 (PDB: 0x005bc260)
    void HandleResourceReady(unsigned int handle, const SectionInfo& info) override;                            // 0x005b9930 (PDB: 0x005bc2e0)
    void* GetBasePointer(unsigned int handle) override;                                                         // 0x005b99c0 (PDB: 0x005bc330)
    unsigned int GetSize(unsigned int handle) override;                                                         // 0x005b9990 (PDB: 0x005bc300)
    unsigned int GetRefCount(unsigned int handle) override;                                                     // 0x005b9a00 (PDB: 0x005bc370)
    unsigned int FindResourceA(int id) override;                                                                // 0x0044efa0 (PDB: 0x004502c0)

    // 0x005b99e0 (PDB: 0x005bc350 / ?GetPointer@DTPDataSection@@SAPAXI@Z)
    static void* GetPointer(unsigned int handle);

    static DTPData* s_dtpData[MAX_DTP_DATA_IDS]; // 0x01118808
};
static_assert(sizeof(DTPDataSection) == 0x04, "DTPDataSection size must be 0x04");

#endif // GAME_RESOLVE_DTPDATASECTION_H
