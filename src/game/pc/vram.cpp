#include "game/pc/vram.h"

#include <cstring>

namespace {

constexpr int kTPageRemapCount = 8192;

#ifdef TRL_USE_RETAIL_GLOBALS

inline uint16_t* TPageRemapTable() {
    return reinterpret_cast<uint16_t*>(0x00f3c540u);
}

#else

static uint16_t s_tpageRemap[kTPageRemapCount];

inline uint16_t* TPageRemapTable() {
    return s_tpageRemap;
}

#endif

inline int CallD3DTextrGetRefCount(uint32_t texId) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int (*)(uint32_t);
    return reinterpret_cast<Fn>(0x0040e180u)(texId);
#else
    (void)texId;
    return 0;
#endif
}

inline void CallD3DTextrAddRef(uint32_t texId) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t);
    reinterpret_cast<Fn>(0x0040e190u)(texId);
#else
    (void)texId;
#endif
}

inline int CallD3DTextrDecRef(uint32_t texId) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int (*)(uint32_t);
    return reinterpret_cast<Fn>(0x0040e1c0u)(texId);
#else
    (void)texId;
    return 0;
#endif
}

inline uint32_t CallD3DTextrAllocSlot() {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uint32_t (*)();
    return reinterpret_cast<Fn>(0x0040e220u)();
#else
    return 0;
#endif
}

inline void CallD3DTextrCreate(uint32_t texId, uint32_t width, uint32_t height,
                               uint32_t format, uint32_t mipCount, uint32_t flags, uint32_t pad) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x0040e2a0u)(texId, width, height, format, mipCount, flags, pad);
#else
    (void)texId;
    (void)width;
    (void)height;
    (void)format;
    (void)mipCount;
    (void)flags;
    (void)pad;
#endif
}

inline void CallD3DTextrUploadData(uint32_t texId, uint32_t offset, const void* data, uint32_t size) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t, uint32_t, const void*, uint32_t);
    reinterpret_cast<Fn>(0x0040e390u)(texId, offset, data, size);
#else
    (void)texId;
    (void)offset;
    (void)data;
    (void)size;
#endif
}

inline void CallD3DTextrReleaseOrUpdate(uint32_t texId, uint32_t mode) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x0040ed80u)(texId, mode);
#else
    (void)texId;
    (void)mode;
#endif
}

inline void CallFxUpdateObject(void* obj) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*);
    reinterpret_cast<Fn>(0x00438ae0u)(obj);
#else
    (void)obj;
#endif
}

inline void CallObtableSetObjectAccess(void* obj) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*);
    reinterpret_cast<Fn>(0x00461eb0u)(obj);
#else
    (void)obj;
#endif
}

inline uint32_t RemapTPageBits(uint32_t val) {
    const uint32_t id = val & 0x1fffu;
    const uint32_t mapped = (id == 0u) ? 0u : static_cast<uint32_t>(TPageRemapTable()[id]);
    return (val & 0xffffe000u) | mapped;
}

inline void RemapBGObjectDrawList(uint8_t* node) {
    while (node != nullptr && *reinterpret_cast<const uint32_t*>(node) != 0u) {
        uint32_t& tpage = *reinterpret_cast<uint32_t*>(node + 0x0c);
        tpage = RemapTPageBits(tpage);
        node = *reinterpret_cast<uint8_t**>(node + 0x18);
    }
}

} // namespace

// Retail: 0x004031b0 | PDB: 0x004037d0
void VRAM_InitVramBlockCache() {
    std::memset(TPageRemapTable(), 0xff, kTPageRemapCount * sizeof(uint16_t));
}

// Retail: 0x004031d0 | PDB: 0x004037f0
bool VRAM_TPageIDLoaded(uint32_t tpageID) {
    if (static_cast<int32_t>(tpageID) >= 0x500 || tpageID == 0xddddddddu) {
        return false;
    }
    return CallD3DTextrGetRefCount(tpageID & 0x7ffu) > 0;
}

