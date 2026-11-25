#include "game/enemy/enemymessage.h"

#include "game/DialogueManager.h"
#include "game/GameDifficulty.h"
#include "game/enemy/enemyapi.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemyhelper.h"
#include "game/enemy/enemyprocess.h"
#include "game/globalinfo.h"
#include "game/instance.h"
#include "game/state.h"

#include <cmath>
#include <cstring>

// ============================================================================
// External engine / enemy symbols
// ============================================================================
extern Instance* s_playerInstance;                  // 0x010e52bc
extern float s_timeScale;                           // 0x010e53d8
extern uint32_t s_gameTrackerFlags;                 // 0x010e5370
extern uint32_t g_gameTimeMs;                       // 0x010e53a8
extern uint32_t g_enemyRandSeed;                    // 0x010e591c
extern void* s_queryExtraData;                      // 0x010c5e40
extern GlobalInfo* g_globalInfo;                    // 0x010c0998
extern void* g_playerObj;                           // 0x0111707c

// Boss health meter singleton (0x00f150e0)
struct BossHealthMeter {
    using Callback = void (*)(float*, float*);
    void SetCallback(Callback cb);                  // 0x00453cb0
};
extern BossHealthMeter g_bossHealthMeter;           // 0x00f150e0

// Retail static: currently displayed boss health meter instance (0x010fe070)
Instance* s_healthMeterEnemy = nullptr;

// External state singletons (Batch 9-11)
extern EnemyState g_stateHostAnim;                  // 0x010fe0d8
extern EnemyState g_stateFall;                      // 0x010fe0e8
extern EnemyState g_stateLand;                      // 0x010fe0f8
extern EnemyState g_stateGetup;                     // 0x010fe108
extern EnemyState g_stateDive;                      // 0x010fe118
extern EnemyState g_stateHit;                       // 0x010fe128
extern EnemyState g_stateGrappled;                  // 0x010fe148
extern EnemyState g_statePanicDive;                 // 0x010fe2f8
extern EnemyState g_stateBlock;                     // 0x010fe318
extern EnemyState g_stateMeleeWait;                 // 0x010fe368
extern EnemyState g_stateSeaSerpentSweep;           // 0x010fe528
extern EnemyState g_stateSeaSerpentTargeted;        // 0x010fe538
extern EnemyState g_stateSeaSerpentDeath;           // 0x010fe5b8
extern EnemyState g_stateBikerHit;                  // 0x010fe5f8
extern EnemyState g_stateMeleeDeath;                // 0x010fe658
extern EnemyState g_stateJeepDriverHit;             // 0x010fe678
extern EnemyState g_stateForceMonsterReduxHit;      // 0x010fe6e8
extern EnemyState g_stateFallDeath;                 // 0x010fe768
extern EnemyState g_stateAirMelee;                  // 0x010fe788

// External helper / game functions
extern int MATH3D_rand();                                                                   // 0x00435870
extern float MATH3D_AngleBetweenVectorsXY(const cdc::Vector3* from, const cdc::Vector3* to);// 0x0045f840
extern void INSTANCE_ClearHandle(InstanceHandle* handle, Instance* inst);                   // 0x00455450
extern Instance* INSTANCE_GetHandle(const InstanceHandle* handle);                          // 0x00455430
extern void INSTANCE_Post(Instance* inst, unsigned int message, int data);                  // 0x00455180
extern unsigned int INSTANCE_DefaultQuery(Instance* inst, unsigned int query);              // 0x00453200
extern void INSTANCE_SetFade(Instance* inst, int fade);                                     // 0x00455f90
extern void FX_ProcessMessage(Instance* inst, uint32_t data);                               // 0x005d3740
extern void EVENT_Trigger(int introUniqueID, int triggerID);                                // 0x0042dc40
extern void ENEMY_PlayBark(Instance* inst, int chance, const void* barkCollection);         // 0x004c5860
extern void ENEMY_StopAnyBark(Instance* inst, uint32_t data, bool flag);                    // 0x004c5960
extern void ENEMY_Die(Instance* inst, const cdc::Vector3& dir, bool instant);               // 0x004c57b0
extern void ENEMY_LoseHitPoints(Instance* inst, const cdc::Vector3& vec, float dmg, int type); // 0x004c9db0
extern bool InDeathStates(const Instance* inst);                                            // 0x004c50a0
extern bool ENEMY_InDeathOrFallStates(const Instance* inst);                                // 0x004c50e0
extern bool ENEMY_IsInState(Instance* inst, int slot, EnemyState* state);                   // 0x00492970
extern bool ENEMY_SwitchStateNoData(Instance* inst, EnemyState& state);                     // 0x00496960
extern bool ENEMY_SwitchStateHostAnim(Instance* inst, EnemyState& state,
                                      const EnemyHostAnimationSwitchData& data);            // 0x00496780
extern bool ENEMY_SwitchStateBlock(Instance* inst, EnemyState& state,
                                   const EnemyBlockSwitchData& data);                       // 0x00496880
extern void ENEMY_ForceSwitchState(Instance* inst, int slot, EnemyState* state);            // 0x00492940
extern void ENEMY_SendMessageToEnemies(Instance* sender, unsigned int msg, int data);       // 0x004bb170
extern void ENEMY_GetVelFromCollideForce(cdc::Vector3* outVel, Instance* inst,
                                         evCollideForceData* forceData);                    // 0x004bbc10
extern bool ENEMY_CheckDodge(Instance* inst, int dodgeType);                                // 0x00496a00
extern bool ENEMY_IsLineOfSightClear(const cdc::Vector3& from, const cdc::Vector3& to, float radius); // 0x0049e0b0
extern void ENEMY_ApplyContactDamageImpulse(Instance* inst, const cdc::Vector3& dir);       // 0x004c9e50
extern void ENEMY_ForceMonsterReduxPlayHitFX(Instance* inst, void* fxData, bool a, bool b); // 0x004c9bb0
extern void* G2Instance_GetKeylist(BaseInstance* inst, int animID);                         // 0x004dee70
extern cdc::Vector3* AnimFragment_GetTotalDisplacement(void* keylist, cdc::Vector3* out);   // 0x0041a770
extern void G2EmulationInstanceToInstanceSwitchAnimationCharacter(
    Instance* inst, Instance* host, int anim, int frame, int frames, int mode);             // 0x004de7e0
extern unsigned int G2EmulationInstanceGetEventAnimPlaying(Instance* inst, int section);    // 0x004deb30
extern bool COLLIDE_TestRay(unsigned int mask, const cdc::Vector3* from, const cdc::Vector3* to,
                            void* outHit, int flags);                                       // 0x00555dd0
extern int COLLIDE_GetSegmentMatrix(Instance* inst, int seg, cdc::Matrix* outMat, int flags); // 0x00425720
extern int16_t MULTIBODY_GetContactDamage(void* bodyInfo);                                  // 0x005526c0
extern float MULTIBODY_GetContactSpeed(Contact* contact);                                   // 0x00552500
extern float MULTIBODY_GetImpactForce(float* speed);                                        // 0x0041f7b0
extern void MULTIBODY_ProcessContact(void* handler, Contact* contacts, int numContacts);    // 0x00550ac0
extern void* GEOM_GetBodyUserData(void* geom);                                              // 0x005087f0
extern cdc::Vector3* BODY_GetLinearVelocity(void* body, cdc::Vector3* outVel);              // 0x00503b40
extern float VEC_LengthSq(const cdc::Vector3* v);                                           // 0x00427650
extern float VEC_Dot(const cdc::Vector3* a, const cdc::Vector3* b);                         // 0x004026b0
extern cdc::Vector3* VEC_Scale(cdc::Vector3* out, float s, const cdc::Vector3* v);          // 0x00408190

namespace {

inline cdc::Vector3 MakeVec3(float x, float y, float z)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
}

inline float Vec3Length(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline bool Vec3IsZero(const cdc::Vector3& v)
{
    return (v.x * v.x + v.y * v.y + v.z * v.z) <= 1.0e-12f;
}

inline void Vec3Normalize(cdc::Vector3& v)
{
    const float len = Vec3Length(v);
    if (len > 1.0e-6f) {
        const float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
}

inline int EnemyRandInline()
{
    g_enemyRandSeed = g_enemyRandSeed * 0x41c64e6du + 0x3039u;
    return static_cast<int>((g_enemyRandSeed >> 16) & 0x7fffu);
}

struct EnemyFallSwitchData {
    cdc::Vector3 m_vel;
    bool m_flag;
    uint8_t m_pad[15];
};

struct EnemyGrappledSwitchData {
    Instance* m_weapon;
    Instance* m_grappler;
};

struct EnemySwitchDataPacket {
    const void* m_payload;
    int m_type;
};

struct EnemyAttackWaveMsgData {
    unsigned int m_waveID;
    int m_breakableID;
    int m_spawnType;
    int m_pmid;
};

struct EnemyProjectileMsgData {
    Instance* m_proj;
    Instance* m_shooter;
    unsigned int m_flags;
};

struct EnemyExplosionMsgData {
    cdc::Vector3 m_pos;
    cdc::Vector3 m_impulse;
    uint8_t m_pad20[0x28];
    int m_type;
};

struct EnemyHostAnimMsgData {
    uint32_t m_pad00;
    Instance* m_host;
    int m_newAnim;
    int m_newFrame;
    int m_frames;
    uint32_t m_pad14;
    int m_mode;
};

struct EnemyMeleeResponseMsgData {
    Instance* m_attacker;
    Instance* m_victim;
    int m_result;
};

struct EnemyPullMsgData {
    void* m_puller;
};

struct EnemyCollideWithPlayerMsgData {
    Instance* m_self;
    Instance* m_other;
};

} // namespace

// ============================================================================
// EnemyCombat methods (enemymessage.obj)
// ============================================================================

// 0x004b30c0 (PDB: 0x004b4c30)
void EnemyCombat::SetPanicTime(const EnemyTime& now, int duration)
{
    m_lastPanicTime = now;
    EnemyTime end = now;
    end.AddTime(static_cast<unsigned int>(duration));
    m_endPanicTime = end;
}

// 0x004b3120 (PDB: 0x004b4c90)
void EnemyCombat::SetThrownGrenade(Instance* grenade)
{
    INSTANCE_ClearHandle(&m_thrownGrenade, grenade);
}

// 0x004b3140 (PDB: 0x004b4cb0)
void EnemyCombat::SetWaitForMeleeHitData(const EnemyTime& now, float duration,
                                         Instance* attacker, const AlignData& align)
{
    m_waitForMeleeExpireTime = now;
    m_waitForMeleeExpireTime.AddTime(static_cast<unsigned int>(static_cast<int>(duration)));
    m_meleeAttacker = attacker;
    m_meleeAlign = align;
}

// 0x004b3190 (PDB: 0x004b4d00)
void EnemyCombat::SetWaitForGrappledCounterData(const EnemyTime& now, float duration, bool isBlock)
{
    m_waitForGrappledCounterExpireTime = now;
    m_waitForGrappledCounterExpireTime.AddTime(static_cast<unsigned int>(static_cast<int>(duration)));
    m_grappleCounterIsBlock = isBlock;
}

// 0x004b31d0 (PDB: 0x004b4d40)
void EnemyCombat::SetPanicRunData(const cdc::Vector3& startPos, int startUnit,
                                  const cdc::Vector3& movePos, int moveUnit, void* obMoveData,
                                  const InstanceHandle& threat, const InstanceHandle& grenade)
{
    m_needToPanicRun = true;
    m_startPos = startPos;
    m_startUnit = startUnit;
    m_movePos = movePos;
    m_moveUnit = moveUnit;
    m_obMoveData = obMoveData;
    m_threat = threat;
    m_grenade = grenade;
}

// 0x004b4030 (PDB: 0x004b5ba0)
void EnemyCombat::RelocateCoords(const cdc::Vector3& offset)
{
    for (int i = 0; i < m_numMovePosLimits; ++i) {
        m_movePosLimitPos[i] = m_movePosLimitPos[i] + offset;
    }
    for (int i = 0; i < m_numPlaneMovePosLimits; ++i) {
        m_planeMovePosLimitPos[i] = m_planeMovePosLimitPos[i] + offset;
    }
    for (int i = 0; i < 8; ++i) {
        m_lastMovePos[i] = m_lastMovePos[i] + offset;
    }
    m_lastCombatMovePos = m_lastCombatMovePos + offset;
    m_stepPos = m_stepPos + offset;
    m_moveAwayPos = m_moveAwayPos + offset;
}

// ============================================================================
// Switch data constructors & state switch helper
// ============================================================================

// 0x004b3270 (PDB: 0x004b4de0)
EnemyHostAnimationSwitchData::EnemyHostAnimationSwitchData(
    Instance* host, int newAnim, int newFrame, int frames, int mode)
    : m_host(host)
    , m_newAnim(newAnim)
    , m_newFrame(newFrame)
    , m_frames(frames)
    , m_mode(mode)
    , m_interrupt(false)
    , m_time(-1)
{
}

// 0x004b32b0 (PDB: 0x004b4e20)
EnemyHitSwitchData::EnemyHitSwitchData(const cdc::Vector3& vecToAttacker, int kbdist, int kbtime,
                                       float hp, int damageType, int uniqueAnimIndex,
                                       const void* obHitData)
    : m_obHitData(obHitData)
    , m_vecToAttacker(vecToAttacker)
    , m_kbdist(kbdist)
    , m_kbtime(kbtime)
    , m_hp(hp)
    , m_damageType(damageType)
    , m_uniqueAnimIndex(uniqueAnimIndex)
{
}

// 0x004b3300 (PDB: 0x004b4e70)
bool ENEMY_SwitchState(Instance* inst, EnemyState& state, const EnemyHitSwitchData& data)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    EnemySwitchDataPacket pkt;
    pkt.m_payload = &data;
    pkt.m_type = 8;
    ed->m_stateControl.SwitchState(inst, &state, &pkt);
    return true;
}

