#include "game/enemy/enemynav.h"

#include <cmath>
#include <cstring>
#include <new>

#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/ExtractPath.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/enemy/enemydata.h"
#include "game/Stream/stream.h"

struct LineProbeResult {
    int hitType;
    cdc::Vector3 hitPos;
    cdc::Vector3 hitNormal;
    void* hitGeom;
    BaseInstance* hitInstance;
    uint32_t data[4];
};

// External engine & planner runtime symbols
extern StreamUnit* STREAM_GetStreamUnitWithID(int unitID); // 0x005d43c0
extern void PLANNER_PlaceObstacle(int obstacleID, StreamUnit* unit);  // 0x004204e0
extern void PLANNER_RemoveObstacle(int obstacleID, StreamUnit* unit); // 0x00420610
extern void PLANNER_AddDynamicObstacle(Instance* instance);           // 0x0041fc20
extern void PLANNER_UpdateDynamicObstacle(Instance* instance);        // 0x004203f0
extern void PLANNER_RemoveDynamicObstacle(Instance* instance);        // 0x00420400
extern int PLANNER_FindPointInfo(int* outUnit, cdc::Vector3* outPos, const cdc::Vector3* inPos); // 0x0041f5e0
extern cdc::Path* PLANNER_FindPath(const cdc::Vector3& start, const cdc::Vector3& end,
                                   const uint16_t* portalFlags, int numPortalFlags); // 0x0041f700
extern void PLANNER_FreePath(cdc::Path* path);

extern bool MULTIBODY_LineProbe(uint32_t mask, const cdc::Vector3& start,
                                const cdc::Vector3& end, LineProbeResult& result,
                                BaseInstance* ignore);
extern void ENEMY_PosTrackerResetIter(EnemyPositionTracker* tracker, float radius);
extern Instance* ENEMY_PosTrackerGetNext(EnemyPositionTracker* tracker);

namespace {

constexpr float kPi        = 3.14159274f;
constexpr float kTwoPi     = 6.28318548f;
constexpr float kHalfPi    = 1.57079637f;
constexpr float kInvTwoPi  = 0.159154937f;
constexpr float kDegToRad  = 0.0174532924f;
constexpr float kEps       = 1.0e-5f;
constexpr float kMaxFloat  = 3.40282347e+38f;
constexpr float kFrameDt   = 0.0333333351f; // 1/30

inline cdc::Vector3 MakeVec3(float x, float y, float z)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
}

inline float Len2D(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline float Dist2D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

inline float Dot2D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return a.x * b.x + a.y * b.y;
}

inline float WrapAngleSigned(float angle)
{
    float turns = angle * kInvTwoPi;
    float wrapped = (turns - std::floor(turns)) * kTwoPi;
    if (wrapped > kPi) {
        wrapped -= kTwoPi;
    }
    return wrapped;
}

inline float Clamp(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// 0x004bc3c0 (PDB: 0x004bdf30)
bool ENEMY_GetWorldPosition(cdc::Vector3* outWorld, const cdc::Vector3* unitRelPos, StreamUnit* unit)
{
    if (!unit || !unit->level) {
        return false;
    }
    const cdc::Vector3* unitOrigin = *reinterpret_cast<const cdc::Vector3* const*>(
        reinterpret_cast<const uint8_t*>(unit->level) + 0x1c);
    if (unitOrigin) {
        outWorld->x = unitRelPos->x + unitOrigin->x;
        outWorld->y = unitRelPos->y + unitOrigin->y;
        outWorld->z = unitRelPos->z + unitOrigin->z;
        outWorld->w = 0.0f;
    } else {
        *outWorld = *unitRelPos;
    }
    return true;
}

// Navigation blocker manager (size 0x990, global pointer at 0x010fe07c)
struct EnemyNavigationUnitData {
    static constexpr int kMaxBlockers = 50;

    struct BlockerSlot {
        Instance* m_instance;      // 0x00
        int m_unitID;              // 0x04
        EnemyTime m_lastMoveTime;  // 0x08
        uint8_t m_pad10[0x20];     // 0x10
    };

    uint32_t m_usedBits[2];        // 0x000
    uint32_t m_activeBits[2];      // 0x008
    uint32_t m_movingBits[2];      // 0x010
    uint8_t m_pad18[0x28];         // 0x018
    BlockerSlot m_slots[kMaxBlockers]; // 0x040 (50 * 0x30 = 0x960? Wait: 0x40 + 0x93c -> 0x980)
    int m_numPathFindsThisFrame;   // 0x980

    // 0x004be600 (PDB: 0x004c0170)
    EnemyNavigationUnitData()
    {
        m_usedBits[0] = m_usedBits[1] = 0;
        m_activeBits[0] = m_activeBits[1] = 0;
        m_movingBits[0] = m_movingBits[1] = 0;
        for (int i = 0; i < kMaxBlockers; ++i) {
            m_slots[i].m_instance = nullptr;
            m_slots[i].m_unitID = 0;
            m_slots[i].m_lastMoveTime.m_time[0] = 0;
            m_slots[i].m_lastMoveTime.m_time[1] = 0;
        }
        m_numPathFindsThisFrame = 0;
    }

    // 0x004bd180 (PDB: 0x004becf0)
    int GetNavigationBlockerIdx(Instance* inst) const
    {
        for (int i = 0; i < kMaxBlockers; ++i) {
            uint32_t bit = 1u << (i & 31);
            int word = i >> 5;
            if ((m_usedBits[word] & bit) && (m_activeBits[word] & bit) &&
                m_slots[i].m_instance == inst) {
                return i;
            }
        }
        return -1;
    }

    // 0x004bd1d0 (PDB: 0x004bed40)
    void RemoveNavigationBlocker(Instance* inst)
    {
        PLANNER_RemoveDynamicObstacle(inst);
        int idx = GetNavigationBlockerIdx(inst);
        if (idx != -1) {
            uint32_t bit = 1u << (idx & 31);
            m_usedBits[idx >> 5] &= ~bit;
        }
    }

    // 0x004bd210 (PDB: 0x004bed80)
    bool PlaceNavigationBlocker(Instance* inst)
    {
        int freeIdx = -1;
        for (int i = 0; i < kMaxBlockers; ++i) {
            uint32_t bit = 1u << (i & 31);
            if ((m_usedBits[i >> 5] & bit) == 0) {
                freeIdx = i;
                break;
            }
        }
        if (freeIdx == -1) {
            return false;
        }
        uint32_t bit = 1u << (freeIdx & 31);
        int word = freeIdx >> 5;
        m_usedBits[word] |= bit;
        m_activeBits[word] |= bit;
        m_slots[freeIdx].m_instance = inst;
        m_slots[freeIdx].m_unitID = inst->currentStreamUnitID;
        PLANNER_AddDynamicObstacle(inst);
        return true;
    }

    // 0x004bd290 (PDB: 0x004bee00)
    void UpdateNavigationBlocker(Instance* inst, bool hasMoved)
    {
        int idx = GetNavigationBlockerIdx(inst);
        if (idx == -1) {
            return;
        }
        uint32_t bit = 1u << (idx & 31);
        int word = idx >> 5;
        if (hasMoved) {
            m_movingBits[word] |= bit;
            m_slots[idx].m_lastMoveTime = g_enemyCurrentTime;
        } else if (m_movingBits[word] & bit) {
            EnemyTime settleTime = m_slots[idx].m_lastMoveTime;
            settleTime.AddTime(15);
            if (g_enemyCurrentTime.m_time[1] > settleTime.m_time[1] ||
                (g_enemyCurrentTime.m_time[1] == settleTime.m_time[1] &&
                 g_enemyCurrentTime.m_time[0] >= settleTime.m_time[0])) {
                m_movingBits[word] &= ~bit;
                PLANNER_UpdateDynamicObstacle(inst);
            }
        }
    }
};

EnemyNavigationUnitData* g_enemyNavUnitData = nullptr; // 0x010fe07c

} // namespace