// Retail: 0x00403200 | PDB: 0x00403820
void VRAM_UpdateObject(ObjectTracker* tracker) {
    uint8_t* trackerBytes = reinterpret_cast<uint8_t*>(tracker);
    uint8_t* obj = *reinterpret_cast<uint8_t**>(trackerBytes + 0x08);
    const int16_t numModels = *reinterpret_cast<const int16_t*>(obj + 0x18);

    for (int i = 0; i < numModels; ++i) {
        uint8_t** modelList = *reinterpret_cast<uint8_t***>(obj + 0x20);
        uint8_t* model = modelList[i];

        uint32_t* matTable = *reinterpret_cast<uint32_t**>(model + 0x4c);
        if (matTable != nullptr) {
            const int32_t groupCount = static_cast<int32_t>(matTable[0]);
            uint32_t* cursor = matTable + 1;
            for (int32_t g = 0; g < groupCount; ++g) {
                const int32_t entryCount = static_cast<int32_t>(cursor[0]);
                for (int32_t e = 0; e < entryCount; ++e) {
                    cursor[1 + e] = RemapTPageBits(cursor[1 + e]);
                }
                cursor += 1 + entryCount;
            }
        }

        uint8_t* animTex = *reinterpret_cast<uint8_t**>(model + 0x58);
        if (animTex != nullptr) {
            while (*reinterpret_cast<const uint16_t*>(animTex) != 0u) {
                uint32_t& tpage = *reinterpret_cast<uint32_t*>(animTex + 0x04);
                tpage = RemapTPageBits(tpage);
                animTex = *reinterpret_cast<uint8_t**>(animTex + 0x10);
            }
        }
    }

    CallFxUpdateObject(obj);
    int16_t& status = *reinterpret_cast<int16_t*>(trackerBytes + 0x0e);
    if (status == 4) {
        status = 2;
    }
    CallObtableSetObjectAccess(obj);
}

// Retail: 0x00403310 | PDB: 0x00403930
void VRAM_UpdateUnit(StreamUnit* unit) {
    uint8_t* unitBytes = reinterpret_cast<uint8_t*>(unit);
    unitBytes[0x06] |= 0x08u;

    uint8_t* level = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
    uint8_t* terrain = *reinterpret_cast<uint8_t**>(level + 0x00);

    const int32_t numGroups = *reinterpret_cast<const int32_t*>(terrain + 0x14);
    for (int32_t g = 0; g < numGroups; ++g) {
        uint8_t* group = *reinterpret_cast<uint8_t**>(terrain + 0x18) + g * 0xb0;
        uint8_t* tlist = *reinterpret_cast<uint8_t**>(group + 0x90);
        if (tlist != nullptr) {
            const int32_t count = *reinterpret_cast<const int32_t*>(tlist);
            for (int32_t i = 0; i < count; ++i) {
                uint32_t& tpage = *reinterpret_cast<uint32_t*>(tlist + 0x04 + i * 0x14);
                tpage = RemapTPageBits(tpage);
            }
        }
    }

    uint32_t* terrainMats = *reinterpret_cast<uint32_t**>(terrain + 0x24);
    if (terrainMats != nullptr) {
        const int32_t groupCount = static_cast<int32_t>(terrainMats[0]);
        uint32_t* cursor = terrainMats + 1;
        for (int32_t g = 0; g < groupCount; ++g) {
            const int32_t entryCount = static_cast<int32_t>(cursor[0]);
            for (int32_t e = 0; e < entryCount; ++e) {
                cursor[1 + e] = RemapTPageBits(cursor[1 + e]);
            }
            cursor += 1 + entryCount;
        }
    }

    const int32_t numBGObjects = *reinterpret_cast<const int32_t*>(terrain + 0x30);
    for (int32_t b = 0; b < numBGObjects; ++b) {
        uint8_t* bgObj = *reinterpret_cast<uint8_t**>(terrain + 0x34) + b * 0x60;
        RemapBGObjectDrawList(*reinterpret_cast<uint8_t**>(bgObj + 0x30));
        uint8_t* list1 = *reinterpret_cast<uint8_t**>(bgObj + 0x34);
        if (list1 != nullptr) {
            RemapBGObjectDrawList(list1);
            uint8_t* list2 = *reinterpret_cast<uint8_t**>(bgObj + 0x38);
            if (list2 != nullptr) {
                RemapBGObjectDrawList(list2);
            }
        }
    }
}

