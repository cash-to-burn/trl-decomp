#include "game/player/playerik.h"

// 0x005b4770 (PDB: 0x005b7080)
void PLAYER_SetSupportFoot(FootSupportEnum foot)
{
    gPlayer->currentSupportFoot = foot;
}

// 0x005b4790 (PDB: 0x005b70a0)
FootSupportEnum PLAYER_GetSupportFoot(void)
{
    return gPlayer->currentSupportFoot;
}