// 0x004bc420 (PDB: 0x004bdf90)
void ENEMY_PlaceNavigationBlocker(int obstacleID, int unitID)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithID(unitID);
    PLANNER_PlaceObstacle(obstacleID, unit);
}

// 0x004bc440 (PDB: 0x004bdfb0)
void ENEMY_RemoveNavigationBlocker(int obstacleID, int unitID)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithID(unitID);
    PLANNER_RemoveObstacle(obstacleID, unit);
}

// 0x004bc460 (PDB: 0x004bdfd0)
bool EnemyRoute::GetStart(cdc::Vector3* outStart) const
{
    StreamUnit* unit = STREAM_GetStreamUnitWithID(m_startUnit);
    if (!unit) {
        return false;
    }
    return ENEMY_GetWorldPosition(outStart, &m_urstart, unit);
}

// 0x004bd5d0 (PDB: 0x004bf140)
void EnemyRoute::RelocateCoords(const cdc::Vector3& offset)
{
    for (uint32_t i = 0; i < m_pathlength; ++i) {
        m_path[i].x += offset.x;
        m_path[i].y += offset.y;
        m_path[i].z += offset.z;
    }
}

// 0x004bc4a0 (PDB: 0x004be010)
CdcEnemyNav::CdcEnemyNav(Instance* inst)
    : m_instance(inst)
    , m_pathDone(false)
    , m_pathFound(false)
    , m_pad0e(0)
{
    m_currentRouteID = 0;
}

// 0x004bc4c0 (PDB: 0x004be030)
bool CdcEnemyNav::PathDone(EnemyNavHandle /*handle*/) const
{
    return m_pathDone;
}

// 0x004bc4d0 (PDB: 0x004be040)
bool CdcEnemyNav::NoPath(EnemyNavHandle /*handle*/) const
{
    return !m_pathFound;
}

// 0x00450370
void CdcEnemyNav::Release(EnemyNavHandle /*handle*/) {}
void CdcEnemyNav::RelocateCoords(const cdc::Vector3& /*offset*/) {}

// 0x004bd620 (PDB: 0x004bf190)
bool CdcEnemyNav::LastPointOnPathNearDest(cdc::Path* path, const cdc::Vector3& dest, float maxDist)
{
    if (!path || path->m_segments.size <= 0) {
        return false;
    }
    const cdc::Vector3& lastPt = path->m_segments.data[path->m_segments.size - 1].m_endPos;
    return Dist2D(lastPt, dest) <= maxDist;
}

// 0x004bd6b0 (PDB: 0x004bf220)
void CdcEnemyNav::FillEnemyRouteFromPath(EnemyRoute* outRoute, cdc::Path* path)
{
    int count = static_cast<int>(path->m_segments.size);
    int clamped = (count < 16) ? count : 16;

    for (int i = 0; i < clamped; ++i) {
        outRoute->m_path[i] = path->m_segments.data[i].m_startPos;
        if (path->m_segments.data[i].m_type == cdc::PathSegment::PLAN_PORTAL) {
            outRoute->m_type[i] = static_cast<uint8_t>(path->m_segments.data[i].m_userData);
        } else {
            outRoute->m_type[i] = 0;
        }
    }

    if (count < 16) {
        outRoute->m_path[count] = path->m_segments.data[count - 1].m_endPos;
        outRoute->m_type[count] = 0;
    }

    ++m_currentRouteID;
    outRoute->m_routeID = m_currentRouteID;
    int finalLen = count + 1;
    outRoute->m_pathlength = static_cast<uint32_t>((finalLen < 16) ? finalLen : 16);
}

