#ifndef GAME_ENEMY_ENEMYANIM_H
#define GAME_ENEMY_ENEMYANIM_H

#include "game/anim/anim.h"
#include "game/enemy/enemydata.h"

struct Instance;

// 0x0048e2d0 (PDB: 0x0048fde0)
int ENEMY_AnimCallback(
    AnimProcessor* ap,
    int sectionID,
    G2AnimCallbackMsg msg,
    int messageDataA,
    int messageDataB,
    void* callbackData);

// 0x0048e420 (PDB: 0x0048ff30)
int ENEMY_SecondAnimCallback(
    AnimProcessor* ap,
    int sectionID,
    G2AnimCallbackMsg msg,
    int messageDataA,
    int messageDataB,
    void* callbackData);

#endif // GAME_ENEMY_ENEMYANIM_H
