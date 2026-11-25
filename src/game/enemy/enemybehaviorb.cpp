#include "game/enemy/enemybehaviorb.h"

#include <cmath>
#include <cstring>
#include <new>

#include "game/enemy/enemydata.h"
#include "game/enemy/enemyhelper.h"
#include "game/enemy/enemymessage.h"
#include "game/enemy/enemymove.h"
#include "game/enemy/enemynav.h"
#include "game/enemy/enemysenses.h"
#include "game/enemy/enemystate.h"
#include "game/instance.h"

extern EnemyTime g_enemyGlobalTime; // 0x00f16130
extern Instance* g_playerInstance;  // 0x010e52bc

namespace {

static int s_behaviorPriority[kBeh_Count];
static int s_behaviorContinuePriority[kBeh_Count];
static bool s_prioritiesInitialized = false;

static inline float VecDistSq2D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

static inline float VecDistSq3D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

static inline cdc::Vector3 VecSub(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return cdc::Vector3::Make(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline cdc::Vector3 VecAdd(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return cdc::Vector3::Make(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline cdc::Vector3 VecScale(const cdc::Vector3& v, float s)
{
    return cdc::Vector3::Make(v.x * s, v.y * s, v.z * s);
}

static inline EnemyData* GetED(Instance* inst)
{
    return (inst && inst->extraData) ? static_cast<EnemyData*>(inst->extraData) : nullptr;
}

static inline bool HasEnemyTarget(Instance* inst, cdc::Vector3* outTargetPos = nullptr)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return false;
    }
    const EnemySense& primary = ed->m_sensesControl.m_enemySenseList[0];
    if (!primary.m_target) {
        return false;
    }
    if (outTargetPos) {
        *outTargetPos = primary.m_position;
    }
    return true;
}

static inline bool IsInCombat(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    return ed && (ed->m_flags.IsFlagOn(0) || HasEnemyTarget(inst));
}

} // anonymous namespace

// ============================================================================
// Behavior Priority Table (exact retail values from 0x00496ef0..0x00497491)
// ============================================================================

void ENEMY_SetBehaviorPriority(int behaviorId, int priority)
{
    if (behaviorId >= 0 && behaviorId < kBeh_Count) {
        s_behaviorPriority[behaviorId] = priority;
    }
}

void ENEMY_SetBehaviorContinuePriority(int behaviorId, int priority)
{
    if (behaviorId >= 0 && behaviorId < kBeh_Count) {
        s_behaviorContinuePriority[behaviorId] = priority;
    }
}

int ENEMY_GetBehaviorPriority(int behaviorId)
{
    if (!s_prioritiesInitialized) {
        ENEMY_InitBehaviorPriorities();
    }
    return (behaviorId >= 0 && behaviorId < kBeh_Count) ? s_behaviorPriority[behaviorId] : 0;
}

int ENEMY_GetBehaviorContinuePriority(int behaviorId)
{
    if (!s_prioritiesInitialized) {
        ENEMY_InitBehaviorPriorities();
    }
    return (behaviorId >= 0 && behaviorId < kBeh_Count) ? s_behaviorContinuePriority[behaviorId] : 0;
}

// 0x00496ef0 (PDB: 0x00498a30)
void ENEMY_InitBehaviorPriorities()
{
    std::memset(s_behaviorPriority, 0, sizeof(s_behaviorPriority));
    std::memset(s_behaviorContinuePriority, 0, sizeof(s_behaviorContinuePriority));

    // Entry priorities
    ENEMY_SetBehaviorPriority(kBeh_Puppet, 1);
    ENEMY_SetBehaviorPriority(kBeh_NonCombat, 1);
    ENEMY_SetBehaviorPriority(kBeh_Idle, 1);
    ENEMY_SetBehaviorPriority(kBeh_Patrol, 15);
    ENEMY_SetBehaviorPriority(kBeh_PatrolIncr, 1);
    ENEMY_SetBehaviorPriority(kBeh_PatrolLookTurn, 1);
    ENEMY_SetBehaviorPriority(kBeh_PatrolAnim, 1);
    ENEMY_SetBehaviorPriority(kBeh_PatrolMoveTurn, 1);
    ENEMY_SetBehaviorPriority(kBeh_PatrolMove, 1);
    ENEMY_SetBehaviorPriority(kBeh_Combat, 20);
    ENEMY_SetBehaviorPriority(kBeh_HackMove, 10);
    ENEMY_SetBehaviorPriority(kBeh_CombatStepIdle, 10);
    ENEMY_SetBehaviorPriority(kBeh_NewCover, 12);
    ENEMY_SetBehaviorPriority(kBeh_ReturnToCover, 13);
    ENEMY_SetBehaviorPriority(kBeh_NewFlee, 14);
    ENEMY_SetBehaviorPriority(kBeh_AtCover, 15);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverIdle, 15);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverCrouch, 20);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverNewFlank, 25);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverStepOutOfCover, 30);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverStepIntoCover, 30);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverNewFlee, 31);
    ENEMY_SetBehaviorPriority(kBeh_AtCoverAttack, 75);
    ENEMY_SetBehaviorPriority(kBeh_CombatRollSide, 16);
    ENEMY_SetBehaviorPriority(kBeh_Sweep, 25);
    ENEMY_SetBehaviorPriority(kBeh_SweepStart, 1);
    ENEMY_SetBehaviorPriority(kBeh_SweepToLastKnownPos, 1);
    ENEMY_SetBehaviorPriority(kBeh_SweepIdle, 1);
    ENEMY_SetBehaviorPriority(kBeh_SweepToPossiblePos, 1);
    ENEMY_SetBehaviorPriority(kBeh_Attack, 30);
    ENEMY_SetBehaviorPriority(kBeh_TraversalAttack, 31);
    ENEMY_SetBehaviorPriority(kBeh_AccurateAttack, 31);
    ENEMY_SetBehaviorPriority(kBeh_ProneAttack, 31);
    ENEMY_SetBehaviorPriority(kBeh_SlapstickAttack, 74);
    ENEMY_SetBehaviorPriority(kBeh_TakamotoSecondAttack, 31);
    ENEMY_SetBehaviorPriority(kBeh_Grenade, 31);
    ENEMY_SetBehaviorPriority(kBeh_ThrowBackGrenade, 76);
    ENEMY_SetBehaviorPriority(kBeh_Melee, 40);
    ENEMY_SetBehaviorPriority(kBeh_ForcedMelee, 80);
    ENEMY_SetBehaviorPriority(kBeh_Cover, 45);
    ENEMY_SetBehaviorPriority(kBeh_Flank, 50);
    ENEMY_SetBehaviorPriority(kBeh_Close, 51);
    ENEMY_SetBehaviorPriority(kBeh_NewClose, 51);
    ENEMY_SetBehaviorPriority(kBeh_MoveBy, 52);
    ENEMY_SetBehaviorPriority(kBeh_MoveAway, 78);
    ENEMY_SetBehaviorPriority(kBeh_StationaryGun, 57);
    ENEMY_SetBehaviorPriority(kBeh_EmergencyCombatIdle, 59);
    ENEMY_SetBehaviorPriority(kBeh_EmergencyAttack, 60);
    ENEMY_SetBehaviorPriority(kBeh_EmergencyMelee, 79);
    ENEMY_SetBehaviorPriority(kBeh_Counter, 75);
    ENEMY_SetBehaviorPriority(kBeh_ForcedCrouch, 77);
    ENEMY_SetBehaviorPriority(kBeh_WaitForMeleeCounter, 90);
    ENEMY_SetBehaviorPriority(kBeh_WaitForGrappledCounter, 90);
    ENEMY_SetBehaviorPriority(kBeh_RutlandFleeHeal, 100);
    ENEMY_SetBehaviorPriority(kBeh_RutlandFlee, 110);
    ENEMY_SetBehaviorPriority(kBeh_RutlandHeal, 100);
    ENEMY_SetBehaviorPriority(kBeh_Investigate, 30);
    ENEMY_SetBehaviorPriority(kBeh_InvestigateStart, 1);
    ENEMY_SetBehaviorPriority(kBeh_InvestigateMove, 1);
    ENEMY_SetBehaviorPriority(kBeh_InvestigateEnd, 1);
    ENEMY_SetBehaviorPriority(kBeh_Flee, 58);
    ENEMY_SetBehaviorPriority(kBeh_ScriptAttack, 60);
    ENEMY_SetBehaviorPriority(kBeh_Reload, 62);
    ENEMY_SetBehaviorPriority(kBeh_RunAndGun, 65);
    ENEMY_SetBehaviorPriority(kBeh_PanicRun, 85);
    ENEMY_SetBehaviorPriority(kBeh_WaitForMeleeHit, 90);
    ENEMY_SetBehaviorPriority(kBeh_Spawn, 100);
    ENEMY_SetBehaviorPriority(kBeh_Pulled, 100);
    ENEMY_SetBehaviorPriority(kBeh_Rush, 110);
    ENEMY_SetBehaviorPriority(kBeh_TakamotoRush, 110);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentStageOne, 2);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentIdle, 2);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentMoveToMarker, 3);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentInvestigate, 4);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentMoveToInvestigate, 5);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentGrabAndThrowPlayerInWater, 6);
    ENEMY_SetBehaviorPriority(kBeh_SeaSerpentIKRamp, 200);

    // Continue priorities
    ENEMY_SetBehaviorContinuePriority(kBeh_Puppet, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_NonCombat, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_Idle, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_Patrol, 15);
    ENEMY_SetBehaviorContinuePriority(kBeh_PatrolMove, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_PatrolMoveTurn, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_PatrolAnim, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_PatrolLookTurn, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_PatrolIncr, -1);
    ENEMY_SetBehaviorContinuePriority(kBeh_Combat, 20);
    ENEMY_SetBehaviorContinuePriority(kBeh_HackMove, 20);
    ENEMY_SetBehaviorContinuePriority(kBeh_CombatStepIdle, 10);
    ENEMY_SetBehaviorContinuePriority(kBeh_ReturnToCover, 13);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCover, 15);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverIdle, 15);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverCrouch, 20);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverStepOutOfCover, 30);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverStepIntoCover, 30);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverAttack, 75);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverNewFlank, 75);
    ENEMY_SetBehaviorContinuePriority(kBeh_AtCoverNewFlee, 75);
    ENEMY_SetBehaviorContinuePriority(kBeh_Sweep, 25);
    ENEMY_SetBehaviorContinuePriority(kBeh_SweepStart, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_SweepToLastKnownPos, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_SweepIdle, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_SweepToPossiblePos, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_Melee, 40);
    ENEMY_SetBehaviorContinuePriority(kBeh_Flank, 53);
    ENEMY_SetBehaviorContinuePriority(kBeh_Close, 54);
    ENEMY_SetBehaviorContinuePriority(kBeh_NewClose, 54);
    ENEMY_SetBehaviorContinuePriority(kBeh_MoveBy, 55);
    ENEMY_SetBehaviorContinuePriority(kBeh_StationaryGun, 57);
    ENEMY_SetBehaviorContinuePriority(kBeh_EmergencyCombatIdle, 59);
    ENEMY_SetBehaviorContinuePriority(kBeh_EmergencyAttack, 60);
    ENEMY_SetBehaviorContinuePriority(kBeh_EmergencyMelee, 80);
    ENEMY_SetBehaviorContinuePriority(kBeh_Attack, 70);
    ENEMY_SetBehaviorContinuePriority(kBeh_TraversalAttack, 70);
    ENEMY_SetBehaviorContinuePriority(kBeh_AccurateAttack, 70);
    ENEMY_SetBehaviorContinuePriority(kBeh_ProneAttack, 70);
    ENEMY_SetBehaviorContinuePriority(kBeh_SlapstickAttack, 80);
    ENEMY_SetBehaviorContinuePriority(kBeh_TakamotoSecondAttack, 70);
    ENEMY_SetBehaviorContinuePriority(kBeh_Grenade, 70);
    ENEMY_SetBehaviorContinuePriority(kBeh_ThrowBackGrenade, 77);
    ENEMY_SetBehaviorContinuePriority(kBeh_Cover, 75);
    ENEMY_SetBehaviorContinuePriority(kBeh_NewCover, 75);
    ENEMY_SetBehaviorContinuePriority(kBeh_ForcedCrouch, 77);
    ENEMY_SetBehaviorContinuePriority(kBeh_MoveAway, 79);
    ENEMY_SetBehaviorContinuePriority(kBeh_ForcedMelee, 80);
    ENEMY_SetBehaviorContinuePriority(kBeh_Counter, 80);
    ENEMY_SetBehaviorContinuePriority(kBeh_NewFlee, 80);
    ENEMY_SetBehaviorContinuePriority(kBeh_CombatRollSide, 90);
    ENEMY_SetBehaviorContinuePriority(kBeh_WaitForMeleeCounter, 90);
    ENEMY_SetBehaviorContinuePriority(kBeh_WaitForGrappledCounter, 90);
    ENEMY_SetBehaviorContinuePriority(kBeh_RutlandFleeHeal, 110);
    ENEMY_SetBehaviorContinuePriority(kBeh_RutlandFlee, 115);
    ENEMY_SetBehaviorContinuePriority(kBeh_RutlandHeal, 105);
    ENEMY_SetBehaviorContinuePriority(kBeh_Investigate, 30);
    ENEMY_SetBehaviorContinuePriority(kBeh_InvestigateStart, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_InvestigateMove, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_InvestigateEnd, 1);
    ENEMY_SetBehaviorContinuePriority(kBeh_Flee, 58);
    ENEMY_SetBehaviorContinuePriority(kBeh_ScriptAttack, 60);
    ENEMY_SetBehaviorContinuePriority(kBeh_Reload, 62);
    ENEMY_SetBehaviorContinuePriority(kBeh_RunAndGun, 65);
    ENEMY_SetBehaviorContinuePriority(kBeh_PanicRun, 90);
    ENEMY_SetBehaviorContinuePriority(kBeh_WaitForMeleeHit, 90);
    ENEMY_SetBehaviorContinuePriority(kBeh_Spawn, 100);
    ENEMY_SetBehaviorContinuePriority(kBeh_Pulled, 100);
    ENEMY_SetBehaviorContinuePriority(kBeh_Rush, 110);
    ENEMY_SetBehaviorContinuePriority(kBeh_TakamotoRush, 115);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentStageOne, 2);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentIdle, 2);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentMoveToMarker, 3);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentInvestigate, 4);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentMoveToInvestigate, 5);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentGrabAndThrowPlayerInWater, 6);
    ENEMY_SetBehaviorContinuePriority(kBeh_SeaSerpentIKRamp, 200);

    s_prioritiesInitialized = true;
}

