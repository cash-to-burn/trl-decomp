#include "game/pc/D3D/d3dtextr.h"

#include <cstring>

static const int MAX_D3D_TEXTURES = 512;
static D3DTextureEntry s_d3dTextures[MAX_D3D_TEXTURES];
static uint32_t s_nextTextureID = 1;

void D3DTextr_Init()
{
    std::memset(s_d3dTextures, 0, sizeof(s_d3dTextures));
    s_nextTextureID = 1;
}

void D3DTextr_Shutdown()
{
    std::memset(s_d3dTextures, 0, sizeof(s_d3dTextures));
}

uint32_t D3DTextr_CreateTexture(int width, int height, uint32_t format, const void* data)
{
    (void)data;
    for (int i = 0; i < MAX_D3D_TEXTURES; ++i) {
        if (s_d3dTextures[i].id == 0) {
            D3DTextureEntry& e = s_d3dTextures[i];
            e.id = s_nextTextureID++;
            if (s_nextTextureID == 0) {
                s_nextTextureID = 1;
            }
            e.width = width;
            e.height = height;
            e.format = format;
            e.d3dTexture = nullptr;
            return e.id;
        }
    }
    return 0;
}

void D3DTextr_ReleaseTexture(uint32_t id)
{
    D3DTextureEntry* e = D3DTextr_GetTexture(id);
    if (e) {
        std::memset(e, 0, sizeof(D3DTextureEntry));
    }
}

D3DTextureEntry* D3DTextr_GetTexture(uint32_t id)
{
    if (id == 0) {
        return nullptr;
    }
    for (int i = 0; i < MAX_D3D_TEXTURES; ++i) {
        if (s_d3dTextures[i].id == id) {
            return &s_d3dTextures[i];
        }
    }
    return nullptr;
}
