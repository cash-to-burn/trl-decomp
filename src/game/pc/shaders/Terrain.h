#ifndef GAME_PC_SHADERS_TERRAIN_H
#define GAME_PC_SHADERS_TERRAIN_H

#include <cstdint>

bool TerrainShader_Init();
void TerrainShader_Shutdown();
void TerrainShader_Bind(int technique);

#endif // GAME_PC_SHADERS_TERRAIN_H
