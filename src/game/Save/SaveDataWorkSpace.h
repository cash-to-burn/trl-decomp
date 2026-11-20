#ifndef GAME_SAVE_SAVEDATAWORKSPACE_H
#define GAME_SAVE_SAVEDATAWORKSPACE_H

#include "game/state.h"
#include <cstddef>

// Size: 0x08 bytes (TI: 0x6b50)
class SaveDataWorkSpace {
public:
    // 0x005bd940 (PDB: 0x005c00b0 / ?GetStorage@SaveDataWorkSpace@@QAEPAUevControlSaveDataData@@H@Z)
    evControlSaveDataData* GetStorage(int size);

private:
    /* 0x00 */ evControlSaveDataData* m_storage;
    /* 0x04 */ int m_size;
};
static_assert(sizeof(SaveDataWorkSpace) == 0x08, "SaveDataWorkSpace size mismatch");

// 0x0113f7a0 (PDB: ?gSaveDataWorkSpace@@3VSaveDataWorkSpace@@A)
extern SaveDataWorkSpace gSaveDataWorkSpace;

#endif // GAME_SAVE_SAVEDATAWORKSPACE_H