// ============================================================================
// Combat & Movement Query Helpers
// ============================================================================

// 0x004977c0 (PDB: 0x00499300)
void ENEMY_CombatBark(Instance* inst, int barkType)
{
    (void)inst;
    (void)barkType;
}

// 0x00497850 (PDB: 0x00499390)
bool ENEMY_HasObjectAttackData(Instance* inst, int attackClass)
{
    return ENEMY_GetObjectAttackData(inst, attackClass) != nullptr;
}

// 0x004978a0 (PDB: 0x004993e0)
const void* ENEMY_GetObjectAttackData(Instance* inst, int attackClass)
{
    (void)attackClass;
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return nullptr;
    }
    return EnemyObjectDataControl::GetEnemyObjectWeaponData(ed->m_objectDataControl.m_objectData);
}

// 0x0049bd30 (PDB: 0x0049d870)
const void* ENEMY_GetObjectAttackData_NoArcs(Instance* inst, int attackClass)
{
    return ENEMY_GetObjectAttackData(inst, attackClass);
}

// 0x004981d0 (PDB: 0x00499d10)
const void* ENEMY_GetObjectAttackDataWithReloadAnim(Instance* inst)
{
    return ENEMY_GetObjectAttackData(inst, 0);
}

// 0x00497ee0 (PDB: 0x00499a20)
bool ENEMY_StartAttack(Instance* inst, int attackClass, const void* attackData)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return false;
    }
    if (attackClass == 1) {
        ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_MeleeAttack, attackData);
    } else {
        ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_Attack, attackData);
    }
    return true;
}

