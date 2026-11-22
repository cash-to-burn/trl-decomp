#ifndef GAME_RELOC_H
#define GAME_RELOC_H

#include <cstddef>
#include <cstdint>

// Windows PE data directory entry used by the retail script/event module relocator.
// Original: game/reloc.cpp (PDB size: 0x08)
struct PEDIRECTORYENTRY {
    /* 0x000 */ int dwVirtualAddress;
    /* 0x004 */ int dwSize;
};
static_assert(sizeof(PEDIRECTORYENTRY) == 0x08, "PEDIRECTORYENTRY size mismatch");

// Windows PE + Optional header layout parsed by reloc.obj.
// Original: game/reloc.cpp (PDB size: 0xc8)
struct PEHEADER {
    /* 0x000 */ int dwSignature;
    /* 0x004 */ uint16_t wMachine;
    /* 0x006 */ uint16_t nSections;
    /* 0x008 */ int dwTimeStamp;
    /* 0x00c */ int dwSymbolTable;
    /* 0x010 */ int dwSymbolTableEntries;
    /* 0x014 */ uint16_t wOptHeaderSize;
    /* 0x016 */ uint16_t wFlags;
    /* 0x018 */ uint16_t wMagic;
    /* 0x01a */ uint16_t wLinkerVersion;
    /* 0x01c */ int dwCodeSize;
    /* 0x020 */ int dwDataSize;
    /* 0x024 */ int dwBssSize;
    /* 0x028 */ int dwEntryPoint;
    /* 0x02c */ int dwCodeBase;
    /* 0x030 */ int dwDataBase;
    /* 0x034 */ int dwImageBase;
    /* 0x038 */ int dwSectionAlign;
    /* 0x03c */ int dwFileAlign;
    /* 0x040 */ int dwOsVersion;
    /* 0x044 */ int dwImageVersion;
    /* 0x048 */ int dwSubSystemVersion;
    /* 0x04c */ int dwReserved;
    /* 0x050 */ int dwImageSize;
    /* 0x054 */ int dwHeaderSize;
    /* 0x058 */ int dwChecksum;
    /* 0x05c */ uint16_t wSubSystem;
    /* 0x05e */ uint16_t wDLLFlags;
    /* 0x060 */ int dwStackSize;
    /* 0x064 */ int dwStackCommitSize;
    /* 0x068 */ int dwHeapSize;
    /* 0x06c */ int dwHeapCommitSize;
    /* 0x070 */ int dwReserved2;
    /* 0x074 */ int nTotalEntries;
    /* 0x078 */ PEDIRECTORYENTRY ExportDirectory;
    /* 0x080 */ PEDIRECTORYENTRY ImportDirectory;
    /* 0x088 */ PEDIRECTORYENTRY ResourceDirectory;
    /* 0x090 */ PEDIRECTORYENTRY ExceptionDirectory;
    /* 0x098 */ PEDIRECTORYENTRY SecurityDirectory;
    /* 0x0a0 */ PEDIRECTORYENTRY RelocationTable;
    /* 0x0a8 */ PEDIRECTORYENTRY DebugDirectory;
    /* 0x0b0 */ PEDIRECTORYENTRY DescriptionText;
    /* 0x0b8 */ PEDIRECTORYENTRY MachineSpecs;
    /* 0x0c0 */ PEDIRECTORYENTRY ThreadLocalStorage;
};
static_assert(sizeof(PEHEADER) == 0xc8, "PEHEADER size mismatch");

// Section header entry inside a PE module image.
// Original: game/reloc.cpp (PDB size: 0x28)
struct PESECTIONHEADER {
    /* 0x000 */ char aName[8];
    /* 0x008 */ int dwVirtualSize;
    /* 0x00c */ int dwVirtualAddress;
    /* 0x010 */ int dwImageSize;
    /* 0x014 */ int dwImageAddress;
    /* 0x018 */ int dwRelocationTable;
    /* 0x01c */ int dwLineNumTable;
    /* 0x020 */ uint16_t wRelocationTableEntries;
    /* 0x022 */ uint16_t wLineNumTableEntries;
    /* 0x024 */ int dwFlags;
};
static_assert(sizeof(PESECTIONHEADER) == 0x28, "PESECTIONHEADER size mismatch");

