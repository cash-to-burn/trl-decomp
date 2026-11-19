#pragma once

#ifndef GAME_PLAYER_PLAYERIK_H
#define GAME_PLAYER_PLAYERIK_H

#include "game/player/player.h"

// 0x005b4770 (PDB: 0x005b7080 / ?PLAYER_SetSupportFoot@@YAXW4FootSupportEnum@@@Z)
void PLAYER_SetSupportFoot(FootSupportEnum foot);

// 0x005b4790 (PDB: 0x005b70a0 / ?PLAYER_GetSupportFoot@@YA?AW4FootSupportEnum@@XZ)
FootSupportEnum PLAYER_GetSupportFoot(void);

#endif // GAME_PLAYER_PLAYERIK_H
