#ifndef GAME_PC_D3D_D3DSHADOW_H
#define GAME_PC_D3D_D3DSHADOW_H

#include <cstdint>

struct BGInstance;

void D3DShadow_ResetShadowLists();                     // PDB: 0x0040ddb0
void D3DShadow_AddTerrainStrip(const void* strip);     // PDB: 0x0040ddd0
void D3DShadow_AddBgInstance(BGInstance* bgInstance);  // PDB: 0x0040de20
void D3DShadow_Render();

#endif // GAME_PC_D3D_D3DSHADOW_H
