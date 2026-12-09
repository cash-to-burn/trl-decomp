#ifndef GAME_PC_D3D_D3DFXDRAW_H
#define GAME_PC_D3D_D3DFXDRAW_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

struct _FXTracker;
struct DRAWVERTEX;

// Retail: 0x00406b90 | PDB: 0x00407370
void FXDRAW_InitSun();

// Retail: 0x004dee60 | PDB: 0x004702f0 (ICF no-op in retail)
void FXDRAW_DrawSun();

// Retail: 0x00406d90 | PDB: 0x00407570
void DRAW_FXDrawList(_FXTracker* fxTracker);

// Retail: 0x00407d70 | PDB: 0x00408550
void FXDRAW_DrawModelParticles(cdc::Matrix* viewMat, _FXTracker* fxTracker);

#endif // GAME_PC_D3D_D3DFXDRAW_H
