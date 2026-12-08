#include "game/pc/shaders/Terrain.h"

namespace {

#ifndef TRL_USE_RETAIL_GLOBALS
static const NxShaderTerrainHeader s_terrainShaderHeader = {
    0x00001000u,
    0x0006ab28u,
};
#endif

} // namespace

const NxShaderTerrainHeader* NxShader_Terrain_GetTable() {
#ifdef TRL_USE_RETAIL_GLOBALS
    return reinterpret_cast<const NxShaderTerrainHeader*>(0x01399000u);
#else
    return &s_terrainShaderHeader;
#endif
}

const uint32_t* NxShader_Terrain_GetShader(uint32_t index) {
#ifdef TRL_USE_RETAIL_GLOBALS
    const NxShaderTerrainHeader* hdr = NxShader_Terrain_GetTable();
    const uint32_t maxEntries = hdr->offsetTableBytes / sizeof(uint32_t);
    if (index >= maxEntries) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(hdr);
    const uint32_t* offsets = reinterpret_cast<const uint32_t*>(base + sizeof(NxShaderTerrainHeader));
    const uint32_t byteOff = offsets[index];
    if (byteOff == 0u || byteOff >= hdr->totalBytes) {
        return nullptr;
    }
    return reinterpret_cast<const uint32_t*>(base + byteOff);
#else
    (void)index;
    return nullptr;
#endif
}
