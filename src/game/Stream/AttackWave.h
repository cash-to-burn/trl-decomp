#pragma once

#include <cstddef>
#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"

struct Instance;
struct Level;
struct Signal;
struct StreamUnit;
struct IntroData;

// PDB TI: 0x71d0 / size: 0x30 (48 bytes)
struct PMarkerData {
    float lx;               // 0x000
    float ly;               // 0x004
    float lz;               // 0x008
    float lrotx;            // 0x00c
    float lroty;            // 0x010
    float lrotz;            // 0x014
    int16_t mx;             // 0x018
    int16_t my;             // 0x01a
    int16_t mz;             // 0x01c
    int16_t px;             // 0x01e
    int16_t py;             // 0x020
    int16_t pz;             // 0x022
    uint16_t flags;         // 0x024 (0x2000 enemy died, 0x4000 check LOS, 0x8000 check visible)
    int16_t minDist;        // 0x026
    int16_t maxDist;        // 0x028
    int16_t maxCombatDist;  // 0x02a
    int16_t pauseTime;      // 0x02c
    uint16_t pad;           // 0x02e
};
static_assert(sizeof(PMarkerData) == 0x30, "PMarkerData size mismatch");

// PDB TI: 0x71d8 / size: 0x24 (36 bytes)
struct VMarkerData {
    float lx;                   // 0x000
    float ly;                   // 0x004
    float lz;                   // 0x008
    int16_t cpflags;            // 0x00c
    uint16_t pad0e;             // 0x00e
    int islandID;               // 0x010
    uint32_t coverflags;        // 0x014
    uint32_t introcoverflags;   // 0x018
    uint32_t los;               // 0x01c
    uint16_t flags;             // 0x020
    uint16_t pad;               // 0x022
};
static_assert(sizeof(VMarkerData) == 0x24, "VMarkerData size mismatch");

// PDB TI: 0x5d53 / size: 0x8 (variable tail)
struct SpecialMarkerList {
    int numMarkers;             // 0x000
    uint32_t data;              // 0x004 (ids[padded], then markers or bitset+markers)

    uint16_t* IDs()
    {
        return reinterpret_cast<uint16_t*>(&data);
    }

    PMarkerData* PMarkers()
    {
        const int padded = (numMarkers + 1) & ~1;
        return reinterpret_cast<PMarkerData*>(
            reinterpret_cast<uint8_t*>(this) + 4 + padded * 2);
    }

    VMarkerData* VMarkers()
    {
        const int padded = (numMarkers + 1) & ~1;
        const int bitsetWords = (numMarkers + 31) >> 5;
        return reinterpret_cast<VMarkerData*>(
            reinterpret_cast<uint8_t*>(this) + 4 + padded * 2 + bitsetWords * 4);
    }
};
static_assert(sizeof(SpecialMarkerList) == 0x08, "SpecialMarkerList size mismatch");

// PDB TI: 0x71da / size: 0x10 (16 bytes)
struct AttackWaveAttacker {
    int16_t objectID;           // 0x000
    uint16_t pauseTime;         // 0x002
    IntroData* intro;           // 0x004
    uint16_t firstPauseTime;    // 0x008
    int8_t spawnType;           // 0x00a
    uint8_t numMarkers;         // 0x00b
    uint16_t markers[2];        // 0x00c (variable length >= numMarkers)
};
static_assert(sizeof(AttackWaveAttacker) == 0x10, "AttackWaveAttacker size mismatch");

// PDB TI: 0x71d6 / size: 0x24 (36 bytes) + variable tail at +0x20
struct AttackWave {
    uint8_t flags;                  // 0x000
    uint8_t numAttackerSpawns;      // 0x001
    uint8_t numAttackersPerWave;    // 0x002
    uint8_t ignoreTimeForFirst;     // 0x003
    uint8_t probability;            // 0x004
    uint8_t triggerRemaining;       // 0x005
    uint8_t numLinkedAttackWaves;   // 0x006
    uint8_t numAttackers;           // 0x007
    uint8_t numAttackWaveVars;      // 0x008
    uint8_t numBlockingAttackWaves; // 0x009
    uint8_t numFinishedAttackWaves; // 0x00a
    uint8_t musicRank;              // 0x00b
    uint16_t radiusCheckMarker;     // 0x00c
    int16_t radiusCheckTime;        // 0x00e
    int16_t radiusCheckRadius;      // 0x010
    uint16_t pad;                   // 0x012
    Signal* enableSignal;           // 0x014
    Signal* disableSignal;          // 0x018
    Signal* killSignal;             // 0x01c
    uint32_t data;                  // 0x020

