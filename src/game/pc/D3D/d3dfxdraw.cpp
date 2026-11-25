#include "game/pc/D3D/d3dfxdraw.h"

static bool s_d3dFxDrawReady = false;

void D3DFXDraw_Init()
{
    s_d3dFxDrawReady = true;
}

void D3DFXDraw_Shutdown()
{
    s_d3dFxDrawReady = false;
}

void D3DFXDraw_DrawQuads(const void* verts, int quadCount, uint32_t textureID, uint32_t blendMode)
{
    (void)verts;
    (void)quadCount;
    (void)textureID;
    (void)blendMode;
    (void)s_d3dFxDrawReady;
}

void D3DFXDraw_DrawLines(const void* verts, int lineCount, uint32_t blendMode)
{
    (void)verts;
    (void)lineCount;
    (void)blendMode;
}

void D3DFXDraw_DrawParticles(const void* particles, int count, uint32_t textureID)
{
    (void)particles;
    (void)count;
    (void)textureID;
}
