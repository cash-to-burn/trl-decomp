#include "game/CdcPlannerRuntime.h"
#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcPlanner/Polyline.h"
#include "game/Stream/stream.h"
#include "game/instance.h"
#include <cmath>
#include <cstdarg>

// External game helpers referenced by CdcPlannerRuntime.obj
extern uintptr_t INSTANCE_Query(Instance* pInst, int query);
extern bool PMARKER_GetBoxData(
    cdc::Vector3* pOutMin,
    cdc::Vector3* pOutMax,
    cdc::Vector3* pOutPos,
    cdc::Euler* pOutRot,
    int markerID,
    int streamUnitID);

cdc::PlanManager* g_pPlanManager = nullptr;     // 0x01035590
TRPlanRender* g_pPlanRender = nullptr;          // 0x01035594
int g_numNewPathRequests = 0;                   // 0x010355a0
cdc::Array<InstObRecord> g_instObstacles;       // 0x010355c0
cdc::Array<MarkerObRecord> g_markerObstacles;   // 0x010355cc

namespace {

struct AllowedMovesFilter {
    int m_count;
    uint16_t* m_pMoves;
};

static bool s_plannerDebugDrawEnabled = false;

} // namespace

// 0x00450370
void RuntimeLog::LogString(const char* str)
{
    (void)str;
}

// 0x0041f800 (PDB: 0x0041e820)
void TRPlanRender::DrawLine(const cdc::Vector3& p0, const cdc::Vector3& p1, unsigned int color)
{
    // Debug draw primitive (D3D immediate line in debug builds)
    (void)p0;
    (void)p1;
    (void)color;
}

// 0x0041f3c0 (PDB: 0x0041e390)
void TRPlanRender::DrawTriangle(
    const cdc::Vector3& p0,
    const cdc::Vector3& p1,
    const cdc::Vector3& p2,
    unsigned int color)
{
    // Debug draw primitive (D3D immediate triangle in debug builds)
    (void)p0;
    (void)p1;
    (void)p2;
    (void)color;
}

// 0x0041f470 (PDB: 0x0041e440)
void TRPlanRender::DrawString(const cdc::Vector3& pos, const char* fmt, ...)
{
    (void)pos;
    (void)fmt;
}

// 0x00420660 (PDB: 0x0041f680)
void CdcPlannerInit()
{
    void* pmMem = cdc::Alloc::Default()->Alloc(sizeof(cdc::PlanManager), cdc::kMemTagDefault);
    g_pPlanManager = pmMem ? new (pmMem) cdc::PlanManager() : nullptr;

    if (g_pPlanRender) {
        g_pPlanRender->~TRPlanRender();
        cdc::Alloc::Default()->Free(g_pPlanRender);
        g_pPlanRender = nullptr;
    }

    void* rendMem = cdc::Alloc::Default()->Alloc(sizeof(TRPlanRender), cdc::kMemTagDefault);
    g_pPlanRender = rendMem ? new (rendMem) TRPlanRender() : nullptr;
    cdc::SetPlanRender(g_pPlanRender);

    void* logMem = cdc::Alloc::Default()->Alloc(sizeof(RuntimeLog), cdc::kMemTagDefault);
    RuntimeLog* pLog = logMem ? new (logMem) RuntimeLog() : nullptr;
    cdc::AddPlanLog(pLog);

    g_markerObstacles.reserve(64u);
    g_instObstacles.reserve(64u);

    // Pre-warm cdc::List<cdc::PolySeg> node pool allocator
    cdc::List<cdc::PolySeg> warmupList;
    warmupList.push_back(cdc::PolySeg(cdc::Vector3::Make(0.0f, 0.0f, 0.0f), 0u, 0u, 0u));
    warmupList.clear();
}

// 0x0041f970 (PDB: 0x0041e990)
void CdcPlannerUnInit()
{
    if (g_pPlanManager) {
        g_pPlanManager->~PlanManager();
        cdc::Alloc::Default()->Free(g_pPlanManager);
        g_pPlanManager = nullptr;
    }

    cdc::SetPlanRender(nullptr);
    g_pPlanRender = nullptr;
    cdc::DeleteAllPlanLogs();
}

// 0x0041f520 (PDB: 0x0041e4f0)
void CdcPlannerInitLevel(Level* pLevel)
{
    if (pLevel && pLevel->pCdcPlannerData && !pLevel->pAreaDBase) {
        pLevel->pAreaDBase = g_pPlanManager->CreateAreaDBase(
            static_cast<char*>(pLevel->pCdcPlannerData),
            false);
    }
}

// 0x00420770 (PDB: 0x0041f790)
void CdcPlannerUnInitLevel(Level* pLevel)
{
    if (pLevel && pLevel->pAreaDBase) {
        RemoveMarkerObRecordsForLevel(pLevel);
        g_pPlanManager->DestroyAreaDBase(pLevel->pAreaDBase);
        pLevel->pAreaDBase = nullptr;
    }
}

