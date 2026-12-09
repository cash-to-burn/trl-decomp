#include "game/pc/D3D/d3dtextr.h"

#include "game/pc/RenderLayer.h"

#include <cstdlib>
#include <cstring>

namespace {

#ifdef TRL_USE_RETAIL_GLOBALS
static inline uint32_t& g_lastTexId() { return *reinterpret_cast<uint32_t*>(0x00ffa660u); }
static inline TextureD3D* g_textureList() { return reinterpret_cast<TextureD3D*>(0x00ffa668u); }
static inline int& g_cacheInit() { return *reinterpret_cast<int*>(0x01001e6cu); }
static inline int& g_initialised() { return *reinterpret_cast<int*>(0x01001e70u); }
static inline uint32_t& g_globalAlphaMask() { return *reinterpret_cast<uint32_t*>(0x00f12720u); }
static inline uint32_t& g_lastAlphaMask() { return *reinterpret_cast<uint32_t*>(0x00f12724u); }
static inline bool& g_bGlobalAlphaTestEnable() { return *reinterpret_cast<bool*>(0x00f12728u); }
static inline bool& g_bLastAlphaTest() { return *reinterpret_cast<bool*>(0x00f12729u); }
static inline uint32_t g_fogColor() { return *reinterpret_cast<const uint32_t*>(0x010023a0u); }

static inline uint8_t* GetDeviceManager()
{
    return *reinterpret_cast<uint8_t**>(0x01392d58u);
}

static inline uint8_t* GetStateManager()
{
    uint8_t* dm = GetDeviceManager();
    return dm ? *reinterpret_cast<uint8_t**>(dm + 0x214) : nullptr;
}

static inline void* GetD3DDevice()
{
    uint8_t* dm = GetDeviceManager();
    return dm ? *reinterpret_cast<void**>(dm + 0x20) : nullptr;
}

// Retail: 0x0040e0d0 | PDB: 0x0040e890 (cdc::PCStateManager::SetRenderState)
static inline void StateManager_SetRenderState(uint8_t* stateMgr, uint32_t state, uint32_t value)
{
    uint32_t* cache = reinterpret_cast<uint32_t*>(stateMgr + 0xec);
    if (cache[state] != value) {
        void* d3dDev = *reinterpret_cast<void**>(stateMgr + 0x0c);
        using SetRSFn = int (__stdcall*)(void*, uint32_t, uint32_t);
        void** vtbl = *reinterpret_cast<void***>(d3dDev);
        reinterpret_cast<SetRSFn>(vtbl[0xe4 / 4])(d3dDev, state, value);
        cache[state] = value;
    }
}

static inline void D3DDev_SetTextureStageState(void* d3dDev, uint32_t stage, uint32_t type, uint32_t value)
{
    using SetTSSFn = int (__stdcall*)(void*, uint32_t, uint32_t, uint32_t);
    void** vtbl = *reinterpret_cast<void***>(d3dDev);
    reinterpret_cast<SetTSSFn>(vtbl[0x10c / 4])(d3dDev, stage, type, value);
}

static inline void StateManager_SetTexture(uint8_t* stateMgr, uint32_t stage, cdc::PCDeviceTexture* devTex)
{
    using Fn = void (__thiscall*)(void*, uint32_t, cdc::PCDeviceTexture*);
    reinterpret_cast<Fn>(0x00ecc9a0u)(stateMgr, stage, devTex);
}

static inline void StateManager_SetTextureWrap(uint8_t* stateMgr, uint32_t stage, uint32_t wrapFlags)
{
    using Fn = void (__thiscall*)(void*, uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x00ecb5b0u)(stateMgr, stage, wrapFlags);
}

static inline void* AllocFromHeap(uint32_t size)
{
    if (*reinterpret_cast<uint8_t*>(0x01159cf4u) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00u)();
    }
    void* heap = *reinterpret_cast<void**>(0x01159cfcu);
    void** vtbl = *reinterpret_cast<void***>(heap);
    using AllocFn = void* (__thiscall*)(void*, uint32_t, uint32_t);
    return reinterpret_cast<AllocFn>(vtbl[0x34 / 4])(heap, size, 0);
}