// ============================================================================
// GameDifficultySettings::EnemyDamageAdjust
// ============================================================================

// 0x004b3340 (PDB: 0x004b4eb0)
float GameDifficultySettings::EnemyDamageAdjust(float damage) const
{
    const int idx = DifficultyIndex();
    return damage * m_setting[idx].ememyDamageMult;
}

// ============================================================================
// Visibility, timers, weapons
// ============================================================================

// 0x004b3360 (PDB: 0x004b4ed0)
void ENEMY_Hide(Instance* inst)
{
    ENEMY_RemoveProcesses(inst);
    inst->iflags |= 0x800u;
    inst->iflags2 |= 0x20000000u;

    for (Instance* child = inst->LinkChild; child != nullptr; child = child->LinkSibling) {
        child->iflags |= 0x800u;
        child->iflags2 |= 0x20000000u;
    }
}

// 0x004b33c0 (PDB: 0x004b4f30)
void ENEMY_Unhide(Instance* inst)
{
    ENEMY_RestoreProcesses(inst);
    auto* ed = static_cast<EnemyData*>(inst->extraData);

    Instance* hpInst = ed->m_healthPack.m_healthPackInstance;
    Instance* weapInst = ed->m_weapon.m_weaponInstance;
    const bool weapHidden = ed->m_weapon.m_hide;
    Instance* altWeapInst = ed->m_altWeapon.m_weaponInstance;
    const bool altWeapHidden = ed->m_altWeapon.m_hide;
    Instance* dropWeapInst = ed->m_altDropWeapon.m_weaponInstance;
    const bool dropWeapHidden = ed->m_altDropWeapon.m_hide;

    inst->iflags &= ~0x800u;
    inst->iflags2 &= ~0x20000000u;

    for (Instance* child = inst->LinkChild; child != nullptr; child = child->LinkSibling) {
        const bool keepHidden =
            (child == hpInst) ||
            (child == weapInst && weapHidden) ||
            (child == altWeapInst && altWeapHidden) ||
            (child == dropWeapInst && dropWeapHidden);
        if (!keepHidden) {
            child->iflags &= ~0x800u;
        }
        child->iflags2 &= ~0x20000000u;
    }
}

// 0x004b3470 (PDB: 0x004b4fe0)
void ENEMY_ResetCritialTimers(Instance* inst)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    ed->m_animControl.ResetLastAnimUpdateTime();
    ed->m_stateControl.ResetSwitchTime();
    ed->m_combat.ClearAttackAllowed();
}

// 0x004b34a0 (PDB: 0x004b5010)
void ENEMY_HideWeapons(Instance* inst)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    ed->m_weapon.HideWeapon();
    ed->m_altWeapon.HideWeapon();
    ed->m_altDropWeapon.HideWeapon();
}

// 0x004b34d0 (PDB: 0x004b5040)
void ENEMY_UnhideWeapons(Instance* inst)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    ed->m_weapon.UnhideWeapon();
    ed->m_altWeapon.UnhideWeapon();
    ed->m_altDropWeapon.UnhideWeapon();
}

// ============================================================================
// Alarm, Hit Barks, Triggers, Hit React, Panic
// ============================================================================

// 0x004b3500 (PDB: 0x004b5070)
bool ENEMY_HandleAlarmMessage(Instance* inst, evMonsterAlarmData* alarm)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* senses = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectSensesData(ed->m_objectDataControl.m_objectData));
    if (!senses) {
        return false;
    }

    if (alarm->sender == INSTANCE_GetHandle(&ed->m_combat.m_thrownGrenade)) {
        INSTANCE_ClearHandle(&ed->m_combat.m_thrownGrenade, nullptr);
        return true;
    }

    float maxDist = 0.0f;
    if (alarm->type == 1) {
        maxDist = static_cast<float>(*reinterpret_cast<const int16_t*>(senses + 0x1c));
    } else if (alarm->type == 2) {
        maxDist = static_cast<float>(*reinterpret_cast<const int16_t*>(senses + 0x1e));
    } else {
        maxDist = static_cast<float>(*reinterpret_cast<const int16_t*>(senses + 0x1a));
    }

    if (cdc::Dist3(alarm->sender->position, inst->position) <= maxDist) {
        ed->m_sensesControl.AddInstance(alarm->about, alarm->position, alarm->sensePos, true);
        return true;
    }
    return false;
}

// 0x004b35e0 (PDB: 0x004b5150)
void ENEMY_HitBark(Instance* inst, int damageType)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* barks = static_cast<const uint8_t*>(ed->m_barksData.m_barks);
    const auto* barksMain = static_cast<const uint8_t*>(ed->m_barksData.m_barksMain);
    if (!barks || !barksMain) {
        return;
    }

    if (damageType == 6 || damageType == 11) {
        const int chance = *reinterpret_cast<const int16_t*>(barksMain + 0x24);
        ENEMY_PlayBark(inst, chance, barks + 0xf0);
    } else if (damageType == 2 || damageType == 10 || damageType == 3 || damageType == 4) {
        const int chance = *reinterpret_cast<const int16_t*>(barksMain + 0x26);
        ENEMY_PlayBark(inst, chance, barks + 0x104);
    } else {
        const int chance = *reinterpret_cast<const int16_t*>(barksMain + 0x28);
        ENEMY_PlayBark(inst, chance, barks + 0x118);
    }
}

// 0x004b3670 (PDB: 0x004b51e0)
void ENEMY_HitEventTrigger(const Instance* inst, const evMonsterHitData* hitData)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    auto* dummy = static_cast<TrainingDummyData*>(ed->m_extraData.GetTrainingDummyData());
    if (!dummy || hitData->damageCategory != 2) {
        return;
    }

    int16_t triggerID = 0;
    switch (hitData->elementType) {
    case 0: triggerID = dummy->m_marioEventTriggerID; break;
    case 1: triggerID = dummy->m_jumpKickEventTriggerID; break;
    case 2: triggerID = dummy->m_jackieChanEventTriggerID; break;
    case 4: triggerID = dummy->m_groinKickEventTriggerID; break;
    default: return;
    }

    if (triggerID > 0) {
        EVENT_Trigger(inst->introUniqueID, triggerID);
    }
}

// 0x004b36f0 (PDB: 0x004b5260)
bool ENEMY_PlayHitReactAnim(const evMonsterHitData* hitData, const void* obHitData, float damage)
{
    const auto* base = static_cast<const uint8_t*>(obHitData);
    const uint8_t* sub = nullptr;

    switch (hitData->attackType) {
    case 0:
        sub = base + 0x20;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 10:
    case 11:
        sub = base + 0xb4;
        break;
    case 8:
        sub = base + 0x1dc;
        break;
    default:
        return true;
    }

    if (!sub) {
        return true;
    }
    if (sub[0x14] == 0) {
        return false;
    }
    if (damage >= 1.0f || sub[0x15] != 0) {
        return true;
    }
    return false;
}

// 0x004b3770 (PDB: 0x004b52e0)
void ENEMY_HandlePanicMessage(Instance* inst, evEnemyPanicData* panicData)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* obPanic = static_cast<const EnemyObjectPanicData*>(
        EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
    if (!obPanic) {
        return;
    }

    Instance* sender = panicData->sender;
    Instance* hitter = panicData->hitter;
    if (hitter != s_playerInstance) {
        return;
    }

    ed->m_sensesControl.AddTarget(hitter, sender->position);
    const float radius = static_cast<float>(*reinterpret_cast<const int16_t*>(obPanic));
    if (cdc::Dist3(sender->position, inst->position) < radius) {
        const int16_t duration = *reinterpret_cast<const int16_t*>(
            reinterpret_cast<const uint8_t*>(obPanic) + 0x06);
        ed->m_combat.SetPanicTime(g_enemyCurrentTime, duration);
        const float angle = MATH3D_AngleBetweenVectorsXY(&sender->position, &inst->position);
        ENEMY_StartPanic(angle, inst, sender, obPanic, 0.0f);
    }
}

// 0x004b3820 (PDB: 0x004b5390)
void ENEMY_GrenadeDiveBark(Instance* inst)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* barks = static_cast<const uint8_t*>(ed->m_barksData.m_barks);
    const auto* barksMain = static_cast<const uint8_t*>(ed->m_barksData.m_barksMain);
    if (!barks || !barksMain) {
        return;
    }

    const int chance = *reinterpret_cast<const int16_t*>(barksMain + 0x1e);
    ENEMY_PlayBark(inst, chance, barks + 0xb4);
}

// 0x004b3860 (PDB: 0x004b53d0)
void ENEMY_StartPanicMove(Instance* inst, Instance* threat, const cdc::Vector3* dir,
                          const EnemyObjectPanicData* panicData, float angleOffset, bool flag)
{
    const auto* raw = reinterpret_cast<const uint8_t*>(panicData);
    const int16_t minDist = *reinterpret_cast<const int16_t*>(raw + 0x1a);
    if (minDist <= 0) {
        return;
    }

    const int16_t maxDist = *reinterpret_cast<const int16_t*>(raw + 0x1c);
    const int16_t stepDist = *reinterpret_cast<const int16_t*>(raw + 0x1e);
    cdc::Vector3 moveDelta = MakeVec3(0.0f, 0.0f, 0.0f);
    int moveUnit = 0;

    if (!ENEMY_GetUnobstructedMoveDir(moveDelta, moveUnit, dir, inst, threat,
                                      angleOffset, minDist, maxDist, stepDist)) {
        return;
    }

    auto* ed = static_cast<EnemyData*>(inst->extraData);
    InstanceHandle emptyHandle;
    INSTANCE_ClearHandle(&emptyHandle, nullptr);
    const int unitID = static_cast<int>(static_cast<int16_t>(inst->currentStreamUnitID));
    const cdc::Vector3 destPos = inst->position + moveDelta;
    void* obMoveData = *reinterpret_cast<void* const*>(raw + 0x50);

    (void)flag;
    ed->m_combat.SetPanicRunData(inst->position, unitID, destPos, unitID,
                                 obMoveData, emptyHandle, emptyHandle);
    ENEMY_GrenadeDiveBark(inst);
}

// 0x004b3980 (PDB: 0x004b54f0)
void ENEMY_StartThrowBackGrenade(Instance* inst, Instance* grenade, Instance* thrower)
{
    (void)thrower;
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* raw = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));

    InstanceHandle emptyThreat;
    INSTANCE_ClearHandle(&emptyThreat, nullptr);
    InstanceHandle grenadeHandle;
    INSTANCE_ClearHandle(&grenadeHandle, grenade);

    void* obMoveData = *reinterpret_cast<void* const*>(raw + 0x54);
    const int selfUnit = static_cast<int>(static_cast<int16_t>(inst->currentStreamUnitID));
    const int grenUnit = static_cast<int>(static_cast<int16_t>(grenade->currentStreamUnitID));

    ed->m_combat.SetPanicRunData(inst->position, selfUnit, grenade->position, grenUnit,
                                 obMoveData, emptyThreat, grenadeHandle);

    uint32_t delay = static_cast<uint16_t>(*reinterpret_cast<const uint16_t*>(raw + 0x6c));
    INSTANCE_Post(grenade, 0x800135u, static_cast<int>(reinterpret_cast<uintptr_t>(&delay)));
}

// 0x004b3a20 (PDB: 0x004b5590)
void ENEMY_HandleCollideForce(Instance* inst, evCollideForceData* forceData)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const void* fallData =
        EnemyObjectDataControl::GetEnemyObjectFallData(ed->m_objectDataControl.m_objectData);
    if (ed->m_health.m_hitPoints <= 0.0f || !fallData) {
        return;
    }

    ed->m_grounding.m_offInst.Set(nullptr);

    cdc::Vector3 vel = MakeVec3(0.0f, 0.0f, 0.0f);
    if (forceData) {
        ENEMY_GetVelFromCollideForce(&vel, inst, forceData);
    }

    EnemyFallSwitchData switchData;
    switchData.m_vel = vel;
    switchData.m_flag = true;

    EnemySwitchDataPacket pkt;
    pkt.m_payload = &switchData;
    pkt.m_type = 4;
    ed->m_stateControl.SwitchState(inst, &g_stateFall, &pkt);
}

// 0x004b3af0 (PDB: 0x004b5660)
void ENEMY_GetMeleeResponseChances(int8_t& outDodge, int8_t& outCounter, int8_t& outBlock,
                                   Instance* inst, uint8_t meleeID)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* raw = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
    if (!raw) {
        return;
    }

    if (meleeID == 5) {
        outDodge = static_cast<int8_t>(raw[0x71]);
        outCounter = static_cast<int8_t>(raw[0x72]);
        outBlock = static_cast<int8_t>(raw[0x73]);
    } else if (meleeID != 6) {
        outDodge = static_cast<int8_t>(raw[0x6e]);
        outCounter = static_cast<int8_t>(raw[0x6f]);
        outBlock = static_cast<int8_t>(raw[0x70]);
    }

    const int count = *reinterpret_cast<const int*>(raw + 0x90);
    const uint8_t* entry = raw + 0x94;
    for (int i = 0; i < count; ++i, entry += 8) {
        if (static_cast<int>(static_cast<int8_t>(entry[0])) == static_cast<int>(meleeID)) {
            outDodge = static_cast<int8_t>(entry[1]);
            outCounter = static_cast<int8_t>(entry[2]);
            outBlock = static_cast<int8_t>(entry[3]);
        }
    }
}

