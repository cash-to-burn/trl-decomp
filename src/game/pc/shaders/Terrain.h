#ifndef GAME_PC_SHADERS_TERRAIN_H
#define GAME_PC_SHADERS_TERRAIN_H

#include <cstddef>
#include <cstdint>

// Header of NxShader_Terrain in retail .shad section @ 0x01399000 (PDB sec=4 off=0x0, 437,032 B)
struct NxShaderTerrainHeader {
    /* 0x00 */ uint32_t offsetTableBytes; // 0x1000 (1024 uint32_t shader permutation offsets)
    /* 0x04 */ uint32_t totalBytes;       // 0x6ab28 (437,032 bytes)
};
static_assert(sizeof(NxShaderTerrainHeader) == 0x08, "NxShaderTerrainHeader size mismatch");

// Returns pointer to retail NxShader_Terrain permutation table (0x01399000 under TRL_USE_RETAIL_GLOBALS)
const NxShaderTerrainHeader* NxShader_Terrain_GetTable();

// Returns pointer to compiled D3D9 shader bytecode for permutation `index` (or nullptr if out of range)
const uint32_t* NxShader_Terrain_GetShader(uint32_t index);

#endif // GAME_PC_SHADERS_TERRAIN_H
