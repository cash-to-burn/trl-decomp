#include "game/reloc.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr int kPeDosMagic = 0x5a4d;       // 'MZ'
constexpr int kPeSignature = 0x4550;      // 'PE\0\0'
constexpr int kPeRelocatedSig = 0x4551;   // 'QE\0\0'
constexpr uint16_t kMachineI386 = 0x014c;

int usedHighAdj[16] = {};  // 0x010f0d18
int lastHighAdj[16] = {};  // 0x010f0d60
char* relocData = nullptr; // 0x010f0d58
char* curptr = nullptr;    // 0x010f0d5c

struct PEIMPORTDESCRIPTOR {
    int dwOriginalFirstThunk;
    int dwTimeDateStamp;
    int dwForwarderChain;
    int dwName;
    int dwFirstThunk;
};
static_assert(sizeof(PEIMPORTDESCRIPTOR) == 0x14, "PEIMPORTDESCRIPTOR size mismatch");

struct PEEXPORTDIRECTORY {
    int dwCharacteristics;
    int dwTimeDateStamp;
    uint16_t wMajorVersion;
    uint16_t wMinorVersion;
    int dwName;
    int dwBase;
    int nNumberOfFunctions;
    int nNumberOfNames;
    int pAddressOfFunctions;
    int pAddressOfNames;
    int pAddressOfNameOrdinals;
};
static_assert(sizeof(PEEXPORTDIRECTORY) == 0x28, "PEEXPORTDIRECTORY size mismatch");

} // namespace

// 0x00463b60 (PDB: 0x00465520 / ?GetRelativeAddress@@YAHPAUPEHANDLE@@H@Z)
uintptr_t GetRelativeAddress(PEHANDLE* handle, int rva)
{
    const uint16_t numSections = handle->lpHeader->nSections;
    PESECTIONHEADER* sec = handle->lpSectionTable;
    const uint32_t uRva = static_cast<uint32_t>(rva);

    for (uint16_t i = 0; i < numSections; ++i, ++sec) {
        const uint32_t secStart = static_cast<uint32_t>(sec->dwVirtualAddress);
        const uint32_t secEnd = secStart + static_cast<uint32_t>(sec->dwVirtualSize);
        if (uRva >= secStart && uRva <= secEnd) {
            return static_cast<uintptr_t>(sec->dwImageAddress - sec->dwVirtualAddress + rva);
        }
    }

    return 0;
}

