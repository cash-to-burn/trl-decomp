#include "game/pc/vram.h"

#include <cstring>

static const int MAX_VRAM_CACHE = 256;
static uint32_t s_vramLoadedTPageIDs[MAX_VRAM_CACHE];
static int s_vramLoadedCount = 0;

// PDB: 0x004037d0
void VRAM_InitVramBlockCache()
{
    std::memset(s_vramLoadedTPageIDs, 0, sizeof(s_vramLoadedTPageIDs));
    s_vramLoadedCount = 0;
}

// PDB: 0x004037f0
bool VRAM_TPageIDLoaded(uint32_t tpageID)
{
    for (int i = 0; i < s_vramLoadedCount; ++i) {
        if (s_vramLoadedTPageIDs[i] == tpageID) {
            return true;
        }
    }
    return false;
}

// PDB: 0x00403820
void VRAM_UpdateObject(Object* object)
{
    (void)object;
}

// PDB: 0x00403930
void VRAM_UpdateUnit(StreamUnit* unit)
{
    (void)unit;
}
