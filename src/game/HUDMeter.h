#ifndef GAME_HUDMETER_H
#define GAME_HUDMETER_H

#include <cstdint>

// PDB TI: 0x6b7d / size: 0x01 (1 byte)
class HUDMeter {
public:
    // 0x00454290 (PDB: 0x00455890)
    void DrawRectARGB(float x, float y, float w, float h, uint32_t color, void* texture, float z);
};
static_assert(sizeof(HUDMeter) == 1, "HUDMeter size mismatch");

#endif // GAME_HUDMETER_H
