#include "game/GameDifficulty.h"
#include "game/GameValue.h"

// 0x0044f5a0 (PDB: 0x00450930)
int GameDifficultySettings::DifficultyIndex() const {
    int idx = static_cast<int>(GetGameValue(kGameDifficultyValue));
    if (idx == 3) {
        idx = 1;
    }
    return idx;
}