    AttackWaveAttacker** Attackers()
    {
        return reinterpret_cast<AttackWaveAttacker**>(&data) + numLinkedAttackWaves;
    }

    int16_t* AttackWaveVars()
    {
        const uint32_t words =
            static_cast<uint32_t>(numLinkedAttackWaves) +
            static_cast<uint32_t>(numAttackers) +
            static_cast<uint32_t>(numBlockingAttackWaves) +
            static_cast<uint32_t>(numFinishedAttackWaves);
        return reinterpret_cast<int16_t*>(reinterpret_cast<uint32_t*>(&data) + words);
    }
};
static_assert(sizeof(AttackWave) == 0x24, "AttackWave size mismatch");

// PDB TI: 0x6d54 / size: 0x14 (20 bytes)
struct AttackWaveRuntimeMovePosLimit {
    float x;            // 0x000
    float y;            // 0x004
    float z;            // 0x008
    float rad;          // 0x00c
    float pursueRad;    // 0x010
};
static_assert(sizeof(AttackWaveRuntimeMovePosLimit) == 0x14, "AttackWaveRuntimeMovePosLimit size mismatch");

// PDB TI: 0x6dcb / size: 0x18 (24 bytes)
struct AttackWaveRuntimePlaneMovePosLimit {
    float px;           // 0x000
    float py;           // 0x004
    float pz;           // 0x008
    float nx;           // 0x00c
    float ny;           // 0x010
    float nz;           // 0x014
};
static_assert(sizeof(AttackWaveRuntimePlaneMovePosLimit) == 0x18, "AttackWaveRuntimePlaneMovePosLimit size mismatch");

// PDB TI: 0x6d58 / size: 0x18 (24 bytes)
struct AttackWaveRuntimeRunAndGunPos {
    float x;                // 0x000
    float y;                // 0x004
    float z;                // 0x008
    int16_t priority;       // 0x00c
    int16_t waittime;       // 0x00e
    int16_t failAction;     // 0x010
    uint16_t pad12;         // 0x012
    const char* markerName; // 0x014
};
static_assert(sizeof(AttackWaveRuntimeRunAndGunPos) == 0x18, "AttackWaveRuntimeRunAndGunPos size mismatch");

// PDB TI: 0x6d5a / size: 0x20 (32 bytes)
struct AttackWaveRuntimePatrolPos {
    float x;            // 0x000
    float y;            // 0x004
    float z;            // 0x008
    float lookx;        // 0x00c
    float looky;        // 0x010
    float lookz;        // 0x014
    int16_t waittime;   // 0x018
    int16_t anim;       // 0x01a
    int16_t mode;       // 0x01c
    int16_t look;       // 0x01e
};
static_assert(sizeof(AttackWaveRuntimePatrolPos) == 0x20, "AttackWaveRuntimePatrolPos size mismatch");

// PDB TI: 0x6dda / size: 0x230 (560 bytes)
struct AttackWaveRuntimeMovePosLimits {
    int numLimits;                                      // 0x000
    AttackWaveRuntimeMovePosLimit limit[6];             // 0x004 (120 bytes)
    int numPlaneLimits;                                 // 0x07c
    AttackWaveRuntimePlaneMovePosLimit planeLimit[1];   // 0x080 (24 bytes)
    int numRunAndGunPos;                                // 0x098
    AttackWaveRuntimeRunAndGunPos runAndGunPos[6];      // 0x09c (144 bytes)
    int16_t numPatrolPos;                               // 0x12c
    int16_t patrolType;                                 // 0x12e
    AttackWaveRuntimePatrolPos patrolPos[8];            // 0x130 (256 bytes)
};
static_assert(sizeof(AttackWaveRuntimeMovePosLimits) == 0x230, "AttackWaveRuntimeMovePosLimits size mismatch");

// PDB TI: 0x6de0 / size: 0x34 (52 bytes)
struct AttackWaveMessages {
    struct awmessage {
        int message;    // 0x00
        int data;       // 0x04
    };
    int numMessages;        // 0x00
    awmessage message[6];   // 0x04
};
static_assert(sizeof(AttackWaveMessages) == 0x34, "AttackWaveMessages size mismatch");