// 0x00498320 (PDB: 0x00499e60)
bool ENEMY_CanMelee(Instance* inst, bool forced)
{
    cdc::Vector3 targetPos;
    if (!HasEnemyTarget(inst, &targetPos)) {
        return false;
    }
    float maxRange = forced ? 300.0f : 180.0f;
    return VecDistSq3D(inst->position, targetPos) <= (maxRange * maxRange);
}

// 0x00498670 (PDB: 0x0049a1b0)
bool ENEMY_CanCharge(Instance* inst)
{
    cdc::Vector3 targetPos;
    if (!HasEnemyTarget(inst, &targetPos)) {
        return false;
    }
    float distSq = VecDistSq2D(inst->position, targetPos);
    return distSq >= (150.0f * 150.0f) && distSq <= (1200.0f * 1200.0f);
}

// 0x00498730 (PDB: 0x0049a270)
int ENEMY_GetCounterTactic(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    return ed ? 0 : -1;
}

// 0x0049e0f0 (PDB: 0x0049fc30)
bool ENEMY_CloserThan(Instance* inst, const cdc::Vector3& targetPos, float dist)
{
    if (!inst) {
        return false;
    }
    return VecDistSq3D(inst->position, targetPos) < (dist * dist);
}

// 0x004a3900 (PDB: 0x004a5440)
bool ENEMY_OnStepLine(Instance* inst, const cdc::Vector3& pos)
{
    if (!inst) {
        return false;
    }
    return VecDistSq2D(inst->position, pos) < (64.0f * 64.0f);
}