// Parsed view over an in-memory PE module.
// Original: game/reloc.cpp (PDB size: 0x10)
struct PEHANDLE {
    /* 0x000 */ PEHEADER* lpHeader;
    /* 0x004 */ PESECTIONHEADER* lpSectionTable;
    /* 0x008 */ int firstReloc;
    /* 0x00c */ int lpImage;
};
static_assert(sizeof(PEHANDLE) == 0x10, "PEHANDLE size mismatch");

// Base relocation page block header.
// Original: game/reloc.cpp (PDB size: 0x08)
struct PERELOCHEADER {
    /* 0x000 */ int dwVirtualAddress;
    /* 0x004 */ int dwSize;
};
static_assert(sizeof(PERELOCHEADER) == 0x08, "PERELOCHEADER size mismatch");

using RelocProc = void(*)(int);

// 0x00463b60 (PDB: 0x00465520 / ?GetRelativeAddress@@YAHPAUPEHANDLE@@H@Z)
uintptr_t GetRelativeAddress(PEHANDLE* handle, int rva);

// 0x00463ba0 (PDB: 0x00465560 / ?RelocatePage@@YAPAUPERELOCHEADER@@PAUPEHANDLE@@PAU1@H@Z)
PERELOCHEADER* RelocatePage(PEHANDLE* handle, PERELOCHEADER* relocHeader, int relocDelta);

// 0x00463e10 (PDB: 0x004657d0 / ?InvalidImport@@YAXXZ)
void InvalidImport();

// 0x00463e20 (PDB: 0x004657e0 / ?ResolveImports@@YAXUPEHANDLE@@@Z)
void ResolveImports(PEHANDLE handle);

// 0x00463f80 (PDB: 0x00465940 / ?MakePeHandle@@YAHPAXPAUPEHANDLE@@@Z)
int MakePeHandle(void* image, PEHANDLE* outHandle);

// 0x00464060 (PDB: 0x00465a20 / ?RelocPE@@YAHPAXH@Z)
int RelocPE(void* image, int relocDelta);

// 0x004641e0 (PDB: 0x00465ba0 / ?GetProcAddress@@YAP6AXH@ZPAXPAD@Z)
RelocProc GetProcAddress(void* image, char* name);

// 0x00464330 (PDB: 0x00465cf0 / ?RELOC_Relocate@@YAXPAXH@Z)
void RELOC_Relocate(void* moduleData, int relocOffset);

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_FixupAfterLoad@@YAXPAX@Z)
void RELOC_FixupAfterLoad(void* moduleData);

// 0x00412a80 (PDB: 0x00412a80 / ?RELOC_ExtractLevelNum@@YAHPAD@Z)
int RELOC_ExtractLevelNum(char* levelName);

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_LoadLibrary@@YAXPAD@Z)
void RELOC_LoadLibrary(char* libName);

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_FreeLibrary@@YAXXZ)
void RELOC_FreeLibrary();

// 0x00464370 (PDB: 0x00465d30 / ?RELOC_GetEntry@@YAPAXPAXH@Z)
void* RELOC_GetEntry(void* moduleData, int unused);

// 0x004643a0 (PDB: 0x00465d60 / ?RELOC_GetCallTrigger@@YAPAXPAXH@Z)
void* RELOC_GetCallTrigger(void* moduleData, int unused);

// 0x004643c0 (PDB: 0x00465d80 / ?RELOC_GetIsTriggerActive@@YAPAXPAXH@Z)
void* RELOC_GetIsTriggerActive(void* moduleData, int unused);

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_ClearLibraryData@@YAXPAXH@Z)
void RELOC_ClearLibraryData(void* moduleData, int unused);

#endif // GAME_RELOC_H
