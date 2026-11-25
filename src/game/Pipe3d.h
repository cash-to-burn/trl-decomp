#ifndef GAME_PIPE3D_H
#define GAME_PIPE3D_H

#include <cstdint>

struct Instance;
struct InstanceList;
struct GameTracker;

void PIPE3D_LabelInstanceListsInvisible(InstanceList* list);                              // PDB: 0x00464410
void PIPE3D_InstanceShowObjectsWithStrName(InstanceList* list, const char* name);         // PDB: 0x00464460
void PIPE3D_SetLODModel(Instance* instance, float distance);                              // PDB: 0x004644d0
bool PIPE3D_CheckInstanceVisibility(Instance* instance, GameTracker* gt);                 // PDB: 0x00464600
void PIPE3D_InstanceListMarkVisible(InstanceList* list, GameTracker* gt);                 // PDB: 0x00464900
void PIPE3D_InstanceListMarkCostumesVisible(InstanceList* list, GameTracker* gt);         // PDB: 0x004649c0
void PIPE3D_InstanceListTransformAndDraw(InstanceList* list, GameTracker* gt);            // PDB: 0x00464a50

#endif // GAME_PIPE3D_H
