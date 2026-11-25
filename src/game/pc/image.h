#ifndef GAME_PC_IMAGE_H
#define GAME_PC_IMAGE_H

#include <cstdint>

struct PCImageHandle {
    uint32_t tpageID;
    int width;
    int height;
    void* pixelData;
};

PCImageHandle* IMAGE_CreateImage(int width, int height);                             // PDB: 0x00401020
bool IMAGE_WriteImage(PCImageHandle* image, const void* srcPixels, int pitch);       // PDB: 0x004011e0
void IMAGE_FreeImage(PCImageHandle* image);                                          // PDB: 0x00401410
PCImageHandle* IMAGE_LoadImage(const char* filename);                                // PDB: 0x00401480
uint32_t IMAGE_GetTPageID(const PCImageHandle* image);                               // PDB: 0x00401510
void IMAGE_DrawImageAlpha(const PCImageHandle* image, float x, float y, float w, float h, float alpha); // PDB: 0x00401520
void IMAGE_GetSize(const PCImageHandle* image, int* outWidth, int* outHeight);       // PDB: 0x004018e0
void IMAGE_DrawImage(const PCImageHandle* image, float x, float y, float w, float h);// PDB: 0x00401900

#endif // GAME_PC_IMAGE_H
