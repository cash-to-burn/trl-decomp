#ifndef GAME_PC_D3D_RENDERRA_H
#define GAME_PC_D3D_RENDERRA_H

#include <cstdint>

void RenderRA_Begin();
void RenderRA_End();
void RenderRA_Flush();
void RenderRA_DrawPrim(int primType, const void* verts, int primCount, uint32_t textureID);

#endif // GAME_PC_D3D_RENDERRA_H