// 0x004b3ba0 (PDB: 0x004b5710)
void ENEMY_SetMeleeCounterAttack(Instance* inst, Instance* attacker, uint8_t meleeID)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* raw = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectMoveInterruptedData(ed->m_objectDataControl.m_objectData));
    if (!raw) {
        return;
    }

    const auto* attackData = *reinterpret_cast<const uint8_t* const*>(raw + 0x38);
    if (!attackData) {
        return;
    }

    const int count = *reinterpret_cast<const int*>(raw + 0x44);
    bool found = false;
    const uint8_t* entry = raw + 0x4c;
    for (int i = 0; i < count && !found; ++i, entry += 8) {
        if (static_cast<int>(static_cast<int8_t>(entry[0])) == static_cast<int>(meleeID)) {
            const auto* overrideData = *reinterpret_cast<const uint8_t* const*>(entry + 4);
            if (overrideData) {
                found = true;
                attackData = overrideData;
            }
        }
    }

    const auto* range = reinterpret_cast<const EnemyRange*>(attackData + 0x04);
    if (ENEMY_InRange(inst->position, inst->rotation, attacker->position, *range)) {
        ed->m_combat.m_shouldMelee = true;
        ed->m_combat.m_meleeNeedsSight = true;
        ed->m_combat.m_shouldMeleeExpirationTime = g_gameTimeMs + 500u;
        ed->m_combat.m_meleeType = 5;
        ed->m_combat.m_obMeleeData = const_cast<uint8_t*>(attackData);
    } else {
        ed->m_combat.m_waitForMeleeCounterExpireTime = g_enemyCurrentTime;
        ed->m_combat.m_waitForMeleeCounterExpireTime.AddTime(10u);
        ed->m_combat.m_meleeCounterAttackTarget = attacker;
        ed->m_combat.m_obCounterAttackData = const_cast<uint8_t*>(attackData);
    }
}

// 0x004b3ca0 (PDB: 0x004b5810)
bool ENEMY_IsImmuneToMelee(Instance* inst, int meleeID)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* raw = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
    if (!raw) {
        return false;
    }
    if (raw[0x75] != 0) {
        return true;
    }

    bool immune = false;
    const int count = *reinterpret_cast<const int*>(raw + 0x90);
    const uint8_t* entry = raw + 0x94;
    for (int i = 0; i < count; ++i, entry += 8) {
        if (static_cast<int>(static_cast<int8_t>(entry[0])) == meleeID) {
            immune = (entry[4] != 0);
        }
    }
    return immune;
}

// 0x004b3d00 (PDB: 0x004b5870)
bool ENEMY_IsImmuneToAirMelee(Instance* inst)
{
    return ENEMY_IsImmuneToMelee(inst, 0) && ENEMY_IsImmuneToMelee(inst, 1);
}

// 0x004b3d30 (PDB: 0x004b58a0)
bool ENEMY_Contact2Damage(Instance* inst, Contact* contacts, int numContacts, bool isGeomA)
{
    (void)inst;
    if (!numContacts) {
        return false;
    }

    auto* rawContact = reinterpret_cast<uint8_t*>(contacts);
    void* geomSelf = *reinterpret_cast<void**>(rawContact + (isGeomA ? 0x58 : 0x5c));
    void* geomOther = *reinterpret_cast<void**>(rawContact + (isGeomA ? 0x5c : 0x58));

    auto* selfInfo = static_cast<Instance**>(GEOM_GetBodyUserData(geomSelf));
    auto* otherInfo = static_cast<Instance**>(GEOM_GetBodyUserData(geomOther));
    Instance* otherInst = otherInfo ? *otherInfo : nullptr;
    Instance* selfInst = selfInfo ? *selfInfo : nullptr;
    if (!otherInst) {
        return false;
    }

    const int16_t dmg = MULTIBODY_GetContactDamage(otherInfo);
    if (dmg == 0) {
        return false;
    }

    Instance* target = selfInst;
    if (target->iflags & 0x400000u) {
        target = *reinterpret_cast<Instance**>(reinterpret_cast<uint8_t*>(target) + 0xf0);
    }
    Instance* attacker = otherInst;
    if (attacker->iflags & 0x400000u) {
        attacker = *reinterpret_cast<Instance**>(reinterpret_cast<uint8_t*>(attacker) + 0xf0);
    }
    if (static_cast<int8_t>(*reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(attacker) + 0xac)) < 0) {
        return false;
    }

    const auto* posA = reinterpret_cast<const cdc::Vector3*>(rawContact + 0x10);
    const auto* posB = reinterpret_cast<const cdc::Vector3*>(rawContact + 0x30);
    if (VEC_Dot(posA, posB) > 0.0f) {
        return false;
    }

    const int hitMsg = SetMonsterHitData(
        attacker, nullptr, nullptr, static_cast<float>(dmg),
        0, 0, nullptr, -1, 8, 0, -1, 0,
        reinterpret_cast<cdc::Vector3*>(contacts),
        reinterpret_cast<BaseInstance*>(selfInst),
        -1, -1, static_cast<DamageCategory>(0), nullptr, false);
    INSTANCE_Post(target, 0x1000000u, hitMsg);
    return true;
}

// ============================================================================
// Health meter callbacks
// ============================================================================

// 0x004b3e30 (PDB: 0x004b59a0)
void ENEMY_GetHealthMeterCallback(float* outHealth, float* outMaxHealth)
{
    if (!s_healthMeterEnemy) {
        *outMaxHealth = 1.0f;
        *outHealth = 1.0f;
        return;
    }

    auto* ed = static_cast<EnemyData*>(s_healthMeterEnemy->extraData);
    const auto* healthData = static_cast<const float*>(
        EnemyObjectDataControl::GetEnemyObjectHealthData(ed->m_objectDataControl.m_objectData));
    *outHealth = ed->m_health.m_hitPoints;
    *outMaxHealth = healthData[0];
}

// 0x004b3e80 (PDB: 0x004b59f0)
void ENEMY_GetForceMonsterHealthMeterCallback(float* outHealth, float* outMaxHealth)
{
    if (!s_healthMeterEnemy) {
        *outMaxHealth = 1.0f;
        *outHealth = 1.0f;
        return;
    }

    auto* ed = static_cast<EnemyData*>(s_healthMeterEnemy->extraData);
    auto* fm = static_cast<ForceMonsterData*>(ed->m_extraData.GetForceMonsterData());
    *outHealth = fm->m_healthBarFraction;
    *outMaxHealth = 1.0f;
}

// 0x004b3ed0 (PDB: 0x004b5a40)
void ENEMY_GetSeaSerpentHealthMeterCallback(float* outHealth, float* outMaxHealth)
{
    if (!s_healthMeterEnemy) {
        *outMaxHealth = 1.0f;
        *outHealth = 1.0f;
        return;
    }

    auto* ed = static_cast<EnemyData*>(s_healthMeterEnemy->extraData);
    *outHealth = ed->m_health.m_hitPoints + 0.5f;
    *outMaxHealth = 4.0f;
}

// 0x004b5d00 (PDB: 0x004b7870)
void ENEMY_GetForceMonsterReduxHealthMeterCallback(float* outHealth, float* outMaxHealth)
{
    if (!s_healthMeterEnemy) {
        *outMaxHealth = 1.0f;
        *outHealth = 1.0f;
        return;
    }

    auto* ed = static_cast<EnemyData*>(s_healthMeterEnemy->extraData);
    auto* fmr = static_cast<ForceMonsterReduxData*>(ed->m_extraData.GetForceMonsterReduxData());
    const auto* fmrObj = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectForceMonsterReduxData(ed->m_objectDataControl.m_objectData));

    const int16_t maxHits = *reinterpret_cast<const int16_t*>(fmrObj + 0x2e);
    const int16_t maxRealHits = *reinterpret_cast<const int16_t*>(fmrObj + 0x1a);
    const int16_t rechargeTime = *reinterpret_cast<const int16_t*>(fmrObj + 0x1c);
    const int16_t realHitWeight = *reinterpret_cast<const int16_t*>(fmrObj + 0x1e);
    const int16_t interactBonus = *reinterpret_cast<const int16_t*>(fmrObj + 0x20);

    const int hitsLeft = maxHits - fmr->m_numHits;
    const int realHitsLeft = maxRealHits - fmr->m_realHits;

    EnemyTime endTime = fmr->m_startHealthBar;
    endTime.AddTime(static_cast<unsigned int>(rechargeTime));
    const float param = g_enemyCurrentTime.ParamBetween(fmr->m_startHealthBar, endTime);

    const float extra = fmr->m_interacted ? 0.0f : static_cast<float>(interactBonus);
    *outMaxHealth = static_cast<float>(maxRealHits) * static_cast<float>(realHitWeight)
                    + static_cast<float>(maxHits) * 100.0f
                    + extra;

    float curHits = static_cast<float>(maxHits) * param;
    if (curHits > static_cast<float>(hitsLeft)) {
        curHits = static_cast<float>(hitsLeft);
    }
    if (curHits < 0.0f) {
        curHits = 0.0f;
    }

    *outHealth = static_cast<float>(realHitsLeft) * static_cast<float>(realHitWeight)
                 + curHits * 100.0f
                 + extra;
}

// ============================================================================
// Query / Message dispatch & RelocateCoords
// ============================================================================

// 0x004b3f10 (PDB: 0x004b5a80)
bool ENEMY_QueryMeleeableJumpTargetableCommon(const Instance* inst)
{
    const auto* objData = static_cast<const uint8_t*>(inst->data);
    const int enemyType = *reinterpret_cast<const int*>(objData + 0x08);
    auto* ed = static_cast<EnemyData*>(inst->extraData);

    if (enemyType == 5 || enemyType == 3) {
        return false;
    }
    if (InDeathStates(inst)) {
        return false;
    }

    EnemyState* curState = ed->m_stateControl.m_currentState[0];
    if (curState == &g_stateFall ||
        curState == &g_stateLand ||
        curState == &g_stateGetup ||
        curState == &g_stateDive ||
        curState == &g_stateMeleeWait ||
        curState == &g_stateAirMelee ||
        curState == &g_statePanicDive) {
        return false;
    }

    return !ed->m_combat.m_isProne;
}

// 0x004b3f90 (PDB: 0x004b5b00)
unsigned int ENEMY_HandleQuery(Instance* inst, EnemyQuery& query)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed) {
        return 0;
    }

    unsigned int result = 0;
    if (ed->m_stateControl.HandleQuery(&result, inst, query)) {
        return result;
    }

    if (ed->m_messageControl.m_queryFunc) {
        return ed->m_messageControl.m_queryFunc(inst, query);
    }
    return 0;
}

// 0x004b3ff0 (PDB: 0x004b5b60)
void EnemyBehaviorControl::RestoreSwitchRequestBehaviorData(bool restore)
{
    if (restore) {
        m_flags.m_bits |= 0x40;
        m_switchRequestBehavior = m_currentStateSystemBehavior;
        m_flags.m_bits |= 0x20;
    } else {
        m_flags.m_bits &= ~0x40;
        m_switchRequestBehavior = nullptr;
        m_flags.m_bits &= ~0x20;
    }
}

// 0x004b4100 (PDB: 0x004b5c70)
void EnemyRagdollImpulses::RelocateCoords(const cdc::Vector3& offset)
{
    for (int i = 0; i < m_impulseCount; ++i) {
        m_impulsePos[i] = m_impulsePos[i] + offset;
    }
    for (int i = 0; i < 2; ++i) {
        m_magnetPos[i] = m_magnetPos[i] + offset;
    }
    for (int i = 0; i < m_explosionCount; ++i) {
        m_explosionPos[i] = m_explosionPos[i] + offset;
    }
}

// 0x004b4190 (PDB: 0x004b5d00)
void EnemyData::RelocateCoords(const cdc::Vector3& offset)
{
    m_grounding.RelocateCoords(offset);
    m_stateControl.RelocateCoords(offset);
    m_cdcNavigation.RelocateCoords(offset);
    m_routing.RelocateCoords(offset);
    m_combat.RelocateCoords(offset);
    m_ragdollImpulses.RelocateCoords(offset);
    m_behaviorControl.RelocateCoords(offset);

    if (m_extraData.m_extraDataType == 0) {
        static_cast<ForceMonsterData*>(m_extraData.GetForceMonsterData())->RelocateCoords(offset);
    } else if (m_extraData.m_extraDataType == 1) {
        static_cast<SeaSerpentData*>(m_extraData.GetSeaSerpentData())->RelocateCoords(offset);
    }

    m_moveData.RelocateCoords(offset);
    m_patrolPath.RelocateCoords(offset);
}

// ============================================================================
// Sense target, Grapple, Dive, Grenade, Projectile, Contact2Death
// ============================================================================

// 0x004b4240 (PDB: 0x004b5db0)
void ENEMY_AddSenseTarget(Instance* inst, Instance* target)
{
    cdc::Vector3 dir = MakeVec3(0.0f, 0.0f, 0.0f);
    if (target) {
        dir = target->position - inst->position;
    }

    auto* ed = static_cast<EnemyData*>(inst->extraData);
    cdc::Vector3 sensePos = inst->position;

    const auto* senses = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectSensesData(ed->m_objectDataControl.m_objectData));
    if (senses && !Vec3IsZero(dir)) {
        Vec3Normalize(dir);
        const float dist = static_cast<float>(*reinterpret_cast<const int16_t*>(senses + 0x20));
        dir.x *= dist;
        dir.y *= dist;
        dir.z = -100.0f;
        sensePos = sensePos + dir;
    }

    cdc::Vector3 lookPos = sensePos;
    lookPos.z += 400.0f;
    ed->m_sensesControl.AddInstance(target, sensePos, lookPos, true);
}

// 0x004b43b0 (PDB: 0x004b5f20)
void ENEMY_HandleGrappledMessage(Instance* inst, Instance* grappler, Instance* weapon)
{
    if (!grappler) {
        return;
    }

    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const void* grappledData =
        EnemyObjectDataControl::GetEnemyObjectGrappledData(ed->m_objectDataControl.m_objectData);

    if (grappledData) {
        ed->m_stateControl.m_flags[0].m_bits |= 1;

        EnemyGrappledSwitchData switchData;
        switchData.m_weapon = weapon;
        switchData.m_grappler = grappler;

        EnemySwitchDataPacket pkt;
        pkt.m_payload = &switchData;
        pkt.m_type = 0x20;
        ed->m_stateControl.SwitchState(inst, &g_stateGrappled, &pkt);
    } else {
        INSTANCE_Post(weapon, 0x800087u, 0);
    }

    auto* dummy = static_cast<TrainingDummyData*>(ed->m_extraData.GetTrainingDummyData());
    if (dummy && dummy->m_grappleEventTriggerID > 0) {
        EVENT_Trigger(inst->introUniqueID, dummy->m_grappleEventTriggerID);
    }

    ENEMY_AddSenseTarget(inst, grappler);
}

