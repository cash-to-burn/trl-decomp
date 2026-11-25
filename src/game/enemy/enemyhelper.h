#ifndef TRL_GAME_ENEMY_ENEMYHELPER_H
#define TRL_GAME_ENEMY_ENEMYHELPER_H

#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"

struct Instance;
struct BaseInstance;
struct EnemyState;

// ---------------------------------------------------------------------------
// Enemy helper structs & enums (verified against tr7.pdb TPI & trl.exe)
// ---------------------------------------------------------------------------

enum EnemyAttackDirection {
    EAD_LEFT  = 0,
    EAD_RIGHT = 1,
    EAD_COUNT = 2
};

struct EnemyRange {
    int16_t m_rangeFront;    // 0x00
    int16_t m_rangeBack;     // 0x02
    int16_t m_heightTop;     // 0x04
    int16_t m_heightBottom;  // 0x06
    int16_t m_arcStart;      // 0x08
    int16_t m_arcEnd;        // 0x0a
};
static_assert(sizeof(EnemyRange) == 0x0c, "EnemyRange size mismatch");

struct EnemyJeepRange {
    int16_t m_leftStart;     // 0x00
    int16_t m_leftEnd;       // 0x02
    int16_t m_leftNear;      // 0x04
    int16_t m_leftFar;       // 0x06
    int16_t m_rightStart;    // 0x08
    int16_t m_rightEnd;      // 0x0a
    int16_t m_rightNear;     // 0x0c
    int16_t m_rightFar;      // 0x0e
};
static_assert(sizeof(EnemyJeepRange) == 0x10, "EnemyJeepRange size mismatch");

struct EnemyBikerRange {
    int16_t m_rangeFront;    // 0x00
    int16_t m_rangeBack;     // 0x02
    int16_t m_rangeLeft;     // 0x04
    int16_t m_rangeRight;    // 0x06
    int16_t m_rangeTop;      // 0x08
    int16_t m_rangeBottom;   // 0x0a
    int16_t m_arcStart;      // 0x0c
    int16_t m_arcEnd;        // 0x0e
};
static_assert(sizeof(EnemyBikerRange) == 0x10, "EnemyBikerRange size mismatch");

struct EnemyObjectPanicData {
    int16_t m_panicDist;                // 0x00
    int16_t m_grenadeDist;              // 0x02
    int16_t m_diveProbeExtraDist;       // 0x04
    int16_t m_panicTime;                // 0x06
    int16_t m_diveChance;               // 0x08
    int16_t m_grenadeDiveChance;        // 0x0a
    int16_t m_grenadeRunChance;         // 0x0c
    int16_t m_grenadeThrowBackChance;   // 0x0e
    int16_t m_projectileDiveChance;     // 0x10
    int16_t m_projectileRunChance;      // 0x12
    int16_t m_projectileStepChance;     // 0x14
    int16_t m_lookChance;               // 0x16
    int16_t m_backupChance;             // 0x18
    int16_t m_grenadeRunDist;           // 0x1a
    int16_t m_grenadeRunDistVariance;   // 0x1c
    int16_t m_numGrenadeRunDirs;        // 0x1e
    const void* m_diveAnim;             // 0x20
    const void* m_leftDiveAnim;         // 0x24
    const void* m_rightDiveAnim;        // 0x28
    const void* m_lookAnim;             // 0x2c
    const void* m_backupAnim;           // 0x30
    const void* m_scoopGrenadeAnim;     // 0x34
    uint8_t m_turnAnims[0x18];          // 0x38
    const void* m_moveData;             // 0x50
    const void* m_throwBackGrenadeMoveData; // 0x54
    float m_lookTurnRate;               // 0x58
    int16_t m_lookTime;                 // 0x5c
    int16_t m_lookVariance;             // 0x5e
    int16_t m_lookPauseTime;            // 0x60
    int16_t m_pauseVariance;            // 0x62
    int16_t m_maxLookTurnAngle;         // 0x64
    int16_t m_scoopGrenadeTime;         // 0x66
    int16_t m_scoopGrenadeDist;         // 0x68
    int16_t m_scoopGrenadeHeight;       // 0x6a
    int16_t m_extraGrenadeFlightTime;   // 0x6c
    int8_t m_meleeEvadeChance;          // 0x6e
    int8_t m_meleeCounterChance;        // 0x6f
    int8_t m_meleeBlockChance;          // 0x70
    int8_t m_grappleEvadeChance;        // 0x71
    int8_t m_grappleCounterChance;      // 0x72
    int8_t m_grappleBlockChance;        // 0x73
    uint8_t m_turnThresholdAngle;       // 0x74
    int8_t m_meleeImmune;               // 0x75
    int8_t m_getupAfterDive;            // 0x76
    int8_t m_getupAfterLeftDive;        // 0x77
    int8_t m_getupAfterRightDive;       // 0x78
    int8_t m_dontEvadeWhileAttacking;   // 0x79
    uint8_t m_pad7a[2];                 // 0x7a
    float m_projectileEvadeTime;        // 0x7c
    float m_projectileEvadeRadius;      // 0x80
    float m_projectileEvadeConeSlope;   // 0x84
    const void* m_attackAfterLeftDive;  // 0x88
    const void* m_attackAfterRightDive; // 0x8c
    int m_numMeleeResponses;            // 0x90
};
static_assert(sizeof(EnemyObjectPanicData) == 0x94, "EnemyObjectPanicData size mismatch");

