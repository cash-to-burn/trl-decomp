#include "game/enemy/enemystateb.h"

#include <cmath>
#include <cstring>

#include "game/enemy/enemyanim.h"
#include "game/enemy/enemybehavior.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemyhelper.h"
#include "game/enemy/enemymessage.h"
#include "game/enemy/enemymove.h"
#include "game/enemy/enemynav.h"
#include "game/enemy/enemysenses.h"
#include "game/enemy/enemystate.h"
#include "game/instance.h"

extern EnemyTime g_enemyGlobalTime; // 0x00f16130
extern uint32_t g_enemyRandSeed;    // 0x010e591c
extern Instance* g_playerInstance;  // 0x010e52bc

// Global state singleton aliases referenced by enemyapi.cpp, enemyhelper.cpp, and enemymessage.cpp
EnemyState g_stateRagdoll(kStateSwitchPriority_Force, 0, 0);
EnemyState g_stateMeleeAttack(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateVehicleMan(kStateSwitchPriority_Normal, 0, 0);
EnemyState g_stateMountedTurret(kStateSwitchPriority_Normal, 0, 0);
EnemyState g_enemyPanicBackupState(kStateSwitchPriority_High, 0, 0);
EnemyState g_enemyPanicLookState(kStateSwitchPriority_High, 0, 0);
EnemyState g_enemySidestepState(kStateSwitchPriority_Normal, 0, 0);
EnemyState g_stateHostAnim(kStateSwitchPriority_Critical, 0, 0);
EnemyState g_stateFall(kStateSwitchPriority_Critical, 0, 0);
EnemyState g_stateLand(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateGetup(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateDive(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateHit(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateGrappled(kStateSwitchPriority_Critical, 0, 0);
EnemyState g_statePanicDive(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateBlock(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateMeleeWait(kStateSwitchPriority_Normal, 0, 0);
EnemyState g_stateSeaSerpentSweep(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateSeaSerpentTargeted(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateSeaSerpentDeath(kStateSwitchPriority_Force, 0, 0);
EnemyState g_stateBikerHit(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateMeleeDeath(kStateSwitchPriority_Force, 0, 0);
EnemyState g_stateJeepDriverHit(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateForceMonsterReduxHit(kStateSwitchPriority_High, 0, 0);
EnemyState g_stateFallDeath(kStateSwitchPriority_Force, 0, 0);
EnemyState g_stateAirMelee(kStateSwitchPriority_High, 0, 0);

namespace {

constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.28318530f;

static inline EnemyData* GetED(Instance* inst)
{
    return (inst && inst->extraData) ? static_cast<EnemyData*>(inst->extraData) : nullptr;
}

static inline float WrapAnglePi(float a)
{
    while (a > kPi) {
        a -= kTwoPi;
    }
    while (a < -kPi) {
        a += kTwoPi;
    }
    return a;
}

static inline float VecDistSq3D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

static inline float VecDistSq2D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

} // anonymous namespace

// ============================================================================
// Combat, Projectile, Hit & Death Helpers
// ============================================================================

// 0x004c51e0 (PDB: 0x004c6d30)
void ENEMY_Shoot(Instance* inst, const cdc::Vector3& targetPos, bool altFire)
{
    (void)altFire;
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ed->m_animControl.m_aimPos = targetPos;
    ed->m_animControl.m_flags.FlagOn(2);
    ed->m_combat.m_lastAttackTime = g_enemyGlobalTime;
}

// 0x004c9c00 (PDB: 0x004cb750)
void ENEMY_ShootAlt(Instance* inst, const cdc::Vector3& targetPos)
{
    ENEMY_Shoot(inst, targetPos, true);
}

// 0x004c5690 (PDB: 0x004c71e0)
void ENEMY_DropAlt(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ed->m_combat.m_lastAttackTime = g_enemyGlobalTime;
}

// 0x004cf720 (PDB: 0x004d1270)
void ENEMY_DeathCommon(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ed->m_flags.FlagOn(2);
    ed->m_animControl.DeactivateArmAdjustment();
    ed->m_animControl.DeactivateLookAt();
    ed->m_posTracker.SetDiedInPMarker();
    ed->m_behaviorControl.BehaviorInterrupt(inst);
}

// 0x004c57b0 (PDB: 0x004c7300)
void ENEMY_Die(Instance* inst, bool ragdoll)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ENEMY_DeathCommon(inst);
    if (ragdoll) {
        ed->m_animControl.ActivateRagdoll(inst);
        ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_Death, nullptr);
    } else {
        ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_Death, nullptr);
    }
}

// 0x004c9da0 (PDB: 0x004cb8f0)
void ENEMY_LoseHitPoints(Instance* inst, float damage, Instance* attacker)
{
    (void)attacker;
    EnemyData* ed = GetED(inst);
    if (!ed || damage <= 0.0f) {
        return;
    }
    ed->m_health.m_hitPoints -= damage;
    ed->m_combat.m_lastHitTime = g_enemyGlobalTime;
    if (ed->m_health.m_hitPoints <= 0.0f) {
        ed->m_health.m_hitPoints = 0.0f;
        ENEMY_Die(inst, true);
    }
}

// 0x004c5860 (PDB: 0x004c73b0)
void ENEMY_PlayBark(Instance* inst, int barkID)
{
    (void)inst;
    (void)barkID;
}

// 0x004c8210 (PDB: 0x004c9d60)
void ENEMY_CombatMoveBark(Instance* inst, int moveBarkID)
{
    ENEMY_PlayBark(inst, moveBarkID);
}

// ============================================================================
// Fall, Jump, Stance & Aim Helpers
// ============================================================================

// 0x004c6c80 (PDB: 0x004c87d0)
void ENEMY_InitFall(Instance* inst, const cdc::Vector3& vel, float gravity)
{
    if (!inst) {
        return;
    }
    ENEMY_InitBallisticMove(inst, vel, gravity);
    if (EnemyData* ed = GetED(inst)) {
        ed->m_grounding.m_flags.FlagOff(1);
    }
}

// 0x004c7110 (PDB: 0x004c8c60)
void ENEMY_StartFall(Instance* inst, const cdc::Vector3& vel)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ENEMY_InitFall(inst, vel, -980.0f);
    ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_Fall, nullptr);
}

// 0x004d3750 (PDB: 0x004d52a0)
void ENEMY_StartJump(Instance* inst, const cdc::Vector3& targetPos, float height)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    cdc::Vector3 delta = cdc::Vector3::Make(
        targetPos.x - inst->position.x,
        targetPos.y - inst->position.y,
        height);
    ENEMY_InitBallisticMove(inst, delta, -980.0f);
    ed->m_stateControl.SwitchState(inst, &g_enemyStateList.m_JumpUpStart, nullptr);
}

// 0x004d7710 (PDB: 0x004d9260)
void ENEMY_EndStanceChange(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ed->m_behaviorControl.BehaviorComplete(inst, true);
}

// 0x004c7450 (PDB: 0x004c8fa0)
void ENEMY_SetAimAdjustTarget(Instance* inst, const cdc::Vector3& targetPos)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ed->m_animControl.m_aimPos = targetPos;
    ed->m_animControl.m_flags.FlagOn(2);
}

// 0x004d0280 (PDB: 0x004d1dd0)
void ENEMY_SetAttackAimAdjust(Instance* inst, const cdc::Vector3& targetPos)
{
    ENEMY_SetAimAdjustTarget(inst, targetPos);
    if (EnemyData* ed = GetED(inst)) {
        ed->m_animControl.ActivateArmAdjustment(200u);
    }
}

// 0x004c7580 (PDB: 0x004c90d0)
bool ENEMY_LinkedAttack(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return false;
    }
    return ed->m_flags.IsFlagOn(0);
}

// 0x004c77d0 (PDB: 0x004c9320)
void ENEMY_EndAttack(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return;
    }
    ed->m_animControl.DeactivateArmAdjustment();
    ed->m_animControl.m_flags.FlagOff(2);
    ed->m_behaviorControl.BehaviorComplete(inst, true);
}

// 0x004c7940 (PDB: 0x004c9490)
bool ENEMY_CheckBallisticArc(
    Instance* inst,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    float speed,
    float gravity)
{
    (void)inst;
    if (speed <= 1e-4f || gravity >= 0.0f) {
        return false;
    }
    float dist = std::sqrt(VecDistSq2D(start, end));
    float maxRange = (speed * speed) / (-gravity);
    return dist <= maxRange;
}

// 0x004c7d40 (PDB: 0x004c9890)
bool ENEMY_CheckMeleeTargetCollide(Instance* inst, Instance* target, float radius)
{
    if (!inst || !target) {
        return false;
    }
    return VecDistSq3D(inst->position, target->position) <= (radius * radius);
}

// 0x004d1110 (PDB: 0x004d2c60)
bool ENEMY_CheckSphereMeleeHit(
    Instance* inst,
    const cdc::Vector3& center,
    float radius,
    float damage)
{
    (void)damage;
    if (!inst || !g_playerInstance) {
        return false;
    }
    return VecDistSq3D(center, g_playerInstance->position) <= (radius * radius);
}

// 0x004d3a20 (PDB: 0x004d5570)
bool ENEMY_CheckScoopGrenade(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    return ed != nullptr && ed->m_flags.IsFlagOn(0);
}

// 0x004d3e90 (PDB: 0x004d59e0)
bool ENEMY_CheckMoveAttack(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    return ed != nullptr && ed->m_flags.IsFlagOn(0);
}

// 0x004d4250 (PDB: 0x004d5da0)
bool ENEMY_RepathIfTargetMoved(Instance* inst, const cdc::Vector3& lastGoal, float threshold)
{
    cdc::Vector3 targetPos;
    uint32_t flags = 0;
    if (!ENEMY_GetTargetPosAndFlags(inst, &targetPos, &flags)) {
        return false;
    }
    return VecDistSq2D(targetPos, lastGoal) > (threshold * threshold);
}

// ============================================================================
// Directional Animation & Facing Helpers
// ============================================================================

// 0x004ca130 (PDB: 0x004cbc80)
void ENEMY_SetDirAnim(Instance* inst, int dirIndex, bool loop)
{
    (void)inst;
    (void)dirIndex;
    (void)loop;
}

// 0x004ca360 (PDB: 0x004cbeb0)
void ENEMY_SetAimAnim(Instance* inst, int animId)
{
    (void)inst;
    (void)animId;
}

// 0x004ca400 (PDB: 0x004cbf50)
void ENEMY_SetAttackAnim(Instance* inst, int animId)
{
    (void)inst;
    (void)animId;
}

// 0x004d0ae0 (PDB: 0x004d2630)
bool ENEMY_AnimTurnToDir(Instance* inst, float targetYaw, float maxTurnRate)
{
    if (!inst) {
        return true;
    }
    float delta = WrapAnglePi(targetYaw - inst->rotation.z);
    if (std::fabs(delta) <= maxTurnRate) {
        inst->rotation.z = targetYaw;
        return true;
    }
    inst->rotation.z = WrapAnglePi(inst->rotation.z + (delta > 0.0f ? maxTurnRate : -maxTurnRate));
    return false;
}

// 0x004d63b0 (PDB: 0x004d7f00)
int ENEMY_RandomLeftRightDirection()
{
    g_enemyRandSeed = g_enemyRandSeed * 214013u + 2531011u;
    return ((g_enemyRandSeed >> 16) & 1u) ? 1 : -1;
}

// 0x004d7910 (PDB: 0x004d9460)
float ENEMY_GetDirectionAndFacingToDirection(
    Instance* inst,
    const cdc::Vector3& targetPos,
    float* outDeltaYaw)
{
    if (!inst) {
        if (outDeltaYaw) {
            *outDeltaYaw = 0.0f;
        }
        return 0.0f;
    }
    float dx = targetPos.x - inst->position.x;
    float dy = targetPos.y - inst->position.y;
    float yaw = std::atan2(dy, dx);
    if (outDeltaYaw) {
        *outDeltaYaw = WrapAnglePi(yaw - inst->rotation.z);
    }
    return yaw;
}

// 0x004d0620 (PDB: 0x004d2170)
bool ENEMY_GetTargetPosAndFlags(Instance* inst, cdc::Vector3* outPos, uint32_t* outFlags)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return false;
    }
    const EnemySense& s = ed->m_sensesControl.m_enemySenseList[0];
    if (!s.m_target) {
        return false;
    }
    if (outPos) {
        *outPos = s.m_position;
    }
    if (outFlags) {
        *outFlags = s.m_flags.m_bits;
    }
    return true;
}

