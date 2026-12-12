#include "game/pc/image.h"

#include <cstring>

namespace {

constexpr uint32_t kImageMagic = 0x494d4721u; // 'IMG!'

// Retail format table at 0x00efd328
constexpr uint32_t kImageD3DFormats[8] = {
    25u,          // D3DFMT_A1R5G5B5
    23u,          // D3DFMT_R5G6B5
    26u,          // D3DFMT_A4R4G4B4
    21u,          // D3DFMT_A8R8G8B8
    0u,           // D3DFMT_UNKNOWN
    0x31545844u,  // 'DXT1'
    0x32545844u,  // 'DXT2'
    0x33545844u,  // 'DXT3'
};

struct TextureInfoResult {
    uint32_t pad0;
    uint32_t texWidth;
    uint32_t texHeight;
};

#ifdef TRL_USE_RETAIL_GLOBALS

inline uint32_t& LastDrawColor() {
    return *reinterpret_cast<uint32_t*>(0x00f2c388u);
}

#else

static uint32_t s_lastDrawColor = 0xffffffffu;

inline uint32_t& LastDrawColor() {
    return s_lastDrawColor;
}

#endif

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

inline void CallD3DTextrWritePixels(uint32_t texId, const void* pixels, int width, int height) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t, const void*, int, int);
    reinterpret_cast<Fn>(0x0040e3c0u)(texId, pixels, width, height);
#else
    (void)texId;
    (void)pixels;
    (void)width;
    (void)height;
#endif
}

inline void CallD3DTextrRelease(uint32_t texId, uint32_t mode) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x0040ed80u)(texId, mode);
#else
    (void)texId;
    (void)mode;
#endif
}

inline TextureInfoResult* CallD3DTextrGetInfo(TextureInfoResult* out, uint32_t texId) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = TextureInfoResult* (*)(TextureInfoResult*, uint32_t);
    return reinterpret_cast<Fn>(0x0040e110u)(out, texId);
#else
    (void)texId;
    out->pad0 = 0;
    out->texWidth = 1;
    out->texHeight = 1;
    return out;
#endif
}

inline void CallRndDrawQuads2D(uint32_t flags, uint32_t tpageId, DRAWVERTEX* verts, int quadCount) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(uint32_t, uint32_t, DRAWVERTEX*, int);
    reinterpret_cast<Fn>(0x00406ae0u)(flags, tpageId, verts, quadCount);
#else
    (void)flags;
    (void)tpageId;
    (void)verts;
    (void)quadCount;
#endif
}

inline void* CallLoadRawFile(const char* filename) {
#ifdef TRL_USE_RETAIL_GLOBALS
    char pathBuf[256];
    using BuildPathFn = void (*)(char*, const char*);
    using GetFsFn = void* (*)();
    using ReadFileFn = void* (*)(const char*, int, void*);
    reinterpret_cast<BuildPathFn>(0x0045c410u)(pathBuf, filename);
    void* fs = reinterpret_cast<GetFsFn>(0x0045c390u)();
    return reinterpret_cast<ReadFileFn>(0x0045c450u)(pathBuf, 0, fs);
#else
    (void)filename;
    return nullptr;
#endif
}

inline void* CallAllocRaw(size_t size) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using InitHeapFn = void (*)();
    if (*reinterpret_cast<uint8_t*>(0x01159cf4u) == 0) {
        reinterpret_cast<InitHeapFn>(0x005d9a00u)();
    }
    void* heap = *reinterpret_cast<void**>(0x01159cfcu);
    using AllocFn = void* (__thiscall*)(void*, size_t, int);
    void** vtbl = *reinterpret_cast<void***>(heap);
    return reinterpret_cast<AllocFn>(vtbl[0x34 / 4])(heap, size, 0);
#else
    return new uint8_t[size];
#endif
}

inline void CallFreeRawFile(void* ptr) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using InitHeapFn = void (*)();
    if (*reinterpret_cast<uint8_t*>(0x01159cf4u) == 0) {
        reinterpret_cast<InitHeapFn>(0x005d9a00u)();
    }
    void* heap = *reinterpret_cast<void**>(0x01159cfcu);
    using FreeFn = void (__thiscall*)(void*, void*);
    void** vtbl = *reinterpret_cast<void***>(heap);
    reinterpret_cast<FreeFn>(vtbl[0x38 / 4])(heap, ptr);
#else
    delete[] reinterpret_cast<uint8_t*>(ptr);
#endif
}

} // namespace