struct EnemyPanicSwitchData {
    const EnemyObjectPanicData* m_obPanicData; // 0x00
    float m_dir;                               // 0x04
    int m_leftRight;                           // 0x08
};
static_assert(sizeof(EnemyPanicSwitchData) == 0x0c, "EnemyPanicSwitchData size mismatch");

struct EnemySidestepSwitchData {
    const void* m_obSidestepData; // 0x00
    float m_dir;                  // 0x04
    int m_sidestepAttackType;     // 0x08
    bool m_isLeft;                // 0x0c
    bool m_attackAfter;           // 0x0d
    uint8_t m_pad0e[2];           // 0x0e
};
static_assert(sizeof(EnemySidestepSwitchData) == 0x10, "EnemySidestepSwitchData size mismatch");

struct EnemyIntroDataTag {
    int type;              // 0x00
    uint8_t data[0x48];    // 0x04 (EnemyIntroData)
};
static_assert(sizeof(EnemyIntroDataTag) == 0x4c, "EnemyIntroDataTag size mismatch");

struct alignas(16) EnemyAttackData {
    uint8_t m_timeData[0x30];             // 0x00 (EnemyTimeData base)
    cdc::Vector3 m_targetPos;             // 0x30
    InstanceHandle m_targetInst;          // 0x40
    EnemySenseHandle m_target;            // 0x48
    const void* m_obAttackData;           // 0x50
    float m_dir;                          // 0x54
    int m_type;                           // 0x58 (AttackType)
    int m_numShots;                       // 0x5c
    float m_turnRatio;                    // 0x60
    float m_turnDir;                      // 0x64
    EnemyTime m_laserEndTime;             // 0x68
    EnemyTime m_traversalFireStartTime;   // 0x70
    float m_targetStartHeight;            // 0x78
    bool m_sentDamage;                    // 0x7c
    bool m_returnToFireState;             // 0x7d
    bool m_success;                       // 0x7e
    uint8_t m_pad7f;                      // 0x7f
};
static_assert(sizeof(EnemyAttackData) == 0x80, "EnemyAttackData size mismatch");

struct EnemyBikerAttackData {
    uint8_t m_timeData[0x30];             // 0x00 (EnemyTimeData base)
    const void* m_obBikerAttackData;      // 0x30
    EnemySenseHandle m_target;            // 0x34
    int m_numShots;                       // 0x3c
    float m_turnRatio;                    // 0x40
    float m_turnDir;                      // 0x44
    EnemyTime m_traversalFireStartTime;   // 0x48
    float m_targetStartHeight;            // 0x50
    bool m_doSwitchAnim;                  // 0x54
    uint8_t m_pad55[3];                   // 0x55
};
static_assert(sizeof(EnemyBikerAttackData) == 0x58, "EnemyBikerAttackData size mismatch");

struct EnemyJeepDriverAttackData {
    uint8_t m_timeData[0x30];             // 0x00 (EnemyTimeData base)
    const void* m_obAttackData;           // 0x30
    EnemySenseHandle m_target;            // 0x34
    int m_numShots;                       // 0x3c
    float m_turnRatio;                    // 0x40
    float m_turnDir;                      // 0x44
    EnemyTime m_traversalFireStartTime;   // 0x48
    float m_targetStartHeight;            // 0x50
};
static_assert(sizeof(EnemyJeepDriverAttackData) == 0x54, "EnemyJeepDriverAttackData size mismatch");