// 0x004becd0 (PDB: 0x004c0840)
EnemyNavHandle CdcEnemyNav::FindPath(EnemyRoute* outRoute, const cdc::Vector3& start, int startUnit,
                                     const cdc::Vector3& end, int endUnit, unsigned int flags)
{
    EnemyNavHandle res{0};
    m_pathFound = false;
    m_pathDone = false;

    if (!g_enemyNavUnitData || g_enemyNavUnitData->m_numPathFindsThisFrame >= 3) {
        return res;
    }

    ++g_enemyNavUnitData->m_numPathFindsThisFrame;

    if (outRoute) {
        uint16_t portalFlags[2];
        int numFlags = 0;
        if (flags & 0x04u) {
            portalFlags[numFlags++] = 2;
        }
        if (flags & 0x02u) {
            portalFlags[numFlags++] = 1;
        }

        cdc::Path* path = PLANNER_FindPath(start, end, portalFlags, numFlags);
        if (path) {
            if (LastPointOnPathNearDest(path, end, 250.0f)) {
                FillEnemyRouteFromPath(outRoute, path);
                outRoute->m_urstart = start;
                outRoute->m_urdest = end;
                outRoute->m_startUnit = startUnit;
                outRoute->m_destUnit = endUnit;
                m_pathFound = true;
            }
            PLANNER_FreePath(path);
        }
    }

    m_pathDone = true;
    res.m_handle = 1;
    return res;
}

// 0x004bc4e0 (PDB: 0x004be050)
void EnemyRouting::ClearPastPositions()
{
    m_past.m_lastUnit = 0;
    m_past.m_lastIslandID = -1;
}

void EnemyRouting::ClearPath()
{
    ClearPastPositions();
}

// 0x004bc4f0 (PDB: 0x004be060)
void EnemyRouting::UpdatePastPosition(Instance* inst)
{
    int unit = 0;
    cdc::Vector3 snapped;
    int islandID = PLANNER_FindPointInfo(&unit, &snapped, &inst->position);
    if (islandID != -1 && unit != 0) {
        m_past.m_lastIslandID = islandID;
        m_past.m_lastUnit = unit;
        m_past.m_lastPosition = snapped;
    }
}

// 0x004bc550 (PDB: 0x004be0c0)
bool EnemyRouting::AddNewRoute(const EnemyRoute& route)
{
    uint32_t len = route.m_pathlength;
    if (len < 2) {
        return false;
    }
    if (len > 16) {
        len = 16;
    }
    for (uint32_t i = 0; i < len; ++i) {
        int dst = m_plPath.m_pathlength;
        m_plPath.m_path[dst] = route.m_path[i];
        m_plPath.m_type[dst] = static_cast<int8_t>(route.m_type[i]);
        ++m_plPath.m_pathlength;
    }
    return true;
}

// 0x004bc600 (PDB: 0x004be170)
bool EnemyRouting::GetLastPastPosition(cdc::Vector3* outPos, int* outUnit) const
{
    if (m_past.m_lastUnit == 0) {
        return false;
    }
    *outPos = m_past.m_lastPosition;
    *outUnit = m_past.m_lastUnit;
    return true;
}

// 0x004bc640 (PDB: 0x004be1b0)
void EnemyRouting::AddObstruction(EnemyObstructions& obs, int& count, const cdc::Vector3& pos,
                                  float deflectRad, float objRad, float factorSqrt, float div)
{
    if (Dist2D(pos, m_instance->position) >= deflectRad * 2.0f) {
        return;
    }
    obs.m_pos[count] = pos;
    obs.m_deflectRad[count] = deflectRad;
    obs.m_objRad[count] = objRad;
    obs.m_factor[count] = factorSqrt * factorSqrt;
    obs.m_factorSqrt[count] = factorSqrt;
    obs.m_div[count] = 1.0f / div;
    ++count;
}

// 0x004bc710 (PDB: 0x004be280)
void EnemyRouting::Update()
{
    UpdatePastPosition(m_instance);
}

// 0x004bc720 (PDB: 0x004be290)
void EnemyRouting::ConvertToPolyLinePath()
{
    int lastSeg = m_plPath.m_pathlength - 1;
    int i = 0;
    for (; i < lastSeg; ++i) {
        if (m_plPath.m_type[i] != 0 && m_plPath.m_type[i + 1] != 0) {
            m_plPath.m_length2[i] = 0.0f;
            m_plPath.m_oolength2[i] = 0.0f;
        } else {
            float segLen = Dist2D(m_plPath.m_path[i], m_plPath.m_path[i + 1]);
            m_plPath.m_length2[i] = segLen;
            m_plPath.m_oolength2[i] = (segLen <= kEps) ? 0.0f : (1.0f / segLen);
        }
    }
    m_plPath.m_length2[i] = 0.0f;
    m_plPath.m_oolength2[i] = 0.0f;
    m_plPath.m_dest = m_plPath.m_path[0];
    m_plPath.m_index = 0;
    m_plPath.m_destlength2 = 0.0f;
}