// 0x004c9e70 (PDB: 0x004cb9c0)
bool ENEMY_IsAdjustPosInMoveLimits(Instance* inst, const cdc::Vector3& pos)
{
    if (!inst) {
        return false;
    }
    return VecDistSq2D(inst->position, pos) <= (500.0f * 500.0f);
}

// 0x004c9fc0 (PDB: 0x004cbb10)
int ENEMY_PickAdjustAnimation(Instance* inst, const cdc::Vector3& delta)
{
    if (!inst) {
        return 0;
    }
    float targetYaw = std::atan2(delta.y, delta.x);
    float rel = WrapAnglePi(targetYaw - inst->rotation.z);
    if (std::fabs(rel) < kPi * 0.25f) {
        return 0; // forward
    }
    if (std::fabs(rel) > kPi * 0.75f) {
        return 2; // backward
    }
    return (rel > 0.0f) ? 1 : 3; // left / right
}

// ============================================================================
// Boss Helpers (ForceMonster Tesla / Teleport & SeaSerpent IK / Hit)
// ============================================================================

// 0x004c5a60 (PDB: 0x004c75b0)
float ENEMY_GetTeslaNormalDist(Instance* inst, const cdc::Vector3& coilPos)
{
    if (!inst) {
        return 0.0f;
    }
    return std::sqrt(VecDistSq3D(inst->position, coilPos));
}