static inline cdc::PCDeviceTexture* ConstructPCDeviceTexture(
    void* mem, int w, int h, uint32_t fmt, int mips, uint32_t usage, uint32_t pool)
{
    using CtorFn = cdc::PCDeviceTexture* (__thiscall*)(void*, int, int, uint32_t, int, uint32_t, uint32_t);
    return reinterpret_cast<CtorFn>(0x00ec8060u)(mem, w, h, fmt, mips, usage, pool);
}

static inline cdc::PCTexture* ConstructPCTexture(
    void* mem, cdc::PCDeviceTexture* devTex, cdc::RenderDevice* pcrd, int flags)
{
    using CtorFn = cdc::PCTexture* (__thiscall*)(void*, cdc::PCDeviceTexture*, cdc::RenderDevice*, int);
    return reinterpret_cast<CtorFn>(0x00615ee0u)(mem, devTex, pcrd, flags);
}

static inline uint32_t PCDeviceTexture_GetDataSize(cdc::PCDeviceTexture* devTex)
{
    using Fn = uint32_t (__thiscall*)(cdc::PCDeviceTexture*);
    return reinterpret_cast<Fn>(0x00ec79b0u)(devTex);
}

static inline void PCDeviceTexture_Upload(cdc::PCDeviceTexture* devTex, void* data, int mipLevel, uint32_t size)
{
    using Fn = void (__thiscall*)(cdc::PCDeviceTexture*, void*, int, uint32_t);
    reinterpret_cast<Fn>(0x00ec8da0u)(devTex, data, mipLevel, size);
}

static inline void* PCDeviceTexture_GetD3DSurface(cdc::PCDeviceTexture* devTex)
{
    // Retail: lea ecx, [eax+0x10]; call [ecx][0] -> IDirect3DSurface9*
    uint8_t* sub = reinterpret_cast<uint8_t*>(devTex) + 0x10;
    void** vtbl = *reinterpret_cast<void***>(sub);
    using Fn = void* (__thiscall*)(void*);
    return reinterpret_cast<Fn>(vtbl[0])(sub);
}

static inline void ReleasePCTexture(cdc::PCTexture* pcTex)
{
    void** vtbl = *reinterpret_cast<void***>(pcTex);
    using Fn = void (__thiscall*)(cdc::PCTexture*);
    reinterpret_cast<Fn>(vtbl[0])(pcTex);
}

static inline void Call_Trace(const char* msg)
{
    reinterpret_cast<void (*)(const char*)>(0x005d9c30u)(msg);
}

static inline void Call_FailAbort(const char* msg)
{
    reinterpret_cast<void (*)(const char*)>(0x00401c00u)(msg);
}

static inline void Call_D3D_CreateBackbufferCopy()
{
    reinterpret_cast<void (*)()>(0x00413d80u)();
}

static inline void* RetailMalloc(uint32_t size)
{
    return reinterpret_cast<void* (*)(uint32_t)>(0x00ee4fc0u)(size);
}

static inline void RetailFree(void* ptr)
{
    reinterpret_cast<void (*)(void*)>(0x00ee4ea8u)(ptr);
}
#else
static uint32_t s_lastTexId = 0xffffffffu;
static TextureD3D s_textureList[D3DTEX_MAX_TEXTURES];
static int s_cacheInit = 0;
static int s_initialised = 0;
static uint32_t s_globalAlphaMask = 0x0fu;
static uint32_t s_lastAlphaMask = 0x0fu;
static bool s_bGlobalAlphaTestEnable = true;
static bool s_bLastAlphaTest = false;

static inline uint32_t& g_lastTexId() { return s_lastTexId; }
static inline TextureD3D* g_textureList() { return s_textureList; }
static inline int& g_cacheInit() { return s_cacheInit; }
static inline int& g_initialised() { return s_initialised; }
static inline uint32_t& g_globalAlphaMask() { return s_globalAlphaMask; }
static inline uint32_t& g_lastAlphaMask() { return s_lastAlphaMask; }
static inline bool& g_bGlobalAlphaTestEnable() { return s_bGlobalAlphaTestEnable; }
static inline bool& g_bLastAlphaTest() { return s_bLastAlphaTest; }
static inline uint32_t g_fogColor() { return 0; }