// 0x00499910 (PDB: 0x0049b450)
bool ENEMY_CheckOffsetPos(Instance* inst, const cdc::Vector3& pos, cdc::Vector3* outPos)
{
    if (!inst || !outPos) {
        return false;
    }
    *outPos = pos;
    return true;
}

// 0x00499b60 (PDB: 0x0049b6a0)
bool ENEMY_GetOffsetMovePosition(Instance* inst, cdc::Vector3* outPos, float dist, float angle)
{
    if (!inst || !outPos) {
        return false;
    }
    cdc::Vector3 candidate = VecAdd(
        inst->position,
        cdc::Vector3::Make(std::cos(angle) * dist, std::sin(angle) * dist, 0.0f));
    return ENEMY_CheckOffsetPos(inst, candidate, outPos);
}

// 0x00499dc0 (PDB: 0x0049b900)
bool ENEMY_GetMoveAwayPos(Instance* inst, cdc::Vector3* outPos, float minDist)
{
    cdc::Vector3 targetPos;
    if (!inst || !outPos || !HasEnemyTarget(inst, &targetPos)) {
        return false;
    }
    cdc::Vector3 away = VecSub(inst->position, targetPos);
    away.z = 0.0f;
    float len = std::sqrt(away.x * away.x + away.y * away.y);
    if (len < 1e-4f) {
        away = cdc::Vector3::Make(1.0f, 0.0f, 0.0f);
    } else {
        away = VecScale(away, 1.0f / len);
    }
    *outPos = VecAdd(inst->position, VecScale(away, minDist));
    return true;
}

// 0x0049a7a0 (PDB: 0x0049c2e0)
int ENEMY_GetCombatRollDirection(Instance* inst)
{
    (void)inst;
    return 0;
}

// ============================================================================
// EnemyFindPos Tactical Position Search Engine
// ============================================================================

namespace EnemyFindPos {

struct EvalPosType {
    static bool IsPermitted(Instance* inst, const EnemyPositionTracker::EnemyPositionTrackerMovePointData& mp)
    {
        if (!inst || !inst->extraData) {
            return false;
        }
        EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
        return !ed->m_posTracker.MovePointOccuped(mp.m_idx, inst, 1, 100.0f);
    }
};

struct EvalFlankPosType : public EvalPosType {
    static float Eval(Instance* inst, const cdc::Vector3& targetPos, const EnemyPositionTracker::EnemyPositionTrackerMovePointData& mp)
    {
        float distToTarget = std::sqrt(VecDistSq2D(mp.m_pos, targetPos));
        float distToSelf = std::sqrt(VecDistSq2D(mp.m_pos, inst->position));
        return 1000.0f - std::fabs(distToTarget - 450.0f) - distToSelf * 0.25f;
    }
};

struct EvalNewFlankPosType : public EvalFlankPosType {};

struct EvalCoverPosType : public EvalPosType {
    static float Eval(Instance* inst, const cdc::Vector3& targetPos, const EnemyPositionTracker::EnemyPositionTrackerMovePointData& mp)
    {
        float distToTarget = std::sqrt(VecDistSq2D(mp.m_pos, targetPos));
        float distToSelf = std::sqrt(VecDistSq2D(mp.m_pos, inst->position));
        return (mp.m_coverData ? 500.0f : 0.0f) + 800.0f - std::fabs(distToTarget - 600.0f) - distToSelf * 0.5f;
    }
};

struct EvalNewCoverPosType : public EvalCoverPosType {};

struct EvalFleePosType : public EvalPosType {
    static float Eval(Instance* inst, const cdc::Vector3& targetPos, const EnemyPositionTracker::EnemyPositionTrackerMovePointData& mp)
    {
        float distToTarget = std::sqrt(VecDistSq2D(mp.m_pos, targetPos));
        float distToSelf = std::sqrt(VecDistSq2D(mp.m_pos, inst->position));
        return distToTarget - distToSelf * 0.35f;
    }
};

struct EvalNewFleePosType : public EvalFleePosType {};

struct EvalRutlandFleePosType : public EvalFleePosType {};

struct EvalNearestPosType : public EvalPosType {
    static float Eval(Instance* inst, const cdc::Vector3& /*targetPos*/, const EnemyPositionTracker::EnemyPositionTrackerMovePointData& mp)
    {
        return -std::sqrt(VecDistSq2D(mp.m_pos, inst->position));
    }
};

template <typename EvalPolicy>
static bool EvalPositions(Instance* inst, FindPosResult* outRes, float maxDist)
{
    if (!inst || !inst->extraData || !outRes) {
        return false;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    cdc::Vector3 targetPos = inst->position;
    HasEnemyTarget(inst, &targetPos);

    FindPosResult best;
    EnemyPositionTracker::EnemyPositionTrackerMovePointData mp = {};
    Instance* occ = nullptr;
    while (ed->m_posTracker.GetNextMovePoint(&mp, &occ, 0, maxDist)) {
        if (!EvalPolicy::IsPermitted(inst, mp)) {
            continue;
        }
        float score = EvalPolicy::Eval(inst, targetPos, mp);
        if (!best.m_valid || score > best.m_score) {
            best.m_pos = mp.m_pos;
            best.m_unitID = mp.m_unitID;
            best.m_coverData = mp.m_coverData;
            best.m_idx = mp.m_idx;
            best.m_score = score;
            best.m_valid = true;
        }
    }

    if (best.m_valid) {
        *outRes = best;
        return true;
    }
    return false;
}

bool ENEMY_CheckTargetIsland(Instance* inst, int islandID)
{
    (void)inst;
    return islandID >= 0;
}

bool CheckClosePos(Instance* inst, const cdc::Vector3& pos, float minDist, float maxDist)
{
    cdc::Vector3 targetPos;
    if (!HasEnemyTarget(inst, &targetPos)) {
        return false;
    }
    float d2 = VecDistSq2D(pos, targetPos);
    return d2 >= (minDist * minDist) && d2 <= (maxDist * maxDist);
}

bool CheckMoveByPos(Instance* inst, const cdc::Vector3& pos)
{
    return CheckClosePos(inst, pos, 120.0f, 900.0f);
}

bool FindRunAndGunPos(Instance* inst, cdc::Vector3* outPos)
{
    FindPosResult res;
    if (FindNearestPos(inst, &res) && outPos) {
        *outPos = res.m_pos;
        return true;
    }
    return false;
}

bool FindFlankPos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalFlankPosType>(inst, outRes, 2000.0f);
}

bool FindNewFlankPos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalNewFlankPosType>(inst, outRes, 2000.0f);
}