// 0x004bc830 (PDB: 0x004be3a0)
void EnemyRouting::IncrementPolyLinePath(int maxIters)
{
    int lastIdx = m_plPath.m_pathlength - 1;
    if (m_plPath.m_index >= lastIdx || m_plPath.m_type[m_plPath.m_index] != 0 || maxIters <= 0) {
        return;
    }

    const cdc::Vector3& instPos = m_instance->position;
    for (int iter = 0; iter < maxIters; ++iter) {
        int idx = m_plPath.m_index;
        float invLen = m_plPath.m_oolength2[idx];
        cdc::Vector3 segDir = MakeVec3(
            (m_plPath.m_path[idx + 1].x - m_plPath.m_path[idx].x) * invLen,
            (m_plPath.m_path[idx + 1].y - m_plPath.m_path[idx].y) * invLen,
            0.0f);
        cdc::Vector3 toDest = MakeVec3(
            m_plPath.m_dest.x - instPos.x,
            m_plPath.m_dest.y - instPos.y,
            0.0f);

        if (Dot2D(segDir, toDest) > 400.0f) {
            return;
        }

        float advance = 200.0f;
        float rem = m_plPath.m_length2[idx] - m_plPath.m_destlength2;
        while (advance >= rem) {
            advance -= rem;
            ++m_plPath.m_index;
            m_plPath.m_destlength2 = 0.0f;
            if (m_plPath.m_index >= lastIdx || m_plPath.m_type[m_plPath.m_index] != 0) {
                m_plPath.m_dest = m_plPath.m_path[m_plPath.m_index];
                return;
            }
            rem = m_plPath.m_length2[m_plPath.m_index];
        }

        idx = m_plPath.m_index;
        m_plPath.m_destlength2 += advance;
        float t = m_plPath.m_destlength2 * m_plPath.m_oolength2[idx];
        m_plPath.m_dest.x = m_plPath.m_path[idx].x + (m_plPath.m_path[idx + 1].x - m_plPath.m_path[idx].x) * t;
        m_plPath.m_dest.y = m_plPath.m_path[idx].y + (m_plPath.m_path[idx + 1].y - m_plPath.m_path[idx].y) * t;
        m_plPath.m_dest.z = m_plPath.m_path[idx].z + (m_plPath.m_path[idx + 1].z - m_plPath.m_path[idx].z) * t;
        m_plPath.m_dest.w = 0.0f;
    }
}

// 0x004bca10 (PDB: 0x004be580)
bool EnemyRouting::IsPositionBlocked(const EnemyObstructions& obs, const cdc::Vector3& pos) const
{
    for (int i = 0; i < obs.m_count; ++i) {
        if (Dist2D(pos, obs.m_pos[i]) < obs.m_objRad[i] * 2.0f) {
            return true;
        }
    }
    return false;
}

// 0x004bcaa0 (PDB: 0x004be610)
void EnemyRouting::CheckForSolidCollisionInFrontOfUs(float dt)
{
    cdc::Vector3 start = MakeVec3(
        m_instance->position.x,
        m_instance->position.y,
        m_instance->position.z + 300.0f);

    float c = std::cos(m_instance->rotation.z);
    float s = std::sin(m_instance->rotation.z);
    // Rotate (0, -400, 0) around Z
    cdc::Vector3 end = MakeVec3(
        start.x + s * 400.0f,
        start.y - c * 400.0f,
        start.z);

    LineProbeResult res;
    if (MULTIBODY_LineProbe(0x042c11ebu, start, end, res, nullptr)) {
        m_timeSinceNoFrontProbe += dt * kFrameDt;
    } else {
        m_timeSinceNoFrontProbe = 0.0f;
    }

    if (m_timeSinceNoFrontProbe > 1.0f) {
        m_isBlocked = true;
    }
}

// 0x004bcbd0 (PDB: 0x004be740)
void EnemyRouting::TravelTaskCompleted()
{
    if (m_plPath.m_index < m_plPath.m_pathlength - 1) {
        ++m_plPath.m_index;
        m_plPath.m_dest = m_plPath.m_path[m_plPath.m_index];
        m_plPath.m_destlength2 = 0.0f;
        IncrementPolyLinePath(5);
    }
}

// 0x004bcc20 (PDB: 0x004be790)
bool EnemyRouting::RouteIsNearPos(const EnemyRoute* route, const cdc::Vector3& pos, float radius)
{
    if (radius < 0.0f || !route || route->m_pathlength < 2) {
        return false;
    }

    float radSq = radius * radius;
    StreamUnit* unit = STREAM_GetStreamUnitWithID(route->m_destUnit);
    if (!unit) {
        return false;
    }

    cdc::Vector3 prevPt;
    uint32_t i = 0;
    bool foundFirst = false;
    for (; i < route->m_pathlength; ++i) {
        if (route->m_type[i] == 0 && ENEMY_GetWorldPosition(&prevPt, &route->m_path[i], unit)) {
            foundFirst = true;
            break;
        }
    }
    if (!foundFirst) {
        return false;
    }

    uint8_t prevType = 0;
    for (++i; i < route->m_pathlength; ++i) {
        cdc::Vector3 curPt;
        if (!ENEMY_GetWorldPosition(&curPt, &route->m_path[i], unit)) {
            continue;
        }
        if (prevType == 0) {
            float segX = curPt.x - prevPt.x;
            float segY = curPt.y - prevPt.y;
            float toPX = pos.x - prevPt.x;
            float toPY = pos.y - prevPt.y;
            float dot = segX * toPX + segY * toPY;
            if (dot >= 0.0f) {
                if (toPX * toPX + toPY * toPY <= radSq) {
                    return true;
                }
                float toEndX = pos.x - curPt.x;
                float toEndY = pos.y - curPt.y;
                if (toEndX * toEndX + toEndY * toEndY <= radSq) {
                    return true;
                }
                float segLenSq = segX * segX + segY * segY;
                if (dot > 0.0f && dot <= segLenSq) {
                    float cross = segY * toPX - segX * toPY;
                    if (cross * cross < segLenSq * radSq) {
                        return true;
                    }
                }
            }
        }
        prevPt = curPt;
        prevType = route->m_type[i];
    }
    return false;
}