static inline uint8_t* GetStateManager() { return nullptr; }
static inline void* GetD3DDevice() { return nullptr; }
static inline void StateManager_SetRenderState(uint8_t*, uint32_t, uint32_t) {}
static inline void D3DDev_SetTextureStageState(void*, uint32_t, uint32_t, uint32_t) {}
static inline void StateManager_SetTexture(uint8_t*, uint32_t, cdc::PCDeviceTexture*) {}
static inline void StateManager_SetTextureWrap(uint8_t*, uint32_t, uint32_t) {}
static inline void* AllocFromHeap(uint32_t) { return nullptr; }
static inline cdc::PCDeviceTexture* ConstructPCDeviceTexture(void*, int, int, uint32_t, int, uint32_t, uint32_t) { return nullptr; }
static inline cdc::PCTexture* ConstructPCTexture(void*, cdc::PCDeviceTexture*, cdc::RenderDevice*, int) { return nullptr; }
static inline uint32_t PCDeviceTexture_GetDataSize(cdc::PCDeviceTexture*) { return 0; }
static inline void PCDeviceTexture_Upload(cdc::PCDeviceTexture*, void*, int, uint32_t) {}
static inline void* PCDeviceTexture_GetD3DSurface(cdc::PCDeviceTexture*) { return nullptr; }
static inline void ReleasePCTexture(cdc::PCTexture*) {}
static inline void Call_Trace(const char*) {}
static inline void Call_FailAbort(const char*) {}
static inline void Call_D3D_CreateBackbufferCopy() {}
static inline void* RetailMalloc(uint32_t size) { return std::malloc(size); }
static inline void RetailFree(void* ptr) { std::free(ptr); }
#endif

// Retail: 0x0040e5e0 | PDB: 0x0040eda0 (D3DTEX_SetColorWrite)
static void D3DTEX_SetColorWrite(uint32_t mask)
{
    uint8_t* stateMgr = GetStateManager();
    const uint32_t effective = g_globalAlphaMask() & mask;
    if (stateMgr != nullptr) {
        StateManager_SetRenderState(stateMgr, 0xa8u, effective); // D3DRS_COLORWRITEENABLE
    }
    g_lastAlphaMask() = mask;
}

// Retail: 0x0040e670 | PDB: 0x0040ee30 (D3DTEX_SetAlphaTestEnable)
static void D3DTEX_SetAlphaTestEnable(bool enable)
{
    uint8_t* stateMgr = GetStateManager();
    const uint32_t effective = (g_bGlobalAlphaTestEnable() && enable) ? 1u : 0u;
    if (stateMgr != nullptr) {
        StateManager_SetRenderState(stateMgr, 0x0fu, effective); // D3DRS_ALPHATESTENABLE
    }
    g_bLastAlphaTest() = enable;
}

} // namespace

// Retail: 0x0040e110 | PDB: 0x0040e8d0
TextureLockInfo D3DTEX_GetTextureInfo(int texId)
{
    TextureLockInfo info = { 0u, 0u, 0u };
    cdc::PCDeviceTexture* devTex = g_textureList()[texId].deviceTexture;
    if (devTex != nullptr) {
        const uint32_t* raw = reinterpret_cast<const uint32_t*>(devTex);
        info.format = raw[0x20 / 4];
        info.width  = raw[0x18 / 4];
        info.height = raw[0x1c / 4];
    }
    return info;
}

