#ifndef GAME_ENEMY_ENEMYBEHAVIORB_H
#define GAME_ENEMY_ENEMYBEHAVIORB_H

#include <cstddef>
#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemybehavior.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemymessage.h"
#include "game/enemy/enemystate.h"

struct Instance;

// Behavior type IDs (0x00..0x4c, matching retail 0x00f15d20..0x00f15f90 tables)
enum EnemyBehaviorType : int {
    kBeh_Combat = 0x00,
    kBeh_NonCombat = 0x01,
    kBeh_Attack = 0x02,
    kBeh_ProneAttack = 0x03,
    kBeh_TraversalAttack = 0x04,
    kBeh_TakamotoSecondAttack = 0x05,
    kBeh_AccurateAttack = 0x06,
    kBeh_SlapstickAttack = 0x07,
    kBeh_Reload = 0x08,
    kBeh_Grenade = 0x09,
    kBeh_ThrowBackGrenade = 0x0a,
    kBeh_Counter = 0x0b,
    kBeh_Idle = 0x0c,
    kBeh_Melee = 0x0d,
    kBeh_ForcedMelee = 0x0e,
    kBeh_EmergencyMelee = 0x0f,
    kBeh_Flee = 0x10,
    kBeh_Puppet = 0x11,
    kBeh_StationaryGun = 0x12,
    kBeh_EmergencyAttack = 0x13,
    kBeh_EmergencyCombatIdle = 0x14,
    kBeh_CombatStepIdle = 0x15,
    kBeh_Close = 0x16,
    kBeh_Flank = 0x17,
    kBeh_Cover = 0x18,
    kBeh_MoveBy = 0x19,
    kBeh_MoveAway = 0x1a,
    kBeh_Spawn = 0x1b,
    kBeh_PanicRun = 0x1c,
    kBeh_CombatRollSide = 0x1d,
    kBeh_ForcedCrouch = 0x1e,
    kBeh_WaitForMeleeHit = 0x1f,
    kBeh_WaitForMeleeCounter = 0x20,
    kBeh_WaitForGrappledCounter = 0x21,
    kBeh_Patrol = 0x22,
    kBeh_PatrolIncr = 0x23,
    kBeh_PatrolMove = 0x24,
    kBeh_PatrolLookTurn = 0x25,
    kBeh_PatrolMoveTurn = 0x26,
    kBeh_PatrolAnim = 0x27,
    kBeh_Investigate = 0x28,
    kBeh_InvestigateStart = 0x29,
    kBeh_InvestigateMove = 0x2a,
    kBeh_InvestigateEnd = 0x2b,
    kBeh_Sweep = 0x2c,
    kBeh_SweepStart = 0x2d,
    kBeh_SweepToLastKnownPos = 0x2e,
    kBeh_SweepIdle = 0x2f,
    kBeh_SweepToPossiblePos = 0x30,
    kBeh_Pulled = 0x31,
    kBeh_Rush = 0x32,
    kBeh_TakamotoRush = 0x33,
    kBeh_ScriptAttack = 0x34,
    kBeh_RunAndGun = 0x35,
    kBeh_AtCover = 0x36,
    kBeh_AtCoverIdle = 0x37,
    kBeh_AtCoverStepOutOfCover = 0x38,
    kBeh_AtCoverStepIntoCover = 0x39,
    kBeh_AtCoverCrouch = 0x3a,
    kBeh_AtCoverAttack = 0x3b,
    kBeh_ReturnToCover = 0x3c,
    kBeh_RutlandFleeHeal = 0x3d,
    kBeh_RutlandFlee = 0x3e,
    kBeh_RutlandHeal = 0x3f,
    kBeh_NewClose = 0x40,
    kBeh_AtCoverNewFlank = 0x41,
    kBeh_NewCover = 0x42,
    kBeh_NewFlee = 0x43,
    kBeh_AtCoverNewFlee = 0x44,
    kBeh_SeaSerpentStageOne = 0x45,
    kBeh_SeaSerpentIdle = 0x46,
    kBeh_SeaSerpentMoveToMarker = 0x47,
    kBeh_SeaSerpentInvestigate = 0x48,
    kBeh_SeaSerpentMoveToInvestigate = 0x49,
    kBeh_SeaSerpentGrabAndThrowPlayerInWater = 0x4a,
    kBeh_SeaSerpentIKRamp = 0x4b,
    kBeh_HackMove = 0x4c,
    kBeh_Count = 0x4d
};

