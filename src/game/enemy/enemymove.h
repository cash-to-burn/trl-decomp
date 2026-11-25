#ifndef GAME_ENEMY_ENEMYMOVE_H
#define GAME_ENEMY_ENEMYMOVE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"

struct Instance;
struct StreamUnit;
struct evCollideForceData;

// Spatial tracker lifecycle & queries
void ENEMY_InitTrackers();                                                                   // 0x004bc360 (PDB: 0x004bded0)
void ENEMY_CollapseTrackers();                                                               // 0x004bb160 (PDB: 0x004bccd0)
void ENEMY_RelocateCoordsForTrackers(StreamUnit* unit, const cdc::Vector3& offset);          // 0x004baff0 (PDB: 0x004bcb60)

// Instance tracker
bool ENEMY_AddToInstanceTracker(Instance* inst);                                             // 0x004bbba0 (PDB: 0x004bd710)
void ENEMY_MoveInstanceTracker(Instance* inst);                                              // 0x004bb040 (PDB: 0x004bcbb0)
void ENEMY_RemoveFromInstanceTracker(Instance* inst);                                        // 0x004bb080 (PDB: 0x004bcbf0)
bool ENEMY_EnemyInInstanceTracker(const cdc::Vector3& pos, float radius, float height);      // 0x004bb0a0 (PDB: 0x004bcc10)
void ENEMY_SendMessageToEnemies(Instance* sender, unsigned int msgID, unsigned int data);    // 0x004bb170 (PDB: 0x004bcce0)

// Markup / stationary gun / water volume tracker
void ENEMY_AddMarkupToTracker(StreamUnit* unit);                                             // 0x004bb020 (PDB: 0x004bcb90)
void ENEMY_RemoveMarkupFromTracker(StreamUnit* unit);                                        // 0x004b8c00 (PDB: 0x004ba770)
void ENEMY_AddStationaryGunToTracker(Instance* gun, const cdc::Vector3& pos);                // 0x004bbbc0 (PDB: 0x004bd730)
void ENEMY_MoveStationaryGunInTracker(Instance* gun, const cdc::Vector3& pos);               // 0x004bb0c0 (PDB: 0x004bcc30)
void ENEMY_RemoveStationaryGunFromTracker(Instance* gun);                                    // 0x004bb110 (PDB: 0x004bcc80)
void ENEMY_AddWaterVolumeToTracker(Instance* vol, const cdc::Vector3& minPt, const cdc::Vector3& maxPt); // 0x004bbbf0 (PDB: 0x004bd760)
void ENEMY_RemoveWaterVolumeFromTracker(Instance* vol);                                      // 0x004bb140 (PDB: 0x004bccb0)

// Ballistic movement helpers
void ENEMY_InitBallisticMove(Instance* inst, const cdc::Vector3& vel, float gravity);        // 0x004b8c20 (PDB: 0x004ba790)
void ENEMY_ProcessBallisticMove(Instance* inst, float dt, float gravity);                    // 0x004bb190 (PDB: 0x004bcd00)
float ENEMY_GetFallDistance(Instance* inst);                                                 // 0x004b8ca0 (PDB: 0x004ba810)
void ENEMY_ExitBallisticMove(Instance* inst);                                                // 0x004b8cc0 (PDB: 0x004ba830)
void ENEMY_GetVelFromCollideForce(cdc::Vector3* outVel, Instance* inst, evCollideForceData* forceData); // 0x004bbc10 (PDB: 0x004bd780)

#endif // GAME_ENEMY_ENEMYMOVE_H