// 0x004bcef0 (PDB: 0x004bea60)
float EnemyRouting::RouteLength2(const EnemyRoute* route)
{
    if (!route || route->m_pathlength < 2) {
        return 0.0f;
    }
    StreamUnit* unit = STREAM_GetStreamUnitWithID(route->m_destUnit);
    if (!unit) {
        return 0.0f;
    }

    cdc::Vector3 prevPt;
    if (!ENEMY_GetWorldPosition(&prevPt, &route->m_path[0], unit)) {
        return 0.0f;
    }

    float total = 0.0f;
    uint8_t prevType = route->m_type[0];
    for (uint32_t i = 1; i < route->m_pathlength; ++i) {
        cdc::Vector3 curPt;
        if (!ENEMY_GetWorldPosition(&curPt, &route->m_path[i], unit)) {
            break;
        }
        if (prevType == 0) {
            total += Dist2D(prevPt, curPt);
        }
        prevPt = curPt;
        prevType = route->m_type[i];
    }
    return total;
}

// 0x004bd070 (PDB: 0x004bebe0)
float EnemyRouting::Dist2ToPathEnd() const
{
    float dist = Dist2D(m_instance->position, m_plPath.m_dest);
    int lastSeg = m_plPath.m_pathlength - 1;
    if (m_plPath.m_index < lastSeg) {
        for (int i = m_plPath.m_index; i < lastSeg; ++i) {
            dist += m_plPath.m_length2[i];
        }
        dist -= m_plPath.m_destlength2;
    }
    return dist;
}

// 0x004bd120 (PDB: 0x004bec90)
void ENEMY_UpdateNavigation()
{
    if (g_enemyNavUnitData) {
        g_enemyNavUnitData->m_numPathFindsThisFrame = 0;
    }
}

// 0x004bd130 (PDB: 0x004beca0)
bool EnemyRouting::EndOfRoute() const
{
    float dz = std::fabs(m_instance->position.z - m_plPath.m_path[m_plPath.m_pathlength - 1].z);
    if (dz > 500.0f) {
        return false;
    }
    return Dist2ToPathEnd() < static_cast<float>(m_destStopDist);
}

// 0x004bd360 (PDB: 0x004beed0)
bool ENEMY_NavigationBlockerHasMoved(Instance* instance)
{
    cdc::Vector3 dPos = MakeVec3(
        instance->position.x - instance->oldPos.x,
        instance->position.y - instance->oldPos.y,
        instance->position.z - instance->oldPos.z);
    cdc::Euler dRot;
    dRot.x = instance->rotation.x - instance->oldRotation.x;
    dRot.y = instance->rotation.y - instance->oldRotation.y;
    dRot.z = instance->rotation.z - instance->oldRotation.z;

    if (std::fabs(dPos.x) > 1.0f || std::fabs(dPos.y) > 1.0f || std::fabs(dPos.z) > 1.0f) {
        return true;
    }
    if (std::fabs(dRot.x) > kDegToRad || std::fabs(dRot.y) > kDegToRad || std::fabs(dRot.z) > kDegToRad) {
        return true;
    }
    return false;
}

// 0x004bd500 (PDB: 0x004bf070)
void ENEMY_HandleNavigationBlocker(Instance* instance)
{
    bool forceBlock = static_cast<int>(INSTANCE_Query(instance, 0x130u)) > 0;
    int idx = g_enemyNavUnitData->GetNavigationBlockerIdx(instance);
    if (idx == -1) {
        if (forceBlock || !(instance->iflags2 & 0x20000000u)) {
            g_enemyNavUnitData->PlaceNavigationBlocker(instance);
        }
    } else {
        if (!forceBlock && (instance->iflags2 & 0x20000000u)) {
            g_enemyNavUnitData->RemoveNavigationBlocker(instance);
        } else {
            bool moved = ENEMY_NavigationBlockerHasMoved(instance);
            g_enemyNavUnitData->UpdateNavigationBlocker(instance, moved);
        }
    }
}

// 0x004bd580 (PDB: 0x004bf0f0)
void ENEMY_RemoveNavigationBlocker(Instance* instance)
{
    if (g_enemyNavUnitData) {
        g_enemyNavUnitData->RemoveNavigationBlocker(instance);
    }
}

// 0x004bd7d0 (PDB: 0x004bf340)
void EnemyRouting::RelocateCoords(const cdc::Vector3& offset)
{
    m_past.m_lastUnit = 0;
    m_past.m_lastIslandID = -1;
    for (int i = 0; i < m_plPath.m_pathlength; ++i) {
        m_plPath.m_path[i].x += offset.x;
        m_plPath.m_path[i].y += offset.y;
        m_plPath.m_path[i].z += offset.z;
    }
    m_past.m_lastPosition.x += offset.x;
    m_past.m_lastPosition.y += offset.y;
    m_past.m_lastPosition.z += offset.z;
    m_plPath.m_dest.x += offset.x;
    m_plPath.m_dest.y += offset.y;
    m_plPath.m_dest.z += offset.z;
    m_dest.x += offset.x;
    m_dest.y += offset.y;
    m_dest.z += offset.z;
}

