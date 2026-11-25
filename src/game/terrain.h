#ifndef GAME_TERRAIN_H
#define GAME_TERRAIN_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

struct Level;
struct StreamUnit;
struct GameTracker;

struct TerrainFSFXEntry {
    uint32_t dtpid;
    int streamUnitID;
    float activeDist;
    float alpha;
    bool active;
};

void TERRAIN_CommonRenderLevel(Level* level, GameTracker* gt);                         // PDB: 0x0046ce50
void TERRAIN_RenderNoCullGroups(Level* level);                                         // PDB: 0x0046cf20
void TERRAIN_GetUnitFog(StreamUnit* unit, float* fogNear, float* fogFar, uint32_t* fogColor); // PDB: 0x0046cfa0
void TERRAIN_DrawUnitFSFX(StreamUnit* unit);                                           // PDB: 0x0046d180
void TERRAIN_FSFXStack_Init();                                                         // PDB: 0x0046d1e0
void TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist);      // PDB: 0x0046d260
void TERRAIN_FSFXStack_Remove(uint32_t dtpid, int streamUnitID);                       // PDB: 0x0046d470
void TERRAIN_FSFXStack_Adjust(uint32_t dtpid, int streamUnitID, float alpha);          // PDB: 0x0046d4c0
void TERRAIN_FSFXStack_Process();                                                      // PDB: 0x0046d510
void TERRAIN_DrawUnits(GameTracker* gt);                                               // PDB: 0x0046d7b0
void TERRAIN_IntroduceInstances(StreamUnit* unit);                                     // PDB: 0x0046d950
void TERRAIN_FSFXStack_Relocate(const cdc::Vector3& offset);                           // PDB: 0x0046dae0

#endif // GAME_TERRAIN_H
