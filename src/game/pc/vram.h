#ifndef GAME_PC_VRAM_H
#define GAME_PC_VRAM_H

#include <cstdint>

struct Object;
struct StreamUnit;

void VRAM_InitVramBlockCache();              // PDB: 0x004037d0
bool VRAM_TPageIDLoaded(uint32_t tpageID);   // PDB: 0x004037f0
void VRAM_UpdateObject(Object* object);      // PDB: 0x00403820
void VRAM_UpdateUnit(StreamUnit* unit);      // PDB: 0x00403930

#endif // GAME_PC_VRAM_H