// 0x004bd860 (PDB: 0x004bf3d0)
void EnemyRouting::SetRoute(const EnemyRoute* route, int stopDist)
{
    if (route->m_routeID == m_routeID) {
        return;
    }
    m_flags.ClearAll();
    m_routeID = 0;

    StreamUnit* destUnit = STREAM_GetStreamUnitWithID(route->m_destUnit);
    if (!destUnit || !ENEMY_GetWorldPosition(&m_dest, &route->m_urdest, destUnit)) {
        return;
    }
    cdc::Vector3 startPos;
    if (!route->GetStart(&startPos)) {
        return;
    }

    m_flags.FlagOn(0);
    m_destUnit = route->m_destUnit;

    if (route->m_pathlength == 0) {
        m_flags.FlagOn(1);
        return;
    }

    m_plPath.m_index = 0;
    m_plPath.m_pathlength = 0;
    if (!AddNewRoute(*route)) {
        m_flags.FlagOn(1);
    } else {
        ConvertToPolyLinePath();
    }

    m_destStopDist = stopDist;
    m_routeID = route->m_routeID;
    IncrementPolyLinePath(5);
}

// 0x004bd930 (PDB: 0x004bf4a0)
void EnemyRouting::GetLocalObstructions(EnemyObstructions* outObs, Instance* inst,
                                        const Instance* ignoreInst)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    ENEMY_PosTrackerResetIter(&ed->m_posTracker, 2560.0f);

    int count = 0;
    while (Instance* other = ENEMY_PosTrackerGetNext(&ed->m_posTracker)) {
        if (count >= 16) {
            break;
        }
        if (INSTANCE_Query(other, 0x139u) == 0 || other == ignoreInst) {
            continue;
        }
        if (std::fabs(inst->position.z - other->position.z) > 320.0f) {
            continue;
        }

        outObs->m_instance[count] = nullptr;
        float div        = static_cast<float>(INSTANCE_Query(other, 0x13du));
        float factorSqrt = static_cast<float>(INSTANCE_Query(other, 0x13cu));
        float objRad     = static_cast<float>(INSTANCE_Query(other, 0x13bu));
        float deflectRad = static_cast<float>(INSTANCE_Query(other, 0x13au));
        AddObstruction(*outObs, count, other->position, deflectRad, objRad, factorSqrt, div);
    }

    outObs->m_count = count;
    int origCount = count;

    // Pairwise virtual midpoint blockers for narrow gaps (480 < dist <= 1280)
    for (int i = 0; i < origCount && count < 16; ++i) {
        for (int j = 0; j < i && count < 16; ++j) {
            float d = Dist2D(outObs->m_pos[i], outObs->m_pos[j]);
            if (d <= 1280.0f && d > 480.0f) {
                outObs->m_instance[count] = nullptr;
                cdc::Vector3 mid = MakeVec3(
                    (outObs->m_pos[i].x + outObs->m_pos[j].x) * 0.5f,
                    (outObs->m_pos[i].y + outObs->m_pos[j].y) * 0.5f,
                    (outObs->m_pos[i].z + outObs->m_pos[j].z) * 0.5f);
                AddObstruction(*outObs, count, mid, d * 0.5f + 640.0f, 0.0f, 800.0f, 640.0f);
            }
        }
    }
    outObs->m_count = count;
}

// 0x004bdbe0 (PDB: 0x004bf750)
cdc::Vector3 EnemyRouting::GetTerrainObstacleDeflection(const cdc::Vector3& pos, const cdc::Vector3& /*dir*/)
{
    cdc::Vector3 deflect = MakeVec3(0.0f, 0.0f, 0.0f);
    cdc::Vector3 probeStart = MakeVec3(pos.x, pos.y, pos.z + 300.0f);
    cdc::Vector3 toDest = MakeVec3(m_plPath.m_dest.x - pos.x, m_plPath.m_dest.y - pos.y, 0.0f);

    float toDestLen = Len2D(toDest);
    if (toDestLen <= kEps) {
        return deflect;
    }

    cdc::Vector3 probeDir = MakeVec3(toDest.x / toDestLen, toDest.y / toDestLen, 0.0f);
    float remaining = 1280.0f;
    float stepLen = toDestLen;

    int idx = m_plPath.m_index;
    while (idx < m_plPath.m_pathlength - 1) {
        if (m_plPath.m_type[idx] == 1 || m_plPath.m_type[idx] == 2) {
            break;
        }
        cdc::Vector3 probeEnd = MakeVec3(
            probeStart.x + probeDir.x * stepLen,
            probeStart.y + probeDir.y * stepLen,
            probeStart.z + probeDir.z * stepLen);

        LineProbeResult res;
        if (MULTIBODY_LineProbe(3u, probeStart, probeEnd, res, nullptr)) {
            cdc::Vector3 delta = MakeVec3(
                probeStart.x - res.hitPos.x,
                probeStart.y - res.hitPos.y,
                0.0f);
            float proj = std::fabs(Dot2D(delta, res.hitNormal));
            float strength = (1.0f - (proj / stepLen)) * 2.5f;
            deflect = MakeVec3(
                res.hitNormal.x * strength,
                res.hitNormal.y * strength,
                res.hitNormal.z * strength);
            return deflect;
        }

        probeStart = probeEnd;
        remaining -= stepLen;
        if (remaining <= 1.0f) {
            break;
        }

        cdc::Vector3 seg = MakeVec3(
            m_plPath.m_path[idx + 1].x - m_plPath.m_path[idx].x,
            m_plPath.m_path[idx + 1].y - m_plPath.m_path[idx].y,
            m_plPath.m_path[idx + 1].z - m_plPath.m_path[idx].z);
        float segLen = std::sqrt(seg.x * seg.x + seg.y * seg.y + seg.z * seg.z);
        if (segLen > kEps) {
            probeDir = MakeVec3(seg.x / segLen, seg.y / segLen, seg.z / segLen);
        }

        float nextDist = Dist2D(m_plPath.m_path[idx + 1], probeStart);
        stepLen = (remaining < nextDist) ? remaining : nextDist;
        ++idx;
    }

    return deflect;
}

