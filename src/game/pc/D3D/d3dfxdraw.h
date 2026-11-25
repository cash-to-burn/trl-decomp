#ifndef GAME_PC_D3D_D3DFXDRAW_H
#define GAME_PC_D3D_D3DFXDRAW_H

#include <cstdint>

void D3DFXDraw_Init();
void D3DFXDraw_Shutdown();
void D3DFXDraw_DrawQuads(const void* verts, int quadCount, uint32_t textureID, uint32_t blendMode);
void D3DFXDraw_DrawLines(const void* verts, int lineCount, uint32_t blendMode);
void D3DFXDraw_DrawParticles(const void* particles, int count, uint32_t textureID);

#endif // GAME_PC_D3D_D3DFXDRAW_H
