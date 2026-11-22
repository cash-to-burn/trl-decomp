#pragma once

#ifndef GAME_RESOLVE_GENERICSECTION_H
#define GAME_RESOLVE_GENERICSECTION_H

#include "game/resolve/resolvesection.h"

// PDB TI: 0x85a2 / size: 0x04 / vtable: 0x00f0611c (??_7GenericSection@@6B@)
class GenericSection : public ResolveSection {
public:
    unsigned int StartResource(int id, unsigned short type, unsigned int size, bool& loaded) override;          // 0x005b9a70 (PDB: 0x005bc3e0)
    void ReleaseResource(unsigned int handle) override;                                                         // 0x005b9ac0 (PDB: 0x005bc430)
    unsigned int HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset) override; // 0x005b9a90 (PDB: 0x005bc400)
    void HandleResourceEnd(unsigned int handle, const SectionInfo& info) override;                              // 0x004693a0 (PDB: 0x0055d060)
    void HandleResourceCancel(unsigned int handle) override;                                                    // 0x005b9ac0 (PDB: 0x005bc430)
    void* GetBasePointer(unsigned int handle) override;                                                         // 0x0044efa0 (PDB: 0x004502c0)
    unsigned int GetSize(unsigned int handle) override;                                                         // 0x005b9ad0 (PDB: 0x005bc440)
    unsigned int GetRefCount(unsigned int handle) override;                                                     // 0x005bab40 (PDB: 0x005bd4b0)
    unsigned int FindResourceA(int id) override;                                                                // 0x0044efa0 (PDB: 0x004502c0)
};
static_assert(sizeof(GenericSection) == 0x04, "GenericSection size must be 0x04");

#endif // GAME_RESOLVE_GENERICSECTION_H
