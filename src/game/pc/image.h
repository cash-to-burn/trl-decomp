#ifndef GAME_PC_IMAGE_H
#define GAME_PC_IMAGE_H

#include "game/fxdraw.h"

#include <cstddef>
#include <cstdint>

// Retail 0x654-byte tiled image descriptor allocated by IMAGE_CreateImage (0x00401020)
struct PCImageHandle {
    /* 0x000 */ uint32_t magic;            // 'IMG!' = 0x494d4721
    /* 0x004 */ int32_t numTilesX;
    /* 0x008 */ int32_t numTilesY;
    /* 0x00c */ int32_t format;
    /* 0x010 */ int32_t width;
    /* 0x014 */ int32_t height;
    /* 0x018 */ int32_t tileWidth;
    /* 0x01c */ int32_t tileHeight;
    /* 0x020 */ int32_t bppShift;
    /* 0x024 */ uint32_t tpageIDs[3][4];
    /* 0x054 */ DRAWVERTEX quads[3][4][4];
};
static_assert(sizeof(PCImageHandle) == 0x654, "PCImageHandle size mismatch");
static_assert(offsetof(PCImageHandle, tpageIDs) == 0x24, "PCImageHandle::tpageIDs offset mismatch");
static_assert(offsetof(PCImageHandle, quads) == 0x54, "PCImageHandle::quads offset mismatch");

// Retail: 0x00401020 | PDB: 0x00401020
PCImageHandle* IMAGE_CreateImage(int width, int height, int bppShift, int format);

// Retail: 0x004011e0 | PDB: 0x004011e0
void IMAGE_WriteImage(PCImageHandle* image, const void* srcPixels);

// Retail: 0x00401410 | PDB: 0x00401410
void IMAGE_FreeImage(PCImageHandle* image);

// Retail: 0x00401480 | PDB: 0x00401480
PCImageHandle* IMAGE_LoadImage(const char* filename);

// Retail: 0x00401520 | PDB: 0x00401510
uint32_t IMAGE_GetTPageID(const PCImageHandle* image, int index);

// Retail: 0x00401530 | PDB: 0x00401520
void IMAGE_DrawImageAlpha(PCImageHandle* image, float x, float y, float w, float h,
                          float z, float r, float g, float b, float alpha, bool forceSort);

// Retail: 0x004018f0 | PDB: 0x004018e0
void IMAGE_GetSize(const PCImageHandle* image, int* outWidth, int* outHeight);

// Retail: 0x00401910 | PDB: 0x00401900
void IMAGE_DrawImage(PCImageHandle* image, float x, float y, float w, float h,
                     float z, float r, float g, float b);

#endif // GAME_PC_IMAGE_H
