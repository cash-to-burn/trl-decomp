#ifndef GAME_PC_D3D_D3DTEXTR_H
#define GAME_PC_D3D_D3DTEXTR_H

#include <cstdint>

struct D3DTextureEntry {
    uint32_t id;
    int width;
    int height;
    uint32_t format;
    void* d3dTexture;
};

void D3DTextr_Init();
void D3DTextr_Shutdown();
uint32_t D3DTextr_CreateTexture(int width, int height, uint32_t format, const void* data);
void D3DTextr_ReleaseTexture(uint32_t id);
D3DTextureEntry* D3DTextr_GetTexture(uint32_t id);

#endif // GAME_PC_D3D_D3DTEXTR_H