// 0x004b4480 (PDB: 0x004b5ff0)
bool ENEMY_CanDive(float angle, float dist, const cdc::Vector3& pos)
{
    cdc::Vector3 start = pos;
    start.z += 100.0f;

    const float s = std::sin(angle);
    const float c = std::cos(angle);
    // Forward direction is (0, -1, 0) rotated around Z by `angle`
    cdc::Vector3 dir = MakeVec3(s, -c, 0.0f);
    cdc::Vector3 end = start;
    end.x += dir.x * dist;
    end.y += dir.y * dist;
    end.z += dir.z * dist;

    uint8_t hitInfo[64];
    return !COLLIDE_TestRay(0x042c11ebu, &start, &end, hitInfo, 0);
}

// 0x004b45c0 (PDB: 0x004b6130)
bool ENEMY_RequestPanicDive(float angle, Instance* inst, const Instance* threat,
                            const EnemyObjectPanicData* panicData, float spreadDeg)
{
    (void)threat;
    if (!panicData) {
        return false;
    }

    const auto* raw = reinterpret_cast<const uint8_t*>(panicData);
    const auto* leftAnim = *reinterpret_cast<const int16_t* const*>(raw + 0x24);
    const auto* rightAnim = *reinterpret_cast<const int16_t* const*>(raw + 0x28);
    const float extraDist = static_cast<float>(*reinterpret_cast<const int16_t*>(raw + 0x04));
    constexpr float kPi = 3.1415927410125732f;
    constexpr float kDegToRad = 0.01745329238474369f;

    if (leftAnim && rightAnim) {
        void* leftKey = G2Instance_GetKeylist(inst, leftAnim[0]);
        void* rightKey = G2Instance_GetKeylist(inst, rightAnim[0]);
        if (leftKey && rightKey) {
            cdc::Vector3 disp;
            AnimFragment_GetTotalDisplacement(leftKey, &disp);
            const float leftDist = Vec3Length(disp) + extraDist;
            AnimFragment_GetTotalDisplacement(rightKey, &disp);
            const float rightDist = Vec3Length(disp) + extraDist;

            const float baseAngle = angle + kPi;
            const float spread = spreadDeg * kDegToRad;
            const int canLeft = ENEMY_CanDive(baseAngle + spread, leftDist, inst->position) ? 1 : 0;
            const int canRight = ENEMY_CanDive(baseAngle - spread, rightDist, inst->position) ? 1 : 0;
            const int total = canLeft + canRight;
            if (total > 0) {
                const int r = MATH3D_rand() % total;
                EnemyPanicSwitchData sw;
                sw.m_obPanicData = panicData;
                sw.m_dir = baseAngle;
                sw.m_leftRight = (r < canLeft) ? 1 : -1;
                ENEMY_SwitchState(inst, g_statePanicDive, sw);
                return true;
            }
        }
    }

    const auto* backAnim = *reinterpret_cast<const int16_t* const*>(raw + 0x20);
    if (!backAnim) {
        return false;
    }
    void* backKey = G2Instance_GetKeylist(inst, backAnim[0]);
    if (!backKey) {
        return false;
    }

    cdc::Vector3 disp;
    AnimFragment_GetTotalDisplacement(backKey, &disp);
    const float backDist = Vec3Length(disp) + extraDist;
    const float spread = spreadDeg * kDegToRad;
    const float angA = angle + spread;
    const float angB = angle - spread;
    const int canA = ENEMY_CanDive(angA, backDist, inst->position) ? 1 : 0;
    const int canB = ENEMY_CanDive(angB, backDist, inst->position) ? 1 : 0;
    const int total = canA + canB;
    if (total <= 0) {
        return false;
    }

    const int r = EnemyRandInline() % total;
    EnemyPanicSwitchData sw;
    sw.m_obPanicData = panicData;
    sw.m_dir = (r < canA) ? angA : angB;
    sw.m_leftRight = 0;
    ENEMY_SwitchState(inst, g_statePanicDive, sw);
    return true;
}

// 0x004b4810 (PDB: 0x004b6380)
void ENEMY_HandleGrenadeMessage(Instance* inst, Instance* grenade, Instance* thrower)
{
    (void)thrower;
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    if (grenade == ed->m_combat.m_droppedGrenade) {
        return;
    }

    const EnemyObjectPanicData* obPanic = nullptr;
    if (ed->m_combat.m_droppedGrenadePanic) {
        obPanic = static_cast<const EnemyObjectPanicData*>(
            EnemyObjectDataControl::GetEnemyObjectDroppedGrenadePanicData(ed->m_objectDataControl.m_objectData));
    } else {
        obPanic = static_cast<const EnemyObjectPanicData*>(
            EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
    }
    ed->m_combat.m_droppedGrenadePanic = false;
    if (!obPanic) {
        return;
    }

    EnemyState* curState = ed->m_stateControl.m_currentState[0];
    if (curState == &g_statePanicDive || curState == &g_stateDive) {
        return;
    }

    const auto* raw = reinterpret_cast<const uint8_t*>(obPanic);
    const float radius = static_cast<float>(*reinterpret_cast<const int16_t*>(raw + 0x02));
    if (cdc::Dist3(grenade->position, inst->position) >= radius) {
        return;
    }

    ed->m_checkedProj.AddCheckedProjectile(grenade);
    const int roll = MATH3D_rand() % 100;
    const int diveChance = *reinterpret_cast<const int16_t*>(raw + 0x0a);
    if (roll < diveChance) {
        const float angle = MATH3D_AngleBetweenVectorsXY(&grenade->position, &inst->position);
        if (ENEMY_RequestPanicDive(angle, inst, grenade, obPanic, 0.0f)) {
            ENEMY_GrenadeDiveBark(inst);
        }
    } else {
        const int runChance = *reinterpret_cast<const int16_t*>(raw + 0x0c);
        if (roll < diveChance + runChance) {
            ENEMY_StartPanicMove(inst, grenade, nullptr, obPanic, 0.0f, false);
        }
    }
}

// 0x004b4930 (PDB: 0x004b64a0)
void ENEMY_HandleProjectileMessage(Instance* inst, Instance* proj, Instance* shooter, unsigned int flags)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    if (proj == ed->m_combat.m_droppedGrenade) {
        return;
    }

    const auto* obPanic = static_cast<const EnemyObjectPanicData*>(
        EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
    const auto* obThrowBack = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectGrenadeThrowBackAttackData(ed->m_objectDataControl.m_objectData));
    if (!obPanic) {
        return;
    }

    const auto* raw = reinterpret_cast<const uint8_t*>(obPanic);
    if (raw[0x79] != 0 && ENEMY_InDeathOrFallStates(inst)) {
        return;
    }
    if (ed->m_checkedProj.IsCheckedProjectile(proj)) {
        return;
    }

    if ((flags & 4u) && obThrowBack) {
        cdc::Vector3 startPos;
        cdc::Vector3 movePos;
        int startUnit = 0;
        int moveUnit = 0;
        void* obMove = nullptr;
        InstanceHandle threatH;
        InstanceHandle grenH;
        ed->m_combat.GetPanicRunData(startPos, startUnit, movePos, moveUnit, obMove, threatH, grenH);
        if (INSTANCE_GetHandle(&grenH) != proj) {
            ed->m_checkedProj.AddCheckedProjectile(proj);
            const int roll = MATH3D_rand() % 100;
            const int throwChance = *reinterpret_cast<const int16_t*>(raw + 0x0e);
            if (roll < throwChance) {
                const float dz = inst->position.z - proj->position.z;
                if (dz <= 30.0f && dz > -30.0f) {
                    const EnemySense* nearest = ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
                    if (nearest) {
                        const auto* range = reinterpret_cast<const EnemyRange*>(obThrowBack + 0x04);
                        if (ENEMY_InRange(proj->position, inst->rotation, nearest->m_target->position, *range)) {
                            ENEMY_StartThrowBackGrenade(inst, proj, shooter);
                            return;
                        }
                    }
                }
            }
        }
    }

    if ((flags & 3u) == 0) {
        return;
    }
    if (flags & 2u) {
        ENEMY_HandleGrenadeMessage(inst, proj, shooter);
        return;
    }
    if ((flags & 1u) == 0) {
        return;
    }

    if (ENEMY_IsInState(inst, 0, &g_statePanicDive) || ENEMY_IsInState(inst, 0, &g_stateDive)) {
        return;
    }

    ed->m_checkedProj.AddCheckedProjectile(proj);
    const int roll = MATH3D_rand() % 100;
    const int diveChance = *reinterpret_cast<const int16_t*>(raw + 0x10);
    const int moveChance = *reinterpret_cast<const int16_t*>(raw + 0x12);
    const int altMoveChance = *reinterpret_cast<const int16_t*>(raw + 0x14);

    if (roll < diveChance) {
        const float angle = MATH3D_AngleBetweenVectorsXY(&proj->position, &inst->position);
        if (ENEMY_RequestPanicDive(angle, inst, proj, obPanic, 90.0f)) {
            ENEMY_GrenadeDiveBark(inst);
        }
    } else if (roll < diveChance + moveChance) {
        ENEMY_StartPanicMove(inst, proj, nullptr, obPanic, 1.5707964f, false);
    } else if (roll < diveChance + moveChance + altMoveChance) {
        ENEMY_StartPanicMove(inst, proj, nullptr, obPanic, 1.5707964f, true);
    }
}

// 0x004b4bd0 (PDB: 0x004b6740)
bool ENEMY_Contact2Death(Instance* inst, Contact* contacts, int numContacts, bool isGeomA)
{
    const auto* objData = static_cast<const uint8_t*>(inst->data);
    if (*reinterpret_cast<const int*>(objData + 0x08) != 0 || !numContacts) {
        return false;
    }

    auto* rawContact = reinterpret_cast<uint8_t*>(contacts);
    void* geomSelf = *reinterpret_cast<void**>(rawContact + (isGeomA ? 0x58 : 0x5c));
    void* geomOther = *reinterpret_cast<void**>(rawContact + (isGeomA ? 0x5c : 0x58));
    void* bodyOther = *reinterpret_cast<void**>(rawContact + (isGeomA ? 0x54 : 0x50));

    (void)GEOM_GetBodyUserData(geomSelf);
    auto* otherInfo = static_cast<uint32_t*>(GEOM_GetBodyUserData(geomOther));
    if (!otherInfo) {
        return false;
    }
    auto* otherInst = reinterpret_cast<Instance*>(otherInfo[0]);
    if (!otherInst || !bodyOther || otherInfo[3] != 0 || otherInfo[2] != 0) {
        return false;
    }

    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* deathData = static_cast<const float*>(
        EnemyObjectDataControl::GetEnemyObjectDeathData(ed->m_objectDataControl.m_objectData));
    const auto* dirDeathData = static_cast<const float*>(
        EnemyObjectDataControl::GetEnemyObjectDirectionalDeathData(ed->m_objectDataControl.m_objectData));

    const float minSpeed = dirDeathData ? dirDeathData[1] : deathData[1];
    cdc::Vector3 vel;
    BODY_GetLinearVelocity(bodyOther, &vel);
    if (VEC_LengthSq(&vel) <= minSpeed * minSpeed) {
        return false;
    }

    Instance* attacker = otherInst;
    if (attacker->iflags & 0x400000u) {
        attacker = *reinterpret_cast<Instance**>(reinterpret_cast<uint8_t*>(attacker) + 0xf0);
    }
    if (static_cast<int8_t>(*reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(attacker) + 0xac)) < 0) {
        return false;
    }

    const float minImpact = dirDeathData ? dirDeathData[0] : deathData[0];
    int i = 0;
    float impact = 0.0f;
    uint8_t* curContact = rawContact;
    for (; i < numContacts; ++i, curContact += 0x80) {
        float speed = MULTIBODY_GetContactSpeed(reinterpret_cast<Contact*>(curContact));
        impact = MULTIBODY_GetImpactForce(&speed);
        if (impact > minImpact) {
            break;
        }
    }

    if (i < numContacts) {
        cdc::Vector3 hitPos = *reinterpret_cast<const cdc::Vector3*>(curContact);
        cdc::Vector3 zero = MakeVec3(0.0f, 0.0f, 0.0f);
        ENEMY_ApplyContactDamageImpulse(inst, zero);
        cdc::Vector3 impulse;
        VEC_Scale(&impulse, impact, reinterpret_cast<const cdc::Vector3*>(rawContact + 0x30));
        ed->m_ragdollImpulses.AddImpulse(hitPos, impulse);
    }
    return true;
}

// ============================================================================
// Message filtering & dispatch
// ============================================================================

// 0x004b4dd0 (PDB: 0x004b6940)
bool ENEMY_BlockMessage(Instance* inst, const EnemyMessage& msg)
{
    if (inst->iflags & 0x20u) {
        return true;
    }
    if (inst->iflags & 0x20000u) {
        return true;
    }

    auto* ed = static_cast<EnemyData*>(inst->extraData);
    if (msg.m_message == 0x200007u) {
        if (ed->m_flags.IsFlagOn(11)) {
            return true;
        }
        if (ed->m_grounding.m_flags.IsFlagOn(5)) {
            return true;
        }
    } else if (msg.m_message == 0x1000000u) {
        if (ed->m_flags.IsFlagOn(11)) {
            return true;
        }
    }
    return false;
}