// 0x004bdf30 (PDB: 0x004bfaa0)
cdc::Vector3 EnemyRouting::GetCircularObstacleDeflection(const EnemyObstructions& obs, int idx,
                                                         const cdc::Vector3& pos, const cdc::Vector3& /*dir*/,
                                                         const cdc::Vector3& fwd, const cdc::Vector3& dest)
{
    const cdc::Vector3& obsPos = obs.m_pos[idx];
    cdc::Vector3 obsToDest = MakeVec3(dest.x - obsPos.x, dest.y - obsPos.y, 0.0f);
    float distDest = Len2D(obsToDest);
    if (distDest <= obs.m_objRad[idx]) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }

    cdc::Vector3 obsToPos = MakeVec3(pos.x - obsPos.x, pos.y - obsPos.y, 0.0f);
    float distPos = Len2D(obsToPos);

    float angleWeight = 1.0f;
    if (distDest <= obs.m_deflectRad[idx] && distPos > kEps && distDest > kEps) {
        angleWeight = 1.0f - (Dot2D(obsToPos, obsToDest) / (distPos * distDest));
    }

    float fwdTerm = 0.0f;
    if (distPos > kEps) {
        float t = 1.0f - (1.0f - (-1.0f / distPos) * Dot2D(obsToPos, fwd));
        if (t > 0.0f) {
            fwdTerm = t;
        }
    }

    if (distPos <= kEps) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }

    float margin = obs.m_deflectRad[idx] - distPos;
    if (margin <= 0.0f) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }

    float mag = ((obs.m_div[idx] * obs.m_factorSqrt[idx] * fwdTerm * angleWeight) / (distPos * distPos)) * margin;
    return MakeVec3(obsToPos.x * mag, obsToPos.y * mag, 0.0f);
}

// 0x004be170 (PDB: 0x004bfce0)
cdc::Vector3 EnemyRouting::GetBoxObstacleDeflection(const EnemyObstructions& obs, int idx,
                                                    const cdc::Vector3& pos, const cdc::Vector3& /*dir*/,
                                                    const cdc::Vector3& /*dest*/)
{
    Instance* boxInst = obs.m_instance[idx];
    float yaw = boxInst->rotation.z;
    float c = std::cos(yaw);
    float s = std::sin(yaw);

    cdc::Vector3 rel = MakeVec3(pos.x - obs.m_pos[idx].x, pos.y - obs.m_pos[idx].y, 0.0f);
    // Transform into box local frame (inverse RotZ)
    float lx =  c * rel.x + s * rel.y;
    float ly = -s * rel.x + c * rel.y;

    float nx = (std::fabs(lx) - 1000.0f) * (1.0f / 920.0f);
    float ny = (std::fabs(ly) - 250.0f)  * (1.0f / 1030.0f);

    float signX = (lx >= 0.0f) ? 1.0f : -1.0f;
    float signY = (ly >= 0.0f) ? 1.0f : -1.0f;

    float strength = 1.0f - Clamp(std::sqrt(nx * nx + ny * ny), -1.0f, 1.0f);
    cdc::Vector3 localDef = MakeVec3(signX * nx * 920.0f, signY * ny * 1030.0f, 0.0f);

    if (ny <= 0.0f) {
        strength = 1.0f - Clamp(nx, -1.0f, 1.0f);
        localDef = MakeVec3(signX, 0.0f, 0.0f);
    } else if (nx <= 0.0f) {
        strength = 1.0f - Clamp(ny, -1.0f, 1.0f);
        localDef = MakeVec3(0.0f, signY, 0.0f);
    }

    float len = Len2D(localDef);
    if (len > kEps) {
        localDef.x /= len;
        localDef.y /= len;
    }

    // Rotate back to world frame
    cdc::Vector3 worldDef = MakeVec3(
        c * localDef.x - s * localDef.y,
        s * localDef.x + c * localDef.y,
        0.0f);

    if (strength <= kEps) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }

    float mag = obs.m_div[idx] * obs.m_factorSqrt[idx] * strength;
    return MakeVec3(worldDef.x * mag, worldDef.y * mag, 0.0f);
}

// 0x004be500 (PDB: 0x004c0070)
bool EnemyRouting::GetLedgeGrabMove(EnemyTravelTask* outTask)
{
    if (m_plPath.m_index >= m_plPath.m_pathlength - 1) {
        return false;
    }
    int8_t segType = m_plPath.m_type[m_plPath.m_index];
    if (segType != 1 && segType != 2) {
        return false;
    }

    float distThresh = 100.0f;
    if (m_instance->characterProxy) {
        int proxyType = *reinterpret_cast<const int*>(
            reinterpret_cast<const uint8_t*>(m_instance->characterProxy) + 0x08);
        if (proxyType == 6) {
            distThresh = 160.0f;
        }
    }

    const cdc::Vector3& startPt = m_plPath.m_path[m_plPath.m_index];
    if (Dist2D(m_instance->position, startPt) > distThresh) {
        return false;
    }

    const cdc::Vector3& endPt = m_plPath.m_path[m_plPath.m_index + 1];
    outTask->m_start = startPt;
    outTask->m_end = endPt;
    outTask->m_task = (startPt.z <= endPt.z) ? TT_JUMPUP : TT_JUMPDOWN;
    outTask->m_dir = std::atan2(endPt.y - startPt.y, endPt.x - startPt.x) - kHalfPi;
    return true;
}

