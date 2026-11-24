#include "game/enemy/enemydata.h"

#include "game/Stream/AttackWave.h"
#include "game/Stream/stream.h"
#include "game/enemy/enemyapi.h"
#include "game/instance.h"
#include "game/obtable.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

extern Instance* s_playerInstance;      // 0x010e52bc
extern float s_timeScale;               // 0x010e53d8
extern void INSTANCE_ClearHandle(InstanceHandle* handle, Instance* inst);               // 0x00455450
extern bool STREAM_GetPMarkerPos(cdc::Vector3* outPos, int markerID, int unitID);       // 0x005cf6a0
extern bool STREAM_GetPMarkerRot(cdc::Euler* outRot, int markerID, int unitID);         // 0x005cf740
extern void GEOM_SetCollisionEnabled(void* geom, bool enabled);                         // 0x00508820

// Retail global enemy timers: 0x00f16130, 0x00f16138
EnemyTime g_enemyCurrentTime;
EnemyTime g_enemyRealTime;

namespace {

// ============================================================================
// ForceMonsterData (0x190), ForceMonsterReduxData (0x24),
// SeaSerpentData (0xb0), TrainingDummyData (0x0c)
// ============================================================================
struct alignas(16) ForceMonsterTeslaCoilItem {
    bool m_isValid;             // 0x00
    uint8_t m_pad01[15];        // 0x01
    cdc::Vector3 m_pos0;        // 0x10
    cdc::Vector3 m_pos1;        // 0x20
};
static_assert(sizeof(ForceMonsterTeslaCoilItem) == 0x30, "ForceMonsterTeslaCoilItem size");

struct alignas(16) ForceMonsterTeleportItem {
    bool m_isValid;             // 0x00
    uint8_t m_pad01[15];        // 0x01
    cdc::Vector3 m_pos;         // 0x10
    float m_fwdAngle;           // 0x20
    uint8_t m_pad24[12];        // 0x24
};
static_assert(sizeof(ForceMonsterTeleportItem) == 0x30, "ForceMonsterTeleportItem size");

struct alignas(16) ForceMonsterData {
    ForceMonsterTeslaCoilItem m_teslaCoilData[4];   // 0x000
    ForceMonsterTeleportItem m_teleportData[4];     // 0x0c0
    float m_healthBarFraction;                      // 0x180
    int16_t m_pushEventTriggerID;                   // 0x184
    int16_t m_pullEventTriggerID;                   // 0x186
    int16_t m_wallEventTriggerID;                   // 0x188
    int16_t m_coilEventTriggerID;                   // 0x18a
    int16_t m_coilReturnEventTriggerID;             // 0x18c
    uint16_t m_pad18e;                              // 0x18e

