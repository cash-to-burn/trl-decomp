#pragma once

#include "cdc/runtime/cdcMath/Math.h"

struct Instance;

// Original: game/enemy/enemydebug.cpp
void ENEMY_NextDebugEnemy();                                                                            // 0x004702f0 (ICF no-op)
void ENEMY_PrevDebugEnemy();                                                                            // 0x004702f0 (ICF no-op)
void ENEMY_CheatPrintXY(Instance* instance, const cdc::Vector3* offset, int xOff, int yOff, const char* fmt, ...); // 0x004b13e0 (PDB: 0x004b2f50)