// 0x00463ba0 (PDB: 0x00465560 / ?RelocatePage@@YAPAUPERELOCHEADER@@PAUPEHANDLE@@PAU1@H@Z)
PERELOCHEADER* RelocatePage(PEHANDLE* handle, PERELOCHEADER* relocHeader, int relocDelta)
{
    uintptr_t pageAddr = GetRelativeAddress(handle, relocHeader->dwVirtualAddress);
    if (pageAddr != 0) {
        pageAddr += static_cast<uintptr_t>(handle->lpImage);
    }

    uint32_t count = static_cast<uint32_t>(relocHeader->dwSize - sizeof(PERELOCHEADER)) >> 1;
    uint16_t* entry = reinterpret_cast<uint16_t*>(relocHeader + 1);

    if (pageAddr == 0 || count == 0) {
        return reinterpret_cast<PERELOCHEADER*>(entry);
    }

    while (count != 0) {
        const uint16_t raw = *entry;
        --count;
        const uint16_t type = raw & 0xf000;
        const uint16_t offset = raw & 0x0fff;

        switch (type) {
        case 0x0000: // IMAGE_REL_BASED_ABSOLUTE
            break;

        case 0x2000: { // IMAGE_REL_BASED_LOW
            int16_t* target = reinterpret_cast<int16_t*>(pageAddr + offset);
            const int targetVal = *target;
            int slot = 0;
            for (; slot < 16; ++slot) {
                if (usedHighAdj[slot] != 0 && ((lastHighAdj[slot] ^ targetVal) & 0xffff) == 0) {
                    usedHighAdj[slot] = 0;
                    break;
                }
            }
            uint32_t val = static_cast<uint32_t>(lastHighAdj[slot]);
            if (handle->firstReloc != 0) {
                val = GetRelativeAddress(handle, static_cast<int>(val) - handle->lpHeader->dwImageBase);
            }
            *target = static_cast<int16_t>(relocDelta + static_cast<int>(val));
            break;
        }

        case 0x3000: { // IMAGE_REL_BASED_HIGHLOW
            uint32_t* target = reinterpret_cast<uint32_t*>(pageAddr + offset);
            if (handle->firstReloc != 0) {
                const int rva = static_cast<int>(*target) - handle->lpHeader->dwImageBase;
                *target = static_cast<uint32_t>(GetRelativeAddress(handle, rva)) + static_cast<uint32_t>(relocDelta);
            } else {
                *target += static_cast<uint32_t>(relocDelta);
            }
            break;
        }

        case 0x4000: { // IMAGE_REL_BASED_HIGHADJ
            const int16_t lowAdj = *reinterpret_cast<int16_t*>(entry + 1);
            int16_t* target = reinterpret_cast<int16_t*>(pageAddr + offset);
            ++entry;
            --count;

            int val = (static_cast<int>(*target) << 16) + lowAdj;
            for (int slot = 0; slot < 16; ++slot) {
                if (usedHighAdj[slot] == 0) {
                    lastHighAdj[slot] = val;
                    usedHighAdj[slot] = 1;
                    break;
                }
            }

            if (handle->firstReloc != 0) {
                val = static_cast<int>(GetRelativeAddress(handle, val - handle->lpHeader->dwImageBase));
            }
            const uint32_t adjusted = static_cast<uint32_t>(val + relocDelta);
            *reinterpret_cast<int16_t*>(entry) = static_cast<int16_t>(adjusted);
            *target = static_cast<int16_t>(static_cast<int32_t>(adjusted + 0x8000u) >> 16);
            break;
        }

        case 0x5000: { // IMAGE_REL_BASED_MIPS_JMPADDR
            uint32_t* target = reinterpret_cast<uint32_t*>(pageAddr + offset);
            const uint32_t orig = *target;
            uint32_t addr = (orig & 0x03ffffffu) << 2;
            if (handle->firstReloc != 0) {
                const uint32_t maskedBase = static_cast<uint32_t>(handle->lpHeader->dwImageBase) & 0x0fffffffu;
                addr = static_cast<uint32_t>(GetRelativeAddress(handle, static_cast<int>(addr - maskedBase)));
            }
            const int relocated = static_cast<int>(addr + static_cast<uint32_t>(relocDelta)) >> 2;
            *target = (orig & 0xfc000000u) | static_cast<uint32_t>(relocated);
            break;
        }

        default:
            return nullptr;
        }

        ++entry;
    }

    return reinterpret_cast<PERELOCHEADER*>(entry);
}

// 0x00463e10 (PDB: 0x004657d0 / ?InvalidImport@@YAXXZ)
void InvalidImport()
{
    std::printf("Unrecognised imported function!\n");
}

// 0x00463e20 (PDB: 0x004657e0 / ?ResolveImports@@YAXUPEHANDLE@@@Z)
void ResolveImports(PEHANDLE handle)
{
    if (handle.lpHeader->ImportDirectory.dwVirtualAddress == 0) {
        return;
    }

    uintptr_t impOff = GetRelativeAddress(&handle, handle.lpHeader->ImportDirectory.dwVirtualAddress);
    if (impOff == 0) {
        return;
    }

    auto* desc = reinterpret_cast<PEIMPORTDESCRIPTOR*>(static_cast<uintptr_t>(handle.lpImage) + impOff);
    while (desc->dwName != 0) {
        const uintptr_t thunkOff = (desc->dwOriginalFirstThunk != 0)
            ? GetRelativeAddress(&handle, desc->dwOriginalFirstThunk)
            : 0;
        const uintptr_t iatOff = GetRelativeAddress(&handle, desc->dwFirstThunk);

        auto* origThunk = reinterpret_cast<int32_t*>(static_cast<uintptr_t>(handle.lpImage) + thunkOff);
        auto* firstThunk = reinterpret_cast<uintptr_t*>(
            reinterpret_cast<uint8_t*>(origThunk) + (iatOff - thunkOff));

        for (int i = 0; origThunk[i] != 0; ++i) {
            if (origThunk[i] >= 0) {
                (void)GetRelativeAddress(&handle, origThunk[i]);
            }
            firstThunk[i] = reinterpret_cast<uintptr_t>(&InvalidImport);
        }
        ++desc;
    }
}