    // 0x004ace50 (PDB: 0x004ae9f0)
    void RelocateCoords(const cdc::Vector3& offset)
    {
        for (int i = 0; i < 4; ++i) {
            if (m_teslaCoilData[i].m_isValid) {
                m_teslaCoilData[i].m_pos0 = m_teslaCoilData[i].m_pos0 + offset;
                m_teslaCoilData[i].m_pos1 = m_teslaCoilData[i].m_pos1 + offset;
            }
            if (m_teleportData[i].m_isValid) {
                m_teleportData[i].m_pos = m_teleportData[i].m_pos + offset;
            }
        }
    }
};
static_assert(sizeof(ForceMonsterData) == 0x190, "ForceMonsterData size");

struct ForceMonsterReduxData {
    int m_numHits;                      // 0x00
    int m_realHits;                     // 0x04
    EnemyTime m_startHealthBar;         // 0x08
    EnemyTime m_startAmandaFadeTime;    // 0x10
    int m_amandaFadeTime;               // 0x18
    float m_amandaStartFadeValue;       // 0x1c
    bool m_interacted;                  // 0x20
    bool m_amandaFadeOut;               // 0x21
    uint16_t m_pad22;                   // 0x22
};
static_assert(sizeof(ForceMonsterReduxData) == 0x24, "ForceMonsterReduxData size");

struct alignas(16) SeaSerpentData {
    cdc::Vector3 m_targetPos;           // 0x00
    cdc::Euler m_targetRot;             // 0x10
    int m_unitID;                       // 0x20
    int m_investigateArea;              // 0x24
    int m_tryInvestigateArea;           // 0x28
    int m_blockAttackTime;              // 0x2c
    void* m_solver;                     // 0x30
    void* m_htSolver;                   // 0x34
    float m_lastDamage;                 // 0x38
    float m_lastForce;                  // 0x3c
    int m_lastAngle;                    // 0x40
    int m_lastStrikeTime;               // 0x44
    void* m_lastRange;                  // 0x48
    void* m_obStickySpitData;           // 0x4c
    void* m_obSweepStrikeData;          // 0x50
    void* m_obTargetedStrikeData;       // 0x54
    void* m_lastAttackWarnAnim;         // 0x58
    void* m_lastAttackAnim;             // 0x5c
    void* m_lastSubmergeAnim;           // 0x60
    void* m_lastSurfaceAnim;            // 0x64
    void* m_IKAnimComponent;            // 0x68
    cdc::Matrix* m_IKMatrixList;        // 0x6c
    cdc::Quat* m_IKSrcQuatList;         // 0x70
    cdc::Quat* m_IKTSQuatList;          // 0x74
    cdc::Quat* m_IKDstQuatList;         // 0x78
    EnemyTime m_IKStartRampTime;        // 0x7c
    EnemyTime m_IKEndRampTime;          // 0x84
    float m_IKRampLastFactor;           // 0x8c
    BaseInstance* m_lastShotByPlayer;   // 0x90
    EnemyTime m_lastSurfaceTime;        // 0x94
    bool m_tsOut;                       // 0x9c
    bool m_headTrack;                   // 0x9d
    bool m_atLeft;                      // 0x9e
    bool m_facingForward;               // 0x9f
    bool m_grabAndThrow;                // 0xa0
    bool m_grabAndThrowKilledPlayer;    // 0xa1
    bool m_blockGrabAndThrow;           // 0xa2
    bool m_broken[4];                   // 0xa3
    uint8_t m_padA7[9];                 // 0xa7

    // 0x004ae1d0 (PDB: 0x004afd70)
    void RelocateCoords(const cdc::Vector3& offset)
    {
        m_targetPos = m_targetPos + offset;
    }
};
static_assert(sizeof(SeaSerpentData) == 0xb0, "SeaSerpentData size");

struct TrainingDummyData {
    int16_t m_marioEventTriggerID;          // 0x00
    int16_t m_jumpKickEventTriggerID;       // 0x02
    int16_t m_jackieChanEventTriggerID;     // 0x04
    int16_t m_groinKickEventTriggerID;      // 0x06
    int16_t m_grappleEventTriggerID;        // 0x08
    int16_t m_slideTackleEventTriggerID;    // 0x0a
};
static_assert(sizeof(TrainingDummyData) == 0x0c, "TrainingDummyData size");

// ============================================================================
// DropObjectTracker (0x140)
// ============================================================================
struct DropObjectTracker {
    static const int kMaxDrops = 20;

    InstanceHandle m_dropInstance[kMaxDrops];   // 0x000
    EnemyTime m_dropTime[kMaxDrops];            // 0x0a0

    void Create()
    {
        for (int i = 0; i < kMaxDrops; ++i) {
            INSTANCE_ClearHandle(&m_dropInstance[i], nullptr);
            m_dropTime[i] = EnemyTime();
        }
    }

    void Clean()
    {
        for (int i = 0; i < kMaxDrops; ++i) {
            if (!m_dropInstance[i].Get()) {
                m_dropInstance[i].Set(nullptr);
            }
        }
    }

    void ReplaceOldest(Instance* inst)
    {
        Clean();
        int oldestIdx = 0;
        for (int i = 0; i < kMaxDrops; ++i) {
            if (!m_dropInstance[i].Get()) {
                m_dropInstance[i].Set(inst);
                m_dropTime[i] = g_enemyCurrentTime;
                return;
            }
            if (m_dropTime[i].m_time[1] < m_dropTime[oldestIdx].m_time[1] ||
                (m_dropTime[i].m_time[1] == m_dropTime[oldestIdx].m_time[1] &&
                 m_dropTime[i].m_time[0] < m_dropTime[oldestIdx].m_time[0])) {
                oldestIdx = i;
            }
        }
        Instance* old = m_dropInstance[oldestIdx].Get();
        if (old) {
            INSTANCE_KillInstance(old);
        }
        m_dropInstance[oldestIdx].Set(inst);
        m_dropTime[oldestIdx] = g_enemyCurrentTime;
    }