// Retail: 0x004034e0 | PDB: 0x00403b00
unsigned int TextureSection::StartResource(int id, unsigned short type, unsigned int size, bool& loaded) {
    (void)type;
    (void)size;
    uint16_t& slot = TPageRemapTable()[id];
    if (slot != 0xffffu) {
        CallD3DTextrAddRef(static_cast<uint32_t>(slot));
        loaded = true;
        return static_cast<unsigned int>(id);
    }
    const uint32_t newSlot = CallD3DTextrAllocSlot();
    slot = static_cast<uint16_t>(newSlot);
    CallD3DTextrAddRef(newSlot);
    loaded = false;
    return static_cast<unsigned int>(id);
}

// Retail: 0x00403530 | PDB: 0x00403b50
void TextureSection::UpdateResourceA(unsigned int handle, int arg1, unsigned int arg2) {
    (void)handle;
    (void)arg2;
    const uint32_t slot = static_cast<uint32_t>(TPageRemapTable()[arg1]);
    CallD3DTextrReleaseOrUpdate(slot, 1u);
}

// Retail: 0x00403550 | PDB: 0x00403b70
void TextureSection::ReleaseResource(unsigned int handle) {
    uint16_t& slot = TPageRemapTable()[handle];
    if (CallD3DTextrDecRef(static_cast<uint32_t>(slot)) == 0) {
        CallD3DTextrReleaseOrUpdate(static_cast<uint32_t>(slot), 0u);
        slot = 0xffffu;
    }
}

// Retail: 0x00403590 | PDB: 0x00403bb0
unsigned int TextureSection::HandleResourceData(unsigned int handle, const char* pData,
                                                unsigned int dataSize, unsigned int offset) {
    unsigned int consumed = 0;
    if (offset == 0u) {
        m_state = 0;
    }
    if (m_state == 0) {
        if (dataSize < 0x18u) {
            return 0u;
        }
        const uint8_t* hdr = reinterpret_cast<const uint8_t*>(pData);
        const uint32_t format = *reinterpret_cast<const uint32_t*>(hdr + 0x04);
        const uint32_t totalSize = *reinterpret_cast<const uint32_t*>(hdr + 0x08);
        const uint32_t width = *reinterpret_cast<const uint16_t*>(hdr + 0x10);
        const uint32_t height = *reinterpret_cast<const uint16_t*>(hdr + 0x12);
        const uint32_t mipCount = hdr[0x15];
        const uint32_t flags = *reinterpret_cast<const uint16_t*>(hdr + 0x16);

        const uint32_t slot = static_cast<uint32_t>(TPageRemapTable()[handle]);
        CallD3DTextrCreate(slot, width, height, format, mipCount, flags, 0u);

        m_dataSize = totalSize;
        m_state = 1;
        consumed = 0x18u;
        dataSize -= 0x18u;
        pData += 0x18u;
        offset += 0x18u;
    }
    if (m_state == 1) {
        const uint32_t slot = static_cast<uint32_t>(TPageRemapTable()[handle]);
        CallD3DTextrUploadData(slot, offset - 0x18u, pData, dataSize);
        consumed += dataSize;
    }
    return consumed;
}

// PDB: 0x0055d060
void TextureSection::HandleResourceEnd(unsigned int handle, const SectionInfo& info) {
    (void)handle;
    (void)info;
}

// PDB: 0x004990d0
void TextureSection::HandleResourceCancel(unsigned int handle) {
    (void)handle;
}

// PDB: 0x0061c550
bool TextureSection::CanUpdate() {
    return true;
}

// PDB: 0x005de930
void* TextureSection::GetBasePointer(unsigned int handle) {
    (void)handle;
    return nullptr;
}

// PDB: 0x005de930
unsigned int TextureSection::GetSize(unsigned int handle) {
    (void)handle;
    return 0u;
}

// Retail: 0x00403650 | PDB: 0x00403c70
unsigned int TextureSection::GetRefCount(unsigned int handle) {
    const uint32_t slot = static_cast<uint32_t>(TPageRemapTable()[handle]);
    return static_cast<unsigned int>(CallD3DTextrGetRefCount(slot));
}

// Retail: 0x00403670 | PDB: 0x00403c90
unsigned int TextureSection::FindResourceA(int id) {
    if (id == 0) {
        return 0u;
    }
    return static_cast<unsigned int>(TPageRemapTable()[id]);
}

// Retail: 0x00403690 | PDB: 0x00403cb0
ResolveSection* CreateTextureSection() {
    return new TextureSection();
}
