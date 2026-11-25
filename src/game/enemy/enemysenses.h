#ifndef TRL_GAME_ENEMY_ENEMYSENSES_H
#define TRL_GAME_ENEMY_ENEMYSENSES_H

#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"

struct Instance;

// PDB TI: EnemySenseFlag / size: 0x04
enum EnemySenseFlag {
    SENSE_FLAG_WASDETECTED             = 0,
    SENSE_FLAG_WASDETECTED_CURIOUS     = 1,
    SENSE_FLAG_ENEMY                   = 2,
    SENSE_FLAG_ALLY                    = 3,
    SENSE_FLAG_DETECTED                = 4,
    SENSE_FLAG_DETECTED_CURIOUS        = 5,
    SENSE_FLAG_SEEN                    = 6,
    SENSE_FLAG_SEEN_CURIOUS            = 7,
    SENSE_FLAG_ISLOST                  = 8,
    SENSE_FLAG_WASLOST                 = 9,
    SENSE_FLAG_BEHINDSHOOTHROUGH       = 10,
    SENSE_FLAG_BLOCKEDBYNONENEMY       = 11,
    SENSE_FLAG_LEFTFIRINGLINECLEAR     = 12,
    SENSE_FLAG_CENTERFIRINGLINECLEAR   = 13,
    SENSE_FLAG_RIGHTFIRINGLINECLEAR    = 14,
    SENSE_FLAG_WASSEEN                 = 15,
    SENSE_FLAG_WIDELEFTFIRINGLINECLEAR = 16,
    SENSE_FLAG_WIDERIGHTFIRINGLINECLEAR= 17,
    SENSE_FLAG_DOFIRINGLINECLEAR       = 18,
    NUM_ENEMY_SENSE_FLAG               = 19
};

// PDB TI: EnemyObjectJointData / size: 0x0e (14 bytes)
struct EnemyObjectJointData {
    int8_t m_sensesJoint;         // 0x00
    int8_t m_lookatJoint;         // 0x01
    int8_t m_aimJoint;            // 0x02
    int8_t m_weaponShoulderJoint; // 0x03
    int8_t m_weaponElbowJoint;    // 0x04
    int8_t m_weaponWristJoint;    // 0x05
    int16_t m_aimArmFrameCount;   // 0x06
    int16_t m_lookAtFrameCount;   // 0x08
    int16_t m_lookAtStartRange;   // 0x0a
    int16_t m_lookAtEndRange;     // 0x0c
};
static_assert(sizeof(EnemyObjectJointData) == 0x0e, "EnemyObjectJointData size mismatch");

// PDB TI: EnemyObjectSensesData / size: 0x24 (36 bytes)
struct EnemyObjectSensesData {
    int16_t m_sightRadius;           // 0x00
    int16_t m_sightArc;              // 0x02
    int16_t m_sightElevation;        // 0x04
    int16_t m_closeSightRadius;      // 0x06
    int16_t m_closeSightArc;         // 0x08
    int16_t m_closeSightElevation;   // 0x0a
    int16_t m_curiousSightRadius;    // 0x0c
    int16_t m_curiousSightArc;       // 0x0e
    int16_t m_curiousSightElevation; // 0x10
    int16_t m_soundRadius;           // 0x12
    int16_t m_soundArc;              // 0x14
    int16_t m_soundElevation;        // 0x16
    int16_t m_scentRadius;           // 0x18
    int16_t m_quietAlarmRadius;      // 0x1a
    int16_t m_loudAlarmRadius;       // 0x1c
    int16_t m_playerFireAlarmRadius; // 0x1e
    int16_t m_uncertainOffset;       // 0x20
    int8_t m_alwaysSees;             // 0x22
    uint8_t m_pad23;                 // 0x23
};
static_assert(sizeof(EnemyObjectSensesData) == 0x24, "EnemyObjectSensesData size mismatch");

// Free functions from enemysenses.obj
bool OBJ_IsBreakable(Instance* instance);                                                // 0x004bf530
bool ENEMY_CloserThanReplace(const cdc::Vector3& a, const cdc::Vector3& b, float& best); // 0x004bf7d0

#endif // TRL_GAME_ENEMY_ENEMYSENSES_H