// Retail: 0x00401020 | PDB: 0x00401020
PCImageHandle* IMAGE_CreateImage(int width, int height, int bppShift, int format) {
    PCImageHandle* img = reinterpret_cast<PCImageHandle*>(CallAllocRaw(sizeof(PCImageHandle)));
    std::memset(img, 0, sizeof(PCImageHandle));

    img->magic = kImageMagic;
    img->format = format;
    img->bppShift = bppShift;
    img->width = width;
    img->height = height;
    img->tileWidth = width;
    img->tileHeight = height;
    img->numTilesX = (width + width - 1) / width;
    img->numTilesY = (height + height - 1) / height;

    for (int ty = 0; ty < img->numTilesY; ++ty) {
        for (int tx = 0; tx < img->numTilesX; ++tx) {
            DRAWVERTEX* q = img->quads[ty][tx];
            q[0].u = 0.0f;
            q[0].v = 0.0f;
            q[1].v = 0.0f;
            q[2].u = 0.0f;

            float uMax = 1.0f;
            if ((tx + 1) * img->tileWidth > img->width) {
                uMax = static_cast<float>(img->width - tx * img->tileWidth) /
                       static_cast<float>(img->tileWidth);
            }
            q[1].u = uMax;
            q[3].u = uMax;

            float vMax = 1.0f;
            if ((ty + 1) * img->tileHeight > img->height) {
                vMax = static_cast<float>(img->height - ty * img->tileHeight) /
                       static_cast<float>(img->tileHeight);
            }
            q[2].v = vMax;
            q[3].v = vMax;

            const uint32_t slot = CallD3DTextrAllocSlot();
            img->tpageIDs[ty][tx] = slot;
            const uint32_t d3dFmt = (format >= 0 && format < 8) ? kImageD3DFormats[format] : 0u;
            CallD3DTextrCreate(slot, static_cast<uint32_t>(img->tileWidth),
                               static_cast<uint32_t>(img->tileHeight), d3dFmt, 0u, 0u, 0u);
        }
    }

    return img;
}

// Retail: 0x004011e0 | PDB: 0x004011e0
void IMAGE_WriteImage(PCImageHandle* image, const void* srcPixels) {
    if (image->numTilesX == 1 && image->numTilesY == 1) {
        CallD3DTextrWritePixels(image->tpageIDs[0][0], srcPixels,
                                image->tileWidth, image->tileHeight);
        return;
    }

    const int shift = image->bppShift;
    const int tileRowBytes = image->tileWidth << shift;
    const int tileBufBytes = (image->tileWidth * image->tileHeight) << shift;
    uint8_t* tileBuf = new uint8_t[tileBufBytes];
    const uint8_t* src = reinterpret_cast<const uint8_t*>(srcPixels);

    for (int ty = 0; ty < image->numTilesY; ++ty) {
        for (int tx = 0; tx < image->numTilesX; ++tx) {
            for (int row = 0; row < image->tileHeight; ++row) {
                uint8_t* dstRow = tileBuf + ((row * image->tileWidth) << shift);
                const int srcY = ty * image->tileHeight + row;
                if (srcY >= image->height) {
                    std::memset(dstRow, 0, static_cast<size_t>(tileRowBytes));
                } else {
                    const int srcX = tx * image->tileWidth;
                    const int srcByteOff = ((srcY * image->width) + srcX) << shift;
                    if (srcX + image->tileWidth > image->width) {
                        const int copyBytes = (image->width - srcX) << shift;
                        std::memcpy(dstRow, src + srcByteOff, static_cast<size_t>(copyBytes));
                        std::memset(dstRow + copyBytes, 0, static_cast<size_t>(tileRowBytes - copyBytes));
                    } else {
                        std::memcpy(dstRow, src + srcByteOff, static_cast<size_t>(tileRowBytes));
                    }
                }
            }
            CallD3DTextrWritePixels(image->tpageIDs[ty][tx], tileBuf,
                                    image->tileWidth, image->tileHeight);
        }
    }

    delete[] tileBuf;
}

// Retail: 0x00401410 | PDB: 0x00401410
void IMAGE_FreeImage(PCImageHandle* image) {
    if (image == nullptr) {
        return;
    }
    for (int ty = 0; ty < image->numTilesY; ++ty) {
        for (int tx = 0; tx < image->numTilesX; ++tx) {
            CallD3DTextrRelease(image->tpageIDs[ty][tx], 0u);
        }
    }
    CallFreeRawFile(image);
}

