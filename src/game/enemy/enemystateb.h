#ifndef GAME_ENEMY_ENEMYSTATEB_H
#define GAME_ENEMY_ENEMYSTATEB_H

#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemymessage.h"
#include "game/enemy/enemystate.h"

struct Instance;

// Combat, projectile, hit & death helpers (enemystateb.obj)
void ENEMY_Shoot(Instance* inst, const cdc::Vector3& targetPos, bool altFire);       // 0x004c51e0 (PDB: 0x004c6d30)
void ENEMY_ShootAlt(Instance* inst, const cdc::Vector3& targetPos);                  // 0x004c9c00 (PDB: 0x004cb750)
void ENEMY_DropAlt(Instance* inst);                                                  // 0x004c5690 (PDB: 0x004c71e0)
void ENEMY_Die(Instance* inst, bool ragdoll);                                        // 0x004c57b0 (PDB: 0x004c7300)
void ENEMY_DeathCommon(Instance* inst);                                              // 0x004cf720 (PDB: 0x004d1270)
void ENEMY_LoseHitPoints(Instance* inst, float damage, Instance* attacker);          // 0x004c9da0 (PDB: 0x004cb8f0)
void ENEMY_PlayBark(Instance* inst, int barkID);                                     // 0x004c5860 (PDB: 0x004c73b0)
void ENEMY_CombatMoveBark(Instance* inst, int moveBarkID);                           // 0x004c8210 (PDB: 0x004c9d60)

// Fall, jump, stance & aim helpers
void ENEMY_InitFall(Instance* inst, const cdc::Vector3& vel, float gravity);         // 0x004c6c80 (PDB: 0x004c87d0)
void ENEMY_StartFall(Instance* inst, const cdc::Vector3& vel);                       // 0x004c7110 (PDB: 0x004c8c60)
void ENEMY_StartJump(Instance* inst, const cdc::Vector3& targetPos, float height);   // 0x004d3750 (PDB: 0x004d52a0)
void ENEMY_EndStanceChange(Instance* inst);                                          // 0x004d7710 (PDB: 0x004d9260)
void ENEMY_SetAimAdjustTarget(Instance* inst, const cdc::Vector3& targetPos);        // 0x004c7450 (PDB: 0x004c8fa0)
void ENEMY_SetAttackAimAdjust(Instance* inst, const cdc::Vector3& targetPos);        // 0x004d0280 (PDB: 0x004d1dd0)
bool ENEMY_LinkedAttack(Instance* inst);                                             // 0x004c7580 (PDB: 0x004c90d0)
void ENEMY_EndAttack(Instance* inst);                                                // 0x004c77d0 (PDB: 0x004c9320)
bool ENEMY_CheckBallisticArc(Instance* inst, const cdc::Vector3& start, const cdc::Vector3& end, float speed, float gravity); // 0x004c7940 (PDB: 0x004c9490)
bool ENEMY_CheckMeleeTargetCollide(Instance* inst, Instance* target, float radius);  // 0x004c7d40 (PDB: 0x004c9890)
bool ENEMY_CheckSphereMeleeHit(Instance* inst, const cdc::Vector3& center, float radius, float damage); // 0x004d1110 (PDB: 0x004d2c60)
bool ENEMY_CheckScoopGrenade(Instance* inst);                                        // 0x004d3a20 (PDB: 0x004d5570)
bool ENEMY_CheckMoveAttack(Instance* inst);                                          // 0x004d3e90 (PDB: 0x004d59e0)
bool ENEMY_RepathIfTargetMoved(Instance* inst, const cdc::Vector3& lastGoal, float threshold); // 0x004d4250 (PDB: 0x004d5da0)

// Directional animation & facing helpers
void ENEMY_SetDirAnim(Instance* inst, int dirIndex, bool loop);                      // 0x004ca130 (PDB: 0x004cbc80)
void ENEMY_SetAimAnim(Instance* inst, int animId);                                   // 0x004ca360 (PDB: 0x004cbeb0)
void ENEMY_SetAttackAnim(Instance* inst, int animId);                                // 0x004ca400 (PDB: 0x004cbf50)
bool ENEMY_AnimTurnToDir(Instance* inst, float targetYaw, float maxTurnRate);        // 0x004d0ae0 (PDB: 0x004d2630)
int ENEMY_RandomLeftRightDirection();                                                // 0x004d63b0 (PDB: 0x004d7f00)
float ENEMY_GetDirectionAndFacingToDirection(Instance* inst, const cdc::Vector3& targetPos, float* outDeltaYaw); // 0x004d7910 (PDB: 0x004d9460)
bool ENEMY_GetTargetPosAndFlags(Instance* inst, cdc::Vector3* outPos, uint32_t* outFlags); // 0x004d0620 (PDB: 0x004d2170)
bool ENEMY_IsAdjustPosInMoveLimits(Instance* inst, const cdc::Vector3& pos);         // 0x004c9e70 (PDB: 0x004cb9c0)
int ENEMY_PickAdjustAnimation(Instance* inst, const cdc::Vector3& delta);            // 0x004c9fc0 (PDB: 0x004cbb10)

// Boss-specific helpers (ForceMonster Tesla / Teleport & SeaSerpent IK / Hit)
float ENEMY_GetTeslaNormalDist(Instance* inst, const cdc::Vector3& coilPos);         // 0x004c5a60 (PDB: 0x004c75b0)
bool ENEMY_CheckTeslaCoils(Instance* inst);                                          // 0x004c5bf0 (PDB: 0x004c7740)
void ENEMY_BirthTeleportPointEffectInstances(Instance* inst, const cdc::Vector3& pos); // 0x004c92a0 (PDB: 0x004cadf0)
bool SSHitHandler(Instance* inst, const EnemyMessage& msg);                          // 0x004c6130 (PDB: 0x004c7c80)
void SerpentIKRampStart(Instance* inst, float duration);                             // 0x004ca500 (PDB: 0x004cc050)
void SetupSeaSerpentIK(Instance* inst);                                              // 0x004ca680 (PDB: 0x004cc1d0)
void SerpentIKRampSetSrc(Instance* inst, const cdc::Vector3& srcPos);                // 0x004ca790 (PDB: 0x004cc2e0)
void SSEndTurnHeadToLara(Instance* inst);                                            // 0x004ca910 (PDB: 0x004cc460)

#endif // GAME_ENEMY_ENEMYSTATEB_H