// 0x004b4e30 (PDB: 0x004b69a0)
void ENEMY_HandleMessage(Instance* inst, const EnemyMessage& msg)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed) {
        return;
    }
    if (ENEMY_BlockMessage(inst, msg)) {
        return;
    }

    if (!ed->m_stateControl.HandleMessage(inst, msg)) {
        const bool wasFlag6 = (ed->m_behaviorControl.m_flags.m_bits & 0x40) != 0;
        ed->m_behaviorControl.m_flags.m_bits &= ~0x40;
        ed->m_behaviorControl.m_switchRequestBehavior = nullptr;
        ed->m_behaviorControl.m_flags.m_bits &= ~0x20;

        if (ed->m_messageControl.m_handlerFunc) {
            ed->m_messageControl.m_handlerFunc(inst, msg);
        }

        ed->m_behaviorControl.RestoreSwitchRequestBehaviorData(wasFlag6);
    }

    const auto* objData = static_cast<const uint8_t*>(inst->data);
    if (*reinterpret_cast<const uint32_t*>(objData + 0x14) != 0) {
        Dialogue::theDialogueManager.HandleMessage(
            inst, static_cast<int>(msg.m_message), static_cast<int>(msg.m_data));
    }
}

// ============================================================================
// Shield / Damage reduction / Hit handlers / Melee
// ============================================================================

// 0x004b4ee0 (PDB: 0x004b6a50)
bool ENEMY_IsShieldedFromDamage(Instance* inst, const cdc::Vector3& attackPos, const cdc::Vector3& hitPos)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* dr = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectDamageReductionData(ed->m_objectDataControl.m_objectData));
    const int16_t joint = *reinterpret_cast<const int16_t*>(dr + 0x00);

    cdc::Matrix mat;
    bool gotMat = false;
    if (joint < 0) {
        gotMat = (COLLIDE_GetSegmentMatrix(inst, -joint, &mat, 0) != 0);
    }
    if (!gotMat) {
        if (joint <= 0) {
            return false;
        }
        const auto* model = *reinterpret_cast<const uint8_t* const*>(
            reinterpret_cast<const uint8_t*>(inst) + 0xf4);
        const auto* matBase = *reinterpret_cast<const uint8_t* const*>(model + 0x04);
        const auto* segMats = *reinterpret_cast<const cdc::Matrix* const*>(matBase + 0x12c);
        mat = segMats[joint];
    }

    // Transform hitPos and attackPos into shield local space using inverse of mat
    cdc::Matrix invMat;
    cdc::OrthonormalInverse3x4(&invMat, mat);

    const cdc::Vector3 localHit = invMat * hitPos;
    const cdc::Vector3 localAtk = invMat * attackPos;

    const float planeOffset = static_cast<float>(*reinterpret_cast<const int16_t*>(dr + 0x06));
    const float halfWidth = static_cast<float>(*reinterpret_cast<const int16_t*>(dr + 0x04));
    const float halfHeight = static_cast<float>(*reinterpret_cast<const int16_t*>(dr + 0x02));

    const float yHit = localHit.y + planeOffset;
    const float yAtk = localAtk.y + planeOffset;
    if (yHit * yAtk > 0.0f) {
        return false;
    }

    const float t = yHit / (localHit.y - localAtk.y);
    const float invT = 1.0f - t;
    const float ix = localAtk.x * invT + localHit.x * t;
    const float iz = localAtk.z * invT + localHit.z * t;

    if (std::fabs(ix) * 2.0f >= halfWidth) {
        return false;
    }
    if (std::fabs(iz) * 2.0f >= halfHeight) {
        return false;
    }
    return true;
}

// 0x004b50e0 (PDB: 0x004b6c50)
void ENEMY_ReduceDamage(float& damage, Instance* inst, const evMonsterHitData* hitData)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const auto* dr = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectDamageReductionData(ed->m_objectDataControl.m_objectData));
    if (!dr) {
        return;
    }

    if (!hitData->bHasAttackPos && dr[0x0c] != 1) {
        return;
    }

    float pct = 0.0f;
    if (hitData->attackType == 8) {
        pct = static_cast<float>(dr[0x0b]);
    } else if (hitData->damageCategory == 1) {
        pct = static_cast<float>(dr[0x08]);
    } else if (hitData->damageCategory == 2) {
        pct = static_cast<float>(dr[0x0a]);
    } else if (hitData->damageCategory == 3) {
        pct = static_cast<float>(dr[0x09]);
    } else {
        return;
    }

    const float mult = pct * 0.01f;
    if (mult > 0.99f) {
        return;
    }

    if (dr[0x0c] == 1 || ENEMY_IsShieldedFromDamage(inst, hitData->attackPos, hitData->hitloc)) {
        damage *= mult;
    }
}

// 0x004b51b0 (PDB: 0x004b6d20)
void ENEMY_HitDamage(float& damage, Instance* inst, const cdc::Vector3& vecToAttacker,
                     const evMonsterHitData* hitData)
{
    ENEMY_ReduceDamage(damage, inst, hitData);
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    ed->m_combat.SetLastHitTime(g_enemyCurrentTime, hitData->attackType != 0);

    if (hitData->bHasHitLoc != 0) {
        ed->m_combat.m_lastHitPosition = hitData->hitloc;
    }

    ENEMY_LoseHitPoints(inst, vecToAttacker, damage, hitData->attackType);
}

// 0x004b5230 (PDB: 0x004b6da0)
void ENEMY_HandleHitMessage(Instance* inst, const evMonsterHitData* hitData, bool allowHitReact)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    EnemyMessage hitMsg(0x1000000u, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(hitData)));
    ed->m_behaviorControl.HandleMessageOnCurrentPath(inst, hitMsg);

    const void* obHitData =
        EnemyObjectDataControl::GetEnemyObjectHitData(ed->m_objectDataControl.m_objectData);
    float damage = hitData->power;
    Instance* sender = hitData->sender;
    cdc::Vector3 vecToAttacker = MakeVec3(0.0f, 0.0f, 0.0f);

    (void)INSTANCE_GetHandle(&ed->m_grounding.m_currentPlatform);

    if (sender) {
        vecToAttacker = sender->position - inst->position;
        cdc::Vector3 senderPos = sender->position;

        const auto* senderObj = reinterpret_cast<const uint8_t*>(sender->object);
        if ((*reinterpret_cast<const uint32_t*>(senderObj + 0x04) & 0x100000u) == 0 &&
            sender != s_playerInstance) {
            sender = s_playerInstance;
        }

        EnemySense* sense = ed->m_sensesControl.GetSenseModify(sender);
        if (sender == s_playerInstance) {
            bool panicked = false;
            if (ed->m_health.m_hitPoints > 0.0f &&
                (!sense || (sense->m_flags.m_bits & 1) == 0) &&
                obHitData) {
                const auto* hitRaw = static_cast<const uint8_t*>(obHitData);
                const float losRad = static_cast<float>(*reinterpret_cast<const int16_t*>(hitRaw + 0x276));
                if (ENEMY_IsLineOfSightClear(inst->position, senderPos, losRad)) {
                    damage *= *reinterpret_cast<const float*>(hitRaw + 0x27c);
                    evEnemyPanicData panicPkt;
                    const int panicMsg = SetEnemyPanicData(&panicPkt, inst, sender);
                    ENEMY_SendMessageToEnemies(inst, 0x2000000u, panicMsg);

                    const auto* obPanic = static_cast<const uint8_t*>(
                        EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
                    if (obPanic) {
                        const int16_t duration = *reinterpret_cast<const int16_t*>(obPanic + 0x06);
                        ed->m_combat.SetPanicTime(g_enemyCurrentTime, duration);
                        ed->m_combat.m_panicSender = sender;
                        ed->m_combat.m_obPanicData = const_cast<uint8_t*>(obPanic);
                    }
                    panicked = true;
                }
            }

            ENEMY_AddSenseTarget(inst, sender);

            if (!panicked && sense) {
                cdc::Vector3 pos = sense->m_position;
                cdc::Vector3 sensePos = sense->m_sensePosition;
                evMonsterAlarmData alarmPkt;
                const int alarmMsg = SetMonsterAlarmData(&alarmPkt, inst, sense->m_target,
                                                         &pos, &sensePos, 0, nullptr);
                ENEMY_SendMessageToEnemies(inst, 0x1000011u, alarmMsg);
            }
            ENEMY_SendMessageToEnemies(inst, 0x2000018u, static_cast<int>(reinterpret_cast<uintptr_t>(inst)));
        }
    }

    ENEMY_HitBark(inst, hitData->attackType);
    ENEMY_HitDamage(damage, inst, vecToAttacker, hitData);
    ENEMY_HitEventTrigger(inst, hitData);

    if (obHitData && allowHitReact &&
        ENEMY_PlayHitReactAnim(hitData, obHitData, damage) &&
        g_enemyCurrentTime >= ed->m_combat.m_nextHitTime) {
        EnemyHitSwitchData sw(vecToAttacker, hitData->knockBackDistance, hitData->knockBackDuration,
                              damage, hitData->attackType, hitData->uniqueAnimIndex, obHitData);
        ENEMY_SwitchState(inst, g_stateHit, sw);
    }
}

// 0x004b5570 (PDB: 0x004b70e0)
void ENEMY_BikerHandleHitMessage(Instance* inst, evMonsterHitData* hitData, bool allowHitReact)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const void* obHitData =
        EnemyObjectDataControl::GetEnemyObjectHitData(ed->m_objectDataControl.m_objectData);
    float damage = hitData->power;
    Instance* sender = hitData->sender;
    cdc::Vector3 vecToAttacker = MakeVec3(0.0f, 0.0f, 0.0f);

    ed->m_combat.m_panicSender = nullptr;
    ed->m_combat.m_obPanicData = nullptr;

    if (sender) {
        vecToAttacker = sender->position - inst->position;
        const auto* senderObj = reinterpret_cast<const uint8_t*>(sender->object);
        if ((*reinterpret_cast<const uint32_t*>(senderObj + 0x04) & 0x100000u) == 0 &&
            sender != s_playerInstance) {
            sender = s_playerInstance;
        }

        EnemySense* sense = ed->m_sensesControl.GetSenseModify(sender);
        if (sender == s_playerInstance) {
            cdc::Vector3 targetPos = inst->position;
            cdc::Vector3 dir = vecToAttacker;
            const auto* senses = static_cast<const uint8_t*>(
                EnemyObjectDataControl::GetEnemyObjectSensesData(ed->m_objectDataControl.m_objectData));
            if (senses && !Vec3IsZero(dir)) {
                Vec3Normalize(dir);
                const float dist = static_cast<float>(*reinterpret_cast<const int16_t*>(senses + 0x20));
                dir.x *= dist;
                dir.y *= dist;
                dir.z = -100.0f;
                targetPos = targetPos + dir;
            }
            ed->m_sensesControl.AddTarget(sender, targetPos);

            if (sense) {
                cdc::Vector3 pos = sense->m_position;
                cdc::Vector3 sensePos = sense->m_sensePosition;
                evMonsterAlarmData alarmPkt;
                const int alarmMsg = SetMonsterAlarmData(&alarmPkt, inst, sense->m_target,
                                                         &pos, &sensePos, 0, nullptr);
                ENEMY_SendMessageToEnemies(inst, 0x1000011u, alarmMsg);
            }
        }
    }

    ENEMY_HitDamage(damage, inst, vecToAttacker, hitData);

    if (obHitData && allowHitReact && g_enemyCurrentTime >= ed->m_combat.m_nextHitTime) {
        EnemyHitSwitchData sw(vecToAttacker, hitData->knockBackDistance, hitData->knockBackDuration,
                              damage, hitData->attackType, hitData->uniqueAnimIndex, obHitData);
        ENEMY_SwitchState(inst, g_stateBikerHit, sw);
    }
}

// 0x004b5810 (PDB: 0x004b7380)
void ENEMY_JeepDriverHandleHitMessage(Instance* inst, evMonsterHitData* hitData, bool allowHitReact)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    const void* obHitData =
        EnemyObjectDataControl::GetEnemyObjectHitData(ed->m_objectDataControl.m_objectData);
    float damage = hitData->power;
    Instance* sender = hitData->sender;
    cdc::Vector3 vecToAttacker = MakeVec3(0.0f, 0.0f, 0.0f);

    ed->m_combat.m_panicSender = nullptr;
    ed->m_combat.m_obPanicData = nullptr;

    if (sender) {
        vecToAttacker = sender->position - inst->position;
        const auto* senderObj = reinterpret_cast<const uint8_t*>(sender->object);
        if ((*reinterpret_cast<const uint32_t*>(senderObj + 0x04) & 0x100000u) == 0 &&
            sender != s_playerInstance) {
            sender = s_playerInstance;
        }

        EnemySense* sense = ed->m_sensesControl.GetSenseModify(sender);
        if (sender == s_playerInstance) {
            cdc::Vector3 targetPos = inst->position;
            cdc::Vector3 dir = vecToAttacker;
            const auto* senses = static_cast<const uint8_t*>(
                EnemyObjectDataControl::GetEnemyObjectSensesData(ed->m_objectDataControl.m_objectData));
            if (senses && !Vec3IsZero(dir)) {
                Vec3Normalize(dir);
                const float dist = static_cast<float>(*reinterpret_cast<const int16_t*>(senses + 0x20));
                dir.x *= dist;
                dir.y *= dist;
                dir.z = -100.0f;
                targetPos = targetPos + dir;
            }
            ed->m_sensesControl.AddTarget(sender, targetPos);

            if (sense) {
                cdc::Vector3 pos = sense->m_position;
                cdc::Vector3 sensePos = sense->m_sensePosition;
                evMonsterAlarmData alarmPkt;
                const int alarmMsg = SetMonsterAlarmData(&alarmPkt, inst, sense->m_target,
                                                         &pos, &sensePos, 0, nullptr);
                ENEMY_SendMessageToEnemies(inst, 0x1000011u, alarmMsg);
            }
        }
    }

    ENEMY_HitDamage(damage, inst, vecToAttacker, hitData);

    if (obHitData && allowHitReact) {
        EnemyHitSwitchData sw(vecToAttacker, hitData->knockBackDistance, hitData->knockBackDuration,
                              damage, hitData->attackType, hitData->uniqueAnimIndex, obHitData);
        ENEMY_SwitchState(inst, g_stateJeepDriverHit, sw);
    }
}

