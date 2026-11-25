#include "game/Draw2D.h"

#include "game/HUDMeter.h"

// PDB: 0x00428280 (?Draw2D_FullRect@@YAXMI@Z)
void Draw2D_FullRect(float z, unsigned int color)
{
    HUDMeter meter;
    meter.DrawRectARGB(0.0f, 0.0f, 1.0f, 1.0f, color, nullptr, z);
}
