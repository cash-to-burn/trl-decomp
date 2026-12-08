#ifndef GAME_PIPE3D_H
#define GAME_PIPE3D_H

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct CameraCore;
struct GameTracker;
struct Level;
struct StreamUnit;

// Visible instance entry stored in retail array at 0x010efbd8 (stride 0x0c)
struct Pipe3dVisibleEntry {
    /* 0x00 */ BaseInstance* instance;
    /* 0x04 */ uint16_t outcode;
    /* 0x06 */ uint16_t reflOutcode;
    /* 0x08 */ float dist;
};
static_assert(sizeof(Pipe3dVisibleEntry) == 0x0c, "Pipe3dVisibleEntry size mismatch");

// Retail: 0x00462a50 | PDB: 0x00464410
void PIPE3D_LabelInstanceListsInvisible();

// Retail: 0x00462aa0 | PDB: 0x00464460
void PIPE3D_InstanceShowObjectsWithStrName(StreamUnit* unit, const char* name, bool show);

// Retail: 0x00462b10 | PDB: 0x004644d0
void PIPE3D_SetLODModel(BaseInstance* instance, int modelIndex);

// Retail: 0x00462c40 | PDB: 0x00464600
void PIPE3D_CheckInstanceVisibility(CameraCore* camera, BaseInstance* instance, Level* level);

// Retail: 0x00462f40 | PDB: 0x00464900
void PIPE3D_InstanceListMarkVisible(StreamUnit* unit, GameTracker* gt, CameraCore* camera);

// Retail: 0x00463000 | PDB: 0x004649c0
void PIPE3D_InstanceListMarkCostumesVisible(StreamUnit* unit, GameTracker* gt, CameraCore* camera);

// Retail: 0x00463090 | PDB: 0x00464a50
void PIPE3D_InstanceListTransformAndDraw(GameTracker* gt, CameraCore* camera);

#endif // GAME_PIPE3D_H