    void Remove(Instance* inst)
    {
        for (int i = 0; i < kMaxDrops; ++i) {
            if (m_dropInstance[i].Get() == inst) {
                INSTANCE_ClearHandle(&m_dropInstance[i], nullptr);
                return;
            }
        }
    }
};
static_assert(sizeof(DropObjectTracker) == 0x140, "DropObjectTracker size");

DropObjectTracker* s_dropObjectTracker = nullptr;

// ============================================================================
// BarksObjectTracker (0x120)
// ============================================================================
struct BarksObjectTracker {
    static const int kMaxObjects = 4;
    static const int kMaxSets = 16;

    int m_objectID[kMaxObjects];                    // 0x000
    int m_maxNumSets[kMaxObjects];                  // 0x010
    int m_barksSetCount[kMaxObjects][kMaxSets];     // 0x020

    BarksObjectTracker()
    {
        std::memset(this, 0, sizeof(*this));
    }

    int AddAndGetSetIdx(int objectID, int numSets)
    {
        if (numSets <= 0) {
            return -1;
        }
        if (numSets > kMaxSets) {
            numSets = kMaxSets;
        }

        int slot = -1;
        for (int i = 0; i < kMaxObjects; ++i) {
            if (m_objectID[i] == objectID) {
                slot = i;
                break;
            }
            if (slot == -1 && m_objectID[i] == 0) {
                slot = i;
            }
        }
        if (slot == -1) {
            return 0;
        }

        if (m_objectID[slot] == 0) {
            m_objectID[slot] = objectID;
            m_maxNumSets[slot] = numSets;
            std::memset(m_barksSetCount[slot], 0, sizeof(m_barksSetCount[slot]));
        }

        int bestIdx = 0;
        for (int s = 1; s < m_maxNumSets[slot]; ++s) {
            if (m_barksSetCount[slot][s] < m_barksSetCount[slot][bestIdx]) {
                bestIdx = s;
            }
        }
        ++m_barksSetCount[slot][bestIdx];
        return bestIdx;
    }

    void Remove(int objectID, int setIdx)
    {
        if (setIdx < 0 || setIdx >= kMaxSets) {
            return;
        }
        for (int i = 0; i < kMaxObjects; ++i) {
            if (m_objectID[i] == objectID) {
                if (m_barksSetCount[i][setIdx] > 0) {
                    --m_barksSetCount[i][setIdx];
                }
                int sum = 0;
                for (int s = 0; s < m_maxNumSets[i]; ++s) {
                    sum += m_barksSetCount[i][s];
                }
                if (sum == 0) {
                    m_objectID[i] = 0;
                    m_maxNumSets[i] = 0;
                }
                return;
            }
        }
    }
};
static_assert(sizeof(BarksObjectTracker) == 0x120, "BarksObjectTracker size");

BarksObjectTracker* s_barksObjectTracker = nullptr;

// ============================================================================
// EnemyFireTeamTracker (0x7e0)
// ============================================================================
struct EnemyFireTeamTracker {
    static const int kMaxTeams = 24;
    static const int kMaxMembers = 4;

    struct EnemyFireTeamTrackerData {
        int m_numInstances;                     // 0x00
        Instance* m_instance[kMaxMembers];      // 0x04
        float m_leaderRadius;                   // 0x14
        int m_leftFlankBlockerID;               // 0x18
        int m_rightFlankBlockerID;              // 0x1c
        int m_advanceBlockerID;                 // 0x20
        int m_backBlockerID;                    // 0x24
        int m_closeBlockerID;                   // 0x28
        EnemyTime m_leftFlankBlockedUntil;      // 0x2c
        EnemyTime m_rightFlankBlockedUntil;     // 0x34
        EnemyTime m_advanceBlockedUntil;        // 0x3c
        EnemyTime m_backBlockedUntil;           // 0x44
        EnemyTime m_closeBlockedUntil;          // 0x4c
    };

