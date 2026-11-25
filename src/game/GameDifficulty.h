#pragma once

#ifndef GAME_GAMEDIFFICULTY_H
#define GAME_GAMEDIFFICULTY_H

#include "common.h"

// PDB TI: 0x8928 / 0x892a
struct GameDifficultySettings {
    struct GameDifficulty {
        /* 0x000 */ float enemyAccuracyMult;
        /* 0x004 */ float ememyDamageMult;
        /* 0x008 */ float healthInitMult;
        /* 0x00c */ float healthDecreaseMult;
        /* 0x010 */ float healthPackDropMult;
        /* 0x014 */ float savingGrabTime;
    };

    /* 0x000 */ GameDifficulty m_setting[3];

    // 0x0044f5a0 (PDB: 0x00450930 / ?DifficultyIndex@GameDifficultySettings@@ABEHXZ)
    int DifficultyIndex() const;

    // 0x004b3340 (PDB: 0x004b4eb0 / ?EnemyDamageAdjust@GameDifficultySettings@@QBEMM@Z)
    float EnemyDamageAdjust(float damage) const;

    // 0x00531720 (PDB: 0x00533400 / ?IsEnabledInGameRADGlow@GameDifficultySettings@@QBE_NXZ)
    bool IsEnabledInGameRADGlow() const;
};

static_assert(sizeof(GameDifficultySettings::GameDifficulty) == 0x18, "GameDifficulty size mismatch");
static_assert(sizeof(GameDifficultySettings) == 0x48, "GameDifficultySettings size mismatch");

#endif // GAME_GAMEDIFFICULTY_H