// 0x00463f80 (PDB: 0x00465940 / ?MakePeHandle@@YAHPAXPAUPEHANDLE@@@Z)
int MakePeHandle(void* image, PEHANDLE* outHandle)
{
    outHandle->lpImage = static_cast<int>(reinterpret_cast<uintptr_t>(image));
    auto* bytes = static_cast<uint8_t*>(image);
    relocData = reinterpret_cast<char*>(bytes);
    curptr = reinterpret_cast<char*>(bytes);

    if (*reinterpret_cast<uint16_t*>(bytes) != kPeDosMagic) {
        return 3;
    }

    const int peOffset = *reinterpret_cast<int*>(bytes + 0x3c);
    PEHEADER* hdr = reinterpret_cast<PEHEADER*>(bytes + peOffset);
    outHandle->lpHeader = hdr;
    outHandle->firstReloc = 1;
    curptr = reinterpret_cast<char*>(hdr) + sizeof(PEHEADER);

    if (hdr->dwSignature != kPeSignature) {
        if (hdr->dwSignature != kPeRelocatedSig) {
            return 3;
        }
        outHandle->firstReloc = 0;
    }

    if (hdr->wMachine != kMachineI386 || (hdr->wFlags & 0x2002) != 0x2002) {
        return 3;
    }

    // Optional header starts at +0x18 inside PEHEADER (total PEHEADER is 0xc8 = 0x18 + 0xb0).
    outHandle->lpSectionTable = reinterpret_cast<PESECTIONHEADER*>(
        curptr + (static_cast<int>(hdr->wOptHeaderSize) - 0xb0));

    curptr = reinterpret_cast<char*>(outHandle->lpSectionTable + hdr->nSections);

    PESECTIONHEADER* sec = outHandle->lpSectionTable;
    for (uint16_t i = 0; i < hdr->nSections; ++i, ++sec) {
        if (static_cast<uint32_t>(sec->dwVirtualSize) < static_cast<uint32_t>(sec->dwImageSize)) {
            sec->dwVirtualSize = sec->dwImageSize;
        }
        if (static_cast<uint32_t>(sec->dwVirtualSize) > static_cast<uint32_t>(sec->dwImageSize)) {
            sec->dwVirtualSize = sec->dwImageSize;
            return -1;
        }
    }

    return 0;
}

// 0x00464060 (PDB: 0x00465a20 / ?RelocPE@@YAHPAXH@Z)
int RelocPE(void* image, int relocDelta)
{
    PEHANDLE handle;
    if (MakePeHandle(image, &handle) != 0) {
        return 3;
    }

    if (handle.firstReloc != 0) {
        ResolveImports(handle);
    }

    const uintptr_t relocStart =
        GetRelativeAddress(&handle, handle.lpHeader->RelocationTable.dwVirtualAddress) +
        static_cast<uintptr_t>(handle.lpImage);
    uintptr_t relocRemaining = static_cast<uintptr_t>(handle.lpHeader->RelocationTable.dwSize);

    for (int i = 0; i < 16; ++i) {
        usedHighAdj[i] = 0;
        lastHighAdj[i] = 0;
    }

    auto* block = reinterpret_cast<PERELOCHEADER*>(relocStart);
    while (relocRemaining != 0 && relocRemaining >= static_cast<uint32_t>(block->dwSize)) {
        relocRemaining -= static_cast<uint32_t>(block->dwSize);
        block = RelocatePage(&handle, block, relocDelta);
        if (block == nullptr) {
            break;
        }
    }

    if (relocRemaining != 0) {
        return 3;
    }

    if (handle.firstReloc != 0) {
        ++handle.lpHeader->dwSignature;
    }

    return 0;
}