    EnemyFireTeamTrackerData m_fireTeamData[kMaxTeams];

    EnemyFireTeamTracker() : m_fireTeamData() {}

    static bool IsBlocked(int blockerID, const EnemyTime& until, Instance* inst)
    {
        if (blockerID == 0 || (inst && blockerID == inst->instanceID)) {
            return false;
        }
        if (g_enemyCurrentTime.m_time[1] < until.m_time[1]) {
            return true;
        }
        return g_enemyCurrentTime.m_time[1] == until.m_time[1] &&
               g_enemyCurrentTime.m_time[0] < until.m_time[0];
    }

    int AddToTeam(Instance* inst, int teamID)
    {
        if (teamID < 0 || teamID >= kMaxTeams) {
            return -1;
        }
        EnemyFireTeamTrackerData& team = m_fireTeamData[teamID];
        for (int i = 0; i < team.m_numInstances; ++i) {
            if (team.m_instance[i] == inst) {
                return teamID;
            }
        }
        if (team.m_numInstances >= kMaxMembers) {
            return -1;
        }
        team.m_instance[team.m_numInstances++] = inst;
        return teamID;
    }

    void RemoveFromTeam(Instance* inst, int teamID)
    {
        if (teamID < 0 || teamID >= kMaxTeams) {
            return;
        }
        EnemyFireTeamTrackerData& team = m_fireTeamData[teamID];
        for (int i = 0; i < team.m_numInstances; ++i) {
            if (team.m_instance[i] == inst) {
                for (int j = i + 1; j < team.m_numInstances; ++j) {
                    team.m_instance[j - 1] = team.m_instance[j];
                }
                team.m_instance[--team.m_numInstances] = nullptr;
                break;
            }
        }
    }

    void SetTeamLeader(Instance* leader, int teamID, float radius)
    {
        if (teamID < 0 || teamID >= kMaxTeams) {
            return;
        }
        EnemyFireTeamTrackerData& team = m_fireTeamData[teamID];
        team.m_leaderRadius = radius;
        for (int i = 0; i < team.m_numInstances; ++i) {
            if (team.m_instance[i] == leader && i != 0) {
                team.m_instance[i] = team.m_instance[0];
                team.m_instance[0] = leader;
                break;
            }
        }
    }
};
static_assert(sizeof(EnemyFireTeamTracker::EnemyFireTeamTrackerData) == 0x54, "EnemyFireTeamTrackerData size");
static_assert(sizeof(EnemyFireTeamTracker) == 0x7e0, "EnemyFireTeamTracker size");

EnemyFireTeamTracker* s_fireTeamTracker = nullptr;

inline double EnemyTimeToDouble(const EnemyTime& t)
{
    return static_cast<double>(t.m_time[1]) + static_cast<double>(t.m_time[0]) * (1.0 / 1048576.0);
}

} // namespace

// ============================================================================
// EnemyTime
// ============================================================================

// 0x004ab770 (PDB: 0x004ad310)
void EnemyTime::AddTime(unsigned int ticks)
{
    m_time[1] += ticks;
}

// 0x004ab780 (PDB: 0x004ad320)
void EnemyTime::UpdateTime(float delta)
{
    const uint32_t whole = static_cast<uint32_t>(delta);
    const float frac = delta - static_cast<float>(whole);
    const uint32_t fracTicks = static_cast<uint32_t>(frac * 1048576.0f);
    const uint32_t accum = m_time[0] + fracTicks;
    m_time[1] += whole + (accum >> 20);
    m_time[0] = accum & 0xfffffu;
}

// 0x004ab7e0 (PDB: 0x004ad380)
bool EnemyTime::MultAfter(const EnemyTime& base, unsigned int interval) const
{
    if (interval == 0) {
        return false;
    }
    if (m_time[1] < base.m_time[1]) {
        return false;
    }
    return ((m_time[1] - base.m_time[1]) % interval) == 0;
}