// 12-byte active/pending attacker slot stored after linked/blocked/finished arrays in AttackWaveRuntime::data
struct AttackWaveAttackerSlot {
    int instanceID;     // 0x00 (-1 = empty, < -1 = pending index|0x80000000, >= 0 = active instanceID)
    float spawnTimer;   // 0x04
    int inRadius;       // 0x08
};
static_assert(sizeof(AttackWaveAttackerSlot) == 0x0c, "AttackWaveAttackerSlot size mismatch");

// PDB TI: 0x6ea5 / size: 0x290 (656 bytes) + variable tail at +0x28c
struct AttackWaveRuntime {
    float radiusCheckTimer;                         // 0x000
    uint8_t flags;                                  // 0x004 (0x80 = off, 0x40/0x20 = auto-reset, 0x10 = alert player)
    uint8_t rtFlags;                                // 0x005 (0x08 = deadDoneLastFrame, 0x10 = pendingBlock, 0x20 = blockedByWave, 0x40 = blockedByVar, 0xe0 = blocked mask)
    uint8_t probability;                            // 0x006
    uint8_t numAttackerSpawns;                      // 0x007 (0xFF = infinite)
    uint8_t numSpawnsThisLoad;                      // 0x008
    uint8_t currentAttacker;                        // 0x009
    uint8_t triggerRemaining;                       // 0x00a
    uint8_t numAttackersPerWave;                    // 0x00b
    uint8_t numLinkedAttackWaves;                   // 0x00c
    uint8_t numBlockedAttackWaves;                  // 0x00d
    uint8_t numFinishedAttackWaves;                 // 0x00e
    uint8_t numAttackers;                           // 0x00f
    uint8_t musicRank;                              // 0x010
    int8_t pad;                                     // 0x011
    uint16_t radiusCheckMarker;                     // 0x012
    int16_t radiusCheckRadius;                      // 0x014
    uint16_t pad16;                                 // 0x016
    AttackWaveRuntime* nextEnableAttackWave;        // 0x018
    AttackWaveRuntime* nextDisableAttackWave;       // 0x01c
    AttackWaveRuntime* nextKillAttackWave;          // 0x020
    AttackWaveRuntimeMovePosLimits movePosLimits;   // 0x024
    AttackWaveMessages messages;                    // 0x254
    int endMarker;                                  // 0x288
    void* data;                                     // 0x28c

    AttackWaveRuntime** LinkedWaves()
    {
        return reinterpret_cast<AttackWaveRuntime**>(&data);
    }

    AttackWaveRuntime** BlockedWaves()
    {
        return reinterpret_cast<AttackWaveRuntime**>(&data) + numLinkedAttackWaves;
    }

    AttackWaveRuntime** FinishedWaves()
    {
        return reinterpret_cast<AttackWaveRuntime**>(&data)
            + numLinkedAttackWaves + numBlockedAttackWaves;
    }

    AttackWaveAttackerSlot* Slots()
    {
        return reinterpret_cast<AttackWaveAttackerSlot*>(
            reinterpret_cast<AttackWaveRuntime**>(&data)
            + numLinkedAttackWaves + numBlockedAttackWaves + numFinishedAttackWaves);
    }
};
static_assert(offsetof(AttackWaveRuntime, nextEnableAttackWave) == 0x018, "AttackWaveRuntime::nextEnableAttackWave offset mismatch");
static_assert(offsetof(AttackWaveRuntime, nextDisableAttackWave) == 0x01c, "AttackWaveRuntime::nextDisableAttackWave offset mismatch");
static_assert(offsetof(AttackWaveRuntime, nextKillAttackWave) == 0x020, "AttackWaveRuntime::nextKillAttackWave offset mismatch");
static_assert(offsetof(AttackWaveRuntime, movePosLimits) == 0x024, "AttackWaveRuntime::movePosLimits offset mismatch");
static_assert(offsetof(AttackWaveRuntime, messages) == 0x254, "AttackWaveRuntime::messages offset mismatch");
static_assert(offsetof(AttackWaveRuntime, endMarker) == 0x288, "AttackWaveRuntime::endMarker offset mismatch");
static_assert(sizeof(AttackWaveRuntime) == 0x290, "AttackWaveRuntime size mismatch");