// 0x004b5af0 (PDB: 0x004b7660)
void ENEMY_HandleStartMelee(Instance* inst, const evEnemyStartMeleeData* meleeData)
{
    EnemyMeleeResponseMsgData resp;
    resp.m_attacker = meleeData->attacker;
    resp.m_victim = inst;
    resp.m_result = 0;

    if (ENEMY_IsImmuneToMelee(inst, meleeData->meleeID)) {
        resp.m_result = 4;
    } else {
        const int roll = EnemyRandInline() % 100;
        int8_t dodgeChance = 0;
        int8_t counterChance = 0;
        int8_t blockChance = 0;
        ENEMY_GetMeleeResponseChances(dodgeChance, counterChance, blockChance, inst, meleeData->meleeID);

        auto* ed = static_cast<EnemyData*>(inst->extraData);
        EnemySense* sense = ed->m_sensesControl.GetSenseModify(meleeData->attacker);
        const bool canSee = (sense != nullptr && ((sense->m_flags.m_bits >> 6) & 1) != 0);
        const int8_t effDodge = canSee ? dodgeChance : 0;
        const int8_t effCounter = canSee ? counterChance : 0;

        if (roll < effDodge) {
            if (ENEMY_CheckDodge(inst, 0)) {
                resp.m_result = 1;
            }
        } else if (roll < effDodge + effCounter) {
            if (meleeData->meleeID == 5) {
                ed->m_combat.SetWaitForGrappledCounterData(g_enemyCurrentTime, 10.0f, false);
            } else {
                ENEMY_SetMeleeCounterAttack(inst, meleeData->attacker, meleeData->meleeID);
            }
            resp.m_result = 2;
        } else if (roll < effDodge + effCounter + blockChance) {
            if (meleeData->meleeID == 5) {
                ed->m_combat.SetWaitForGrappledCounterData(g_enemyCurrentTime, 10.0f, true);
            } else {
                EnemyBlockSwitchData sw;
                sw.m_obBlockData = EnemyObjectDataControl::GetEnemyObjectBlockData(
                    ed->m_objectDataControl.m_objectData);
                sw.m_attacker = canSee ? meleeData->attacker : nullptr;
                sw.m_blockType = 1;
                ENEMY_SwitchStateBlock(inst, g_stateBlock, sw);
            }
            resp.m_result = 3;
        }
    }

    INSTANCE_Post(meleeData->attacker, 0x2000005u, static_cast<int>(reinterpret_cast<uintptr_t>(&resp)));
    EnemyMessage selfMsg(0x2000005u, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&resp)));
    ENEMY_HandleMessage(inst, selfMsg);
}

// ============================================================================
// Default Message Handler
// ============================================================================

// 0x004b5e60 (PDB: 0x004b79d0)
bool ENEMY_DefaultHandler(Instance* inst, const EnemyMessage& msg)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);

    switch (msg.m_message) {
    case 0x40003u: {
        const auto* hostData = reinterpret_cast<const EnemyHostAnimMsgData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (ed->m_flags.IsFlagOn(9)) {
            G2EmulationInstanceToInstanceSwitchAnimationCharacter(
                inst, hostData->m_host, hostData->m_newAnim, hostData->m_newFrame,
                hostData->m_frames, hostData->m_mode);
        } else {
            EnemyHostAnimationSwitchData sw(hostData->m_host, hostData->m_newAnim,
                                            hostData->m_newFrame, hostData->m_frames, hostData->m_mode);
            ENEMY_SwitchStateHostAnim(inst, g_stateHostAnim, sw);
            ed->m_flags.FlagOn(8);
        }
        return true;
    }

    case 0x4000au:
        FX_ProcessMessage(inst, msg.m_data);
        return true;

    case 0x4000bu:
        INSTANCE_SetFade(inst, static_cast<int>(msg.m_data));
        return true;

    case 0x4000eu:
        if (msg.m_data == 0) {
            ed->m_flags.FlagOff(0);
        } else {
            ed->m_flags.FlagOn(0);
        }
        return true;

    case 0x40013u:
        if (msg.m_data != 0) {
            ENEMY_Hide(inst);
        } else {
            ENEMY_Unhide(inst);
        }
        return true;

    case 0x40017u: {
        cdc::Vector3 zero = MakeVec3(0.0f, 0.0f, 0.0f);
        ENEMY_Die(inst, zero, false);
        return true;
    }

    case 0x40026u:
        if (msg.m_data == 0) {
            ENEMY_RemoveProcesses(inst);
            ENEMY_TurnOffProxyCollision(inst);
            ENEMY_TurnOffAnimatedGeomCollision(inst);
        } else {
            ENEMY_ResetCritialTimers(inst);
            ENEMY_RestoreProcesses(inst);
            ENEMY_TurnOnProxyCollision(inst);
            ENEMY_TurnOnAnimatedGeomCollision(inst);
        }
        return true;

    case 0x4003au:
    case 0x4003cu:
    case 0x1000067u:
    case 0x1000068u:
    case 0x2000007u:
    case 0x200001cu:
        ed->m_behaviorControl.HandleMessage(inst, msg);
        return true;

    case 0x40043u:
        ed->m_weapon.Drop(true);
        ed->m_altWeapon.Drop(true);
        ed->m_healthPack.Drop(true);
        ENEMY_KillEnemy(inst);
        return true;

    case 0x4004au:
        if (msg.m_data == 0) {
            ed->m_flags.FlagOff(9);
            ENEMY_RestoreProcesses(inst);
            ENEMY_TurnOnProxyCollision(inst);
            if (ed->m_flags.IsFlagOn(21)) {
                ENEMY_UnhideWeapons(inst);
            }
        } else {
            ed->m_flags.FlagOn(9);
            ENEMY_RemoveNonSenseProcesses(inst);
            ENEMY_SwitchStateNoData(inst, g_stateHostAnim);
            ed->m_flags.FlagOff(8);
            ENEMY_TurnOffProxyCollision(inst);
            if (ed->m_flags.IsFlagOn(21)) {
                ENEMY_HideWeapons(inst);
            }
        }
        return true;

    case 0x100008u: {
        const auto* offset = reinterpret_cast<const cdc::Vector3*>(static_cast<uintptr_t>(msg.m_data));
        ed->RelocateCoords(*offset);
        return true;
    }

    case 0x200007u:
        if (ed->m_flags.IsFlagOn(22)) {
            ENEMY_HandleCollideForce(inst, reinterpret_cast<evCollideForceData*>(static_cast<uintptr_t>(msg.m_data)));
        }
        return true;

    case 0x800083u: {
        const auto* expData = reinterpret_cast<const EnemyExplosionMsgData*>(static_cast<uintptr_t>(msg.m_data));
        void* ragdoll = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(inst) + 0x25c);
        if (expData->m_type == 10) {
            if (ragdoll) {
                EnemyAnimControl::ApplyImpulseToRagdoll(inst, expData->m_pos, expData->m_impulse);
            } else {
                ed->m_ragdollImpulses.AddImpulse(expData->m_pos, expData->m_impulse);
            }
        } else {
            const float mag = Vec3Length(expData->m_impulse);
            if (ragdoll) {
                EnemyAnimControl::ApplyExplosionToRagdoll(inst, expData->m_pos, 400.0f, mag);
            } else {
                ed->m_ragdollImpulses.AddExplosion(expData->m_pos, 400.0f, mag);
            }
        }
        return true;
    }

    case 0x800113u: {
        const auto* pushData = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectPushData(ed->m_objectDataControl.m_objectData));
        if (pushData && pushData[0] != 0) {
            const void* pushHit = *reinterpret_cast<const void* const*>(pushData + 0x18);
            if (pushHit && !ed->m_behaviorControl.HandleMessageOnCurrentPath(inst, msg) &&
                g_enemyCurrentTime >= ed->m_combat.m_nextHitTime) {
                const auto* hitData = reinterpret_cast<const evMonsterHitData*>(
                    static_cast<uintptr_t>(msg.m_data));
                const cdc::Vector3 vec = hitData->sender->position - inst->position;
                EnemyHitSwitchData sw(vec, 0, 0, 0.0f, 0, -1, pushHit);
                ENEMY_SwitchState(inst, g_stateHit, sw);

                auto* fm = static_cast<ForceMonsterData*>(ed->m_extraData.GetForceMonsterData());
                if (fm && fm->m_pushEventTriggerID != 0) {
                    EVENT_Trigger(inst->introUniqueID, fm->m_pushEventTriggerID);
                }
            }
        }
        return true;
    }

    case 0x800114u: {
        const auto* pullData = reinterpret_cast<const EnemyPullMsgData*>(static_cast<uintptr_t>(msg.m_data));
        if (pullData) {
            ed->m_combat.m_needsToBePulled = true;
            ed->m_combat.m_puller = pullData->m_puller;
        }
        return true;
    }

    case 0x800116u:
        ed->m_combat.m_needsToBePulled = false;
        ed->m_combat.m_puller = nullptr;
        return true;

    case 0x800128u:
        ed->m_flags.FlagOn(5);
        return true;

    case 0x800146u: {
        const auto* projData = reinterpret_cast<const EnemyProjectileMsgData*>(
            static_cast<uintptr_t>(msg.m_data));
        ENEMY_HandleProjectileMessage(inst, projData->m_proj, projData->m_shooter, projData->m_flags);
        return true;
    }

    case 0x800205u: {
        const auto* grapData = reinterpret_cast<Instance* const*>(static_cast<uintptr_t>(msg.m_data));
        ENEMY_HandleGrappledMessage(inst, grapData[0], grapData[1]);
        return true;
    }

    case 0x800302u: {
        const auto* contactNotify = reinterpret_cast<const evContactNotifyData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (!contactNotify) {
            return true;
        }
        auto* rawContact = reinterpret_cast<uint8_t*>(contactNotify->contact);
        auto* infoA = static_cast<uint32_t*>(GEOM_GetBodyUserData(*reinterpret_cast<void**>(rawContact + 0x58)));
        auto* infoB = static_cast<uint32_t*>(GEOM_GetBodyUserData(*reinterpret_cast<void**>(rawContact + 0x5c)));

        if (infoA && infoB && infoA[0] && infoB[0]) {
            auto* instA = reinterpret_cast<Instance*>(infoA[0]);
            auto* instB = reinterpret_cast<Instance*>(infoB[0]);
            if (instA->LinkParent == instB || instB->LinkParent == instA) {
                return true;
            }
        }
        if (infoA && reinterpret_cast<Instance*>(infoA[0]) == inst) {
            if (infoA[3]) {
                MULTIBODY_ProcessContact(reinterpret_cast<void*>(infoA[3]),
                                         contactNotify->contact, contactNotify->numContacts);
            }
            ENEMY_Contact2Damage(inst, contactNotify->contact, contactNotify->numContacts, true);
            ENEMY_Contact2Death(inst, contactNotify->contact, contactNotify->numContacts, true);
        }
        if (infoB && reinterpret_cast<Instance*>(infoB[0]) == inst) {
            if (infoB[3]) {
                MULTIBODY_ProcessContact(reinterpret_cast<void*>(infoB[3]),
                                         contactNotify->contact, contactNotify->numContacts);
            }
            ENEMY_Contact2Damage(inst, contactNotify->contact, contactNotify->numContacts, false);
            ENEMY_Contact2Death(inst, contactNotify->contact, contactNotify->numContacts, false);
        }
        return true;
    }

    case 0x1000000u: {
        const bool allowReact = ed->m_flags.IsFlagOn(22);
        ENEMY_HandleHitMessage(inst, reinterpret_cast<const evMonsterHitData*>(static_cast<uintptr_t>(msg.m_data)),
                               allowReact);
        return true;
    }

    case 0x1000011u:
        ENEMY_HandleAlarmMessage(inst, reinterpret_cast<evMonsterAlarmData*>(static_cast<uintptr_t>(msg.m_data)));
        return true;

    case 0x1000012u: {
        const auto* notice = reinterpret_cast<const evMonsterNoticeData*>(static_cast<uintptr_t>(msg.m_data));
        ed->m_sensesControl.AddTarget(notice->notice, notice->notice->position);
        return true;
    }

    case 0x100003du: {
        const auto* waveData = reinterpret_cast<const EnemyAttackWaveMsgData*>(
            static_cast<uintptr_t>(msg.m_data));
        ed->m_attackWave.m_spawnTime = g_enemyCurrentTime;
        ed->m_attackWave.m_waveID = waveData->m_waveID;
        ed->m_attackWave.m_spawnType = waveData->m_spawnType;
        if (ed->m_attackWave.NumPatrolPos(inst) > 0) {
            ed->m_patrolPath.SetPatrolPos(0);
        }
        return true;
    }

    case 0x1000050u: {
        auto* target = reinterpret_cast<Instance*>(static_cast<uintptr_t>(msg.m_data));
        if (target == s_playerInstance) {
            ed->m_sensesControl.AddTarget(target, target->position);
        }
        return true;
    }

    case 0x1000063u:
    case 0x100006cu: {
        const auto* m = reinterpret_cast<const evMarkerData*>(static_cast<uintptr_t>(msg.m_data));
        ed->m_combat.AddMovePosLimit(m->markerid, m->unitid, m->radius, m->pursueRadius);
        return true;
    }

    case 0x1000064u:
        ed->m_combat.m_numMovePosLimits = 0;
        ed->m_combat.m_numPlaneMovePosLimits = 0;
        return true;

    case 0x1000066u:
        ed->m_sensesControl.RemoveAllEnemies();
        return true;

    case 0x100006bu: {
        const auto* m = reinterpret_cast<const evMarkerData*>(static_cast<uintptr_t>(msg.m_data));
        ed->m_combat.AddPlaneMovePosLimit(inst, m->markerid, m->unitid);
        return true;
    }

    case 0x2000000u:
        ENEMY_HandlePanicMessage(inst, reinterpret_cast<evEnemyPanicData*>(static_cast<uintptr_t>(msg.m_data)));
        return true;

    case 0x2000002u:
        if (msg.m_data == 0) {
            ed->m_flags.FlagOff(4);
        } else {
            ed->m_flags.FlagOn(4);
        }
        return true;

    case 0x2000003u: {
        const auto* blockData = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectBlockData(ed->m_objectDataControl.m_objectData));
        if (blockData && blockData[0x10] != 0) {
            auto* attacker = *reinterpret_cast<Instance* const*>(static_cast<uintptr_t>(msg.m_data));
            ed->m_sensesControl.AddTarget(attacker, attacker->position);
            EnemyBlockSwitchData sw;
            sw.m_obBlockData = blockData;
            sw.m_attacker = attacker;
            sw.m_blockType = 4;
            ENEMY_SwitchStateBlock(inst, g_stateBlock, sw);
            return true;
        }
        if (ed->m_flags.IsFlagOn(11) && !ed->m_grounding.m_flags.IsFlagOn(5)) {
            ENEMY_HandleCollideForce(inst, reinterpret_cast<evCollideForceData*>(static_cast<uintptr_t>(msg.m_data)));
        }
        auto* dummy = static_cast<TrainingDummyData*>(ed->m_extraData.GetTrainingDummyData());
        if (dummy && dummy->m_slideTackleEventTriggerID > 0) {
            EVENT_Trigger(inst->introUniqueID, dummy->m_slideTackleEventTriggerID);
        }
        return true;
    }

    case 0x2000004u:
        ENEMY_HandleStartMelee(inst, reinterpret_cast<const evEnemyStartMeleeData*>(
            static_cast<uintptr_t>(msg.m_data)));
        return true;

    case 0x2000009u:
        if (msg.m_data != 0) {
            s_healthMeterEnemy = inst;
            const auto* objData = static_cast<const uint8_t*>(inst->data);
            const int enemyType = *reinterpret_cast<const int*>(objData + 0x08);
            if (enemyType == 3) {
                g_bossHealthMeter.SetCallback(ENEMY_GetForceMonsterHealthMeterCallback);
            } else if (enemyType == 7) {
                g_bossHealthMeter.SetCallback(ENEMY_GetForceMonsterReduxHealthMeterCallback);
            } else if (enemyType == 1) {
                g_bossHealthMeter.SetCallback(ENEMY_GetSeaSerpentHealthMeterCallback);
            } else {
                g_bossHealthMeter.SetCallback(ENEMY_GetHealthMeterCallback);
            }
        } else if (s_healthMeterEnemy == inst) {
            s_healthMeterEnemy = nullptr;
            g_bossHealthMeter.SetCallback(nullptr);
        }
        return true;

    case 0x200000au:
        if (msg.m_data == 1) {
            ed->m_flags.FlagOn(11);
        } else {
            ed->m_flags.FlagOff(11);
        }
        return true;

    case 0x200000bu:
        if (msg.m_data == 1) {
            ed->m_flags.FlagOn(12);
        } else {
            ed->m_flags.FlagOff(12);
        }
        return true;

    case 0x200000cu:
    case 0x200000du:
        ed->m_behaviorControl.HandleMessageOnCurrentPath(inst, msg);
        return true;

    case 0x200000eu: {
        if (!ENEMY_IsImmuneToAirMelee(inst)) {
            auto* attacker = *reinterpret_cast<Instance* const*>(static_cast<uintptr_t>(msg.m_data));
            AlignData align;
            ed->m_combat.SetWaitForMeleeHitData(g_enemyCurrentTime, 10.0f, attacker, align);
        }
        return true;
    }

    case 0x2000011u:
        ENEMY_SwitchStateNoData(inst, g_stateMeleeDeath);
        return true;

    case 0x2000012u:
        ENEMY_StopAnyBark(inst, msg.m_data, true);
        return true;

    case 0x2000013u:
        ed->m_patrolPath.AddPatrol(reinterpret_cast<void*>(static_cast<uintptr_t>(msg.m_data)));
        return true;

    case 0x2000014u:
        ed->m_patrolPath.m_numPatrolPos = 0;
        ed->m_patrolPath.SetPatrolPos(-1);
        ed->m_behaviorControl.HandleMessageOnCurrentPath(inst, msg);
        return true;

    case 0x2000015u:
        ed->m_patrolPath.m_type = static_cast<int>(msg.m_data);
        return true;

    case 0x2000016u:
        ed->m_patrolPath.SetPatrolPos(static_cast<int>(msg.m_data));
        ed->m_behaviorControl.HandleMessageOnCurrentPath(inst, msg);
        return true;

    case 0x2000017u:
        ed->m_objectDataControl.SetAge(inst, static_cast<int>(msg.m_data), false);
        return true;

    case 0x2000019u:
        if (msg.m_data == 0 || msg.m_data == 1) {
            ed->m_behaviorControl.HandleMessageOnCurrentPath(inst, msg);
        }
        return true;

    case 0x200001au:
        ed->m_health.m_hitPoints = 0.0f;
        ed->m_stateControl.m_flags[0].m_bits |= 1;
        ENEMY_SwitchStateNoData(inst, g_stateFallDeath);
        return true;

    case 0x200001eu:
        ENEMY_StopAnyBark(inst, msg.m_data, false);
        return true;

    case 0x200001fu:
        ed->m_combat.SetGlobalBlockAttackTime(g_enemyCurrentTime, static_cast<int>(msg.m_data));
        return true;

    case 0x201000bu:
        if (msg.m_data == 1) {
            ENEMY_HideWeapons(inst);
        } else {
            ENEMY_UnhideWeapons(inst);
        }
        return true;

    case 0x201000du: {
        const float dmg = static_cast<float>(msg.m_data);
        cdc::Vector3 zero = MakeVec3(0.0f, 0.0f, 0.0f);
        ENEMY_LoseHitPoints(inst, zero, dmg, 0);
        return true;
    }

    default:
        return true;
    }
}