// 0x004aeb90 (PDB: 0x004b0730)
float EnemyTime::ParamBetween(const EnemyTime& start, const EnemyTime& end) const
{
    const double s = EnemyTimeToDouble(start);
    const double e = EnemyTimeToDouble(end);
    const double cur = EnemyTimeToDouble(*this);
    if (e <= s) {
        return (cur >= e) ? 1.0f : 0.0f;
    }
    const double t = (cur - s) / (e - s);
    if (t <= 0.0) {
        return 0.0f;
    }
    if (t >= 1.0) {
        return 1.0f;
    }
    return static_cast<float>(t);
}

// 0x004ad120 (PDB: 0x004aecc0)
void ENEMY_ResetGlobalTime()
{
    g_enemyCurrentTime = EnemyTime();
    g_enemyRealTime = EnemyTime();
}

// ============================================================================
// EnemySenseHandle
// ============================================================================

// 0x004aa190 (PDB: 0x004abd30)
EnemySense* EnemySenseHandle::GetSense() const
{
    if (m_sense && m_sense->m_targetID == m_instanceID) {
        return m_sense;
    }
    return nullptr;
}

// ============================================================================
// EnemyExtraData
// ============================================================================

// 0x004ab660 (PDB: 0x004ad200)
void* EnemyExtraData::CreateForceMonsterData()
{
    auto* data = static_cast<ForceMonsterData*>(std::calloc(1, sizeof(ForceMonsterData)));
    m_extraData = data;
    m_extraDataType = 0;
    return data;
}

// 0x004ab6c0 (PDB: 0x004ad260)
void* EnemyExtraData::GetForceMonsterData()
{
    return (m_extraDataType == 0) ? m_extraData : nullptr;
}

// 0x004ad3f0 (PDB: 0x004aef90)
void* EnemyExtraData::CreateSeaSerpentData()
{
    auto* data = static_cast<SeaSerpentData*>(std::calloc(1, sizeof(SeaSerpentData)));
    m_extraData = data;
    m_extraDataType = 1;
    return data;
}

// 0x004ab6d0 (PDB: 0x004ad270)
void* EnemyExtraData::GetSeaSerpentData()
{
    return (m_extraDataType == 1) ? m_extraData : nullptr;
}

// 0x004ab6e0 (PDB: 0x004ad280)
void* EnemyExtraData::CreateForceMonsterReduxData()
{
    auto* data = static_cast<ForceMonsterReduxData*>(std::calloc(1, sizeof(ForceMonsterReduxData)));
    m_extraData = data;
    m_extraDataType = 2;
    return data;
}

// 0x004ab730 (PDB: 0x004ad2d0)
void* EnemyExtraData::GetForceMonsterReduxData()
{
    return (m_extraDataType == 2) ? m_extraData : nullptr;
}

// 0x004ab740 (PDB: 0x004ad2e0)
void* EnemyExtraData::CreateTrainingDummyData()
{
    auto* data = static_cast<TrainingDummyData*>(std::calloc(1, sizeof(TrainingDummyData)));
    m_extraData = data;
    m_extraDataType = 3;
    return data;
}

// 0x004ab760 (PDB: 0x004ad300)
void* EnemyExtraData::GetTrainingDummyData()
{
    return (m_extraDataType == 3) ? m_extraData : nullptr;
}

// ============================================================================
// EnemyObjectDataControl & Check
// ============================================================================

// 0x004ac830 (PDB: 0x004ae3d0)
bool ENEMY_CheckEnemyObjectData(Instance* inst)
{
    return inst && inst->data != nullptr;
}

// 0x004aeb30 (PDB: 0x004ac3c0)
void EnemyObjectDataControl::SetInitialObjectData(Instance* inst)
{
    if (!inst || !inst->data) {
        m_objectData = nullptr;
        m_age = 0;
        return;
    }
    // Primary DTP EnemyObjectData pointer lives at inst->data + 0x0c
    m_objectData = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(inst->data) + 0x0c);
    m_age = 0;
}

// 0x004aa8f0 (PDB: 0x004ac490)
void* EnemyObjectDataControl::GetEnemyObjectWeaponData(void* objData)
{
    if (!objData) {
        return nullptr;
    }
    return *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(objData) + 0x08);
}

// 0x004ab090
void* EnemyObjectDataControl::GetEnemyObjectMoveData(void* objData)
{
    if (!objData) {
        return nullptr;
    }
    return *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(objData) + 0x48);
}

