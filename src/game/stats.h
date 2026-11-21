#pragma once

#ifndef GAME_STATS_H
#define GAME_STATS_H

#include "common.h"

// 0x0046ac90 (PDB: 0x0046c640)
int STATS_PlayedChapterCount();

// 0x0046ad00 (PDB: 0x0046c6b0)
int STATS_PlayableChapterCount();

// 0x0046ad40 (PDB: 0x0046c6f0)
void STATS_UpdateCurrentPercentComplete(bool updateSaved);

#endif // GAME_STATS_H