// ============================================================================
// Biker / JeepDriver message handlers
// ============================================================================

// 0x004b6d50 (PDB: 0x004b88c0)
bool ENEMY_BikerHandleMessage(Instance* inst, const EnemyMessage& msg)
{
    if (msg.m_message == 0x800083u) {
        ENEMY_DefaultHandler(inst, msg);
        return true;
    }
    if (msg.m_message == 0x1000000u) {
        ENEMY_BikerHandleHitMessage(
            inst, reinterpret_cast<evMonsterHitData*>(static_cast<uintptr_t>(msg.m_data)), true);
        return true;
    }
    if (msg.m_message == 0x2010008u) {
        auto* ed = static_cast<EnemyData*>(inst->extraData);
        ed->m_leanData.m_ratio = *reinterpret_cast<const float*>(static_cast<uintptr_t>(msg.m_data));
        return true;
    }
    return true;
}

// 0x004b6db0 (PDB: 0x004b8920)
bool ENEMY_JeepDriverHandleMessage(Instance* inst, const EnemyMessage& msg)
{
    if (msg.m_message == 0x800083u) {
        ENEMY_DefaultHandler(inst, msg);
        return true;
    }
    if (msg.m_message == 0x1000000u) {
        ENEMY_JeepDriverHandleHitMessage(
            inst, reinterpret_cast<evMonsterHitData*>(static_cast<uintptr_t>(msg.m_data)), true);
        return true;
    }
    return true;
}

// ============================================================================
// Default Query Handler
// ============================================================================

