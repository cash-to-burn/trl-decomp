#ifndef GAME_PC_D3D_D3DTERRAIN_H
#define GAME_PC_D3D_D3DTERRAIN_H

#include <cstdint>

struct Level;
struct TerrainGroup;

void D3DTerrain_PrepareLevel(Level* level);
void D3DTerrain_ReleaseLevel(Level* level);
void D3DTerrain_DrawLevel(Level* level, uint32_t flags);
void D3DTerrain_DrawGroup(TerrainGroup* group, uint32_t flags);

#endif // GAME_PC_D3D_D3DTERRAIN_H