// PDB TI: 0x5d4d / size: 0x8
struct AttackWaveList {
    int numAttackWaves;     // 0x000
    uint32_t data;          // 0x004 (uint16_t ids[padded], AttackWaveRuntime* rt[N], AttackWave* waves[N])

    uint16_t* IDs()
    {
        return reinterpret_cast<uint16_t*>(&data);
    }

    AttackWaveRuntime** Runtimes()
    {
        const int padded = (numAttackWaves + 1) & ~1;
        return reinterpret_cast<AttackWaveRuntime**>(
            reinterpret_cast<uint8_t*>(this) + 4 + padded * 2);
    }

    AttackWave** Waves()
    {
        return reinterpret_cast<AttackWave**>(Runtimes() + numAttackWaves);
    }
};
static_assert(sizeof(AttackWaveList) == 0x08, "AttackWaveList size mismatch");

// PDB TI: 0x5d7b / size: 0x8
struct AttackWaveGroupList {
    int numAttackWaveGroups;    // 0x000
    uint32_t data;              // 0x004
};
static_assert(sizeof(AttackWaveGroupList) == 0x08, "AttackWaveGroupList size mismatch");

// PDB TI: 0x71c9 / size: 0x30 (48 bytes)
struct AttackWavePatrolPosData {
    cdc::Vector3 pos;       // 0x000
    cdc::Vector3 lookPos;   // 0x010
    bool shouldLook;        // 0x020
    uint8_t pad21[3];       // 0x021
    int waittime;           // 0x024
    int anim;               // 0x028
    int mode;               // 0x02c
};
static_assert(sizeof(AttackWavePatrolPosData) == 0x30, "AttackWavePatrolPosData size mismatch");

// Parameter structs passed via script/event data pointer
struct AttackWaveMovePosLimitParam {
    int markerID;           // 0x00
    int unitID;             // 0x04
    int rad;                // 0x08
    int pursueRad;          // 0x0c
};

struct AttackWavePlaneMovePosLimitParam {
    int markerID;           // 0x00
    int unitID;             // 0x04
};

struct AttackWaveRunAndGunPosParam {
    int markerID;           // 0x00
    int unitID;             // 0x04
    int16_t failAction;     // 0x08
    int16_t pad0a;          // 0x0a
    int16_t priority;       // 0x0c
    int16_t pad0e;          // 0x0e
    int16_t waittime;       // 0x10
};

struct AttackWavePatrolPosParam {
    int markerID;           // 0x00
    int unitID;             // 0x04
    int lookMarkerID;       // 0x08
    int lookUnitID;         // 0x0c
    int16_t waittime;       // 0x10
    int16_t pad12;          // 0x12
    int16_t anim;           // 0x14
    int16_t pad16;          // 0x16
    int16_t mode;           // 0x18
};

