#pragma once

#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemyhelper.h"
#include "game/state.h"

struct Instance;
struct Contact;

// PDB TI: EnemyQuery / size: 0x04 (4 bytes)
struct EnemyQuery {
    uint32_t m_query;   // 0x00

    explicit EnemyQuery(uint32_t q = 0) : m_query(q) {}
};
static_assert(sizeof(EnemyQuery) == 0x04, "EnemyQuery size mismatch");

// PDB TI: EnemyMessage / size: 0x08 (8 bytes)
struct EnemyMessage {
    uint32_t m_message; // 0x00
    uint32_t m_data;    // 0x04

    EnemyMessage(uint32_t msg = 0, uint32_t data = 0) : m_message(msg), m_data(data) {}
};
static_assert(sizeof(EnemyMessage) == 0x08, "EnemyMessage size mismatch");

// PDB TI: evEnemyStartMeleeData / size: 0x40 (64 bytes)
struct alignas(16) evEnemyStartMeleeData {
    AlignData align;    // 0x00
    uint8_t meleeID;    // 0x30
    uint8_t pad31[3];   // 0x31
    Instance* attacker; // 0x34
    uint8_t pad38[8];   // 0x38
};
static_assert(sizeof(evEnemyStartMeleeData) == 0x40, "evEnemyStartMeleeData size mismatch");

// PDB TI: EnemyHitSwitchData / size: 0x40 (64 bytes)
struct alignas(16) EnemyHitSwitchData {
    const void* m_obHitData;        // 0x00
    uint8_t m_pad04[12];            // 0x04
    cdc::Vector3 m_vecToAttacker;   // 0x10
    int m_kbdist;                   // 0x20
    int m_kbtime;                   // 0x24
    float m_hp;                     // 0x28
    int m_damageType;               // 0x2c
    int m_uniqueAnimIndex;          // 0x30
    uint8_t m_pad34[12];            // 0x34

    // 0x004b32b0 (PDB: 0x004b4e20)
    EnemyHitSwitchData(const cdc::Vector3& vecToAttacker, int kbdist, int kbtime, float hp,
                       int damageType, int uniqueAnimIndex, const void* obHitData);
};
static_assert(sizeof(EnemyHitSwitchData) == 0x40, "EnemyHitSwitchData size mismatch");

// PDB TI: EnemyHostAnimationSwitchData / size: 0x1c (28 bytes)
struct EnemyHostAnimationSwitchData {
    Instance* m_host;   // 0x00
    int m_newAnim;      // 0x04
    int m_newFrame;     // 0x08
    int m_frames;       // 0x0c
    int m_mode;         // 0x10
    bool m_interrupt;   // 0x14
    uint8_t m_pad15[3]; // 0x15
    int m_time;         // 0x18

    // 0x004b3270 (PDB: 0x004b4de0)
    EnemyHostAnimationSwitchData(Instance* host, int newAnim, int newFrame, int frames, int mode);
};
static_assert(sizeof(EnemyHostAnimationSwitchData) == 0x1c, "EnemyHostAnimationSwitchData size mismatch");

// PDB TI: EnemyBlockSwitchData / size: 0x0c (12 bytes)
struct EnemyBlockSwitchData {
    const void* m_obBlockData;  // 0x00
    Instance* m_attacker;       // 0x04
    int m_blockType;            // 0x08
};
static_assert(sizeof(EnemyBlockSwitchData) == 0x0c, "EnemyBlockSwitchData size mismatch");

// ============================================================================
// Enemy Message & Query API (Original: game/enemy/enemymessage.cpp)
// ============================================================================

// 0x004b3300 (PDB: 0x004b4e70)
bool ENEMY_SwitchState(Instance* inst, EnemyState& state, const EnemyHitSwitchData& data);