// 0x004641e0 (PDB: 0x00465ba0 / ?GetProcAddress@@YAP6AXH@ZPAXPAD@Z)
RelocProc GetProcAddress(void* image, char* name)
{
    PEHANDLE handle;
    if (MakePeHandle(image, &handle) != 0) {
        return nullptr;
    }

    if (handle.firstReloc != 0) {
        std::printf("Error, getting entry-point from an unrelocated PE");
    }

    const uintptr_t expOff = GetRelativeAddress(&handle, handle.lpHeader->ExportDirectory.dwVirtualAddress);
    auto* expDir = reinterpret_cast<PEEXPORTDIRECTORY*>(static_cast<uintptr_t>(handle.lpImage) + expOff);
    if (expDir == nullptr) {
        return nullptr;
    }

    auto* nameRvas = reinterpret_cast<int*>(
        static_cast<uintptr_t>(handle.lpImage) + GetRelativeAddress(&handle, expDir->pAddressOfNames));
    auto* funcRvas = reinterpret_cast<int*>(
        static_cast<uintptr_t>(handle.lpImage) + GetRelativeAddress(&handle, expDir->pAddressOfFunctions));

    const uint32_t numNames = static_cast<uint32_t>(expDir->nNumberOfNames);
    for (uint32_t i = 0; i < numNames; ++i) {
        const char* expName = reinterpret_cast<const char*>(
            static_cast<uintptr_t>(handle.lpImage) + GetRelativeAddress(&handle, nameRvas[i]));
        if (std::strcmp(expName, name) == 0) {
            const uintptr_t fnAddr =
                GetRelativeAddress(&handle, funcRvas[i]) + static_cast<uintptr_t>(handle.lpImage);
            return reinterpret_cast<RelocProc>(fnAddr);
        }
    }

    return nullptr;
}

// 0x00464330 (PDB: 0x00465cf0 / ?RELOC_Relocate@@YAXPAXH@Z)
void RELOC_Relocate(void* moduleData, int relocOffset)
{
    const int err = RelocPE(moduleData, relocOffset);
    if (err != 0) {
        std::printf("Error relocating module code %d", err);
    }

    char relocSym[] = "EventRelocate";
    RelocProc fn = GetProcAddress(moduleData, relocSym);
    if (fn != nullptr) {
        fn(relocOffset);
    }
}

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_FixupAfterLoad@@YAXPAX@Z)
void RELOC_FixupAfterLoad(void* /*moduleData*/)
{
}

// 0x00412a80 (PDB: 0x00412a80 / ?RELOC_ExtractLevelNum@@YAHPAD@Z)
int RELOC_ExtractLevelNum(char* /*levelName*/)
{
    return 0;
}

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_LoadLibrary@@YAXPAD@Z)
void RELOC_LoadLibrary(char* /*libName*/)
{
}

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_FreeLibrary@@YAXXZ)
void RELOC_FreeLibrary()
{
}

// 0x00464370 (PDB: 0x00465d30 / ?RELOC_GetEntry@@YAPAXPAXH@Z)
void* RELOC_GetEntry(void* moduleData, int /*unused*/)
{
    if (moduleData == nullptr) {
        return nullptr;
    }

    char entrySym[] = "EventMain";
    RelocProc entry = GetProcAddress(moduleData, entrySym);
    if (entry == nullptr) {
        std::printf("Error finding module entry-point");
    }
    return reinterpret_cast<void*>(entry);
}

// 0x004643a0 (PDB: 0x00465d60 / ?RELOC_GetCallTrigger@@YAPAXPAXH@Z)
void* RELOC_GetCallTrigger(void* moduleData, int /*unused*/)
{
    if (moduleData == nullptr) {
        return nullptr;
    }

    char sym[] = "CallTrigger";
    return reinterpret_cast<void*>(GetProcAddress(moduleData, sym));
}

// 0x004643c0 (PDB: 0x00465d80 / ?RELOC_GetIsTriggerActive@@YAPAXPAXH@Z)
void* RELOC_GetIsTriggerActive(void* moduleData, int /*unused*/)
{
    char sym[] = "IsTriggerActive";
    return reinterpret_cast<void*>(GetProcAddress(moduleData, sym));
}

// 0x004702f0 (PDB: 0x004702f0 / ?RELOC_ClearLibraryData@@YAXPAXH@Z)
void RELOC_ClearLibraryData(void* /*moduleData*/, int /*unused*/)
{
}