// Retail: 0x00401480 | PDB: 0x00401480
PCImageHandle* IMAGE_LoadImage(const char* filename) {
    void* rawFile = CallLoadRawFile(filename);
    if (rawFile == nullptr) {
        return nullptr;
    }
    const uint8_t* hdr = reinterpret_cast<const uint8_t*>(rawFile);
    const uint32_t pixelOffset = *reinterpret_cast<const uint32_t*>(hdr + 0x04);
    const int32_t format = *reinterpret_cast<const int32_t*>(hdr + 0x0c);
    const int32_t width = *reinterpret_cast<const int32_t*>(hdr + 0x14);
    const int32_t height = *reinterpret_cast<const int32_t*>(hdr + 0x18);
    const int bppShift = (format == 3) ? 2 : 1;

    PCImageHandle* img = IMAGE_CreateImage(width, height, bppShift, format);
    IMAGE_WriteImage(img, hdr + pixelOffset);
    CallFreeRawFile(rawFile);
    return img;
}

// Retail: 0x00401520 | PDB: 0x00401510
uint32_t IMAGE_GetTPageID(const PCImageHandle* image, int index) {
    const uint32_t* flat = &image->tpageIDs[0][0];
    return flat[index];
}

// Retail: 0x00401530 | PDB: 0x00401520
void IMAGE_DrawImageAlpha(PCImageHandle* image, float x, float y, float w, float h,
                          float z, float r, float g, float b, float alpha, bool forceSort) {
    const float ndcX0 = x * 2.0f - 1.0f;
    const float ndcY0 = y * 2.0f - 1.0f;
    const float ndcW = w * 2.0f;
    const float ndcH = h * 2.0f;

    const int ri = static_cast<int>(r * 128.0f);
    const int gi = static_cast<int>(g * 128.0f);
    const int bi = static_cast<int>(b * 128.0f);

    uint32_t col = 0;
    if (alpha == -1.0f) {
        col = (static_cast<uint32_t>(ri) | 0xffff8000u);
    } else {
        const int ai = static_cast<int>(alpha * 128.0f);
        col = (static_cast<uint32_t>(ai) << 8) | static_cast<uint32_t>(ri);
    }
    col = (col << 8) | static_cast<uint32_t>(gi);
    col = (col << 8) | static_cast<uint32_t>(bi);
    LastDrawColor() = col;

    float sumU = 0.0f;
    for (int tx = 0; tx < image->numTilesX; ++tx) {
        sumU += image->quads[0][tx][1].u;
    }
    float sumV = 0.0f;
    for (int ty = 0; ty < image->numTilesY; ++ty) {
        sumV += image->quads[ty][0][2].v;
    }

    TextureInfoResult texInfo;
    CallD3DTextrGetInfo(&texInfo, image->tpageIDs[0][0]);
    const float scaleX = (ndcW / sumU) * static_cast<float>(texInfo.texWidth) /
                         static_cast<float>(image->width);
    const float scaleY = (ndcH / sumV) * static_cast<float>(texInfo.texHeight) /
                         static_cast<float>(image->height);

    const uint32_t baseFlags = forceSort ? 0x400u : 0u;

    float curY = ndcY0;
    for (int ty = 0; ty < image->numTilesY; ++ty) {
        float curX = ndcX0;
        for (int tx = 0; tx < image->numTilesX; ++tx) {
            DRAWVERTEX* q = image->quads[ty][tx];
            for (int v = 0; v < 4; ++v) {
                q[v].color = LastDrawColor();
                q[v].z = z;
                q[v].x = q[v].u * scaleX + curX;
                q[v].y = q[v].v * scaleY + curY;
            }
            const uint32_t drawFlags = (alpha == -1.0f) ? baseFlags : (baseFlags | 2u);
            CallRndDrawQuads2D(drawFlags, image->tpageIDs[ty][tx], q, 1);
            curX += scaleX;
        }
        curY += scaleY;
    }
}

// Retail: 0x004018f0 | PDB: 0x004018e0
void IMAGE_GetSize(const PCImageHandle* image, int* outWidth, int* outHeight) {
    if (outWidth != nullptr) {
        *outWidth = image->width;
    }
    if (outHeight != nullptr) {
        *outHeight = image->height;
    }
}

// Retail: 0x00401910 | PDB: 0x00401900
void IMAGE_DrawImage(PCImageHandle* image, float x, float y, float w, float h,
                     float z, float r, float g, float b) {
    IMAGE_DrawImageAlpha(image, x, y, w, h, z, r, g, b, -1.0f, false);
}