// 0x004ab540
void* EnemyObjectDataControl::GetEnemyObjectForceMonsterData(void* objData)
{
    if (!objData) {
        return nullptr;
    }
    return *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(objData) + 0x70);
}

// ============================================================================
// EnemyWeapon / EnemyHealthPack / EnemyFirstThings / EnemyProxyAdjust
// ============================================================================

EnemyWeapon::EnemyWeapon(Instance* inst)
    : m_instance(inst)
    , m_weaponObjectID(-1)
    , m_weaponJoint(0)
    , m_dropImpulse(1.0f)
    , m_weaponInstance(nullptr)
    , m_weaponInstanceID(0)
    , m_hide(false)
{
    m_complete = true;
    m_cost = 1.0f;
}

// 0x004abd30 (PDB: 0x004ad8d0)
void EnemyWeapon::Init(int objectID, int joint, float dropImpulse)
{
    m_weaponObjectID = objectID;
    m_weaponJoint = joint;
    m_dropImpulse = dropImpulse;
    ENEMY_AddToProcessList(m_instance, this, kEnemyProcList_Main);
}

// 0x004abd60 (PDB: 0x004ad900)
void EnemyWeapon::Update()
{
    if (m_handle.m_list) {
        m_handle.m_list->Remove(this);
    }
}

// 0x004ad950 (PDB: 0x004af4f0)
void EnemyWeapon::Drop(bool immediate)
{
    if (!m_weaponInstance) {
        return;
    }
    if (immediate) {
        INSTANCE_KillInstance(m_weaponInstance);
    }
    m_weaponInstance = nullptr;
    m_weaponInstanceID = 0;
}

EnemyHealthPack::EnemyHealthPack(Instance* inst)
    : m_instance(inst)
    , m_healthPackObjectID(-1)
    , m_healthPackJoint(0)
    , m_dropImpulse(1.0f)
    , m_healthPackInstance(nullptr)
    , m_healthPackInstanceID(0)
{
    m_complete = true;
    m_cost = 1.0f;
}

// 0x004adb00 (PDB: 0x004af670)
void EnemyHealthPack::Init(bool /*force*/)
{
}

// 0x004abe50 (PDB: 0x004ad9f0)
void EnemyHealthPack::Update()
{
    if (m_handle.m_list) {
        m_handle.m_list->Remove(this);
    }
}

// 0x004adc00 (PDB: 0x004af770)
void EnemyHealthPack::Drop(bool immediate)
{
    if (!m_healthPackInstance) {
        return;
    }
    if (immediate) {
        INSTANCE_KillInstance(m_healthPackInstance);
    }
    m_healthPackInstance = nullptr;
    m_healthPackInstanceID = 0;
}

EnemyFirstThings::EnemyFirstThings(Instance* inst)
    : m_instance(inst)
{
    m_complete = true;
    m_cost = 0.0f;
    ENEMY_AddToProcessList(inst, this, kEnemyProcList_Main);
}

// 0x004b1220 (PDB: 0x004b2dc0)
void EnemyFirstThings::Update()
{
}

EnemyProxyAdjust::EnemyProxyAdjust(Instance* inst)
    : m_instance(inst)
{
    m_complete = true;
    m_cost = 0.0f;
    ENEMY_AddToProcessList(inst, this, kEnemyAfterAnimProcList_ProxyAdjust);
}

// 0x004b09f0 (PDB: 0x004b2590)
void EnemyProxyAdjust::Update()
{
}

EnemySensesPositionUpdate::EnemySensesPositionUpdate(Instance* inst)
    : m_instance(inst)
{
    m_complete = true;
    m_cost = 0.0f;
    ENEMY_AddToProcessList(inst, this, kEnemyProcList_Main);
}

void EnemySensesPositionUpdate::Update()
{
}

EnemyBehaviorControl::EnemyBehaviorControl(Instance* inst)
    : m_flags(0)
    , m_instance(inst)
    , m_treeData(nullptr)
    , m_root(nullptr)
    , m_currentBehavior(nullptr)
    , m_currentStateSystemBehavior(nullptr)
    , m_switchBehavior(nullptr)
    , m_switchRequestBehavior(nullptr)
{
    m_complete = true;
    m_cost = 1.0f;
}