// Retail: 0x0040e140 | PDB: 0x0040e900
int D3DTEX_LockTexture(int texId, void* lockedRect, void* rect, bool discard)
{
    (void)rect;
    cdc::PCDeviceTexture* devTex = g_textureList()[texId].deviceTexture;
    if (devTex == nullptr) {
        return 0;
    }
    void* surface = PCDeviceTexture_GetD3DSurface(devTex);
    if (surface == nullptr) {
        return 0;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    using LockRectFn = int (__stdcall*)(void*, void*, void*, uint32_t);
    void** vtbl = *reinterpret_cast<void***>(surface);
    const uint32_t flags = discard ? 0x10u : 0u; // D3DLOCK_READONLY
    const int hr = reinterpret_cast<LockRectFn>(vtbl[0x34 / 4])(surface, lockedRect, nullptr, flags);
    return (hr >= 0) ? 1 : 0;
#else
    (void)lockedRect;
    (void)discard;
    return 0;
#endif
}

// Retail: 0x0040e180 | PDB: 0x0040e940
int SKUTEX_GetRefCount(int texId)
{
    return static_cast<int>(g_textureList()[texId].refcount);
}

// Retail: 0x0040e190 | PDB: 0x0040e950
int SKUTEX_IncRefCount(int texId)
{
    uint8_t& rc = g_textureList()[texId].refcount;
    ++rc;
    return static_cast<int>(rc);
}

// Retail: 0x0040e1b0 | PDB: 0x0040e970
void D3DTEX_ClearUsedFlag(int texId)
{
    g_textureList()[texId].texflags &= static_cast<uint8_t>(~0x08u);
}

// Retail: 0x0040e1c0 | PDB: 0x0040e980
int SKUTEX_DecRefCount(int texId)
{
    uint8_t& rc = g_textureList()[texId].refcount;
    --rc;
    return static_cast<int>(rc);
}

// Retail: 0x0040e1e0 | PDB: 0x0040e9a0
void D3DTEX_UpdateSpecialTexture(uint32_t texId, cdc::PCDeviceTexture* deviceTex)
{
    g_textureList()[texId].deviceTexture = deviceTex;
}

// Retail: 0x0040e200 | PDB: 0x0040e9c0
cdc::TextureMap* D3DTEX_GetCDCTexture(int tpageId)
{
    return reinterpret_cast<cdc::TextureMap*>(g_textureList()[tpageId & 0x7ff].pcTexture);
}

// Retail: 0x0040e220 | PDB: 0x0040e9e0
int SKUTEX_AllocateTextureSlot()
{
    TextureD3D* list = g_textureList();
    for (int i = 0; i < D3DTEX_MAX_TEXTURES; ++i) {
        if ((list[i].texflags & 0x01u) == 0u) {
            list[i].texflags = 0x01u;
            list[i].width = list[0].width;
            list[i].height = list[0].height;
            list[i].miplevels = list[0].miplevels;
            list[i].refcount = 0u;
            list[i].flags = 0;
            return i;
        }
    }
    Call_Trace("Out of texture slots!\n");
    return -1;
}

// Retail: 0x0040e2a0 | PDB: 0x0040ea60
void SKUTEX_AllocateTexture(
    int texId,
    int width,
    int height,
    uint32_t d3dFormat,
    int mipLevels,
    int flags,
    bool isDynamic)
{
    TextureD3D& entry = g_textureList()[texId];
    entry.width = static_cast<uint32_t>(width);
    entry.height = static_cast<uint32_t>(height);
    entry.miplevels = static_cast<uint8_t>(mipLevels);
    entry.flags = flags;

    if (((width & (width - 1)) != 0) || ((height & (height - 1)) != 0)) {
        entry.texflags |= 0x10u;
    }

    void* devMem = AllocFromHeap(0x40u);
    if (devMem != nullptr) {
        const uint32_t usage = isDynamic ? 3u : 0u;
        entry.deviceTexture = ConstructPCDeviceTexture(
            devMem, width, height, d3dFormat, mipLevels + 1, usage, 0x12u);
    } else {
        entry.deviceTexture = nullptr;
    }

    void* texMem = AllocFromHeap(0x20u);
    if (texMem != nullptr) {
        cdc::RenderDevice* pcrd = cdcRenderLayer::GetPCRD();
        entry.pcTexture = ConstructPCTexture(texMem, entry.deviceTexture, pcrd, flags);
    } else {
        entry.pcTexture = nullptr;
    }
}

// Retail: 0x0040e390 | PDB: 0x0040eb50
void SKUTEX_UploadPartialTexture(int texId, int mipLevel, void* data, int size)
{
    cdc::PCDeviceTexture* devTex = g_textureList()[texId].deviceTexture;
    if (devTex != nullptr) {
        PCDeviceTexture_Upload(devTex, data, mipLevel, static_cast<uint32_t>(size));
    }
}

// Retail: 0x0040e3c0 | PDB: 0x0040eb80
void SKUTEX_WritePixels(int texId, void* data, int width, int height)
{
    TextureD3D& entry = g_textureList()[texId];
    void* uploadData = data;

    if ((entry.flags & 0x10) != 0) {
        // 32-bit RLE decoder (escape sentinel 0x50ff00fe, followed by color and runCount).
        const uint32_t byteSize = static_cast<uint32_t>(width * height) * 4u;
        uint32_t* dstBuf = static_cast<uint32_t*>(RetailMalloc(byteSize));
        uint32_t* dst = dstBuf;
        uint32_t* dstEnd = dstBuf + (byteSize / 4u);
        const uint32_t* src = static_cast<const uint32_t*>(data);

        while (dst != dstEnd) {
            const uint32_t val = *src++;
            if (val == 0x50ff00feu) {
                const uint32_t color = *src++;
                const uint32_t runCount = *src++;
                for (uint32_t k = 0; k < runCount; ++k) {
                    *dst++ = color;
                }
            } else {
                *dst++ = val;
            }
        }
        uploadData = dstBuf;
    } else if ((entry.flags & 0x08) != 0) {
        // 7-bit-per-channel packed RLE decoder (4 LSBs encode runCount - 1).
        const uint32_t byteSize = static_cast<uint32_t>(width * height) * 4u;
        uint32_t* dstBuf = static_cast<uint32_t*>(RetailMalloc(byteSize));
        uint32_t* dst = dstBuf;
        uint32_t* dstEnd = dstBuf + (byteSize / 4u);
        const uint32_t* src = static_cast<const uint32_t*>(data);

        while (dst != dstEnd) {
            const uint32_t packed = *src++;
            const uint32_t runCount =
                (((packed >> 21) & 0x8u) |
                 ((packed >> 14) & 0x4u) |
                 ((packed >> 7)  & 0x2u) |
                 (packed & 0x1u)) + 1u;

            const uint32_t r = ((((packed >> 1) & 0x7f0000u) * 255u) / 127u) & 0xff0000u;
            const uint32_t g = ((((packed >> 1) & 0x007f00u) * 255u) / 127u) & 0x00ff00u;
            const uint32_t b = ((((packed >> 1) & 0x00007fu) * 255u) / 127u) & 0x0000ffu;
            const uint32_t a = (((packed >> 25) * 255u) / 127u) << 24;
            const uint32_t color = a | r | g | b;

            for (uint32_t k = 0; k < runCount; ++k) {
                *dst++ = color;
            }
        }
        uploadData = dstBuf;
    }

    if (entry.deviceTexture != nullptr) {
        const uint32_t dataSize = PCDeviceTexture_GetDataSize(entry.deviceTexture);
        PCDeviceTexture_Upload(entry.deviceTexture, uploadData, 0, dataSize);
    }

    if ((entry.flags & 0x18) != 0) {
        RetailFree(uploadData);
    }
}

// Retail: 0x0040e5d0 | PDB: 0x0040ed90
void D3DTEX_FlushStateCache()
{
    g_lastTexId() = 0xffffffffu;
}

// Retail: 0x0040e620 | PDB: 0x0040ede0
void D3DTEX_UpdateGlobalColorWrite(uint32_t mask)
{
    const uint32_t lastMask = g_lastAlphaMask();
    g_globalAlphaMask() = mask;
    uint8_t* stateMgr = GetStateManager();
    if (stateMgr != nullptr) {
        StateManager_SetRenderState(stateMgr, 0xa8u, lastMask & mask);
    }
    g_lastAlphaMask() = lastMask;
}

// Retail: 0x0040e6c0 | PDB: 0x0040ee80
void D3DTEX_UpdateGlobalAlphaTestEnable(bool enable)
{
    const bool lastTest = g_bLastAlphaTest();
    g_bGlobalAlphaTestEnable() = enable;
    uint8_t* stateMgr = GetStateManager();
    if (stateMgr != nullptr) {
        const uint32_t effective = (enable && lastTest) ? 1u : 0u;
        StateManager_SetRenderState(stateMgr, 0x0fu, effective);
    }
    g_bLastAlphaTest() = lastTest;
}

// Retail: 0x0040e710 | PDB: 0x0040eed0
void D3DTEX_SetTPageStateCached(uint32_t tpageId)
{
    const uint32_t texIndex = tpageId & 0x7ffu;
    if (texIndex == 0x4feu) {
        Call_D3D_CreateBackbufferCopy();
    }

    TextureD3D* list = g_textureList();
    TextureD3D& tex = list[texIndex];
    if ((tex.texflags & 0x10u) != 0u) {
        tpageId &= ~0x00c00000u;
    } else {
        if ((tex.flags & 0x1) != 0) {
            tpageId |= 0x00400000u;
        }
        if ((tex.flags & 0x2) != 0) {
            tpageId |= 0x00800000u;
        }
    }

    uint32_t diff;
    if (g_lastTexId() == 0xffffffffu) {
        diff = 0xe0f1ffffu;
    } else {
        diff = (g_lastTexId() ^ tpageId) & 0xe0f1ffffu;
        if (diff == 0u) {
            return;
        }
    }

    uint8_t* stateMgr = GetStateManager();
    g_lastTexId() = tpageId;

    // Texture binding change (bits 0..10)
    if ((diff & 0x7ffu) != 0u) {
        if (stateMgr != nullptr) {
            cdc::PCDeviceTexture* devTex = tex.deviceTexture ? tex.deviceTexture : list[0].deviceTexture;
            StateManager_SetTexture(stateMgr, 0u, devTex);
        }
        diff &= ~0x7ffu;
    }
    if (diff == 0u) {
        return;
    }

    // Blend mode change (bits 13..16: mask 0x1e000)
    if ((diff & 0x1e000u) != 0u) {
        void* d3dDev = GetD3DDevice();
        const uint32_t blendMode = tpageId & 0x1e000u;
        switch (blendMode) {
        case 0x0000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 0u); // ALPHABLENDENABLE = FALSE
                StateManager_SetRenderState(stateMgr, 0x22u, g_fogColor()); // FOGCOLOR
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 2u); // COLORARG1 = TEXTURE
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0u); // COLORARG2 = DIFFUSE
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0x2000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u); // BLENDOP = ADD
                StateManager_SetRenderState(stateMgr, 0x22u, g_fogColor());
                StateManager_SetRenderState(stateMgr, 0x13u, 5u); // SRCBLEND = SRCALPHA
                StateManager_SetRenderState(stateMgr, 0x14u, 6u); // DESTBLEND = INVSRCALPHA
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 2u);
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0u);
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0x4000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u); // ADD
                StateManager_SetRenderState(stateMgr, 0x22u, 0u); // black fog
                StateManager_SetRenderState(stateMgr, 0x13u, 5u); // SRCALPHA
                StateManager_SetRenderState(stateMgr, 0x14u, 2u); // ONE
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 2u);
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0u);
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0x6000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 3u); // REVSUBTRACT
                StateManager_SetRenderState(stateMgr, 0x22u, 0u);
                StateManager_SetRenderState(stateMgr, 0x13u, 5u); // SRCALPHA
                StateManager_SetRenderState(stateMgr, 0x14u, 2u); // ONE
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 2u);
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0u);
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0x8000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u); // ADD
                StateManager_SetRenderState(stateMgr, 0x22u, g_fogColor());
                StateManager_SetRenderState(stateMgr, 0x13u, 9u); // DESTCOLOR
                StateManager_SetRenderState(stateMgr, 0x14u, 5u); // SRCALPHA
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 0x22u); // TEXTURE | ALPHAREPLICATE
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0x20u); // DIFFUSE | ALPHAREPLICATE
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0xc000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u);
                StateManager_SetRenderState(stateMgr, 0x13u, 1u); // ZERO
                StateManager_SetRenderState(stateMgr, 0x14u, 2u); // ONE
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0xe000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u);
                StateManager_SetRenderState(stateMgr, 0x22u, g_fogColor());
                StateManager_SetRenderState(stateMgr, 0x13u, 7u); // DESTALPHA
                StateManager_SetRenderState(stateMgr, 0x14u, 8u); // INVDESTALPHA
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 2u);
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0u);
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0x10000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u);
                StateManager_SetRenderState(stateMgr, 0x22u, 0u);
                StateManager_SetRenderState(stateMgr, 0x13u, 7u); // DESTALPHA
                StateManager_SetRenderState(stateMgr, 0x14u, 2u); // ONE
            }
            if (d3dDev != nullptr) {
                D3DDev_SetTextureStageState(d3dDev, 0u, 2u, 2u);
                D3DDev_SetTextureStageState(d3dDev, 0u, 3u, 0u);
            }
            D3DTEX_SetColorWrite(0x0fu);
            break;

        case 0x12000u:
            if (stateMgr != nullptr) {
                StateManager_SetRenderState(stateMgr, 0x1bu, 1u);
                StateManager_SetRenderState(stateMgr, 0xabu, 1u);
                StateManager_SetRenderState(stateMgr, 0x13u, 2u); // ONE
                StateManager_SetRenderState(stateMgr, 0x14u, 1u); // ZERO
            }
            D3DTEX_SetColorWrite(0x08u); // ALPHA only
            diff |= 0x1000u;
            tpageId |= 0x1000u;
            g_lastTexId() = tpageId;
            break;

        default:
            break;
        }
        diff &= ~0x1e000u;
    }
    if (diff == 0u) {
        return;
    }

    // Cull mode (bit 21: 0x200000)
    if ((diff & 0x200000u) != 0u) {
        if (stateMgr != nullptr) {
            StateManager_SetRenderState(stateMgr, 0x16u, (tpageId & 0x200000u) ? 2u : 1u);
        }
        diff &= ~0x200000u;
    }
    if (diff == 0u) {
        return;
    }

    // Texture wrap U/V (bits 22..23: 0xc00000)
    if ((diff & 0xc00000u) != 0u) {
        uint32_t wrap = 0u;
        if ((tpageId & 0x400000u) != 0u) {
            wrap = 1u;
        }
        if ((tpageId & 0x800000u) != 0u) {
            wrap |= 2u;
        }
        if (stateMgr != nullptr) {
            StateManager_SetTextureWrap(stateMgr, 0u, wrap);
        }
        diff &= ~0xc00000u;
    }
    if (diff == 0u) {
        return;
    }

    // Alpha test enable (bit 12: 0x1000 — inverted)
    if ((diff & 0x1000u) != 0u) {
        D3DTEX_SetAlphaTestEnable((tpageId & 0x1000u) == 0u);
        diff &= ~0x1000u;
    }
    if (diff == 0u) {
        return;
    }

    // Stencil pass op (bit 29: 0x20000000 -> KEEP=1 / REPLACE=3)
    if ((diff & 0x20000000u) != 0u) {
        if (stateMgr != nullptr) {
            StateManager_SetRenderState(stateMgr, 0x37u, (tpageId & 0x20000000u) ? 3u : 1u);
        }
        diff &= ~0x20000000u;
    }
    if (diff == 0u) {
        return;
    }

    // Stencil func (bit 30: 0x40000000 -> EQUAL=3 / ALWAYS=8)
    if ((diff & 0x40000000u) != 0u) {
        if (stateMgr != nullptr) {
            StateManager_SetRenderState(stateMgr, 0x38u, (tpageId & 0x40000000u) ? 3u : 8u);
        }
        diff &= ~0x40000000u;
    }
    if (diff == 0u) {
        return;
    }

    // Fog enable (bit 20: 0x100000 — inverted)
    if ((diff & 0x100000u) != 0u) {
        if (stateMgr != nullptr) {
            StateManager_SetRenderState(stateMgr, 0x1cu, (tpageId & 0x100000u) ? 0u : 1u);
        }
        diff &= ~0x100000u;
    }
    if (diff == 0u) {
        return;
    }

    // Alpha ref (bit 31: 0x80000000 -> 16 / 1)
    if ((diff & 0x80000000u) != 0u) {
        if (stateMgr != nullptr) {
            StateManager_SetRenderState(stateMgr, 0x18u, (tpageId & 0x80000000u) ? 16u : 1u);
        }
        diff &= ~0x80000000u;
    }
    if (diff == 0u) {
        return;
    }

    // Fill mode (bit 11: 0x800 -> WIREFRAME=2 / SOLID=3)
    if ((diff & 0x800u) != 0u) {
        if (stateMgr != nullptr) {
            StateManager_SetRenderState(stateMgr, 0x08u, (tpageId & 0x800u) ? 2u : 3u);
        }
        diff &= ~0x800u;
    }
    if (diff != 0u) {
        Call_FailAbort("Failed to handle renderstate change!");
    }
}

