#ifndef GAME_FXDRAW_H
#define GAME_FXDRAW_H

#include "game/fx.h"

void FX_DrawList(_FXTracker* fxTracker);
void FX_DrawAllGeneralEffects(_FXTracker* fxTracker);
void FX_DrawBlastring(_FXBlastringEffect* effect);
void FX_DrawRibbon(_FXRibbon* ribbon);
void FX_DrawLightning(_FXLightning* lightning);
void FX_DrawWeather(); // PDB: 0x00437ac0
void FX_DrawSprite(_FX_PRIM* prim);
void FX_DrawModel(_FX_PRIM* prim);
void FX_DrawScreenFlash(unsigned int color, float alpha);

#endif // GAME_FXDRAW_H
