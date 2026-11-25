#include "game/pc/shaders/Terrain.h"

static bool s_terrainShaderReady = false;

bool TerrainShader_Init()
{
    s_terrainShaderReady = true;
    return s_terrainShaderReady;
}

void TerrainShader_Shutdown()
{
    s_terrainShaderReady = false;
}

void TerrainShader_Bind(int technique)
{
    (void)technique;
    (void)s_terrainShaderReady;
}
