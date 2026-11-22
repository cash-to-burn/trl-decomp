#pragma once

#ifndef GAME_RESOLVE_SHADERLIBSECTION_H
#define GAME_RESOLVE_SHADERLIBSECTION_H

#include "game/resolve/resolvesection.h"
#include <cstddef>
#include <cstdint>

namespace cdc {
class IShaderLib;
struct ShaderLibData;
} // namespace cdc

// PDB TI: 0x857c / size: 0x10
struct ShaderDBEntry {
    union {
        cdc::IShaderLib* pShaderLib;
        cdc::ShaderLibData* pShaderLibData;
    };
    /* 0x04 */ unsigned int refCount;
    /* 0x08 */ unsigned int size;
    /* 0x0c */ bool isPending;
    /* 0x0d */ uint8_t pad0d[3];
};
static_assert(sizeof(ShaderDBEntry) == 0x10, "ShaderDBEntry size mismatch");
static_assert(offsetof(ShaderDBEntry, refCount) == 0x04, "ShaderDBEntry::refCount offset mismatch");
static_assert(offsetof(ShaderDBEntry, size) == 0x08, "ShaderDBEntry::size offset mismatch");
static_assert(offsetof(ShaderDBEntry, isPending) == 0x0c, "ShaderDBEntry::isPending offset mismatch");

// PDB TI: 0x858d / size: 0x04 / vtable: 0x00f0617c (??_7ShaderLibSection@@6B@)
class ShaderLibSection : public ResolveSection {
public:
    unsigned int StartResource(int id, unsigned short type, unsigned int size, bool& loaded) override;          // 0x005bb4f0 (PDB: 0x005bde60)
    void ReleaseResource(unsigned int handle) override;                                                         // 0x005bb3a0 (PDB: 0x005bdd10)
    unsigned int HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset) override; // 0x005bb1b0 (PDB: 0x005bdb20)
    void HandleResourceEnd(unsigned int handle, const SectionInfo& info) override;                              // 0x005bb210 (PDB: 0x005bdb80)
    void HandleResourceCancel(unsigned int handle) override;                                                    // 0x005bb3f0 (PDB: 0x005bdd60)
    void* GetBasePointer(unsigned int handle) override;                                                         // 0x005bb270 (PDB: 0x005bdbe0)
    unsigned int GetSize(unsigned int handle) override;                                                         // 0x005bb2b0 (PDB: 0x005bdc20)
    unsigned int GetRefCount(unsigned int handle) override;                                                     // 0x005bb2f0 (PDB: 0x005bdc60)
    unsigned int FindResourceA(int id) override;                                                                // 0x0044efa0 (PDB: 0x004502c0)
};
static_assert(sizeof(ShaderLibSection) == 0x04, "ShaderLibSection size must be 0x04");

#endif // GAME_RESOLVE_SHADERLIBSECTION_H