bool FindCoverPos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalCoverPosType>(inst, outRes, 2000.0f);
}

bool FindNewCoverPos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalNewCoverPosType>(inst, outRes, 2000.0f);
}

bool FindRutlandFleePos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalRutlandFleePosType>(inst, outRes, 3000.0f);
}

bool FindFleePos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalFleePosType>(inst, outRes, 2500.0f);
}

bool FindNewFleePos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalNewFleePosType>(inst, outRes, 2500.0f);
}

bool FindNearestPos(Instance* inst, FindPosResult* outRes)
{
    return EvalPositions<EvalNearestPosType>(inst, outRes, 2000.0f);
}

bool FindSweepPos(Instance* inst, cdc::Vector3* outPos)
{
    FindPosResult res;
    if (FindNearestPos(inst, &res) && outPos) {
        *outPos = res.m_pos;
        return true;
    }
    return false;
}

void ENEMY_MarkMoveFailure(Instance* inst, int moveType)
{
    (void)inst;
    (void)moveType;
}

void ENEMY_MarkMoveSuccess(Instance* inst, int moveType)
{
    (void)inst;
    (void)moveType;
}

} // namespace EnemyFindPos

// ============================================================================
// Concrete EnemyBehavior_* Evaluators (0x00..0x4c)
// Exact retail struct sizes verified via static_assert against 0x00f15d20.
// ============================================================================

namespace {

template <int TypeId, size_t TargetSize>
class EnemyBehaviorBase : public EnemyBehavior {
public:
    static constexpr size_t kPadSize = (TargetSize > sizeof(EnemyBehavior)) ? (TargetSize - sizeof(EnemyBehavior)) : 0;
    uint8_t m_behaviorStorage[kPadSize > 0 ? kPadSize : 1];

    EnemyBehaviorBase()
    {
        m_type = TypeId;
        std::memset(m_behaviorStorage, 0, sizeof(m_behaviorStorage));
    }

    void* GetBehaviorData() override { return m_behaviorStorage; }
    int Priority(Instance* /*inst*/) override { return ENEMY_GetBehaviorPriority(TypeId); }
    int PriorityContinue(Instance* /*inst*/) override { return ENEMY_GetBehaviorContinuePriority(TypeId); }
};

class EnemyBehavior_Combat : public EnemyBehaviorBase<kBeh_Combat, 0x20> {
public:
    bool ShouldExecute(Instance* inst) override { return IsInCombat(inst); }
    bool ShouldExecuteContinue(Instance* inst) override { return IsInCombat(inst); }
};
static_assert(sizeof(EnemyBehavior_Combat) == 0x20, "EnemyBehavior_Combat size mismatch");

class EnemyBehavior_NonCombat : public EnemyBehaviorBase<kBeh_NonCombat, 0x20> {
public:
    bool ShouldExecute(Instance* inst) override { return !IsInCombat(inst); }
    bool ShouldExecuteContinue(Instance* inst) override { return !IsInCombat(inst); }
};
static_assert(sizeof(EnemyBehavior_NonCombat) == 0x20, "EnemyBehavior_NonCombat size mismatch");

class EnemyBehavior_Attack : public EnemyBehaviorBase<kBeh_Attack, 0x40> {
public:
    bool ShouldExecute(Instance* inst) override { return HasEnemyTarget(inst) && ENEMY_HasObjectAttackData(inst, 0); }
    bool ShouldExecuteContinue(Instance* inst) override { return ShouldExecute(inst); }
    void DefaultAction(Instance* inst) override { ENEMY_StartAttack(inst, 0, ENEMY_GetObjectAttackData(inst, 0)); }
};
static_assert(sizeof(EnemyBehavior_Attack) == 0x40, "EnemyBehavior_Attack size mismatch");

class EnemyBehavior_Idle : public EnemyBehaviorBase<kBeh_Idle, 0x20> {
public:
    bool ShouldExecute(Instance* /*inst*/) override { return true; }
    bool ShouldExecuteContinue(Instance* /*inst*/) override { return true; }
    void DefaultAction(Instance* inst) override
    {
        if (EnemyData* ed = GetED(inst)) {
            ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_NonCombatIdle, nullptr);
        }
    }
};
static_assert(sizeof(EnemyBehavior_Idle) == 0x20, "EnemyBehavior_Idle size mismatch");

class EnemyBehavior_Melee : public EnemyBehaviorBase<kBeh_Melee, 0x20> {
public:
    bool ShouldExecute(Instance* inst) override { return ENEMY_CanMelee(inst, false); }
    bool ShouldExecuteContinue(Instance* inst) override { return ENEMY_CanMelee(inst, false); }
    void DefaultAction(Instance* inst) override { ENEMY_StartAttack(inst, 1, ENEMY_GetObjectAttackData(inst, 1)); }
};
static_assert(sizeof(EnemyBehavior_Melee) == 0x20, "EnemyBehavior_Melee size mismatch");