// 0x0041f560 (PDB: 0x0041e530)
void CdcPlannerRelocateLevel(Level* pLevel, const cdc::Vector3& newPos)
{
    if (pLevel && pLevel->pAreaDBase) {
        g_pPlanManager->RelocateAreaDBase(pLevel->pAreaDBase, newPos);
    }
}

// 0x004dee60 (PDB: 0x004702f0 — no-op in release)
void CdcPlannerDraw()
{
}

// PDB: 0x0041e560
void CdcPlannerEnableDebugDraw(bool enable)
{
    s_plannerDebugDrawEnabled = enable;
    if (!enable && g_pPlanManager) {
        g_pPlanManager->ClearDebugDrawCache();
    }
}

// 0x0041f590 (PDB: 0x0041e5b0)
int GetClosestIslandToPos(const cdc::Vector3& pos)
{
    const cdc::AreaHandle handle = g_pPlanManager->GetClosestAreaToPos(pos);
    if (!handle.IsValid()) {
        return -1;
    }
    return g_pPlanManager->GetIsland(handle);
}

// 0x0041f5e0 (PDB: 0x0041e600)
int GetClosestBuildIslandAndSafePosToPos(
    int* pOutStreamUnitID,
    cdc::Vector3* pOutSafePos,
    const cdc::Vector3& pos)
{
    const cdc::AreaHandle handle = g_pPlanManager->GetClosestAreaToPos(pos);
    if (!handle.IsValid()) {
        return -1;
    }

    const int buildIsland = g_pPlanManager->GetBuildIsland(handle);

    if (pOutStreamUnitID) {
        *pOutStreamUnitID = 0;
        for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
            if (StreamUnitList[i].used == 2 &&
                StreamUnitList[i].level &&
                StreamUnitList[i].level->pAreaDBase == handle.m_pAreaDBase) {
                *pOutStreamUnitID = StreamUnitList[i].StreamUnitID;
                break;
            }
        }
    }

    if (pOutSafePos) {
        *pOutSafePos = g_pPlanManager->SnapPosIntoArea(pos, handle);
    }

    return buildIsland;
}

// 0x0041f6c0 (PDB: 0x0041e6e0)
bool CdcPlannerAllowedMovesCallback(uint16_t userData, void* pCallbackData)
{
    const AllowedMovesFilter* pFilter = static_cast<const AllowedMovesFilter*>(pCallbackData);
    if (!pFilter) {
        return false;
    }
    for (int i = 0; i < pFilter->m_count; ++i) {
        if (pFilter->m_pMoves[i] == userData) {
            return true;
        }
    }
    return false;
}

// 0x0041f700 (PDB: 0x0041e720)
cdc::Path* CdcPlannerGetNewPath(
    const cdc::Vector3& startPos,
    const cdc::Vector3& endPos,
    uint16_t* pAllowedMoves,
    int numAllowedMoves)
{
    ++g_numNewPathRequests;

    AllowedMovesFilter filter;
    filter.m_count = numAllowedMoves;
    filter.m_pMoves = pAllowedMoves;

    cdc::PathGenSpec spec;
    if (numAllowedMoves > 0) {
        spec.m_usePortals = true;
        spec.m_portalCallbackUserData = &filter;
        spec.m_portalCallback = &CdcPlannerAllowedMovesCallback;
    } else {
        spec.m_usePortals = false;
        spec.m_portalCallbackUserData = nullptr;
        spec.m_portalCallback = nullptr;
    }

    return g_pPlanManager->GetNewPath(startPos, endPos, spec);
}

// 0x0041f760 (PDB: 0x0041e780)
bool IsIslandReachableFromIsland(uint8_t islandA, int unitIdA, uint8_t islandB, int unitIdB)
{
    Level* pLevelA = STREAM_GetLevelWithID(unitIdA);
    Level* pLevelB = STREAM_GetLevelWithID(unitIdB);
    if (!pLevelA || !pLevelB) {
        return false;
    }
    return g_pPlanManager->IsIslandReachable(
        pLevelA->pAreaDBase,
        islandA,
        pLevelB->pAreaDBase,
        islandB);
}

