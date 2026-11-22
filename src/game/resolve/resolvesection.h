#pragma once

#ifndef GAME_RESOLVE_RESOLVESECTION_H
#define GAME_RESOLVE_RESOLVESECTION_H

#include "common.h"

// TI 0x6f83
enum SectionType {
    SECTION_GENERAL = 0,
    SECTION_EMPTY = 1,
    SECTION_ANIMATION = 2,
    SECTION_PUSHBUFFER_WC = 3,
    SECTION_PUSHBUFFER = 4,
    SECTION_TEXTURE = 5,
    SECTION_WAVE = 6,
    SECTION_DTPDATA = 7,
    SECTION_SCRIPT = 8,
    SECTION_SHADERLIB = 9,
    NUM_SECTION_TYPES = 10
};

// TI 0x7f14 / size: 0x14
struct SectionInfo {
    int size;             // 0x00
    uint8_t type;         // 0x04 (SectionType)
    uint8_t flags;        // 0x05 (bit 0: skip, bit 1: __free)
    uint16_t versionID;   // 0x06
    uint32_t packedLen;   // 0x08 (bits 8..31: numRelocations)
    int id;               // 0x0c
    unsigned int specMask;// 0x10
};
static_assert(sizeof(SectionInfo) == 0x14, "SectionInfo size must be 0x14");
static_assert(offsetof(SectionInfo, id) == 0x0c, "SectionInfo::id offset mismatch");
static_assert(offsetof(SectionInfo, specMask) == 0x10, "SectionInfo::specMask offset mismatch");

// TI 0x7f3e / size: 0x04
class ResolveSection {
public:
    virtual unsigned int StartResource(int id, unsigned short type, unsigned int size, bool& loaded) = 0; // +0x00
    virtual void UpdateResourceA(unsigned int handle, int, unsigned int) { (void)handle; } // +0x04: 0x00613780 (PDB: 0x00450390)
    virtual void ReleaseResource(unsigned int handle) = 0;                  // +0x08
    virtual unsigned int HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset) = 0; // +0x0c
    virtual void HandleResourceEnd(unsigned int handle, const SectionInfo& info) = 0; // +0x10
    virtual void HandleResourceCancel(unsigned int handle) = 0;             // +0x14
    virtual void HandleResourceReady(unsigned int handle, const SectionInfo& info) { (void)handle; (void)info; } // +0x18: 0x004693a0 (PDB: 0x0055d060)
    virtual bool CanUpdate() { return false; }                              // +0x1c: 0x0042ef30 (PDB: 0x00450380)
    virtual void* GetBasePointer(unsigned int handle) = 0;                  // +0x20
    virtual unsigned int GetSize(unsigned int handle) = 0;                  // +0x24
    virtual unsigned int GetRefCount(unsigned int handle) = 0;              // +0x28
    virtual unsigned int FindResourceA(int id) = 0;                         // +0x2c

    // 0x005bab50 (PDB: 0x005bd4c0 / ?Init@ResolveSection@@SAXXZ)
    static void Init();
    static void Register(SectionType type, ResolveSection* pSection);
    static ResolveSection* Get(SectionType type);

    static ResolveSection* s_pSection[NUM_SECTION_TYPES]; // 0x01138810 (PDB seg 3:0x00229a70)
};
static_assert(sizeof(ResolveSection) == 0x04, "ResolveSection size must be 0x04");

// TI 0x85b3 / size: 0x04 / vtable: 0x00f060ec
class EmptySection : public ResolveSection {
public:
    unsigned int StartResource(int id, unsigned short type, unsigned int size, bool& loaded) override;          // 0x005bab20 (PDB: 0x005bd490)
    void ReleaseResource(unsigned int handle) override;                                                         // 0x00613790 (PDB: 0x00450370)
    unsigned int HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset) override; // 0x005bab30 (PDB: 0x005bd4a0)
    void HandleResourceEnd(unsigned int handle, const SectionInfo& info) override;                              // 0x004693a0 (PDB: 0x0055d060)
    void HandleResourceCancel(unsigned int handle) override;                                                    // 0x00613790 (PDB: 0x00450370)
    void* GetBasePointer(unsigned int handle) override;                                                         // 0x005da080 (PDB: 0x005de930)
    unsigned int GetSize(unsigned int handle) override;                                                         // 0x005da080 (PDB: 0x005de930)
    unsigned int GetRefCount(unsigned int handle) override;                                                     // 0x005bab40 (PDB: 0x005bd4b0)
    unsigned int FindResourceA(int id) override;                                                                // 0x005da080 (PDB: 0x005de930)
};
static_assert(sizeof(EmptySection) == 0x04, "EmptySection size must be 0x04");

// External section factories registered by ResolveSection::Init
extern ResolveSection* CreateTextureSection(); // 0x00403690 (PDB: 0x00403cb0)
extern ResolveSection* CreateWaveSection();    // 0x005c5930 (PDB: 0x005c7e90)

#endif // GAME_RESOLVE_RESOLVESECTION_H
