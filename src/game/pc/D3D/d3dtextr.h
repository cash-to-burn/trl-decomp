#ifndef GAME_PC_D3D_D3DTEXTR_H
#define GAME_PC_D3D_D3DTEXTR_H

#include <cstddef>
#include <cstdint>

namespace cdc {
class PCDeviceTexture;
class PCTexture;
class TextureMap;
} // namespace cdc

// PDB struct TextureLockInfo (sizeof == 0x0c)
struct TextureLockInfo {
    uint32_t format; // +0x00 (D3DFORMAT)
    uint32_t width;  // +0x04
    uint32_t height; // +0x08
};
static_assert(sizeof(TextureLockInfo) == 0x0c, "TextureLockInfo size mismatch");
static_assert(offsetof(TextureLockInfo, width) == 0x04, "TextureLockInfo::width offset mismatch");
static_assert(offsetof(TextureLockInfo, height) == 0x08, "TextureLockInfo::height offset mismatch");

// PDB struct TextureD3D (sizeof == 0x18)
struct TextureD3D {
    uint32_t width;                     // +0x00
    uint32_t height;                    // +0x04
    uint8_t texflags;                   // +0x08 (bit0=inUse, bit1=special/persistent, bit3=used, bit4=nonPow2)
    uint8_t refcount;                   // +0x09
    uint8_t miplevels;                  // +0x0a
    uint8_t pad0b;                      // +0x0b
    cdc::PCDeviceTexture* deviceTexture;// +0x0c
    cdc::PCTexture* pcTexture;          // +0x10
    int flags;                          // +0x14 (bit0=clampU, bit1=clampV, bit3=rle7, bit4=rle32)
};
static_assert(sizeof(TextureD3D) == 0x18, "TextureD3D size mismatch");
static_assert(offsetof(TextureD3D, texflags) == 0x08, "TextureD3D::texflags offset mismatch");
static_assert(offsetof(TextureD3D, refcount) == 0x09, "TextureD3D::refcount offset mismatch");
static_assert(offsetof(TextureD3D, miplevels) == 0x0a, "TextureD3D::miplevels offset mismatch");
static_assert(offsetof(TextureD3D, deviceTexture) == 0x0c, "TextureD3D::deviceTexture offset mismatch");
static_assert(offsetof(TextureD3D, pcTexture) == 0x10, "TextureD3D::pcTexture offset mismatch");
static_assert(offsetof(TextureD3D, flags) == 0x14, "TextureD3D::flags offset mismatch");

static constexpr int D3DTEX_MAX_TEXTURES = 1280; // 30,720 bytes at retail 0x00ffa668

// Retail: 0x0040e110 | PDB: 0x0040e8d0
TextureLockInfo D3DTEX_GetTextureInfo(int texId);

// Retail: 0x0040e140 | PDB: 0x0040e900
int D3DTEX_LockTexture(int texId, void* lockedRect, void* rect, bool discard);

// Retail: 0x0040e180 | PDB: 0x0040e940
int SKUTEX_GetRefCount(int texId);

// Retail: 0x0040e190 | PDB: 0x0040e950
int SKUTEX_IncRefCount(int texId);

// Retail: 0x0040e1b0 | PDB: 0x0040e970
void D3DTEX_ClearUsedFlag(int texId);

// Retail: 0x0040e1c0 | PDB: 0x0040e980
int SKUTEX_DecRefCount(int texId);

// Retail: 0x0040e1e0 | PDB: 0x0040e9a0
void D3DTEX_UpdateSpecialTexture(uint32_t texId, cdc::PCDeviceTexture* deviceTex);

// Retail: 0x0040e200 | PDB: 0x0040e9c0
cdc::TextureMap* D3DTEX_GetCDCTexture(int tpageId);

// Retail: 0x0040e220 | PDB: 0x0040e9e0
int SKUTEX_AllocateTextureSlot();

// Retail: 0x0040e2a0 | PDB: 0x0040ea60
void SKUTEX_AllocateTexture(
    int texId,
    int width,
    int height,
    uint32_t d3dFormat,
    int mipLevels,
    int flags,
    bool isDynamic);

// Retail: 0x0040e390 | PDB: 0x0040eb50
void SKUTEX_UploadPartialTexture(int texId, int mipLevel, void* data, int size);

// Retail: 0x0040e3c0 | PDB: 0x0040eb80
void SKUTEX_WritePixels(int texId, void* data, int width, int height);

// Retail: 0x0040e5d0 | PDB: 0x0040ed90
void D3DTEX_FlushStateCache();

// Retail: 0x0040e620 | PDB: 0x0040ede0
void D3DTEX_UpdateGlobalColorWrite(uint32_t mask);

// Retail: 0x0040e6c0 | PDB: 0x0040ee80
void D3DTEX_UpdateGlobalAlphaTestEnable(bool enable);

// Retail: 0x0040e710 | PDB: 0x0040eed0
void D3DTEX_SetTPageStateCached(uint32_t tpageId);

// Retail: 0x0040ec80 | PDB: 0x0040f440
int D3DTEX_UnLockTexture(int texId);

// Retail: 0x0040ecc0 | PDB: 0x0040f480
int D3DTEX_Init();

// Retail: 0x0040ed80 | PDB: 0x0040f540
void SKUTEX_FreeTexture(int texId, bool keepSlot);

// Retail: 0x0040ee10 | PDB: 0x0040f5d0
void D3DTEX_ReleaseAll();

// Retail: 0x0040ee70 | PDB: 0x0040f630
int D3DTEX_Shutdown(bool releaseAll);

#endif // GAME_PC_D3D_D3DTEXTR_H