// ============================================================================
// EnemyAttackWave / EnemyCombat / EnemyFireTeam / EnemyBarksData /
// EnemyCheckedProjectileList / EnemyTacticTracker
// ============================================================================

// 0x004ab850 (PDB: 0x004ad3f0)
void EnemyAttackWave::RemoveFromAttackWave(Instance* inst)
{
    if (m_waveID != 0xffffffffu) {
        STREAM_RemoveFromAttackWave(inst, m_waveID);
        m_waveID = 0xffffffffu;
    }
}

// 0x004aba00 (PDB: 0x004ad5a0)
void EnemyCombat::ClearLastMovePos()
{
    for (int i = 0; i < 8; ++i) {
        m_lastMovePos[i] = cdc::Vector3::Make(1.0e30f, 1.0e30f, 1.0e30f, 0.0f);
    }
    m_currMovePos = 0;
}

EnemyFireTeam::EnemyFireTeam(Instance* inst)
    : m_fireTeamID(-1)
    , m_instance(inst)
    , m_leaderID(0)
{
    m_complete = true;
    m_cost = 1.0f;
}

// 0x004af6c0 (PDB: 0x004b1260)
void EnemyFireTeam::Update()
{
}

// 0x004abf40 (PDB: 0x004adae0)
void EnemyFireTeam::RemoveFromTeam()
{
    if (s_fireTeamTracker && m_fireTeamID >= 0) {
        s_fireTeamTracker->RemoveFromTeam(m_instance, m_fireTeamID);
        m_fireTeamID = -1;
    }
}

// 0x004ac670 (PDB: 0x004ae210)
void EnemyBarksData::Remove()
{
    if (s_barksObjectTracker && m_barksIndex >= 0) {
        s_barksObjectTracker->Remove(m_barksObjectID, m_barksIndex);
    }
    m_barksMain = nullptr;
    m_barks = nullptr;
    m_barksObjectID = 0;
    m_barksIndex = -1;
}

// 0x004acaf0 (PDB: 0x004ae690)
EnemyCheckedProjectileList::EnemyCheckedProjectileList()
    : m_currCheckedProjectile(0)
{
    for (int i = 0; i < 4; ++i) {
        INSTANCE_ClearHandle(&m_checkedProjectile[i], nullptr);
    }
}

// 0x004adfb0 (PDB: 0x004afb50)
EnemyTacticTracker::EnemyTacticTracker(Instance* inst)
    : m_instance(inst)
    , m_tacticBits(0)
    , m_lastCWTime(0)
    , m_lastCCWTime(0)
    , m_lastApproachTime(0)
    , m_lastRetreatTime(0)
    , m_lastSeenTime(0)
    , m_posHistoryIndex(0)
    , m_targetPosHistoryIndex(0)
    , m_reversalHistoryIndex(0)
    , m_localAimLag(0.0f)
    , m_enterLOSLag(0.0f)
    , m_enterLOSDecayRate(0.0f)
{
    m_complete = true;
    m_cost = 1.0f;
    m_target.m_sense = nullptr;
    m_target.m_instanceID = 0;
    m_lastSeenTargetPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_avgTargetVel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    std::memset(m_reversalHistory, 0, sizeof(m_reversalHistory));
    ENEMY_AddToProcessList(inst, this, kEnemyProcList_Tactic);
}

// 0x004afa10 (PDB: 0x004b15b0)
void EnemyTacticTracker::Update()
{
}

// ============================================================================
// EnemyData::RelocateCoords
// ============================================================================