// 0x004be650 (PDB: 0x004c01c0)
bool EnemyRouting::GetDeflectedDirection(cdc::Vector3* outDir, const cdc::Vector3& pos,
                                         const cdc::Vector3& dir, const cdc::Vector3& fwd,
                                         const EnemyObstructions& obs, const cdc::Vector3& dest)
{
    cdc::Vector3 totalDef = GetTerrainObstacleDeflection(pos, dir);
    for (int i = 0; i < obs.m_count; ++i) {
        cdc::Vector3 d = obs.m_instance[i]
            ? GetBoxObstacleDeflection(obs, i, pos, dir, dest)
            : GetCircularObstacleDeflection(obs, i, pos, dir, fwd, dest);
        totalDef.x += d.x;
        totalDef.y += d.y;
        totalDef.z += d.z;
    }

    float defLen = Len2D(totalDef);
    if (defLen > kEps) {
        // Project out forward component
        float proj = Dot2D(fwd, totalDef);
        cdc::Vector3 lat = MakeVec3(totalDef.x - fwd.x * proj, totalDef.y - fwd.y * proj, 0.0f);
        float latLen = Len2D(lat);
        if (latLen > kEps) {
            lat.x = (lat.x / latLen) * defLen;
            lat.y = (lat.y / latLen) * defLen;
            outDir->x = dir.x + lat.x;
            outDir->y = dir.y + lat.y;
            outDir->z = dir.z;
            outDir->w = 0.0f;
            return true;
        }
    }

    *outDir = dir;
    m_ldirOld = MakeVec3(0.0f, 0.0f, 0.0f);
    return false;
}

// 0x004be810 (PDB: 0x004c0380)
bool EnemyRouting::GetTravelDirection(float* outAngle, float turnRate, float /*maxTurnRate*/,
                                      float dt, const Instance* ignoreInst)
{
    if (m_plPath.m_pathlength <= 1) {
        *outAngle = m_instance->rotation.z;
        return false;
    }

    cdc::Vector3 toDest = MakeVec3(
        m_plPath.m_dest.x - m_instance->position.x,
        m_plPath.m_dest.y - m_instance->position.y,
        0.0f);
    float dist = Len2D(toDest);
    if (dist <= 50.0f) {
        *outAngle = m_instance->rotation.z;
        return false;
    }

    cdc::Vector3 desiredDir = MakeVec3(toDest.x / dist, toDest.y / dist, 0.0f);

    // Local forward vector based on m_travelDir
    float yaw = m_instance->rotation.z;
    if (m_travelDir == 2) {
        yaw += kPi;
    } else if (m_travelDir == 3) {
        yaw += kHalfPi;
    } else if (m_travelDir == 4) {
        yaw -= kHalfPi;
    }
    cdc::Vector3 fwd = MakeVec3(std::sin(yaw), -std::cos(yaw), 0.0f);

    EnemyObstructions obs;
    GetLocalObstructions(&obs, m_instance, ignoreInst);

    const cdc::Vector3& finalDest = m_plPath.m_path[m_plPath.m_pathlength - 1];
    m_isBlocked = false;
    if (IsPositionBlocked(obs, finalDest) && Dist2D(finalDest, m_instance->position) < 480.0f) {
        m_isBlocked = true;
    }

    cdc::Vector3 deflectedDir;
    bool deflected = GetDeflectedDirection(&deflectedDir, m_instance->position, desiredDir, fwd, obs, finalDest);

    // Shift 15-frame history buffer
    for (int i = 14; i > 0; --i) {
        m_ldirHistory[i] = m_ldirHistory[i - 1];
    }
    m_ldirHistory[0] = deflectedDir;

    if (deflected) {
        cdc::Vector3 avg = MakeVec3(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < 15; ++i) {
            avg.x += m_ldirHistory[i].x;
            avg.y += m_ldirHistory[i].y;
            avg.z += m_ldirHistory[i].z;
        }
        deflectedDir = MakeVec3(avg.x / 15.0f, avg.y / 15.0f, avg.z / 15.0f);
    }

    m_ldirOld = deflectedDir;
    float angle = std::atan2(deflectedDir.y, deflectedDir.x) - kHalfPi;

    float distFromStart = Dist2D(m_instance->position, m_plPath.m_path[0]);
    if (deflected) {
        if (distFromStart > 10.0f) {
            if (m_oldAngle <= kMaxFloat) {
                float delta = WrapAngleSigned(angle - m_oldAngle);
                float maxStep = turnRate * dt * kDegToRad;
                delta = Clamp(delta, -maxStep, maxStep);
                angle = m_oldAngle + delta;
            }
        } else {
            m_ldirOld = MakeVec3(0.0f, 0.0f, 0.0f);
        }
    }

    *outAngle = angle;
    m_oldAngle = angle;
    CheckForSolidCollisionInFrontOfUs(dt);
    return true;
}

// 0x004bec20 (PDB: 0x004c0790)
void EnemyRouting::GetTravelTask(EnemyTravelTask* outTask, float turnRate, float maxTurnRate,
                                 float dt, const Instance* ignoreInst)
{
    outTask->m_task = TT_NONE;
    if (!m_flags.IsFlagOn(0) || m_flags.IsFlagOn(1)) {
        return;
    }
    if (EndOfRoute()) {
        outTask->m_task = TT_ENDOFROUTE;
        return;
    }

    IncrementPolyLinePath(1);
    if (GetLedgeGrabMove(outTask)) {
        return;
    }

    bool moving = GetTravelDirection(&outTask->m_dir, turnRate, maxTurnRate, dt, ignoreInst);
    outTask->m_task = moving ? TT_MOVEINDIR : TT_TURNTODIR;
}

// 0x004beca0 (PDB: 0x004c0810)
void ENEMY_InitNavigation()
{
    g_enemyNavUnitData = new (std::nothrow) EnemyNavigationUnitData();
}