// 0x0041fc20 (PDB: 0x0041ec40)
void CdcPlannerAddObstacleForInstance(Instance* pInstance)
{
    if (!pInstance) {
        return;
    }

    // Remove any previous obstacle registered for this instance
    CdcPlannerRemoveObstacleForInstance(pInstance);

    // Note: retail gathers up to 32 Multibody CollideBox shapes from either
    // INSTANCE_Query(pInstance, 0x130/0x131) or pInstance->m_pPhysObj (+0xe8),
    // selects the largest-volume box as the reference OBB, merges all other boxes
    // into its local frame, expands min/max by 10.0f (0x00efe474), and calls
    // g_pPlanManager->CreateObstacle(pos, euler, bbox).
    const int numSubInsts = static_cast<int>(INSTANCE_Query(pInstance, 0x130));
    (void)numSubInsts;

    static constexpr float kObstaclePad = 10.0f; // 0x00efe474
    cdc::Box bbox;
    bbox.m_min = cdc::Vector3::Make(-kObstaclePad, -kObstaclePad, -kObstaclePad);
    bbox.m_max = cdc::Vector3::Make(kObstaclePad, kObstaclePad, kObstaclePad);

    cdc::Vector3 pos = cdc::Vector3::Make(
        pInstance->position.x,
        pInstance->position.y,
        pInstance->position.z);
    cdc::Euler rot;
    rot.x = pInstance->rotation.x;
    rot.y = pInstance->rotation.y;
    rot.z = pInstance->rotation.z;
    rot.w = 0.0f;

    cdc::Obstacle* pOb = g_pPlanManager->CreateObstacle(pos, rot, bbox);
    InstObRecord rec;
    rec.m_pInstance = pInstance;
    rec.m_pObstacle = pOb;
    g_instObstacles.push_back(rec);
}

// 0x004203f0 (PDB: 0x0041f410)
void CdcPlannerMoveObstacleForInstance(Instance* pInstance)
{
    CdcPlannerAddObstacleForInstance(pInstance);
}

// 0x00420400 (PDB: 0x0041f420)
void CdcPlannerRemoveObstacleForInstance(Instance* pInstance)
{
    for (uint32_t i = 0; i < g_instObstacles.size; ++i) {
        if (g_instObstacles[i].m_pInstance == pInstance) {
            g_pPlanManager->RemoveObstacle(g_instObstacles[i].m_pObstacle);
            for (uint32_t j = i + 1; j < g_instObstacles.size; ++j) {
                g_instObstacles[j - 1] = g_instObstacles[j];
            }
            --g_instObstacles.size;
            return;
        }
    }
}

// 0x00420450 (PDB: 0x0041f470)
void CdcPlannerRemoveObstacle(cdc::Obstacle* pObstacle)
{
    for (uint32_t i = 0; i < g_instObstacles.size; ++i) {
        if (g_instObstacles[i].m_pObstacle == pObstacle) {
            g_pPlanManager->RemoveObstacle(pObstacle);
            for (uint32_t j = i + 1; j < g_instObstacles.size; ++j) {
                g_instObstacles[j - 1] = g_instObstacles[j];
            }
            --g_instObstacles.size;
            return;
        }
    }

    for (uint32_t i = 0; i < g_markerObstacles.size; ++i) {
        if (g_markerObstacles[i].m_pObstacle == pObstacle) {
            g_pPlanManager->RemoveObstacle(pObstacle);
            for (uint32_t j = i + 1; j < g_markerObstacles.size; ++j) {
                g_markerObstacles[j - 1] = g_markerObstacles[j];
            }
            --g_markerObstacles.size;
            return;
        }
    }
}

// 0x004204e0 (PDB: 0x0041f500)
void CdcPlannerAddObstacleForPMarker(int markerID, Level* pLevel)
{
    if (!pLevel) {
        return;
    }

    for (uint32_t i = 0; i < g_markerObstacles.size; ++i) {
        if (g_markerObstacles[i].m_markerID == markerID) {
            return;
        }
    }

    cdc::Vector3 boxMin = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 boxMax = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 pos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Euler rot;
    rot.SetZero();

    if (!PMARKER_GetBoxData(&boxMin, &boxMax, &pos, &rot, markerID, pLevel->streamUnitID)) {
        return;
    }

    cdc::Box bbox;
    bbox.m_min = boxMin;
    bbox.m_max = boxMax;

    MarkerObRecord rec;
    rec.m_markerID = markerID;
    rec.m_pObstacle = g_pPlanManager->CreateObstacle(pos, rot, bbox);
    rec.m_pLevel = pLevel;
    g_markerObstacles.push_back(rec);
}

// 0x004205a0 (PDB: 0x0041f5c0)
void RemoveMarkerObRecordsForLevel(Level* pLevel)
{
    for (uint32_t i = 0; i < g_markerObstacles.size;) {
        if (g_markerObstacles[i].m_pLevel == pLevel) {
            g_pPlanManager->RemoveObstacle(g_markerObstacles[i].m_pObstacle);
            for (uint32_t j = i + 1; j < g_markerObstacles.size; ++j) {
                g_markerObstacles[j - 1] = g_markerObstacles[j];
            }
            --g_markerObstacles.size;
        } else {
            ++i;
        }
    }
}

// 0x00420610 (PDB: 0x0041f630)
void CdcPlannerRemoveObstacleForPMarker(int markerID)
{
    for (uint32_t i = 0; i < g_markerObstacles.size; ++i) {
        if (g_markerObstacles[i].m_markerID == markerID) {
            g_pPlanManager->RemoveObstacle(g_markerObstacles[i].m_pObstacle);
            for (uint32_t j = i + 1; j < g_markerObstacles.size; ++j) {
                g_markerObstacles[j - 1] = g_markerObstacles[j];
            }
            --g_markerObstacles.size;
            return;
        }
    }
}
