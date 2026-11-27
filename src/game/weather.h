#ifndef GAME_WEATHER_H
#define GAME_WEATHER_H

#include <cstdint>

struct Level;
namespace cdc {
struct Vector3;
}

// Retail: 0x0046f3d0 | PDB: 0x00470d40 (292 B)
// Looks up the weather heightmap for `level` at world position `pos` (X, Y).
// Returns -32767 (0xffff8001) if out of bounds or no height data exists.
int Weather_GetHeight(Level* level, const cdc::Vector3* pos);

// Retail: ICF 0x0046f500 | PDB: 0x00470e70 (98 B)
// Queries `level` and all currently drawn active StreamUnits for the highest weather height at `pos`.
int Weather_GetHeight_Drawn(Level* level, const cdc::Vector3* pos);

// Retail: ICF 0x0046f500 | PDB: 0x00470e70 (98 B)
int Weather_GetHeight_DrawnShort(Level* level, const cdc::Vector3* pos);

#endif // GAME_WEATHER_H