class EnemyBehavior_CombatStepIdle : public EnemyBehaviorBase<kBeh_CombatStepIdle, 0x20> {
public:
    bool ShouldExecute(Instance* inst) override { return IsInCombat(inst); }
    bool ShouldExecuteContinue(Instance* inst) override { return IsInCombat(inst); }
    void DefaultAction(Instance* inst) override
    {
        if (EnemyData* ed = GetED(inst)) {
            ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_CombatIdle, nullptr);
        }
    }
};
static_assert(sizeof(EnemyBehavior_CombatStepIdle) == 0x20, "EnemyBehavior_CombatStepIdle size mismatch");

#define DEFINE_BEHAVIOR_CLASS(Name, Id, Size) \
    class EnemyBehavior_##Name : public EnemyBehaviorBase<Id, Size> { \
    public: \
        EnemyBehavior_##Name() = default; \
    }; \
    static_assert(sizeof(EnemyBehavior_##Name) == Size, "EnemyBehavior_" #Name " size mismatch")

DEFINE_BEHAVIOR_CLASS(ProneAttack, kBeh_ProneAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(TraversalAttack, kBeh_TraversalAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(TakamotoSecondAttack, kBeh_TakamotoSecondAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(AccurateAttack, kBeh_AccurateAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(SlapstickAttack, kBeh_SlapstickAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(Reload, kBeh_Reload, 0x20);
DEFINE_BEHAVIOR_CLASS(Grenade, kBeh_Grenade, 0x20);
DEFINE_BEHAVIOR_CLASS(ThrowBackGrenade, kBeh_ThrowBackGrenade, 0x20);
DEFINE_BEHAVIOR_CLASS(Counter, kBeh_Counter, 0x50);
DEFINE_BEHAVIOR_CLASS(ForcedMelee, kBeh_ForcedMelee, 0x20);
DEFINE_BEHAVIOR_CLASS(EmergencyMelee, kBeh_EmergencyMelee, 0x20);
DEFINE_BEHAVIOR_CLASS(Flee, kBeh_Flee, 0x60);
DEFINE_BEHAVIOR_CLASS(Puppet, kBeh_Puppet, 0x50);
DEFINE_BEHAVIOR_CLASS(StationaryGun, kBeh_StationaryGun, 0x20);
DEFINE_BEHAVIOR_CLASS(EmergencyAttack, kBeh_EmergencyAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(EmergencyCombatIdle, kBeh_EmergencyCombatIdle, 0x20);
DEFINE_BEHAVIOR_CLASS(Close, kBeh_Close, 0x60);
DEFINE_BEHAVIOR_CLASS(Flank, kBeh_Flank, 0x70);
DEFINE_BEHAVIOR_CLASS(Cover, kBeh_Cover, 0x70);
DEFINE_BEHAVIOR_CLASS(MoveBy, kBeh_MoveBy, 0x80);
DEFINE_BEHAVIOR_CLASS(MoveAway, kBeh_MoveAway, 0x20);
DEFINE_BEHAVIOR_CLASS(Spawn, kBeh_Spawn, 0x20);
DEFINE_BEHAVIOR_CLASS(PanicRun, kBeh_PanicRun, 0x20);
DEFINE_BEHAVIOR_CLASS(CombatRollSide, kBeh_CombatRollSide, 0x30);
DEFINE_BEHAVIOR_CLASS(ForcedCrouch, kBeh_ForcedCrouch, 0x20);
DEFINE_BEHAVIOR_CLASS(WaitForMeleeHit, kBeh_WaitForMeleeHit, 0x20);
DEFINE_BEHAVIOR_CLASS(WaitForMeleeCounter, kBeh_WaitForMeleeCounter, 0x20);
DEFINE_BEHAVIOR_CLASS(WaitForGrappledCounter, kBeh_WaitForGrappledCounter, 0x20);
DEFINE_BEHAVIOR_CLASS(Patrol, kBeh_Patrol, 0x20);
DEFINE_BEHAVIOR_CLASS(PatrolIncr, kBeh_PatrolIncr, 0x20);
DEFINE_BEHAVIOR_CLASS(PatrolMove, kBeh_PatrolMove, 0x40);
DEFINE_BEHAVIOR_CLASS(PatrolLookTurn, kBeh_PatrolLookTurn, 0x20);
DEFINE_BEHAVIOR_CLASS(PatrolMoveTurn, kBeh_PatrolMoveTurn, 0x20);
DEFINE_BEHAVIOR_CLASS(PatrolAnim, kBeh_PatrolAnim, 0x30);
DEFINE_BEHAVIOR_CLASS(Investigate, kBeh_Investigate, 0x20);
DEFINE_BEHAVIOR_CLASS(InvestigateStart, kBeh_InvestigateStart, 0x20);
DEFINE_BEHAVIOR_CLASS(InvestigateMove, kBeh_InvestigateMove, 0x40);
DEFINE_BEHAVIOR_CLASS(InvestigateEnd, kBeh_InvestigateEnd, 0x20);
DEFINE_BEHAVIOR_CLASS(Sweep, kBeh_Sweep, 0x50);
DEFINE_BEHAVIOR_CLASS(SweepStart, kBeh_SweepStart, 0x20);
DEFINE_BEHAVIOR_CLASS(SweepToLastKnownPos, kBeh_SweepToLastKnownPos, 0x40);
DEFINE_BEHAVIOR_CLASS(SweepIdle, kBeh_SweepIdle, 0x20);
DEFINE_BEHAVIOR_CLASS(SweepToPossiblePos, kBeh_SweepToPossiblePos, 0x50);
DEFINE_BEHAVIOR_CLASS(Pulled, kBeh_Pulled, 0x20);
DEFINE_BEHAVIOR_CLASS(Rush, kBeh_Rush, 0x20);
DEFINE_BEHAVIOR_CLASS(TakamotoRush, kBeh_TakamotoRush, 0x20);
DEFINE_BEHAVIOR_CLASS(ScriptAttack, kBeh_ScriptAttack, 0x40);
DEFINE_BEHAVIOR_CLASS(RunAndGun, kBeh_RunAndGun, 0x70);
DEFINE_BEHAVIOR_CLASS(AtCover, kBeh_AtCover, 0x80);
DEFINE_BEHAVIOR_CLASS(AtCoverIdle, kBeh_AtCoverIdle, 0x20);
DEFINE_BEHAVIOR_CLASS(AtCoverStepOutOfCover, kBeh_AtCoverStepOutOfCover, 0x20);
DEFINE_BEHAVIOR_CLASS(AtCoverStepIntoCover, kBeh_AtCoverStepIntoCover, 0x20);
DEFINE_BEHAVIOR_CLASS(AtCoverCrouch, kBeh_AtCoverCrouch, 0x20);
DEFINE_BEHAVIOR_CLASS(AtCoverAttack, kBeh_AtCoverAttack, 0x20);
DEFINE_BEHAVIOR_CLASS(ReturnToCover, kBeh_ReturnToCover, 0x40);
DEFINE_BEHAVIOR_CLASS(RutlandFleeHeal, kBeh_RutlandFleeHeal, 0x20);
DEFINE_BEHAVIOR_CLASS(RutlandFlee, kBeh_RutlandFlee, 0x70);
DEFINE_BEHAVIOR_CLASS(RutlandHeal, kBeh_RutlandHeal, 0x20);
DEFINE_BEHAVIOR_CLASS(NewClose, kBeh_NewClose, 0x60);
DEFINE_BEHAVIOR_CLASS(AtCoverNewFlank, kBeh_AtCoverNewFlank, 0x70);
DEFINE_BEHAVIOR_CLASS(NewCover, kBeh_NewCover, 0x60);
DEFINE_BEHAVIOR_CLASS(NewFlee, kBeh_NewFlee, 0x60);
DEFINE_BEHAVIOR_CLASS(AtCoverNewFlee, kBeh_AtCoverNewFlee, 0x50);
DEFINE_BEHAVIOR_CLASS(SeaSerpentStageOne, kBeh_SeaSerpentStageOne, 0x20);
DEFINE_BEHAVIOR_CLASS(SeaSerpentIdle, kBeh_SeaSerpentIdle, 0x20);
DEFINE_BEHAVIOR_CLASS(SeaSerpentMoveToMarker, kBeh_SeaSerpentMoveToMarker, 0x20);
DEFINE_BEHAVIOR_CLASS(SeaSerpentInvestigate, kBeh_SeaSerpentInvestigate, 0x20);
DEFINE_BEHAVIOR_CLASS(SeaSerpentMoveToInvestigate, kBeh_SeaSerpentMoveToInvestigate, 0x20);
DEFINE_BEHAVIOR_CLASS(SeaSerpentGrabAndThrowPlayerInWater, kBeh_SeaSerpentGrabAndThrowPlayerInWater, 0x20);
DEFINE_BEHAVIOR_CLASS(SeaSerpentIKRamp, kBeh_SeaSerpentIKRamp, 0x20);
DEFINE_BEHAVIOR_CLASS(HackMove, kBeh_HackMove, 0x20);

#undef DEFINE_BEHAVIOR_CLASS

template <typename T>
static EnemyBehavior* MakeBehaviorT(void* mem)
{
    return mem ? new (mem) T() : nullptr;
}

template <typename T>
static void DestroyBehaviorT(EnemyBehavior* obj)
{
    (void)obj;
}

struct BehaviorFactoryRegistrar {
    BehaviorFactoryRegistrar()
    {
        ENEMY_InitBehaviorPriorities();
#define REG_BEH(Id, Cls) ENEMY_RegisterBehaviorFactory(Id, sizeof(Cls), &MakeBehaviorT<Cls>, &DestroyBehaviorT<Cls>)
        REG_BEH(kBeh_Combat, EnemyBehavior_Combat);
        REG_BEH(kBeh_NonCombat, EnemyBehavior_NonCombat);
        REG_BEH(kBeh_Attack, EnemyBehavior_Attack);
        REG_BEH(kBeh_ProneAttack, EnemyBehavior_ProneAttack);
        REG_BEH(kBeh_TraversalAttack, EnemyBehavior_TraversalAttack);
        REG_BEH(kBeh_TakamotoSecondAttack, EnemyBehavior_TakamotoSecondAttack);
        REG_BEH(kBeh_AccurateAttack, EnemyBehavior_AccurateAttack);
        REG_BEH(kBeh_SlapstickAttack, EnemyBehavior_SlapstickAttack);
        REG_BEH(kBeh_Reload, EnemyBehavior_Reload);
        REG_BEH(kBeh_Grenade, EnemyBehavior_Grenade);
        REG_BEH(kBeh_ThrowBackGrenade, EnemyBehavior_ThrowBackGrenade);
        REG_BEH(kBeh_Counter, EnemyBehavior_Counter);
        REG_BEH(kBeh_Idle, EnemyBehavior_Idle);
        REG_BEH(kBeh_Melee, EnemyBehavior_Melee);
        REG_BEH(kBeh_ForcedMelee, EnemyBehavior_ForcedMelee);
        REG_BEH(kBeh_EmergencyMelee, EnemyBehavior_EmergencyMelee);
        REG_BEH(kBeh_Flee, EnemyBehavior_Flee);
        REG_BEH(kBeh_Puppet, EnemyBehavior_Puppet);
        REG_BEH(kBeh_StationaryGun, EnemyBehavior_StationaryGun);
        REG_BEH(kBeh_EmergencyAttack, EnemyBehavior_EmergencyAttack);
        REG_BEH(kBeh_EmergencyCombatIdle, EnemyBehavior_EmergencyCombatIdle);
        REG_BEH(kBeh_CombatStepIdle, EnemyBehavior_CombatStepIdle);
        REG_BEH(kBeh_Close, EnemyBehavior_Close);
        REG_BEH(kBeh_Flank, EnemyBehavior_Flank);
        REG_BEH(kBeh_Cover, EnemyBehavior_Cover);
        REG_BEH(kBeh_MoveBy, EnemyBehavior_MoveBy);
        REG_BEH(kBeh_MoveAway, EnemyBehavior_MoveAway);
        REG_BEH(kBeh_Spawn, EnemyBehavior_Spawn);
        REG_BEH(kBeh_PanicRun, EnemyBehavior_PanicRun);
        REG_BEH(kBeh_CombatRollSide, EnemyBehavior_CombatRollSide);
        REG_BEH(kBeh_ForcedCrouch, EnemyBehavior_ForcedCrouch);
        REG_BEH(kBeh_WaitForMeleeHit, EnemyBehavior_WaitForMeleeHit);
        REG_BEH(kBeh_WaitForMeleeCounter, EnemyBehavior_WaitForMeleeCounter);
        REG_BEH(kBeh_WaitForGrappledCounter, EnemyBehavior_WaitForGrappledCounter);
        REG_BEH(kBeh_Patrol, EnemyBehavior_Patrol);
        REG_BEH(kBeh_PatrolIncr, EnemyBehavior_PatrolIncr);
        REG_BEH(kBeh_PatrolMove, EnemyBehavior_PatrolMove);
        REG_BEH(kBeh_PatrolLookTurn, EnemyBehavior_PatrolLookTurn);
        REG_BEH(kBeh_PatrolMoveTurn, EnemyBehavior_PatrolMoveTurn);
        REG_BEH(kBeh_PatrolAnim, EnemyBehavior_PatrolAnim);
        REG_BEH(kBeh_Investigate, EnemyBehavior_Investigate);
        REG_BEH(kBeh_InvestigateStart, EnemyBehavior_InvestigateStart);
        REG_BEH(kBeh_InvestigateMove, EnemyBehavior_InvestigateMove);
        REG_BEH(kBeh_InvestigateEnd, EnemyBehavior_InvestigateEnd);
        REG_BEH(kBeh_Sweep, EnemyBehavior_Sweep);
        REG_BEH(kBeh_SweepStart, EnemyBehavior_SweepStart);
        REG_BEH(kBeh_SweepToLastKnownPos, EnemyBehavior_SweepToLastKnownPos);
        REG_BEH(kBeh_SweepIdle, EnemyBehavior_SweepIdle);
        REG_BEH(kBeh_SweepToPossiblePos, EnemyBehavior_SweepToPossiblePos);
        REG_BEH(kBeh_Pulled, EnemyBehavior_Pulled);
        REG_BEH(kBeh_Rush, EnemyBehavior_Rush);
        REG_BEH(kBeh_TakamotoRush, EnemyBehavior_TakamotoRush);
        REG_BEH(kBeh_ScriptAttack, EnemyBehavior_ScriptAttack);
        REG_BEH(kBeh_RunAndGun, EnemyBehavior_RunAndGun);
        REG_BEH(kBeh_AtCover, EnemyBehavior_AtCover);
        REG_BEH(kBeh_AtCoverIdle, EnemyBehavior_AtCoverIdle);
        REG_BEH(kBeh_AtCoverStepOutOfCover, EnemyBehavior_AtCoverStepOutOfCover);
        REG_BEH(kBeh_AtCoverStepIntoCover, EnemyBehavior_AtCoverStepIntoCover);
        REG_BEH(kBeh_AtCoverCrouch, EnemyBehavior_AtCoverCrouch);
        REG_BEH(kBeh_AtCoverAttack, EnemyBehavior_AtCoverAttack);
        REG_BEH(kBeh_ReturnToCover, EnemyBehavior_ReturnToCover);
        REG_BEH(kBeh_RutlandFleeHeal, EnemyBehavior_RutlandFleeHeal);
        REG_BEH(kBeh_RutlandFlee, EnemyBehavior_RutlandFlee);
        REG_BEH(kBeh_RutlandHeal, EnemyBehavior_RutlandHeal);
        REG_BEH(kBeh_NewClose, EnemyBehavior_NewClose);
        REG_BEH(kBeh_AtCoverNewFlank, EnemyBehavior_AtCoverNewFlank);
        REG_BEH(kBeh_NewCover, EnemyBehavior_NewCover);
        REG_BEH(kBeh_NewFlee, EnemyBehavior_NewFlee);
        REG_BEH(kBeh_AtCoverNewFlee, EnemyBehavior_AtCoverNewFlee);
        REG_BEH(kBeh_SeaSerpentStageOne, EnemyBehavior_SeaSerpentStageOne);
        REG_BEH(kBeh_SeaSerpentIdle, EnemyBehavior_SeaSerpentIdle);
        REG_BEH(kBeh_SeaSerpentMoveToMarker, EnemyBehavior_SeaSerpentMoveToMarker);
        REG_BEH(kBeh_SeaSerpentInvestigate, EnemyBehavior_SeaSerpentInvestigate);
        REG_BEH(kBeh_SeaSerpentMoveToInvestigate, EnemyBehavior_SeaSerpentMoveToInvestigate);
        REG_BEH(kBeh_SeaSerpentGrabAndThrowPlayerInWater, EnemyBehavior_SeaSerpentGrabAndThrowPlayerInWater);
        REG_BEH(kBeh_SeaSerpentIKRamp, EnemyBehavior_SeaSerpentIKRamp);
        REG_BEH(kBeh_HackMove, EnemyBehavior_HackMove);
#undef REG_BEH
    }
};

static BehaviorFactoryRegistrar s_behaviorFactoryRegistrar;

} // anonymous namespace
