#include "game/enemy/enemymove.h"

#include <cmath>
#include <cstring>

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Physics/MultibodyClient.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemymessage.h"
#include "game/enemy/enemyprocess.h"
#include "game/instance.h"
#include "game/Stream/stream.h"

extern BaseInstance* INSTANCE_GetHandle(const InstanceHandle* handle);

namespace {

static inline cdc::Vector3 VecAdd(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return cdc::Vector3::Make(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline cdc::Vector3 VecSub(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return cdc::Vector3::Make(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline cdc::Vector3 VecScale(const cdc::Vector3& v, float s)
{
    return cdc::Vector3::Make(v.x * s, v.y * s, v.z * s);
}

static inline float VecDot(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline float VecLen(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline float VecDistSq(const cdc::Vector3& a, const cdc::Vector3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// 0x004b8ce0 (PDB: 0x004ba850 / cdc::IsPointInsideBox)
static bool IsPointInsideBox(const cdc::Vector3& pt, const cdc::Vector3& boxMin, const cdc::Vector3& boxMax)
{
    return pt.x >= boxMin.x && pt.x <= boxMax.x &&
           pt.y >= boxMin.y && pt.y <= boxMax.y &&
           pt.z >= boxMin.z && pt.z <= boxMax.z;
}

// ============================================================================
// EnemyInstanceTracker (0x010fe074)
// Tracks active enemy instances for spatial queries and broadcasts.
// ============================================================================
class EnemyInstanceTracker {
public:
    static const int kMaxInstances = 128;

    int m_count;
    int m_iterIndex;
    float m_iterRadiusSq;
    cdc::Vector3 m_iterOrigin;
    Instance* m_iterIgnore;
    Instance* m_instances[kMaxInstances];
    cdc::Vector3 m_positions[kMaxInstances];

    // 0x004bb5d0 (PDB: 0x004bd140)
    EnemyInstanceTracker()
        : m_count(0)
        , m_iterIndex(0)
        , m_iterRadiusSq(0.0f)
        , m_iterOrigin(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_iterIgnore(nullptr)
    {
        std::memset(m_instances, 0, sizeof(m_instances));
        std::memset(m_positions, 0, sizeof(m_positions));
    }

    int FindIndex(Instance* inst) const
    {
        for (int i = 0; i < m_count; ++i) {
            if (m_instances[i] == inst) {
                return i;
            }
        }
        return -1;
    }

    // 0x004b8e30 (PDB: 0x004ba9a0)
    bool Add(Instance* inst)
    {
        if (!inst) {
            return false;
        }
        int existing = FindIndex(inst);
        if (existing >= 0) {
            m_positions[existing] = inst->position;
            return true;
        }
        if (m_count >= kMaxInstances) {
            return false;
        }
        m_instances[m_count] = inst;
        m_positions[m_count] = inst->position;
        ++m_count;
        return true;
    }

    // 0x004b7d80 (PDB: 0x004b98f0)
    void Move(int idx, const cdc::Vector3& pos, float /*radius*/)
    {
        if (idx >= 0 && idx < m_count) {
            m_positions[idx] = pos;
        }
    }

    // 0x004b8fc0 (PDB: 0x004bab30)
    void Remove(Instance* inst)
    {
        int idx = FindIndex(inst);
        if (idx < 0) {
            return;
        }
        m_instances[idx] = nullptr;
    }

    // 0x004b9040 (PDB: 0x004babb0)
    void Collapse()
    {
        int dst = 0;
        for (int src = 0; src < m_count; ++src) {
            if (m_instances[src] != nullptr) {
                if (dst != src) {
                    m_instances[dst] = m_instances[src];
                    m_positions[dst] = m_positions[src];
                }
                ++dst;
            }
        }
        for (int i = dst; i < m_count; ++i) {
            m_instances[i] = nullptr;
        }
        m_count = dst;
    }

    // 0x004b9130 (PDB: 0x004baca0)
    void ResetInstanceIter(Instance* inst, float radius)
    {
        m_iterIndex = 0;
        m_iterIgnore = inst;
        m_iterOrigin = inst ? inst->position : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        m_iterRadiusSq = (radius > 0.0f) ? (radius * radius) : -1.0f;
    }

    // 0x004b91f0 (PDB: 0x004bad60)
    Instance* GetNextInstance(Instance* inst)
    {
        while (m_iterIndex < m_count) {
            Instance* cand = m_instances[m_iterIndex];
            cdc::Vector3 candPos = m_positions[m_iterIndex];
            ++m_iterIndex;
            if (!cand || cand == inst || cand == m_iterIgnore) {
                continue;
            }
            if (m_iterRadiusSq < 0.0f || VecDistSq(candPos, m_iterOrigin) <= m_iterRadiusSq) {
                return cand;
            }
        }
        return nullptr;
    }

    // 0x004b9360 (PDB: 0x004baed0)
    bool EnemyInInstanceTracker(const cdc::Vector3& pos, float radius, float height) const
    {
        float radSq = radius * radius;
        for (int i = 0; i < m_count; ++i) {
            if (!m_instances[i]) {
                continue;
            }
            float dx = m_positions[i].x - pos.x;
            float dy = m_positions[i].y - pos.y;
            float dz = std::fabs(m_positions[i].z - pos.z);
            if ((dx * dx + dy * dy) <= radSq && dz <= height) {
                return true;
            }
        }
        return false;
    }

    // 0x004b9560 (PDB: 0x004bb0d0)
    void SendMessageToEnemies(Instance* sender, unsigned int msgID, unsigned int data)
    {
        EnemyMessage msg(msgID, data);
        for (int i = 0; i < m_count; ++i) {
            Instance* inst = m_instances[i];
            if (inst && inst != sender) {
                ENEMY_BlockMessage(inst, msg);
            }
        }
    }

    // 0x004b95e0 (PDB: 0x004bb150)
    void RelocateCoords(StreamUnit* unit, const cdc::Vector3& offset)
    {
        (void)unit;
        for (int i = 0; i < m_count; ++i) {
            if (m_instances[i]) {
                m_positions[i] = VecAdd(m_positions[i], offset);
            }
        }
    }
};

// ============================================================================
// EnemyMarkupTracker (0x010fe078)
// Tracks cover points, stationary guns, and water volumes for enemies.
// ============================================================================
class EnemyMarkupTracker {
public:
    static const int kMaxCoverPoints = 256;
    static const int kMaxStationaryGuns = 32;
    static const int kMaxWaterVolumes = 64;
    static const int kMaxTrackedInstances = 128;

    struct EnemyDynamicMarkupData {
        Instance* m_instance;
        cdc::Vector3 m_pos;
        cdc::Vector3 m_boxMin;
        cdc::Vector3 m_boxMax;
        int m_type;
        bool m_active;

        // 0x00411a00
        EnemyDynamicMarkupData()
            : m_instance(nullptr)
            , m_pos(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
            , m_boxMin(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
            , m_boxMax(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
            , m_type(0)
            , m_active(false)
        {}
    };

    struct CoverPointEntry {
        cdc::Vector3 m_pos;
        int m_unitID;
        VMarkerData* m_coverData;
        int m_idx;
        int m_islandID;
        int m_numOcc;
        bool m_active;
    };

    CoverPointEntry m_coverPoints[kMaxCoverPoints];
    int m_coverCount;

    EnemyDynamicMarkupData m_stationaryGuns[kMaxStationaryGuns];
    int m_gunCount;

    EnemyDynamicMarkupData m_waterVolumes[kMaxWaterVolumes];
    int m_waterCount;

    Instance* m_trackedInstances[kMaxTrackedInstances];
    cdc::Vector3 m_trackedPos[kMaxTrackedInstances];
    int m_trackedCount;

    int m_iterType;
    int m_iterIndex;

    // 0x004bb620 (PDB: 0x004bd190)
    EnemyMarkupTracker()
        : m_coverCount(0)
        , m_gunCount(0)
        , m_waterCount(0)
        , m_trackedCount(0)
        , m_iterType(0)
        , m_iterIndex(0)
    {
        std::memset(m_coverPoints, 0, sizeof(m_coverPoints));
        std::memset(m_trackedInstances, 0, sizeof(m_trackedInstances));
        std::memset(m_trackedPos, 0, sizeof(m_trackedPos));
    }

    // 0x004b9f70 (PDB: 0x004bbae0)
    bool AddInstance(Instance* inst)
    {
        if (!inst) {
            return false;
        }
        for (int i = 0; i < m_trackedCount; ++i) {
            if (m_trackedInstances[i] == inst) {
                m_trackedPos[i] = inst->position;
                return true;
            }
        }
        if (m_trackedCount >= kMaxTrackedInstances) {
            return false;
        }
        m_trackedInstances[m_trackedCount] = inst;
        m_trackedPos[m_trackedCount] = inst->position;
        ++m_trackedCount;
        return true;
    }

    // 0x004b8dc0 (PDB: 0x004ba930)
    void MoveInstanceSAPBox(Instance* inst, const cdc::Vector3& pos, float /*radius*/, int /*slot*/, bool /*flag*/)
    {
        for (int i = 0; i < m_trackedCount; ++i) {
            if (m_trackedInstances[i] == inst) {
                m_trackedPos[i] = pos;
                return;
            }
        }
    }

    // 0x004b8450 (PDB: 0x004b9fc0)
    void RemoveInstance(Instance* inst)
    {
        for (int i = 0; i < m_trackedCount; ++i) {
            if (m_trackedInstances[i] == inst) {
                m_trackedInstances[i] = m_trackedInstances[m_trackedCount - 1];
                m_trackedPos[i] = m_trackedPos[m_trackedCount - 1];
                m_trackedInstances[m_trackedCount - 1] = nullptr;
                --m_trackedCount;
                return;
            }
        }
    }

    // 0x004b9650 (PDB: 0x004bb1c0)
    void AddMarkup(StreamUnit* unit)
    {
        (void)unit;
    }

    // 0x004b7e80 (PDB: 0x004b99f0)
    void RemoveMarkup(StreamUnit* unit)
    {
        if (!unit) {
            return;
        }
        int unitID = unit->StreamUnitID;
        for (int i = 0; i < m_coverCount; ++i) {
            if (m_coverPoints[i].m_active && m_coverPoints[i].m_unitID == unitID) {
                m_coverPoints[i].m_active = false;
            }
        }
    }

    // 0x004b9cf0 (PDB: 0x004bb860)
    void AddMarkupInstance(Instance* gun, const cdc::Vector3& pos)
    {
        if (!gun) {
            return;
        }
        for (int i = 0; i < m_gunCount; ++i) {
            if (m_stationaryGuns[i].m_active && m_stationaryGuns[i].m_instance == gun) {
                m_stationaryGuns[i].m_pos = pos;
                return;
            }
        }
        for (int i = 0; i < kMaxStationaryGuns; ++i) {
            if (!m_stationaryGuns[i].m_active) {
                m_stationaryGuns[i].m_instance = gun;
                m_stationaryGuns[i].m_pos = pos;
                m_stationaryGuns[i].m_active = true;
                if (i >= m_gunCount) {
                    m_gunCount = i + 1;
                }
                return;
            }
        }
    }

    // 0x004b7f20 (PDB: 0x004b9a90)
    void MoveMarkupInstance(Instance* gun, const cdc::Vector3& pos)
    {
        for (int i = 0; i < m_gunCount; ++i) {
            if (m_stationaryGuns[i].m_active && m_stationaryGuns[i].m_instance == gun) {
                m_stationaryGuns[i].m_pos = pos;
                return;
            }
        }
    }

    // 0x004b8070 (PDB: 0x004b9be0)
    void RemoveMarkupInstance(Instance* gun)
    {
        for (int i = 0; i < m_gunCount; ++i) {
            if (m_stationaryGuns[i].m_active && m_stationaryGuns[i].m_instance == gun) {
                m_stationaryGuns[i].m_active = false;
                m_stationaryGuns[i].m_instance = nullptr;
                return;
            }
        }
    }

    // 0x004b9e80 (PDB: 0x004bb9f0)
    void AddBasicMarkupInstance(Instance* vol, const cdc::Vector3& minPt, const cdc::Vector3& maxPt)
    {
        if (!vol) {
            return;
        }
        for (int i = 0; i < m_waterCount; ++i) {
            if (m_waterVolumes[i].m_active && m_waterVolumes[i].m_instance == vol) {
                m_waterVolumes[i].m_boxMin = minPt;
                m_waterVolumes[i].m_boxMax = maxPt;
                return;
            }
        }
        for (int i = 0; i < kMaxWaterVolumes; ++i) {
            if (!m_waterVolumes[i].m_active) {
                m_waterVolumes[i].m_instance = vol;
                m_waterVolumes[i].m_boxMin = minPt;
                m_waterVolumes[i].m_boxMax = maxPt;
                m_waterVolumes[i].m_active = true;
                if (i >= m_waterCount) {
                    m_waterCount = i + 1;
                }
                return;
            }
        }
    }

    // 0x004b8180 (PDB: 0x004b9cf0)
    void RemoveBasicMarkupInstance(Instance* vol)
    {
        for (int i = 0; i < m_waterCount; ++i) {
            if (m_waterVolumes[i].m_active && m_waterVolumes[i].m_instance == vol) {
                m_waterVolumes[i].m_active = false;
                m_waterVolumes[i].m_instance = nullptr;
                return;
            }
        }
    }

    // 0x004b8550 (PDB: 0x004ba0c0)
    void ResetMarkupIterByType(int type)
    {
        m_iterType = type;
        m_iterIndex = 0;
    }

    // 0x004b8a10 (PDB: 0x004ba580)
    CoverPointEntry* GetCoverPointByIdx(int idx)
    {
        for (int i = 0; i < m_coverCount; ++i) {
            if (m_coverPoints[i].m_active && m_coverPoints[i].m_idx == idx) {
                return &m_coverPoints[i];
            }
        }
        return nullptr;
    }

    // 0x004b8a70 (PDB: 0x004ba5e0)
    EnemyDynamicMarkupData* GetStationaryGunByPtr(Instance* gun)
    {
        for (int i = 0; i < m_gunCount; ++i) {
            if (m_stationaryGuns[i].m_active && m_stationaryGuns[i].m_instance == gun) {
                return &m_stationaryGuns[i];
            }
        }
        return nullptr;
    }

    bool IsPointUnderwater(const cdc::Vector3& pt) const
    {
        for (int i = 0; i < m_waterCount; ++i) {
            if (m_waterVolumes[i].m_active &&
                IsPointInsideBox(pt, m_waterVolumes[i].m_boxMin, m_waterVolumes[i].m_boxMax)) {
                return true;
            }
        }
        return false;
    }

    // 0x004ba1a0 (PDB: 0x004bbd10)
    void RelocateCoords(StreamUnit* unit, const cdc::Vector3& offset)
    {
        int unitID = unit ? unit->StreamUnitID : -1;
        for (int i = 0; i < m_coverCount; ++i) {
            if (m_coverPoints[i].m_active && (unitID < 0 || m_coverPoints[i].m_unitID == unitID)) {
                m_coverPoints[i].m_pos = VecAdd(m_coverPoints[i].m_pos, offset);
            }
        }
        for (int i = 0; i < m_gunCount; ++i) {
            if (m_stationaryGuns[i].m_active) {
                m_stationaryGuns[i].m_pos = VecAdd(m_stationaryGuns[i].m_pos, offset);
            }
        }
        for (int i = 0; i < m_waterCount; ++i) {
            if (m_waterVolumes[i].m_active) {
                m_waterVolumes[i].m_boxMin = VecAdd(m_waterVolumes[i].m_boxMin, offset);
                m_waterVolumes[i].m_boxMax = VecAdd(m_waterVolumes[i].m_boxMax, offset);
            }
        }
    }
};

static EnemyInstanceTracker* s_instanceTracker = nullptr; // 0x010fe074
static EnemyMarkupTracker* s_markupTracker = nullptr;     // 0x010fe078

// 0x004ba790 (PDB: 0x004bc300 / ENEMY_CheckThenDrown)
static void ENEMY_CheckThenDrown(Instance* inst)
{
    if (!inst || !inst->extraData) {
        return;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    if (ed->m_posTracker.IsUnderwater()) {
        EnemyMessage msg(0x2000011u, 0u);
        ENEMY_BlockMessage(inst, msg);
    }
}

} // anonymous namespace

// ============================================================================
// EnemyPositionTracker
// ============================================================================

// 0x004b8ae0 (PDB: 0x004ba650)
EnemyPositionTracker::EnemyPositionTracker(Instance* inst)
    : EnemyProcess()
    , m_instance(inst)
    , m_created(false)
    , m_pad19{}
{
}

// 0x004bb6c0 (PDB: 0x004bd230)
bool EnemyPositionTracker::Create(Instance* inst)
{
    m_instance = inst;
    if (!s_instanceTracker || !s_markupTracker) {
        ENEMY_InitTrackers();
    }
    bool ok = false;
    if (s_instanceTracker) {
        ok = s_instanceTracker->Add(inst);
    }
    if (s_markupTracker) {
        s_markupTracker->AddInstance(inst);
    }
    m_created = ok;
    return ok;
}

// 0x004ba2a0 (PDB: 0x004bbe10)
void EnemyPositionTracker::Destroy(Instance* inst)
{
    if (s_instanceTracker) {
        s_instanceTracker->Remove(inst);
    }
    if (s_markupTracker) {
        s_markupTracker->RemoveInstance(inst);
    }
    m_created = false;
}

// 0x004ba220 (PDB: 0x004bbd90 / DoProcess)
void EnemyPositionTracker::Update()
{
    if (!m_instance) {
        return;
    }
    if (s_instanceTracker) {
        int idx = s_instanceTracker->FindIndex(m_instance);
        s_instanceTracker->Move(idx, m_instance->position, -1.0f);
    }
    if (s_markupTracker) {
        s_markupTracker->MoveInstanceSAPBox(m_instance, m_instance->position, -1.0f, 1, false);
        s_markupTracker->MoveInstanceSAPBox(m_instance, m_instance->position, 320.0f, 0, false);
        s_markupTracker->MoveInstanceSAPBox(m_instance, m_instance->position, -1.0f, 2, true);
    }
}

// 0x004ba2d0 (PDB: 0x004bbe40)
void EnemyPositionTracker::ResetInstanceIter(float radius)
{
    if (m_created && s_instanceTracker) {
        s_instanceTracker->ResetInstanceIter(m_instance, radius);
    }
}

// 0x004ba2f0 (PDB: 0x004bbe60)
Instance* EnemyPositionTracker::GetNextInstance()
{
    if (m_created && s_instanceTracker) {
        return s_instanceTracker->GetNextInstance(m_instance);
    }
    return nullptr;
}

// 0x004ba310 (PDB: 0x004bbe80)
void EnemyPositionTracker::ResetMarkupIter()
{
    if (s_markupTracker) {
        s_markupTracker->ResetMarkupIterByType(0);
    }
}

// 0x004b8b40 (PDB: 0x004ba6b0)
bool EnemyPositionTracker::MovePointOccuped(int idx, Instance* excludeInst, int maxOcc, float radius)
{
    if (!s_markupTracker || !s_instanceTracker) {
        return false;
    }
    auto* cp = s_markupTracker->GetCoverPointByIdx(idx);
    if (!cp) {
        return false;
    }
    int count = 0;
    float radSq = radius * radius;
    for (int i = 0; i < s_instanceTracker->m_count; ++i) {
        Instance* other = s_instanceTracker->m_instances[i];
        if (!other || other == excludeInst) {
            continue;
        }
        if (VecDistSq(s_instanceTracker->m_positions[i], cp->m_pos) <= radSq) {
            ++count;
            if (count >= maxOcc) {
                return true;
            }
        }
    }
    return false;
}

// 0x004bb7b0 (PDB: 0x004bd320)
void EnemyPositionTracker::SetMovePointOccupier(const cdc::Vector3& pos)
{
    if (s_markupTracker && m_instance) {
        s_markupTracker->MoveInstanceSAPBox(m_instance, pos, 320.0f, 0, false);
    }
}

// 0x004ba330 (PDB: 0x004bbea0)
bool EnemyPositionTracker::GetNextMovePoint(
    EnemyPositionTrackerMovePointData* outData,
    Instance** outOcc,
    int type,
    float maxDist)
{
    if (!outData || !s_markupTracker || !m_instance) {
        return false;
    }
    float maxDistSq = (maxDist > 0.0f) ? (maxDist * maxDist) : -1.0f;
    if (type == 1) {
        while (s_markupTracker->m_iterIndex < s_markupTracker->m_gunCount) {
            int i = s_markupTracker->m_iterIndex++;
            const auto& g = s_markupTracker->m_stationaryGuns[i];
            if (!g.m_active) {
                continue;
            }
            if (maxDistSq >= 0.0f && VecDistSq(g.m_pos, m_instance->position) > maxDistSq) {
                continue;
            }
            outData->m_pos = g.m_pos;
            outData->m_unitID = 0;
            outData->m_coverData = nullptr;
            outData->m_idx = i;
            outData->m_stationaryGun = g.m_instance;
            outData->m_numOcc = 0;
            outData->m_islandID = 0;
            if (outOcc) {
                *outOcc = nullptr;
            }
            return true;
        }
        return false;
    }

    while (s_markupTracker->m_iterIndex < s_markupTracker->m_coverCount) {
        int i = s_markupTracker->m_iterIndex++;
        const auto& cp = s_markupTracker->m_coverPoints[i];
        if (!cp.m_active) {
            continue;
        }
        if (maxDistSq >= 0.0f && VecDistSq(cp.m_pos, m_instance->position) > maxDistSq) {
            continue;
        }
        outData->m_pos = cp.m_pos;
        outData->m_unitID = cp.m_unitID;
        outData->m_coverData = cp.m_coverData;
        outData->m_idx = cp.m_idx;
        outData->m_stationaryGun = nullptr;
        outData->m_numOcc = cp.m_numOcc;
        outData->m_islandID = cp.m_islandID;
        if (outOcc) {
            *outOcc = nullptr;
        }
        return true;
    }
    return false;
}

// 0x004ba540 (PDB: 0x004bc0b0)
bool EnemyPositionTracker::IsUnderwater()
{
    if (!m_created || !m_instance || !s_markupTracker) {
        return false;
    }
    cdc::Vector3 headPos = m_instance->position;
    headPos.z += 120.0f;
    return s_markupTracker->IsPointUnderwater(headPos);
}

// 0x004ba690 (PDB: 0x004bc200)
void EnemyPositionTracker::SetDiedInPMarker()
{
    if (!m_created || !m_instance || !s_markupTracker) {
        return;
    }
}

// ============================================================================
// EnemyGrounding
// ============================================================================

// 0x004bb7e0 (PDB: 0x004bd350)
EnemyGrounding::EnemyGrounding(Instance* inst)
    : EnemyProcess()
    , m_pad14{}
    , m_lastMTPD{}
    , m_attachedMove(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_lastValidPosition(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_lastValidShadowPosition(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_lastValidOffsetPosition(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_lastValidOffsetShadowPosition(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_slideNormal(cdc::Vector3::Make(0.0f, 0.0f, 1.0f))
    , m_offset(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_instance(inst)
    , m_flags()
    , m_lastZ(0.0f)
    , m_lastValidFace(nullptr)
    , m_lastValidTerrainGroup(nullptr)
    , m_lastValidPlatform()
    , m_lastValidOffsetFace(nullptr)
    , m_lastValidOffsetTerrainGroup(nullptr)
    , m_lastValidOffsetPlatform()
    , m_offInst()
    , m_currentPlatform()
    , m_pad15c(0)
{
    m_lastMTPD.m_relativeMatrix.Identity();
    if (inst) {
        m_lastZ = inst->position.z;
    }
}

// 0x004b8d40 (PDB: 0x004ba8b0)
void EnemyGrounding::SetLastValidPosition()
{
    if (!m_instance) {
        return;
    }
    m_lastValidPosition = m_instance->position;
    m_lastValidShadowPosition = m_instance->shadowPosition;
    m_lastValidFace = m_lastMTPD.m_face;
    m_lastValidTerrainGroup = m_lastMTPD.m_terrainGroup;
    m_lastValidPlatform.Set(m_lastMTPD.m_platform);
    m_flags.FlagOn(3);
}

// 0x004b7c70 (PDB: 0x004b97e0)
void EnemyGrounding::SetLastValidOffsetPosition()
{
    if (!m_instance) {
        return;
    }
    m_lastValidOffsetPosition = m_instance->position;
    m_lastValidOffsetShadowPosition = m_instance->shadowPosition;
    m_lastValidOffsetFace = m_lastMTPD.m_face;
    m_lastValidOffsetTerrainGroup = m_lastMTPD.m_terrainGroup;
    m_lastValidOffsetPlatform.Set(m_lastMTPD.m_platform);
}

// 0x004b7ce0 (PDB: 0x004b9850)
void EnemyGrounding::SetSlideNormal(const cdc::Vector3& normal)
{
    m_slideNormal = normal;
}

// 0x004ba7d0 (PDB: 0x004bc340)
void EnemyGrounding::SetInstanceOffset(BaseInstance* parent, const cdc::Vector3& offset)
{
    m_offInst.Set(parent);
    m_flags.FlagOff(6);
    m_offset = offset;
}

// 0x004bba80 (PDB: 0x004bd5f0)
void EnemyGrounding::SetInstanceOffset(
    BaseInstance* parent,
    const cdc::Vector3& offset,
    const cdc::Euler& rot)
{
    (void)rot;
    m_offInst.Set(parent);
    m_flags.FlagOn(6);
    m_offset = offset;
}

// 0x004ba810 (PDB: 0x004bc380)
void EnemyGrounding::MoveToPosition(MoveToPositionData& data)
{
    if (!m_instance) {
        return;
    }
    m_instance->position = data.m_position;
    m_instance->shadowPosition = data.m_shadowPosition;
    m_instance->rotation = data.m_rotation;
    m_currentPlatform.Set(data.m_platform);
}

// 0x004bbb30 (PDB: 0x004bd6a0)
void EnemyGrounding::MoveToLastPosition()
{
    MoveToPosition(m_lastMTPD);
}

// 0x004bb370 (PDB: 0x004bcee0)
void EnemyGrounding::MoveToLastValidPosition()
{
    if (!m_instance) {
        return;
    }
    m_instance->position = m_lastValidPosition;
    m_instance->shadowPosition = m_lastValidShadowPosition;
    m_currentPlatform = m_lastValidPlatform;
}

// 0x004bb440 (PDB: 0x004bcfb0)
void EnemyGrounding::MoveToLastValidOffsetPosition()
{
    if (!m_instance) {
        return;
    }
    m_instance->position = m_lastValidOffsetPosition;
    m_instance->shadowPosition = m_lastValidOffsetShadowPosition;
    m_currentPlatform = m_lastValidOffsetPlatform;
}

// 0x004bb510 (PDB: 0x004bd080)
void EnemyGrounding::MoveToTestPosition(const cdc::Vector3& pos)
{
    if (!m_instance) {
        return;
    }
    m_instance->position = pos;
}

// 0x004ba950 (PDB: 0x004bc4c0)
EnemyGrounding::GroundCheckData EnemyGrounding::GroundCheck(
    float startZ,
    bool checkPlatforms,
    bool allowSteep)
{
    (void)checkPlatforms;
    (void)allowSteep;

    GroundCheckData res = {};
    res.m_normal = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
    if (!m_instance) {
        return res;
    }

    cdc::Vector3 start = m_instance->position;
    start.z = startZ + 120.0f;
    cdc::Vector3 end = m_instance->position;
    end.z = startZ - 240.0f;

    LineProbeResult probe;
    if (MULTIBODY_LineProbe(0xFFFFFFFFu, &start, &end, &probe, m_instance)) {
        res.m_hit = true;
        res.m_groundZ = probe.point.z;
        res.m_normal = probe.normal;
        res.m_steep = (probe.normal.z < 0.70710677f);
        m_lastMTPD.m_position = probe.point;
        m_lastMTPD.m_shadowPosition = probe.point;
        m_lastMTPD.m_rotation = m_instance->rotation;
        SetSlideNormal(probe.normal);
        m_flags.FlagOn(1);
        if (res.m_steep) {
            m_flags.FlagOn(2);
        } else {
            m_flags.FlagOff(2);
        }
    } else {
        m_flags.FlagOff(1);
        m_flags.FlagOff(2);
    }
    return res;
}

// 0x004bb950 (PDB: 0x004bd4c0)
void EnemyGrounding::InitNoGroundCheck()
{
    if (!m_instance) {
        return;
    }
    m_lastMTPD.m_position = m_instance->position;
    m_lastMTPD.m_shadowPosition = m_instance->shadowPosition;
    m_lastMTPD.m_rotation = m_instance->rotation;
    m_lastZ = m_instance->position.z;
    SetLastValidPosition();
    SetLastValidOffsetPosition();
}

// 0x004bbd20 (PDB: 0x004bd890)
void EnemyGrounding::Init()
{
    InitNoGroundCheck();
    GroundCheckData gcd = GroundCheck(m_lastZ, true, true);
    if (gcd.m_hit && !gcd.m_steep) {
        MoveToLastPosition();
        SetLastValidPosition();
        SetLastValidOffsetPosition();
    } else {
        m_flags.FlagOff(3);
    }
}

// 0x004bbd80 (PDB: 0x004bd8f0)
void EnemyGrounding::DoMoveToGround()
{
    if (!m_instance) {
        return;
    }

    BaseInstance* offInst = INSTANCE_GetHandle(&m_offInst);
    if (offInst) {
        m_instance->position = VecAdd(offInst->position, m_offset);
        return;
    }

    if (m_flags.IsFlagOn(4)) {
        return;
    }

    GroundCheckData gcd = GroundCheck(m_lastZ, true, false);
    if (gcd.m_hit && !gcd.m_steep) {
        m_instance->position.z = gcd.m_groundZ;
        m_instance->shadowPosition = m_instance->position;
        SetLastValidPosition();
        SetLastValidOffsetPosition();
    }
}

// 0x004bc2f0 (PDB: 0x004bde60 / DoProcess)
void EnemyGrounding::Update()
{
    if (!m_instance) {
        return;
    }
    if (m_instance->multibodyRagdoll != nullptr) {
        return;
    }
    if ((m_instance->iflags2 & 0x40u) != 0) {
        return;
    }

    if (m_flags.IsFlagOn(5)) {
        m_instance->position = m_instance->oldPos;
    } else {
        DoMoveToGround();
    }

    ENEMY_CheckThenDrown(m_instance);
    m_lastZ = m_instance->position.z;
}

// 0x004baf80 (PDB: 0x004bcaf0)
void EnemyGrounding::RelocateCoords(const cdc::Vector3& offset)
{
    m_lastMTPD.m_position = VecAdd(m_lastMTPD.m_position, offset);
    m_lastMTPD.m_shadowPosition = VecAdd(m_lastMTPD.m_shadowPosition, offset);
    m_lastValidPosition = VecAdd(m_lastValidPosition, offset);
    m_lastValidShadowPosition = VecAdd(m_lastValidShadowPosition, offset);
    m_lastValidOffsetPosition = VecAdd(m_lastValidOffsetPosition, offset);
    m_lastValidOffsetShadowPosition = VecAdd(m_lastValidOffsetShadowPosition, offset);
    m_lastZ += offset.z;
}

// ============================================================================
// Global C-style Enemy Tracker & Ballistic Move API
// ============================================================================

// 0x004bc360 (PDB: 0x004bded0)
void ENEMY_InitTrackers()
{
    if (!s_instanceTracker) {
        void* mem = cdc::Alloc::Default()->Alloc(sizeof(EnemyInstanceTracker), cdc::kMemTagDefault);
        if (mem) {
            s_instanceTracker = new (mem) EnemyInstanceTracker();
        }
    }
    if (!s_markupTracker) {
        void* mem = cdc::Alloc::Default()->Alloc(sizeof(EnemyMarkupTracker), cdc::kMemTagDefault);
        if (mem) {
            s_markupTracker = new (mem) EnemyMarkupTracker();
        }
    }
}

// 0x004bb160 (PDB: 0x004bccd0)
void ENEMY_CollapseTrackers()
{
    if (s_instanceTracker) {
        s_instanceTracker->Collapse();
    }
}

// 0x004baff0 (PDB: 0x004bcb60)
void ENEMY_RelocateCoordsForTrackers(StreamUnit* unit, const cdc::Vector3& offset)
{
    if (s_instanceTracker) {
        s_instanceTracker->RelocateCoords(unit, offset);
    }
    if (s_markupTracker) {
        s_markupTracker->RelocateCoords(unit, offset);
    }
}

// 0x004bbba0 (PDB: 0x004bd710)
bool ENEMY_AddToInstanceTracker(Instance* inst)
{
    if (!s_instanceTracker) {
        ENEMY_InitTrackers();
    }
    return s_instanceTracker ? s_instanceTracker->Add(inst) : false;
}

// 0x004bb040 (PDB: 0x004bcbb0)
void ENEMY_MoveInstanceTracker(Instance* inst)
{
    if (!s_instanceTracker || !inst) {
        return;
    }
    int idx = s_instanceTracker->FindIndex(inst);
    if (idx >= 0) {
        s_instanceTracker->Move(idx, inst->position, -1.0f);
    }
}

// 0x004bb080 (PDB: 0x004bcbf0)
void ENEMY_RemoveFromInstanceTracker(Instance* inst)
{
    if (s_instanceTracker) {
        s_instanceTracker->Remove(inst);
    }
}

// 0x004bb0a0 (PDB: 0x004bcc10)
bool ENEMY_EnemyInInstanceTracker(const cdc::Vector3& pos, float radius, float height)
{
    return s_instanceTracker ? s_instanceTracker->EnemyInInstanceTracker(pos, radius, height) : false;
}

// 0x004bb170 (PDB: 0x004bcce0)
void ENEMY_SendMessageToEnemies(Instance* sender, unsigned int msgID, unsigned int data)
{
    if (s_instanceTracker) {
        s_instanceTracker->SendMessageToEnemies(sender, msgID, data);
    }
}

// 0x004bb020 (PDB: 0x004bcb90)
void ENEMY_AddMarkupToTracker(StreamUnit* unit)
{
    if (!s_markupTracker) {
        ENEMY_InitTrackers();
    }
    if (s_markupTracker) {
        s_markupTracker->AddMarkup(unit);
    }
}

// 0x004b8c00 (PDB: 0x004ba770)
void ENEMY_RemoveMarkupFromTracker(StreamUnit* unit)
{
    if (s_markupTracker) {
        s_markupTracker->RemoveMarkup(unit);
    }
}

// 0x004bbbc0 (PDB: 0x004bd730)
void ENEMY_AddStationaryGunToTracker(Instance* gun, const cdc::Vector3& pos)
{
    if (!s_markupTracker) {
        ENEMY_InitTrackers();
    }
    if (s_markupTracker) {
        s_markupTracker->AddMarkupInstance(gun, pos);
    }
}

// 0x004bb0c0 (PDB: 0x004bcc30)
void ENEMY_MoveStationaryGunInTracker(Instance* gun, const cdc::Vector3& pos)
{
    if (s_markupTracker) {
        s_markupTracker->MoveMarkupInstance(gun, pos);
    }
}

// 0x004bb110 (PDB: 0x004bcc80)
void ENEMY_RemoveStationaryGunFromTracker(Instance* gun)
{
    if (s_markupTracker) {
        s_markupTracker->RemoveMarkupInstance(gun);
    }
}

// 0x004bbbf0 (PDB: 0x004bd760)
void ENEMY_AddWaterVolumeToTracker(Instance* vol, const cdc::Vector3& minPt, const cdc::Vector3& maxPt)
{
    if (!s_markupTracker) {
        ENEMY_InitTrackers();
    }
    if (s_markupTracker) {
        s_markupTracker->AddBasicMarkupInstance(vol, minPt, maxPt);
    }
}

// 0x004bb140 (PDB: 0x004bccb0)
void ENEMY_RemoveWaterVolumeFromTracker(Instance* vol)
{
    if (s_markupTracker) {
        s_markupTracker->RemoveBasicMarkupInstance(vol);
    }
}

// 0x004b8c20 (PDB: 0x004ba790)
void ENEMY_InitBallisticMove(Instance* inst, const cdc::Vector3& vel, float gravity)
{
    if (!inst) {
        return;
    }
    *reinterpret_cast<cdc::Vector3*>(reinterpret_cast<uint8_t*>(inst) + 0x180) = vel;
    *reinterpret_cast<cdc::Vector3*>(reinterpret_cast<uint8_t*>(inst) + 0x190) =
        cdc::Vector3::Make(0.0f, 0.0f, gravity);
}

// 0x004bb190 (PDB: 0x004bcd00)
void ENEMY_ProcessBallisticMove(Instance* inst, float dt, float gravity)
{
    if (!inst || !inst->extraData) {
        return;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    cdc::Vector3& vel = *reinterpret_cast<cdc::Vector3*>(reinterpret_cast<uint8_t*>(inst) + 0x180);
    cdc::Vector3& acc = *reinterpret_cast<cdc::Vector3*>(reinterpret_cast<uint8_t*>(inst) + 0x190);

    if (ed->m_grounding.m_flags.IsFlagOn(1)) {
        if (ed->m_grounding.m_flags.IsFlagOn(2)) {
            cdc::Vector3 n = ed->m_grounding.m_slideNormal;
            float vn = VecDot(vel, n);
            if (vn < 0.0f) {
                vel = VecSub(vel, VecScale(n, vn));
                if (VecLen(vel) <= 300.0f) {
                    acc = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                } else {
                    cdc::Vector3 g = cdc::Vector3::Make(0.0f, 0.0f, gravity);
                    float gn = VecDot(g, n);
                    acc = VecSub(g, VecScale(n, gn));
                }
            }
        }
    } else {
        acc.z = gravity;
    }

    cdc::Vector3 disp = VecAdd(VecScale(vel, dt), VecScale(acc, 0.5f * dt * dt));
    inst->position = VecAdd(inst->position, disp);
    vel = VecAdd(vel, VecScale(acc, dt));
}

// 0x004b8ca0 (PDB: 0x004ba810)
float ENEMY_GetFallDistance(Instance* inst)
{
    if (!inst) {
        return 0.0f;
    }
    const cdc::Vector3& vel = *reinterpret_cast<const cdc::Vector3*>(reinterpret_cast<const uint8_t*>(inst) + 0x180);
    return vel.z * vel.z * (1.0f / 6.0f);
}

// 0x004b8cc0 (PDB: 0x004ba830)
void ENEMY_ExitBallisticMove(Instance* inst)
{
    if (!inst) {
        return;
    }
    *reinterpret_cast<cdc::Vector3*>(reinterpret_cast<uint8_t*>(inst) + 0x180) =
        cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    *reinterpret_cast<cdc::Vector3*>(reinterpret_cast<uint8_t*>(inst) + 0x190) =
        cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
}

// 0x004bbc10 (PDB: 0x004bd780)
void ENEMY_GetVelFromCollideForce(cdc::Vector3* outVel, Instance* inst, evCollideForceData* forceData)
{
    if (!outVel || !inst || !inst->extraData || !forceData) {
        return;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    const uint8_t* moveData = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectMoveData(ed->m_objectDataControl.m_objectData));
    float mass = (moveData != nullptr) ? *reinterpret_cast<const float*>(moveData + 0x2c) : 1.0f;
    if (mass <= 1e-6f) {
        mass = 1.0f;
    }

    float speed = -std::sqrt((forceData->throwEnergy / mass) * 1920.0f);
    float pitchRad = forceData->throwAngle * -6.2831854820251465f;
    float yawRad = forceData->throwDir;

    float sp = std::sin(pitchRad);
    float cp = std::cos(pitchRad);
    float sy = std::sin(yawRad);
    float cy = std::cos(yawRad);

    // RotX(pitch) * (0, speed, 0) = (0, speed * cp, speed * sp)
    // RotZ(yaw) * (0, y', z') = (-y' * sy, y' * cy, z')
    float yPrime = speed * cp;
    float zPrime = speed * sp;
    *outVel = cdc::Vector3::Make(-yPrime * sy, yPrime * cy, zPrime);
}