// Retail: 0x0040ec80 | PDB: 0x0040f440
int D3DTEX_UnLockTexture(int texId)
{
    g_lastTexId() = 0xffffffffu;
    cdc::PCDeviceTexture* devTex = g_textureList()[texId].deviceTexture;
    if (devTex == nullptr) {
        return 0;
    }
    void* surface = PCDeviceTexture_GetD3DSurface(devTex);
    if (surface == nullptr) {
        return 0;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    using UnlockRectFn = int (__stdcall*)(void*);
    void** vtbl = *reinterpret_cast<void***>(surface);
    const int hr = reinterpret_cast<UnlockRectFn>(vtbl[0x38 / 4])(surface);
    return (hr >= 0) ? 1 : 0;
#else
    return 0;
#endif
}

// Retail: 0x0040ecc0 | PDB: 0x0040f480
int D3DTEX_Init()
{
    if (g_cacheInit() == 0) {
        TextureD3D* list = g_textureList();
        for (int i = 0; i < D3DTEX_MAX_TEXTURES; ++i) {
            list[i].deviceTexture = nullptr;
            list[i].texflags = 0u;
        }

        const int whiteSlot = SKUTEX_AllocateTextureSlot();
        SKUTEX_AllocateTexture(whiteSlot, 8, 8, 0x15u /* D3DFMT_A8R8G8B8 */, 3, 0, false);

        uint32_t whitePixels[128];
        std::memset(whitePixels, 0xff, sizeof(whitePixels));
        SKUTEX_WritePixels(0, whitePixels, 8, 8);

        // Reserve special texture slots 1275..1279.
        list[1277].texflags = 0x13u;
        list[1278].texflags = 0x13u;
        list[1279].texflags = 0x13u;
        list[1276].texflags = 0x03u;
        list[1275].texflags = 0x13u;

        g_cacheInit() = 1;
    }

    g_lastTexId() = 0xffffffffu;
    if (g_initialised() == 0) {
        g_initialised() = 1;
    }
    return 1;
}

// Retail: 0x0040ed80 | PDB: 0x0040f540
void SKUTEX_FreeTexture(int texId, bool keepSlot)
{
    TextureD3D* list = g_textureList();
    TextureD3D& entry = list[texId];

    if (entry.deviceTexture != nullptr) {
        if (entry.pcTexture != nullptr) {
            ReleasePCTexture(entry.pcTexture);
        }
        entry.pcTexture = nullptr;
        entry.deviceTexture = nullptr;
    }

    entry.texflags = 0u;
    if (static_cast<int>(g_lastTexId() & 0x7ffu) == texId) {
        g_lastTexId() = 0xffffffffu;
    }

    if (keepSlot) {
        entry.texflags = 0x01u;
        entry.width = list[0].width;
        entry.height = list[0].height;
        entry.miplevels = list[0].miplevels;
        entry.flags = 0;
    }
}

// Retail: 0x0040ee10 | PDB: 0x0040f5d0
void D3DTEX_ReleaseAll()
{
    TextureD3D* list = g_textureList();
    for (int i = 0; i < D3DTEX_MAX_TEXTURES; ++i) {
        if ((list[i].texflags & 0x01u) != 0u && (list[i].texflags & 0x02u) == 0u) {
            if (list[i].deviceTexture != nullptr) {
                if (list[i].pcTexture != nullptr) {
                    ReleasePCTexture(list[i].pcTexture);
                }
                list[i].pcTexture = nullptr;
                list[i].deviceTexture = nullptr;
            }
            list[i].texflags = 0u;
            if (static_cast<int>(g_lastTexId() & 0x7ffu) == i) {
                g_lastTexId() = 0xffffffffu;
            }
        }
    }
}

// Retail: 0x0040ee70 | PDB: 0x0040f630
int D3DTEX_Shutdown(bool releaseAll)
{
    if (g_initialised() != 0) {
        if (releaseAll) {
            D3DTEX_ReleaseAll();
        }
        g_initialised() = 0;
    }
    return 1;
}