// Priority table initialization & lookup
void ENEMY_InitBehaviorPriorities();                                 // 0x00496ef0 (PDB: 0x00498a30)
void ENEMY_SetBehaviorPriority(int behaviorId, int priority);        // 0x00494c40
void ENEMY_SetBehaviorContinuePriority(int behaviorId, int priority);// 0x00494c50
int ENEMY_GetBehaviorPriority(int behaviorId);
int ENEMY_GetBehaviorContinuePriority(int behaviorId);

// Combat & movement query helpers
void ENEMY_CombatBark(Instance* inst, int barkType);                 // 0x004977c0 (PDB: 0x00499300)
bool ENEMY_HasObjectAttackData(Instance* inst, int attackClass);     // 0x00497850 (PDB: 0x00499390)
const void* ENEMY_GetObjectAttackData(Instance* inst, int attackClass); // 0x004978a0 (PDB: 0x004993e0)
const void* ENEMY_GetObjectAttackData_NoArcs(Instance* inst, int attackClass); // 0x0049bd30 (PDB: 0x0049d870)
const void* ENEMY_GetObjectAttackDataWithReloadAnim(Instance* inst); // 0x004981d0 (PDB: 0x00499d10)
bool ENEMY_StartAttack(Instance* inst, int attackClass, const void* attackData); // 0x00497ee0 (PDB: 0x00499a20)
bool ENEMY_CanMelee(Instance* inst, bool forced);                    // 0x00498320 (PDB: 0x00499e60)
bool ENEMY_CanCharge(Instance* inst);                                // 0x00498670 (PDB: 0x0049a1b0)
int ENEMY_GetCounterTactic(Instance* inst);                          // 0x00498730 (PDB: 0x0049a270)
bool ENEMY_CloserThan(Instance* inst, const cdc::Vector3& targetPos, float dist); // 0x0049e0f0 (PDB: 0x0049fc30)
bool ENEMY_OnStepLine(Instance* inst, const cdc::Vector3& pos);      // 0x004a3900 (PDB: 0x004a5440)
bool ENEMY_CheckOffsetPos(Instance* inst, const cdc::Vector3& pos, cdc::Vector3* outPos); // 0x00499910 (PDB: 0x0049b450)
bool ENEMY_GetOffsetMovePosition(Instance* inst, cdc::Vector3* outPos, float dist, float angle); // 0x00499b60 (PDB: 0x0049b6a0)
bool ENEMY_GetMoveAwayPos(Instance* inst, cdc::Vector3* outPos, float minDist); // 0x00499dc0 (PDB: 0x0049b900)
int ENEMY_GetCombatRollDirection(Instance* inst);                    // 0x0049a7a0 (PDB: 0x0049c2e0)

// Tactical position search namespace (EnemyFindPos)
namespace EnemyFindPos {

struct FindPosResult {
    cdc::Vector3 m_pos;
    int m_unitID;
    VMarkerData* m_coverData;
    int m_idx;
    float m_score;
    bool m_valid;

    FindPosResult()
        : m_pos(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_unitID(0)
        , m_coverData(nullptr)
        , m_idx(-1)
        , m_score(-1e9f)
        , m_valid(false)
    {}
};

bool ENEMY_CheckTargetIsland(Instance* inst, int islandID);
bool CheckClosePos(Instance* inst, const cdc::Vector3& pos, float minDist, float maxDist);
bool CheckMoveByPos(Instance* inst, const cdc::Vector3& pos);
bool FindRunAndGunPos(Instance* inst, cdc::Vector3* outPos);
bool FindFlankPos(Instance* inst, FindPosResult* outRes);
bool FindNewFlankPos(Instance* inst, FindPosResult* outRes);
bool FindCoverPos(Instance* inst, FindPosResult* outRes);
bool FindNewCoverPos(Instance* inst, FindPosResult* outRes);
bool FindRutlandFleePos(Instance* inst, FindPosResult* outRes);
bool FindFleePos(Instance* inst, FindPosResult* outRes);
bool FindNewFleePos(Instance* inst, FindPosResult* outRes);
bool FindNearestPos(Instance* inst, FindPosResult* outRes);
bool FindSweepPos(Instance* inst, cdc::Vector3* outPos);
void ENEMY_MarkMoveFailure(Instance* inst, int moveType);
void ENEMY_MarkMoveSuccess(Instance* inst, int moveType);

} // namespace EnemyFindPos

#endif // GAME_ENEMY_ENEMYBEHAVIORB_H