// 0x004b6df0 (PDB: 0x004b8960)
unsigned int ENEMY_DefaultQuery(Instance* inst, EnemyQuery& query)
{
    const auto* objData = static_cast<const uint8_t*>(inst->data);
    const bool hasDialogue = (*reinterpret_cast<const uint32_t*>(objData + 0x14) != 0);
    auto* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed) {
        return 0;
    }

    switch (query.m_query) {
    case 0x00u: {
        unsigned int flags = 0;
        if (InDeathStates(inst)) {
            flags = 0x40000000u;
        }
        if (ed->m_health.m_hitPoints <= 0.0f) {
            flags |= 0x04000000u;
        }
        return flags;
    }

    case 0x01u:
        return 0x200u;

    case 0x0bu: {
        const auto* sidestep = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectSidestepData(ed->m_objectDataControl.m_objectData));
        if (!sidestep) {
            return 0;
        }
        const int seg = static_cast<int>(static_cast<int8_t>(sidestep[1]));
        auto* mats = reinterpret_cast<cdc::Matrix*>(inst->matrix);
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&mats[seg]));
    }

    case 0x1du: {
        int hp = static_cast<int>(ed->m_health.m_hitPoints);
        return (hp > 0) ? static_cast<unsigned int>(hp) : 0u;
    }

    case 0x53u: {
        const EnemySense* nearest = ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
        return nearest ? static_cast<unsigned int>(reinterpret_cast<uintptr_t>(nearest->m_target)) : 0u;
    }

    case 0x55u:
        return 0u;

    case 0xaau:
        return InDeathStates(inst) ? 1u : 0u;

    case 0xcau:
        return *reinterpret_cast<const unsigned int*>(objData + 0x04);

    case 0xcbu:
        return *reinterpret_cast<const unsigned int*>(objData + 0x08);

    case 0xcfu: {
        cdc::Vector3 offset = MakeVec3(0.0f, 0.0f, 200.0f);
        if (inst->matrix && inst->oldMatrix && inst->object) {
            const auto* obj = reinterpret_cast<const uint8_t*>(inst->object);
            const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(obj + 0x20);
            if (modelList) {
                const int modelIdx = static_cast<int>(static_cast<int8_t>(inst->currentBaseModel));
                const uint8_t* model = modelList[modelIdx];
                if (*reinterpret_cast<const int*>(model + 0x04) > 1) {
                    const auto* mat1Pos = reinterpret_cast<const cdc::Vector3*>(
                        reinterpret_cast<const uint8_t*>(inst->matrix) + 0x70);
                    offset = *mat1Pos - inst->position;
                }
            }
        }
        return static_cast<unsigned int>(SetVectorData(offset));
    }

    case 0xd1u: {
        auto* extra = static_cast<uint32_t*>(s_queryExtraData);
        if (!extra) {
            return 0u;
        }
        const uint32_t wantID = extra[4];
        const auto* obj = reinterpret_cast<const uint8_t*>(inst->object);
        const int numModels = *reinterpret_cast<const int16_t*>(obj + 0x18);
        const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(obj + 0x20);
        for (int m = 0; m < numModels; ++m) {
            const uint8_t* model = modelList[m];
            const int numMarkers = *reinterpret_cast<const int*>(model + 0x84);
            const auto* markers = *reinterpret_cast<const uint8_t* const*>(model + 0x88);
            for (int k = 0; k < numMarkers; ++k) {
                const uint8_t* mk = markers + k * 0x20;
                if (*reinterpret_cast<const uint32_t*>(mk + 0x1c) == wantID) {
                    const cdc::Vector3 localPos = MakeVec3(
                        *reinterpret_cast<const float*>(mk + 0x04),
                        *reinterpret_cast<const float*>(mk + 0x08),
                        *reinterpret_cast<const float*>(mk + 0x0c));
                    const uint16_t seg = *reinterpret_cast<const uint16_t*>(mk + 0x00);
                    const auto* mats = reinterpret_cast<const cdc::Matrix*>(inst->matrix);
                    const cdc::Vector3 worldPos = mats[seg] * localPos;
                    *reinterpret_cast<cdc::Vector3*>(extra) = worldPos;
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0xe5u:
    case 0xe6u:
        if ((s_gameTrackerFlags & 0x4000u) == 0) {
            (void)ed->m_flags.IsFlagOn(0);
        }
        return 0u;

    case 0xe8u:
        return (ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false) != nullptr) ? 1u : 0u;

    case 0xe9u:
        if ((s_gameTrackerFlags & 0x4000u) != 0) {
            return 1u;
        }
        return ed->m_flags.IsFlagOn(0) ? 1u : 0u;

    case 0xebu:
        if (ed->m_combat.m_lastHitTime >= ed->m_stateControl.m_stateExecuteProcess.m_lastExecuteTime &&
            ed->m_combat.m_lastHitTime <= g_enemyCurrentTime) {
            return 1u;
        }
        return 0u;

    case 0xf1u: {
        const EnemySense* nearest = ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
        if (nearest && ((nearest->m_flags.m_bits >> 6) & 1) != 0) {
            return 1u;
        }
        return 0u;
    }

    case 0x11cu:
        return *reinterpret_cast<const unsigned int*>(objData + 0x14);

    case 0x11du:
    case 0x11eu:
    case 0x11fu:
        if (!hasDialogue) {
            return 0u;
        }
        return Dialogue::theDialogueManager.Query(inst, query.m_query);

    case 0x126u:
        return 1u;

    case 0x139u:
        return (inst->scale.x <= 0.1f) ? 1u : 0u;

    case 0x13au:
    case 0x13du:
        return 0x280u;

    case 0x13bu:
        return 0xa0u;

    case 0x13cu:
        return 0x320u;

    case 0x140u: {
        const EnemySense* nearest = ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
        cdc::Vector3 targetPos;
        if (!ENEMY_GetTargetPosition(targetPos, inst, nearest, nullptr)) {
            return 0u;
        }
        return static_cast<unsigned int>(SetPositionData(targetPos.x, targetPos.y, targetPos.z));
    }

    case 0x141u:
        return (ed->m_stateControl.m_currentState[0] == &g_stateBlock) ? 1u : 0u;

    case 0x144u:
        if (ed->m_flags.IsFlagOn(9)) {
            return G2EmulationInstanceGetEventAnimPlaying(inst, 0);
        }
        if (ed->m_flags.IsFlagOn(8)) {
            return 1u;
        }
        if (ed->m_stateControl.m_currentState[0] == &g_stateHostAnim) {
            return G2EmulationInstanceGetEventAnimPlaying(inst, 0);
        }
        return 0u;

    case 0x14au: {
        const auto* hitData = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectHitData(ed->m_objectDataControl.m_objectData));
        if (!hitData) {
            return 0u;
        }
        return static_cast<unsigned int>(static_cast<int>(static_cast<int8_t>(hitData[0x282])));
    }

    case 0x14bu: {
        const auto* hitData = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectHitData(ed->m_objectDataControl.m_objectData));
        if (!hitData) {
            return 0u;
        }
        return static_cast<unsigned int>(static_cast<int>(static_cast<int8_t>(hitData[0x283])));
    }

    case 0x14cu: {
        auto* extra = static_cast<cdc::Vector3*>(s_queryExtraData);
        if (!extra) {
            return 0u;
        }
        const auto* obj = reinterpret_cast<const uint8_t*>(inst->object);
        const int numModels = *reinterpret_cast<const int16_t*>(obj + 0x18);
        const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(obj + 0x20);
        for (int m = 0; m < numModels; ++m) {
            const uint8_t* model = modelList[m];
            const int numMarkers = *reinterpret_cast<const int*>(model + 0x84);
            const auto* markers = *reinterpret_cast<const uint8_t* const*>(model + 0x88);
            for (int k = 0; k < numMarkers; ++k) {
                const uint8_t* mk = markers + k * 0x20;
                if ((mk[2] & 1u) != 0) {
                    const cdc::Vector3 localPos = MakeVec3(
                        *reinterpret_cast<const float*>(mk + 0x04),
                        *reinterpret_cast<const float*>(mk + 0x08),
                        *reinterpret_cast<const float*>(mk + 0x0c));
                    const uint16_t seg = *reinterpret_cast<const uint16_t*>(mk + 0x00);
                    const auto* mats = reinterpret_cast<const cdc::Matrix*>(inst->matrix);
                    *extra = mats[seg] * localPos;
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0x14fu: {
        auto* extra = static_cast<uint32_t*>(s_queryExtraData);
        const auto* obPanic = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectPanicData(ed->m_objectDataControl.m_objectData));
        if (!extra || !obPanic) {
            return 0u;
        }
        extra[0] = *reinterpret_cast<const uint32_t*>(obPanic + 0x7c);
        extra[1] = *reinterpret_cast<const uint32_t*>(obPanic + 0x80);
        extra[2] = *reinterpret_cast<const uint32_t*>(obPanic + 0x84);
        return 1u;
    }

    case 0x151u:
    case 0x152u:
        return ENEMY_QueryMeleeableJumpTargetableCommon(inst) ? 1u : 0u;

    default:
        return INSTANCE_DefaultQuery(inst, query.m_query);
    }
}

// ============================================================================
// EnemyMessageControl defaults
// ============================================================================

// 0x004b7580 (PDB: 0x004b90f0)
void EnemyMessageControl::UseDefaultHandler()
{
    m_handlerFunc = ENEMY_DefaultHandler;
}

// 0x004b7590 (PDB: 0x004b9100)
void EnemyMessageControl::UseDefaultQuery()
{
    m_queryFunc = ENEMY_DefaultQuery;
}

// ============================================================================
// Boss Handlers & Queries: ForceMonsterRedux, Takamoto, SeaSerpent
// ============================================================================

// 0x004b75a0 (PDB: 0x004b9110)
bool ENEMY_ForceMonsterReduxHandleMessage(Instance* inst, const EnemyMessage& msg)
{
    if (msg.m_message == 0x200007u || msg.m_message == 0x800302u || msg.m_message == 0x2000003u) {
        return false;
    }
    if (msg.m_message == 0x100000bu) {
        inst->position.z -= s_timeScale * 500.0f;
        return false;
    }
    if (msg.m_message == 0x1000000u) {
        const auto* hitData = reinterpret_cast<const evMonsterHitData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (hitData->attackType == 11) {
            auto* ed = static_cast<EnemyData*>(inst->extraData);
            auto* fmr = static_cast<ForceMonsterReduxData*>(ed->m_extraData.GetForceMonsterReduxData());
            const auto* fmrObj = static_cast<const uint8_t*>(
                EnemyObjectDataControl::GetEnemyObjectForceMonsterReduxData(ed->m_objectDataControl.m_objectData));
            if (fmr && fmrObj) {
                const int16_t maxHits = *reinterpret_cast<const int16_t*>(fmrObj + 0x2e);
                if (fmr->m_numHits < maxHits) {
                    const int hitIdx = fmr->m_numHits;
                    fmr->m_numHits = hitIdx + 1;
                    void* fx = *reinterpret_cast<void* const*>(fmrObj + hitIdx * 8 + 0x34);
                    if (fx) {
                        ENEMY_ForceMonsterReduxPlayHitFX(inst, fx, true, true);
                    }
                    if (ed->m_flags.IsFlagOn(22) || fmr->m_numHits >= maxHits) {
                        ENEMY_ForceSwitchState(inst, 0, &g_stateForceMonsterReduxHit);
                    }
                }
            }
        }
        return true;
    }
    return ENEMY_DefaultHandler(inst, msg);
}

// 0x004b7690 (PDB: 0x004b9200)
unsigned int ENEMY_ForceMonsterReduxQuery(Instance* inst, EnemyQuery& query)
{
    if (query.m_query == 0x1du) {
        return 0xa2c2au;
    }
    if (query.m_query == 0u) {
        auto* ed = static_cast<EnemyData*>(inst->extraData);
        auto* fmr = static_cast<ForceMonsterReduxData*>(ed->m_extraData.GetForceMonsterReduxData());
        const auto* fmrObj = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectForceMonsterReduxData(ed->m_objectDataControl.m_objectData));
        if (fmr && fmrObj) {
            const int16_t maxRealHits = *reinterpret_cast<const int16_t*>(fmrObj + 0x1a);
            if (fmr->m_realHits >= maxRealHits) {
                return 0x40000000u;
            }
        }
        return 0u;
    }
    return ENEMY_DefaultQuery(inst, query);
}

// 0x004b7700 (PDB: 0x004b9270)
bool ENEMY_TakamotoHandleMessage(Instance* inst, const EnemyMessage& msg)
{
    if (msg.m_message == 0x200007u) {
        return true;
    }
    if (msg.m_message == 0x1000000u) {
        const auto* hitData = reinterpret_cast<const evMonsterHitData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (hitData->attackType == 11) {
            Instance* sender = hitData->sender;
            if (!sender) {
                return true;
            }
            Instance* owner = *reinterpret_cast<Instance**>(
                reinterpret_cast<uint8_t*>(sender) + 0x1c8);
            if (owner != s_playerInstance) {
                return true;
            }
        }
        return ENEMY_DefaultHandler(inst, msg);
    }
    if (msg.m_message == 0x2000008u) {
        const auto* col = reinterpret_cast<const EnemyCollideWithPlayerMsgData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (col->m_other == s_playerInstance) {
            const float throwDir = s_playerInstance->rotation.z;
            const int cfData = SetCollideForceData(
                s_playerInstance, 60.0f, throwDir, 0.16666667f,
                -1, 0u, 0, 0, 0, 0.125f, 400.0f, 400.0f, 0.25f,
                32000.0f, -32000.0f, 32000.0f, 0, 0);
            INSTANCE_Post(s_playerInstance, 0x200007u, cfData);

            const int hitData = SetMonsterHitData(
                inst, inst, nullptr, 100.0f, 20, 0, nullptr, -1, 3, 0, -1, 0,
                nullptr, nullptr, -1, -1, static_cast<DamageCategory>(0), nullptr, false);
            INSTANCE_Post(s_playerInstance, 0x1000000u, hitData);
        }
        return true;
    }
    return ENEMY_DefaultHandler(inst, msg);
}

// 0x004b7810 (PDB: 0x004b9380)
bool ENEMY_SeaSerpentHandleMessage(Instance* inst, const EnemyMessage& msg)
{
    switch (msg.m_message) {
    case 0x200007u:
    case 0x800302u:
    case 0x1000000u:
    case 0x2000003u:
        return true;

    case 0x1000011u: {
        const auto* alarm = reinterpret_cast<const evMonsterAlarmData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (alarm->victim && alarm->type == 2) {
            auto* ed = static_cast<EnemyData*>(inst->extraData);
            auto* ss = static_cast<SeaSerpentData*>(ed->m_extraData.GetSeaSerpentData());
            ss->m_lastShotByPlayer = alarm->victim;
        }
        return true;
    }

    case 0x2000008u: {
        const auto* col = reinterpret_cast<const EnemyCollideWithPlayerMsgData*>(
            static_cast<uintptr_t>(msg.m_data));
        if (col->m_other != s_playerInstance) {
            return true;
        }
        auto* ed = static_cast<EnemyData*>(inst->extraData);
        auto* ss = static_cast<SeaSerpentData*>(ed->m_extraData.GetSeaSerpentData());
        const float dmg = g_globalInfo->gameDifficulty->EnemyDamageAdjust(ss->m_lastDamage);
        if (dmg <= 0.0f) {
            return true;
        }

        constexpr float kDegToRad = 0.01745329238474369f;
        const float throwAngle = static_cast<float>(ss->m_lastAngle) * kDegToRad;
        EnemyState* curState = ed->m_stateControl.m_currentState[0];
        if (curState == &g_stateSeaSerpentTargeted) {
            const int cfData = SetCollideForceData(
                s_playerInstance, ss->m_lastForce, inst->rotation.z, throwAngle,
                -1, 0u, 0, 0, 0, 0.125f, 400.0f, 400.0f, 0.25f,
                32000.0f, -32000.0f, 32000.0f, 0, 0);
            INSTANCE_Post(s_playerInstance, 0x200007u, cfData);
        } else if (curState == &g_stateSeaSerpentSweep) {
            const int cfData = SetCollideForceData(
                s_playerInstance, ss->m_lastForce, inst->rotation.z, throwAngle,
                -1, 0u, 0, 0, 0, 0.125f, 400.0f, 400.0f, 0.25f,
                32000.0f, -32000.0f, 32000.0f, 0, 0);
            INSTANCE_Post(s_playerInstance, 0x200007u, cfData);
        } else {
            return true;
        }

        const int hitData = SetMonsterHitData(
            inst, inst, nullptr, dmg, 20, 0, nullptr, -1, 3, 0, -1, 0,
            nullptr, nullptr, -1, -1, static_cast<DamageCategory>(0), nullptr, false);
        INSTANCE_Post(s_playerInstance, 0x1000000u, hitData);
        ss->m_lastDamage = 0.0f;
        return true;
    }

    case 0x2010001u: {
        auto* ed = static_cast<EnemyData*>(inst->extraData);
        const void* ssHurt =
            EnemyObjectDataControl::GetEnemyObjectSSHurtData(ed->m_objectDataControl.m_objectData);
        if (ssHurt) {
            auto* ss = static_cast<SeaSerpentData*>(ed->m_extraData.GetSeaSerpentData());
            ss->m_grabAndThrow = true;
            ss->m_grabAndThrowKilledPlayer = (msg.m_data == 1u);
        }
        return true;
    }

    case 0x2010002u: {
        auto* ed = static_cast<EnemyData*>(inst->extraData);
        const auto* ssHurt = static_cast<const float*>(
            EnemyObjectDataControl::GetEnemyObjectSSHurtData(ed->m_objectDataControl.m_objectData));
        if (!ssHurt) {
            return true;
        }
        auto* ss = static_cast<SeaSerpentData*>(ed->m_extraData.GetSeaSerpentData());
        if (ss->m_grabAndThrowKilledPlayer) {
            INSTANCE_Post(s_playerInstance, 0x40011u, 0);
            return true;
        }
        const float dmg = g_globalInfo->gameDifficulty->EnemyDamageAdjust(ssHurt[0]);
        const int hitData = SetMonsterHitData(
            s_playerInstance, nullptr, nullptr, dmg, 0, 0, nullptr, 0, 7, 0, 0, 0,
            nullptr, nullptr, -1, -1, static_cast<DamageCategory>(0), nullptr, false);
        INSTANCE_Post(s_playerInstance, 0x1000000u, hitData);
        return true;
    }

    default:
        return ENEMY_DefaultHandler(inst, msg);
    }
}

// 0x004b7b80 (PDB: 0x004b96f0)
unsigned int ENEMY_SeaSerpentQuery(Instance* inst, EnemyQuery& query)
{
    auto* ed = static_cast<EnemyData*>(inst->extraData);

    switch (query.m_query) {
    case 0x00u:
        return (ed->m_stateControl.m_currentState[0] == &g_stateSeaSerpentDeath) ? 0x40000000u : 0u;

    case 0x153u: {
        const auto* ssHurt = static_cast<const float*>(
            EnemyObjectDataControl::GetEnemyObjectSSHurtData(ed->m_objectDataControl.m_objectData));
        if (!ssHurt) {
            return 0u;
        }
        const float dmg = g_globalInfo->gameDifficulty->EnemyDamageAdjust(ssHurt[0]);
        const float playerHp = *reinterpret_cast<const float*>(
            static_cast<const uint8_t*>(g_playerObj) + 0x5a0);
        return (dmg >= playerHp) ? 1u : 0u;
    }

    case 0x154u: {
        auto* ss = static_cast<SeaSerpentData*>(ed->m_extraData.GetSeaSerpentData());
        return ss->m_grabAndThrowKilledPlayer ? 1u : 0u;
    }

    case 0x155u: {
        auto* ss = static_cast<SeaSerpentData*>(ed->m_extraData.GetSeaSerpentData());
        return ss->m_grabAndThrow ? 1u : 0u;
    }

    default:
        return ENEMY_DefaultQuery(inst, query);
    }
}