// Public AttackWave API (Original: game/Stream/AttackWave.cpp)
void STREAM_InitAttackWaves(StreamUnit* unit);                                                                                      // 0x005cfb60 (PDB: 0x005d2620)
AttackWaveRuntime* STREAM_RemoveFromAttackWaveCommon(Instance* instance, unsigned int waveIdx);                                     // 0x005cfbf0 (PDB: 0x005d26b0)
AttackWaveRuntime* STREAM_RemoveFromAttackWave(Instance* instance, unsigned int waveIdx);                                           // 0x005cfc80 (PDB: 0x005d2740)
AttackWaveRuntime* STREAM_FindAttackWaveRuntime(Level* level, unsigned int waveID);                                                 // 0x005cfc90 (PDB: 0x005d2750)
int STREAM_AttackWaveNumActiveAttackers(AttackWaveRuntime* rt);                                                                     // 0x005cfce0 (PDB: 0x005d27a0)
int STREAM_AttackWaveNumFilledSlots(AttackWaveRuntime* rt);                                                                         // 0x005cfd20 (PDB: 0x005d27e0)
void STREAM_FinishAttackWave(AttackWaveRuntime* rt);                                                                                // 0x005cfd60 (PDB: 0x005d2820)
void STREAM_ResetAttackWave(AttackWave* wave, AttackWaveRuntime* rt);                                                               // 0x005cfe60 (PDB: 0x005d2920)
void STREAM_ResetAttackWave(Level* level, unsigned int waveID);                                                                     // 0x005cfec0 (PDB: 0x005d2980)
void STREAM_SetAttackWaveDone(Level* level, unsigned int waveID);                                                                   // 0x005cff40 (PDB: 0x005d2a00)
int STREAM_AttackWaveBornDone(Level* level, unsigned int waveID);                                                                   // 0x005cffb0 (PDB: 0x005d2a70)
int STREAM_AttackWaveDeadDone(Level* level, unsigned int waveID);                                                                   // 0x005cfff0 (PDB: 0x005d2ab0)
void STREAM_TurnOnAttackWave(Level* level, unsigned int waveID);                                                                    // 0x005d0040 (PDB: 0x005d2b00)
void STREAM_TurnOffAttackWave(Level* level, unsigned int waveID);                                                                   // 0x005d0090 (PDB: 0x005d2b50)
void STREAM_SignalTurnOnAttackWave(AttackWaveRuntime* rt);                                                                          // 0x005d00d0 (PDB: 0x005d2b90)
void STREAM_SignalTurnOffAttackWave(AttackWaveRuntime* rt);                                                                         // 0x005d00f0 (PDB: 0x005d2bb0)
int STREAM_IsAttackWaveOn(Level* level, unsigned int waveID);                                                                       // 0x005d0100 (PDB: 0x005d2bc0)
int STREAM_AttackWaveNumBorn(Level* level, unsigned int waveID);                                                                    // 0x005d0150 (PDB: 0x005d2c10)
int STREAM_AttackWaveNumDead(Level* level, unsigned int waveID);                                                                    // 0x005d01d0 (PDB: 0x005d2c90)
void STREAM_SendMessageToAttackWaveInstances(AttackWaveRuntime* rt, int message, int data, int persist);                            // 0x005d0270 (PDB: 0x005d2d30)
void STREAM_SendMessageToAttackWaveInstances(Level* level, unsigned int waveID, int message, int data, int persist);                // 0x005d0330 (PDB: 0x005d2df0)
void STREAM_ClearMessagesToAttackWaveInstances(Level* level, unsigned int waveID);                                                  // 0x005d0360 (PDB: 0x005d2e20)
int STREAM_DoesAnyAttackWaveAttackerQueryReturnNonZero(AttackWaveRuntime* rt, unsigned int query);                                  // 0x005d0390 (PDB: 0x005d2e50)
int STREAM_DoesAnyAttackWaveAttackerQueryReturnNonZero(Level* level, unsigned int waveID, unsigned int query);                      // 0x005d0400 (PDB: 0x005d2ec0)
void STREAM_ApplyMessagesToAttackWaveInstance(AttackWaveRuntime* rt, Instance* instance);                                           // 0x005d0430 (PDB: 0x005d2ef0)
void STREAM_SetAttackWaveVar(int val);                                                                                              // 0x005d0480 (PDB: 0x005d2f40)
int STREAM_GetAttackWaveVar();                                                                                                      // 0x005d04c0 (PDB: 0x005d2f80)
int STREAM_AttackWaveDeadDoneLastFrame(Level* level, unsigned int waveID);                                                          // 0x005d04d0 (PDB: 0x005d2f90)
void STREAM_SetAttackWaveMusicVars();                                                                                               // 0x005d0510 (PDB: 0x005d2fd0)
bool STREAM_InCover(const cdc::Vector3* dir, SpecialMarkerList* list, VMarkerData* vmarker);                                        // 0x005d0630 (PDB: 0x005d30f0)
bool STREAM_InCover(const cdc::Vector3* dir, int vmarkerIdx, int unitID);                                                           // 0x005d06a0 (PDB: 0x005d3160)
void STREAM_AddAttackWavePlaneMovePosLimit(int waveID, int unitID, int paramPtr);                                                   // 0x005d0700 (PDB: 0x005d31c0)
void STREAM_ClearAttackWaveMovePosLimits(int waveID, int unitID);                                                                   // 0x005d0840 (PDB: 0x005d3300)
void STREAM_AddAttackWaveRunAndGunPos(int waveID, int unitID, int paramPtr);                                                        // 0x005d0880 (PDB: 0x005d3340)
void STREAM_ClearAttackWaveRunAndGunPos(int waveID, int unitID);                                                                    // 0x005d0970 (PDB: 0x005d3430)
int STREAM_NumRunAndGunPos(int waveIdx, int unitID);                                                                                // 0x005d09b0 (PDB: 0x005d3470)
bool STREAM_GetRunAndGunPriorityIdx(int* outVal, int idx, int waveIdx, int unitID);                                                 // 0x005d09f0 (PDB: 0x005d34b0)
bool STREAM_GetRunAndGunWaitTimeIdx(int* outVal, int idx, int waveIdx, int unitID);                                                 // 0x005d0a50 (PDB: 0x005d3510)
bool STREAM_GetRunAndGunFailActionIdx(int* outVal, int idx, int waveIdx, int unitID);                                               // 0x005d0ac0 (PDB: 0x005d3580)
bool STREAM_GetRunAndGunPosIdx(cdc::Vector3* outPos, int idx, int waveIdx, int unitID);                                             // 0x005d0b30 (PDB: 0x005d35f0)
void STREAM_ResetPMarkerFlags();                                                                                                    // 0x005d0bb0 (PDB: 0x005d3670)
int STREAM_EnemyDiedInPMarker(Level* level, unsigned int pmarkerID);                                                                // 0x005d0c00 (PDB: 0x005d36c0)
void STREAM_AddAttackWavePatrolPos(int waveID, int unitID, int paramPtr);                                                           // 0x005d0c50 (PDB: 0x005d3710)
void STREAM_ClearAttackWavePatrolPos(int waveID, int unitID);                                                                       // 0x005d0e10 (PDB: 0x005d38d0)
void STREAM_SetAttackWavePatrolType(int waveID, int unitID, int patrolType);                                                        // 0x005d0e40 (PDB: 0x005d3900)
int STREAM_NumPatrolPos(int waveIdx, int unitID);                                                                                   // 0x005d0e70 (PDB: 0x005d3930)
int STREAM_GetPatrolType(int waveIdx, int unitID);                                                                                  // 0x005d0eb0 (PDB: 0x005d3970)
bool STREAM_GetPatrolPosIdx(AttackWavePatrolPosData* outData, int idx, int waveIdx, int unitID);                                    // 0x005d0ef0 (PDB: 0x005d39b0)
void STREAM_GetPMarkerBounds(cdc::Vector3* outMin, cdc::Vector3* outMax, cdc::Vector3* outPos, cdc::Euler* outRot, Level* level, PMarkerData* pmarker); // 0x005d1180 (PDB: 0x005d3c40)
bool STREAM_GetPMarkerBounds(cdc::Vector3* outMin, cdc::Vector3* outMax, cdc::Vector3* outPos, cdc::Euler* outRot, int pmarkerID, int unitID);          // 0x005d13a0 (PDB: 0x005d3e60)
bool AttackWaveAndLinkedAttackWavesFinished(AttackWaveRuntime* rt, int depth);                                                      // 0x005d1400 (PDB: 0x005d3ec0)
void STREAM_HandleAttackWaves(StreamUnit* unit);                                                                                    // 0x005d1470 (PDB: 0x005d3f30)
void STREAM_KillAttackWaveMonsters(AttackWaveRuntime* rt);                                                                          // 0x005d1c80 (PDB: 0x005d4740)
void STREAM_KillAttackWaveMonsters(Level* level, unsigned int waveID);                                                              // 0x005d1d10 (PDB: 0x005d47d0)
void STREAM_SignalKillAttackWaveMonsters(AttackWaveRuntime* rt);                                                                    // 0x005d1d50 (PDB: 0x005d4810)
void STREAM_AddAttackWaveMovePosLimit(int waveID, int unitID, int paramPtr);                                                        // 0x005d1d70 (PDB: 0x005d4830)
bool STREAM_InMovePosLimitsIdx(int waveIdx, int unitID, const cdc::Vector3* testPos, const cdc::Vector3* enemyPos, const cdc::Vector3* targetPos);      // 0x005d1e30 (PDB: 0x005d48f0)
void STREAM_GetPMarkerAABB(cdc::Vector3* outMin, cdc::Vector3* outMax, PMarkerData* pmarker, const cdc::Vector3* levelOffset);      // 0x005d2100 (PDB: 0x005d4bc0)
bool STREAM_IsInsidePMarker(const cdc::Vector3* pos, Level* level, PMarkerData* pmarker);                                           // 0x005d2470 (PDB: 0x005d4f30)
void STREAM_SetPMarkerEnemyDiedFlag(const cdc::Vector3* pos, int pmarkerIdx, int unitID);                                           // 0x005d25b0 (PDB: 0x005d5070)