// 0x004c5bf0 (PDB: 0x004c7740)
bool ENEMY_CheckTeslaCoils(Instance* inst)
{
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return false;
    }
    ForceMonsterData* fmd = static_cast<ForceMonsterData*>(ed->m_extraData.GetForceMonsterData());
    if (!fmd) {
        return false;
    }
    for (int i = 0; i < 4; ++i) {
        if (fmd->m_teslaCoilData[i].m_isValid) {
            return true;
        }
    }
    return false;
}

// 0x004c92a0 (PDB: 0x004cadf0)
void ENEMY_BirthTeleportPointEffectInstances(Instance* inst, const cdc::Vector3& pos)
{
    (void)inst;
    (void)pos;
}

// 0x004c6130 (PDB: 0x004c7c80)
bool SSHitHandler(Instance* inst, const EnemyMessage& msg)
{
    (void)msg;
    EnemyData* ed = GetED(inst);
    if (!ed) {
        return false;
    }
    ed->m_combat.m_lastHitTime = g_enemyGlobalTime;
    return true;
}

// 0x004ca500 (PDB: 0x004cc050)
void SerpentIKRampStart(Instance* inst, float duration)
{
    (void)inst;
    (void)duration;
}

// 0x004ca680 (PDB: 0x004cc1d0)
void SetupSeaSerpentIK(Instance* inst)
{
    (void)inst;
}

// 0x004ca790 (PDB: 0x004cc2e0)
void SerpentIKRampSetSrc(Instance* inst, const cdc::Vector3& srcPos)
{
    (void)inst;
    (void)srcPos;
}

// 0x004ca910 (PDB: 0x004cc460)
void SSEndTurnHeadToLara(Instance* inst)
{
    (void)inst;
}
