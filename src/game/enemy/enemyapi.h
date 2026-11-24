#pragma once

#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"

struct Instance;
struct GameTracker;
struct StreamUnit;
struct EnemyState;

// Public Enemy API (Original: game/enemy/enemyapi.cpp)
void ENEMY_SwitchState(Instance* inst, EnemyState* state, const void* data);        // 0x00492900 (PDB: 0x00494410)
void ENEMY_SwitchState(Instance* inst, int slot, EnemyState* state);                // 0x00492940 (PDB: 0x00494450)
bool ENEMY_InState(Instance* inst, int slot, EnemyState* state);                    // 0x00492970 (PDB: 0x00494480)
void ENEMY_SetupHPrims(Instance* inst);                                             // 0x004929a0 (PDB: 0x004944b0)
void ENEMY_SetupSeaSerpentHPrims(Instance* inst);                                   // 0x00492a00 (PDB: 0x00494510)
void ENEMY_SetupHPrimsVehicleMan(Instance* inst);                                   // 0x00492a60 (PDB: 0x00494570)
void ENEMY_InitGeoms(Instance* inst);                                               // 0x00492ae0 (PDB: 0x004945f0)

void EnemyInitFunc(Instance* inst, GameTracker* gameTracker);                       // 0x00494030 (PDB: 0x00495b70)
void EnemyProcessFunc(Instance* inst, GameTracker* gameTracker);                    // 0x00492b20 (PDB: 0x00494630)
unsigned int EnemyQueryFunc(Instance* inst, unsigned int query);                    // 0x00492b90 (PDB: 0x004946a0)
void EnemyMessageFunc(Instance* inst, unsigned int message, unsigned int data);     // 0x00492bc0 (PDB: 0x004946d0)
void EnemyCollideFunc(Instance* inst, GameTracker* gameTracker);                    // 0x00492f30 (PDB: 0x00494a70)
void EnemyAdditionalCollideFunc(Instance* inst, GameTracker* gameTracker);          // 0x004932c0 (PDB: 0x00494e00)

void ENEMY_InitSystem();                                                            // 0x00492c00 (PDB: 0x00494710)
void ENEMY_InitSystemForUnit(StreamUnit* unit);                                     // 0x00492c30 (PDB: 0x00494740)
void ENEMY_UninitSystemForUnit(StreamUnit* unit);                                   // 0x00492c40 (PDB: 0x00494750)
void ENEMY_RelocateCoordsForSystem(StreamUnit* unit, const cdc::Vector3& offset);   // 0x00492c50 (PDB: 0x00494760)
void ENEMY_UpdateSystem();                                                          // 0x00492c60 (PDB: 0x00494770)
void ENEMY_UpdateSystemAfterAnimation();                                            // 0x00492c80 (PDB: 0x00494790)
void ENEMY_UpdateSystemAfterCollide();                                              // 0x00493850 (PDB: 0x00495390)
void ENEMY_ResetSystem();                                                           // 0x00492c90 (PDB: 0x004947a0)
void ENEMY_UpdateMusicVarsForEnemy(Instance* inst);                                 // 0x004936a0 (PDB: 0x004951e0)
void ENEMY_UpdateMusicVars();                                                       // 0x00493790 (PDB: 0x004952d0)

void* ENEMY_SetPuppetGoalData(int a, int b, int c, int d);                          // 0x00492ca0 (PDB: 0x004947b0)
void ENEMY_ToggleOneHitKill();                                                      // 0x00492cd0 (PDB: 0x004947e0)
