#ifndef GAME_PLAYER_MARKUP_H
#define GAME_PLAYER_MARKUP_H

#include "game/markup.h"

// 0x005d7e70 (PDB: 0x005da9c0 / ?PLAYER_PolyLineGetSegmentDirection@@YA?AVVector3@cdc@@PBVMarkUpBox@@HM@Z)
cdc::Vector3 PLAYER_PolyLineGetSegmentDirection(const MarkUpBox* markup, int seg, float zRot);

#endif // GAME_PLAYER_MARKUP_H