// 0x004b3360 (PDB: 0x004b4ed0)
void ENEMY_Hide(Instance* inst);
// 0x004b33c0 (PDB: 0x004b4f30)
void ENEMY_Unhide(Instance* inst);
// 0x004b3470 (PDB: 0x004b4fe0)
void ENEMY_ResetCritialTimers(Instance* inst);
// 0x004b34a0 (PDB: 0x004b5010)
void ENEMY_HideWeapons(Instance* inst);
// 0x004b34d0 (PDB: 0x004b5040)
void ENEMY_UnhideWeapons(Instance* inst);

// 0x004b3500 (PDB: 0x004b5070)
bool ENEMY_HandleAlarmMessage(Instance* inst, evMonsterAlarmData* alarm);
// 0x004b35e0 (PDB: 0x004b5150)
void ENEMY_HitBark(Instance* inst, int damageType);
// 0x004b3670 (PDB: 0x004b51e0)
void ENEMY_HitEventTrigger(const Instance* inst, const evMonsterHitData* hitData);
// 0x004b36f0 (PDB: 0x004b5260)
bool ENEMY_PlayHitReactAnim(const evMonsterHitData* hitData, const void* obHitData, float damage);
// 0x004b3770 (PDB: 0x004b52e0)
void ENEMY_HandlePanicMessage(Instance* inst, evEnemyPanicData* panicData);
// 0x004b3820 (PDB: 0x004b5390)
void ENEMY_GrenadeDiveBark(Instance* inst);
// 0x004b3860 (PDB: 0x004b53d0)
void ENEMY_StartPanicMove(Instance* inst, Instance* threat, const cdc::Vector3* dir,
                          const EnemyObjectPanicData* panicData, float angleOffset, bool flag);
// 0x004b3980 (PDB: 0x004b54f0)
void ENEMY_StartThrowBackGrenade(Instance* inst, Instance* grenade, Instance* thrower);
// 0x004b3a20 (PDB: 0x004b5590)
void ENEMY_HandleCollideForce(Instance* inst, evCollideForceData* forceData);
// 0x004b3af0 (PDB: 0x004b5660)
void ENEMY_GetMeleeResponseChances(int8_t& outDodge, int8_t& outCounter, int8_t& outBlock,
                                   Instance* inst, uint8_t meleeID);
// 0x004b3ba0 (PDB: 0x004b5710)
void ENEMY_SetMeleeCounterAttack(Instance* inst, Instance* attacker, uint8_t meleeID);
// 0x004b3ca0 (PDB: 0x004b5810)
bool ENEMY_IsImmuneToMelee(Instance* inst, int meleeID);
// 0x004b3d00 (PDB: 0x004b5870)
bool ENEMY_IsImmuneToAirMelee(Instance* inst);
// 0x004b3d30 (PDB: 0x004b58a0)
bool ENEMY_Contact2Damage(Instance* inst, Contact* contacts, int numContacts, bool isGeomA);

// Health meter callbacks
// 0x004b3e30 (PDB: 0x004b59a0)
void ENEMY_GetHealthMeterCallback(float* outHealth, float* outMaxHealth);
// 0x004b3e80 (PDB: 0x004b59f0)
void ENEMY_GetForceMonsterHealthMeterCallback(float* outHealth, float* outMaxHealth);
// 0x004b3ed0 (PDB: 0x004b5a40)
void ENEMY_GetSeaSerpentHealthMeterCallback(float* outHealth, float* outMaxHealth);
// 0x004b5d00 (PDB: 0x004b7870)
void ENEMY_GetForceMonsterReduxHealthMeterCallback(float* outHealth, float* outMaxHealth);

// 0x004b3f10 (PDB: 0x004b5a80)
bool ENEMY_QueryMeleeableJumpTargetableCommon(const Instance* inst);
// 0x004b3f90 (PDB: 0x004b5b00)
unsigned int ENEMY_HandleQuery(Instance* inst, EnemyQuery& query);

