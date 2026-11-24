#pragma once

#ifndef GAME_CDC_PLANNER_RUNTIME_H
#define GAME_CDC_PLANNER_RUNTIME_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/PlanManager.h"
#include "cdc/runtime/cdcPlanner/PlanRender.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstdint>

struct Instance;
struct Level;

// Size: 0x04 bytes (TI: 0xc2ab)
class RuntimeLog : public cdc::PlanLog {
public:
    ~RuntimeLog() override = default;
    // 0x00450370
    void LogString(const char* str) override;
};
static_assert(sizeof(RuntimeLog) == 0x04, "RuntimeLog size mismatch");

// Size: 0x04 bytes (TI: 0xc2ba)
class TRPlanRender : public cdc::PlanRender {
public:
    ~TRPlanRender() override = default;
    // 0x0041f800 (PDB: 0x0041e820)
    void DrawLine(const cdc::Vector3& p0, const cdc::Vector3& p1, unsigned int color) override;
    // 0x0041f3c0 (PDB: 0x0041e390)
    void DrawTriangle(const cdc::Vector3& p0, const cdc::Vector3& p1, const cdc::Vector3& p2, unsigned int color) override;
    // 0x0041f470 (PDB: 0x0041e440)
    void DrawString(const cdc::Vector3& pos, const char* fmt, ...);
};
static_assert(sizeof(TRPlanRender) == 0x04, "TRPlanRender size mismatch");

// Size: 0x08 bytes
struct InstObRecord {
    /* 0x00 */ Instance* m_pInstance;
    /* 0x04 */ cdc::Obstacle* m_pObstacle;
};
static_assert(sizeof(InstObRecord) == 0x08, "InstObRecord size mismatch");

// Size: 0x0c bytes
struct MarkerObRecord {
    /* 0x00 */ int m_markerID;
    /* 0x04 */ cdc::Obstacle* m_pObstacle;
    /* 0x08 */ Level* m_pLevel;
};
static_assert(sizeof(MarkerObRecord) == 0x0c, "MarkerObRecord size mismatch");

extern cdc::PlanManager* g_pPlanManager;                  // 0x01035590
extern TRPlanRender* g_pPlanRender;                       // 0x01035594
extern int g_numNewPathRequests;                          // 0x010355a0
extern cdc::Array<InstObRecord> g_instObstacles;          // 0x010355c0
extern cdc::Array<MarkerObRecord> g_markerObstacles;      // 0x010355cc

// 0x00420660 (PDB: 0x0041f680)
void CdcPlannerInit();
// 0x0041f970 (PDB: 0x0041e990)
void CdcPlannerUnInit();

// 0x0041f520 (PDB: 0x0041e4f0)
void CdcPlannerInitLevel(Level* pLevel);
// 0x00420770 (PDB: 0x0041f790)
void CdcPlannerUnInitLevel(Level* pLevel);
// 0x0041f560 (PDB: 0x0041e530)
void CdcPlannerRelocateLevel(Level* pLevel, const cdc::Vector3& newPos);

// 0x004dee60 (PDB: 0x004702f0 — no-op in release)
void CdcPlannerDraw();
// PDB: 0x0041e560
void CdcPlannerEnableDebugDraw(bool enable);

// 0x0041f590 (PDB: 0x0041e5b0)
int GetClosestIslandToPos(const cdc::Vector3& pos);
// 0x0041f5e0 (PDB: 0x0041e600)
int GetClosestBuildIslandAndSafePosToPos(int* pOutStreamUnitID, cdc::Vector3* pOutSafePos, const cdc::Vector3& pos);

// 0x0041f6c0 (PDB: 0x0041e6e0)
bool CdcPlannerAllowedMovesCallback(uint16_t userData, void* pCallbackData);
// 0x0041f700 (PDB: 0x0041e720)
cdc::Path* CdcPlannerGetNewPath(
    const cdc::Vector3& startPos,
    const cdc::Vector3& endPos,
    uint16_t* pAllowedMoves,
    int numAllowedMoves);

// 0x0041f760 (PDB: 0x0041e780)
bool IsIslandReachableFromIsland(uint8_t islandA, int unitIdA, uint8_t islandB, int unitIdB);

// 0x0041fc20 (PDB: 0x0041ec40)
void CdcPlannerAddObstacleForInstance(Instance* pInstance);
// 0x004203f0 (PDB: 0x0041f410)
void CdcPlannerMoveObstacleForInstance(Instance* pInstance);
// 0x00420400 (PDB: 0x0041f420)
void CdcPlannerRemoveObstacleForInstance(Instance* pInstance);
// 0x00420450 (PDB: 0x0041f470)
void CdcPlannerRemoveObstacle(cdc::Obstacle* pObstacle);

// 0x004204e0 (PDB: 0x0041f500)
void CdcPlannerAddObstacleForPMarker(int markerID, Level* pLevel);
// 0x004205a0 (PDB: 0x0041f5c0)
void RemoveMarkerObRecordsForLevel(Level* pLevel);
// 0x00420610 (PDB: 0x0041f630)
void CdcPlannerRemoveObstacleForPMarker(int markerID);

#endif // GAME_CDC_PLANNER_RUNTIME_H