// 0x004b4160 (PDB: 0x004b5d00)
void EnemyData::RelocateCoords(const cdc::Vector3& offset)
{
    for (int i = 0; i < m_combat.m_numMovePosLimits; ++i) {
        m_combat.m_movePosLimitPos[i] = m_combat.m_movePosLimitPos[i] + offset;
    }
    for (int i = 0; i < m_combat.m_numPlaneMovePosLimits; ++i) {
        m_combat.m_planeMovePosLimitPos[i] = m_combat.m_planeMovePosLimitPos[i] + offset;
    }
    for (int i = 0; i < m_combat.m_numRunAndGunPos; ++i) {
        m_combat.m_runAndGunPos[i] = m_combat.m_runAndGunPos[i] + offset;
    }
    for (int i = 0; i < m_patrolPath.m_numPatrolPos; ++i) {
        m_patrolPath.m_patrolPos[i] = m_patrolPath.m_patrolPos[i] + offset;
        m_patrolPath.m_patrolLookPos[i] = m_patrolPath.m_patrolLookPos[i] + offset;
    }

    if (m_extraData.m_extraDataType == 0) {
        auto* fm = static_cast<ForceMonsterData*>(m_extraData.GetForceMonsterData());
        if (fm) {
            fm->RelocateCoords(offset);
        }
    } else if (m_extraData.m_extraDataType == 1) {
        auto* ss = static_cast<SeaSerpentData*>(m_extraData.GetSeaSerpentData());
        if (ss) {
            ss->RelocateCoords(offset);
        }
    }
}

// ============================================================================
// Global Tracker & Proxy Helpers
// ============================================================================

// 0x004ac860 (PDB: 0x004ae400)
void ENEMY_InitBarksObjectTracker()
{
    if (!s_barksObjectTracker) {
        s_barksObjectTracker = new BarksObjectTracker();
    }
}

// 0x004ac8a0 (PDB: 0x004ae440)
void ENEMY_InitDropObjectTracker()
{
    if (!s_dropObjectTracker) {
        s_dropObjectTracker = new DropObjectTracker();
    }
    s_dropObjectTracker->Create();
}

// 0x004ac8b0 (PDB: 0x004ae450)
void ENEMY_ReplaceOldestInDropObjectTracker(Instance* inst)
{
    if (s_dropObjectTracker) {
        s_dropObjectTracker->ReplaceOldest(inst);
    }
}

// 0x004ac8d0 (PDB: 0x004ae470)
void ENEMY_RemoveFromDropObjectTracker(Instance* inst)
{
    if (s_dropObjectTracker) {
        s_dropObjectTracker->Remove(inst);
    }
}

// 0x004ae1f0 (PDB: 0x004afd90)
void ENEMY_InitFireTeams()
{
    if (!s_fireTeamTracker) {
        s_fireTeamTracker = new EnemyFireTeamTracker();
    }
}

// 0x004ae560 (PDB: 0x004b0100)
void ENEMY_InitCharacterProxy(Instance* /*inst*/)
{
}

// 0x004ae7d0 (PDB: 0x004b0370)
void ENEMY_RemoveCharacterProxy(Instance* /*inst*/)
{
}

// 0x004ae820 (PDB: 0x004b03c0)
void ENEMY_KillCharacterProxy(Instance* /*inst*/)
{
}

// 0x004ae840 (PDB: 0x004b03e0)
void ENEMY_TurnOnProxyCollision(Instance* /*inst*/)
{
}

// 0x004ae870 (PDB: 0x004b0410)
void ENEMY_TurnOffProxyCollision(Instance* /*inst*/)
{
}

// 0x004ae8a0 (PDB: 0x004b0440)
void ENEMY_TurnOffAnimatedGeomCollision(Instance* inst)
{
    if (!inst || !inst->animatedGeoms) {
        return;
    }
    struct PhysCompView {
        void* geoms[40];
        int numGeoms;
    };
    const auto* pc = reinterpret_cast<const PhysCompView*>(inst->animatedGeoms);
    for (int i = 0; i < pc->numGeoms; ++i) {
        GEOM_SetCollisionEnabled(pc->geoms[i], false);
    }
}

// 0x004b0950 (PDB: 0x004b24f0)
void ENEMY_TurnOnAnimatedGeomCollision(Instance* inst)
{
    if (!inst || !inst->animatedGeoms) {
        return;
    }
    struct PhysCompView {
        void* geoms[40];
        int numGeoms;
    };
    const auto* pc = reinterpret_cast<const PhysCompView*>(inst->animatedGeoms);
    for (int i = 0; i < pc->numGeoms; ++i) {
        GEOM_SetCollisionEnabled(pc->geoms[i], true);
    }
}

// 0x004b05b0 (PDB: 0x004b2150)
void ENEMY_ProcessIntroData(Instance* /*inst*/)
{
}