// 0x004b4240 (PDB: 0x004b5db0)
void ENEMY_AddSenseTarget(Instance* inst, Instance* target);
// 0x004b43b0 (PDB: 0x004b5f20)
void ENEMY_HandleGrappledMessage(Instance* inst, Instance* grappler, Instance* weapon);
// 0x004b4480 (PDB: 0x004b5ff0)
bool ENEMY_CanDive(float angle, float dist, const cdc::Vector3& pos);
// 0x004b45c0 (PDB: 0x004b6130)
bool ENEMY_RequestPanicDive(float angle, Instance* inst, const Instance* threat,
                            const EnemyObjectPanicData* panicData, float spreadDeg);
// 0x004b4810 (PDB: 0x004b6380)
void ENEMY_HandleGrenadeMessage(Instance* inst, Instance* grenade, Instance* thrower);
// 0x004b4930 (PDB: 0x004b64a0)
void ENEMY_HandleProjectileMessage(Instance* inst, Instance* proj, Instance* shooter, unsigned int flags);
// 0x004b4bd0 (PDB: 0x004b6740)
bool ENEMY_Contact2Death(Instance* inst, Contact* contacts, int numContacts, bool isGeomA);
// 0x004b4dd0 (PDB: 0x004b6940)
bool ENEMY_BlockMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b4e30 (PDB: 0x004b69a0)
void ENEMY_HandleMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b4ee0 (PDB: 0x004b6a50)
bool ENEMY_IsShieldedFromDamage(Instance* inst, const cdc::Vector3& attackPos, const cdc::Vector3& hitPos);
// 0x004b50e0 (PDB: 0x004b6c50)
void ENEMY_ReduceDamage(float& damage, Instance* inst, const evMonsterHitData* hitData);
// 0x004b51b0 (PDB: 0x004b6d20)
void ENEMY_HitDamage(float& damage, Instance* inst, const cdc::Vector3& vecToAttacker,
                     const evMonsterHitData* hitData);
// 0x004b5230 (PDB: 0x004b6da0)
void ENEMY_HandleHitMessage(Instance* inst, const evMonsterHitData* hitData, bool allowHitReact);
// 0x004b5570 (PDB: 0x004b70e0)
void ENEMY_BikerHandleHitMessage(Instance* inst, evMonsterHitData* hitData, bool allowHitReact);
// 0x004b5810 (PDB: 0x004b7380)
void ENEMY_JeepDriverHandleHitMessage(Instance* inst, evMonsterHitData* hitData, bool allowHitReact);
// 0x004b5af0 (PDB: 0x004b7660)
void ENEMY_HandleStartMelee(Instance* inst, const evEnemyStartMeleeData* meleeData);

// Default & boss message/query handlers
// 0x004b5e60 (PDB: 0x004b79d0)
bool ENEMY_DefaultHandler(Instance* inst, const EnemyMessage& msg);
// 0x004b6d50 (PDB: 0x004b88c0)
bool ENEMY_BikerHandleMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b6db0 (PDB: 0x004b8920)
bool ENEMY_JeepDriverHandleMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b6df0 (PDB: 0x004b8960)
unsigned int ENEMY_DefaultQuery(Instance* inst, EnemyQuery& query);
// 0x004b75a0 (PDB: 0x004b9110)
bool ENEMY_ForceMonsterReduxHandleMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b7690 (PDB: 0x004b9200)
unsigned int ENEMY_ForceMonsterReduxQuery(Instance* inst, EnemyQuery& query);
// 0x004b7700 (PDB: 0x004b9270)
bool ENEMY_TakamotoHandleMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b7810 (PDB: 0x004b9380)
bool ENEMY_SeaSerpentHandleMessage(Instance* inst, const EnemyMessage& msg);
// 0x004b7b80 (PDB: 0x004b96f0)
unsigned int ENEMY_SeaSerpentQuery(Instance* inst, EnemyQuery& query);