// ---------------------------------------------------------------------------
// enemyhelper.obj public API (30 functions)
// ---------------------------------------------------------------------------

bool ENEMY_SwitchState(Instance* instance, EnemyState& state, const EnemyPanicSwitchData& data);
bool ENEMY_SwitchState(Instance* instance, EnemyState& state, const EnemySidestepSwitchData& data);

bool ENEMY_InRange(const cdc::Vector3& pos, const cdc::Vector3& dir,
                   const cdc::Vector3& right, const cdc::Vector3& targetPos,
                   const EnemyJeepRange& range);
bool ENEMY_InRange_NoArcs(const cdc::Vector3& pos, const cdc::Vector3& targetPos,
                          const EnemyRange& range);
bool ENEMY_InRange(const cdc::Vector3& pos, const cdc::Euler& rot,
                   const cdc::Vector3& targetPos, const EnemyRange& range);
bool ENEMY_InRange(const cdc::Vector3& pos, const cdc::Vector3& forward,
                   const cdc::Vector3& right, const cdc::Vector3& up,
                   const cdc::Vector3& targetPos, const EnemyBikerRange& range);

EnemyAttackDirection ENEMY_GetAttackDirection(Instance* instance, const cdc::Vector3& targetPos);
void ENEMY_KillEnemy(Instance* instance);
void ENEMY_StartPanic(float dir, Instance* instance, const Instance* source,
                      const EnemyObjectPanicData* obPanicData, float panicAngle);

bool ENEMY_IsPosInMoveLimits(Instance* instance, const cdc::Vector3& pos, const cdc::Vector3& targetPos);
bool ENEMY_IsPosInMoveLimits(Instance* instance, const cdc::Vector3& pos);
bool ENEMY_HasMeleeAttack(Instance* instance);

int GetPathSide(const cdc::Vector3* moveDir, const Instance* instance, const Instance* target);

void ENEMY_CreateJeepDriverIntroData(EnemyIntroDataTag* tag);
void ENEMY_CreateJeepGunnerIntroData(EnemyIntroDataTag* tag);
void ENEMY_CreateMeatTurretIntroData(EnemyIntroDataTag* tag);
void ENEMY_CreateBikerIntroData(EnemyIntroDataTag* tag);

void ENEMY_SetParent(Instance* instance, BaseInstance* parent, Instance* target);
bool IsValidTurnAnim(const Instance* instance, int animID);

Instance* ENEMY_BirthInstance(Instance* parent, int objectID, int markerOrSegment, int introID);

cdc::Vector3 ENEMY_GetTargetOffset(const EnemyAttackData* attackData,
                                   const cdc::Vector3& targetPos, Instance* instance);
cdc::Vector3 ENEMY_GetTargetOffset(const EnemyBikerAttackData* attackData,
                                   const cdc::Vector3& targetPos, Instance* instance);
cdc::Vector3 ENEMY_GetTargetOffset(const EnemyJeepDriverAttackData* attackData,
                                   const cdc::Vector3& targetPos, Instance* instance);

bool ENEMY_GetTargetPosition(cdc::Vector3& outPos, Instance* instance,
                             const EnemySense* sense, const EnemyAttackData* attackData);
bool ENEMY_GetTargetPosition(cdc::Vector3& outPos, Instance* instance,
                             const EnemyBikerAttackData* attackData);
bool ENEMY_GetTargetPosition(cdc::Vector3& outPos, Instance* instance,
                             const EnemyJeepDriverAttackData* attackData);

bool DirProbe(cdc::Vector3& outOffset, float angle, float dist, const Instance* instance);
bool ENEMY_GetUnobstructedMoveDir(cdc::Vector3& outDir, int& outSide,
                                  const cdc::Vector3* prefDir,
                                  const Instance* instance, const Instance* target,
                                  float angleOffset, int minDist, int distVariance, int numDirs);
bool ENEMY_RequestSidestep(Instance* instance, bool attackAfter);
void ENEMY_GetRandomOffsetVector(cdc::Vector3* outVec, const cdc::Vector3& dir, float maxAngleDeg);

#endif // TRL_GAME_ENEMY_ENEMYHELPER_H
