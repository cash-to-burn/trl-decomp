#include "game/enemy/enemysenses.h"

#include <cmath>
#include <cstring>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/enemy/enemyprocess.h"

struct LineProbeResult {
    int hitType;
    cdc::Vector3 hitPos;
    cdc::Vector3 hitNormal;
    void* hitGeom;
    BaseInstance* hitInstance;
    uint32_t data[4];
};

struct LegacyCollideInfo {
    uint32_t pad00[4];
    BaseInstance* hitInstance; // +0x10 (varies by probe)
    uint32_t pad14[7];
    cdc::Vector3 startPoint;   // +0x30
    cdc::Vector3 endPoint;     // +0x40
};

extern Instance* g_playerInstance; // 0x010e52bc

extern int OBJ_IsObjectType(Instance* instance, int objType); // 0x005317d0
extern void INSTANCE_Post(Instance* instance, int message, intptr_t data);
extern void MULTIBODY_LegacyLineProbe(uint32_t mask, LegacyCollideInfo* info, BaseInstance* ignore);
extern bool MULTIBODY_LineProbe(uint32_t mask, const cdc::Vector3& start,
                                const cdc::Vector3& end, LineProbeResult& result,
                                BaseInstance* ignore);
extern void** MULTIBODY_GetGeomOwner(void* geom); // 0x005087f0
extern void ENEMY_PosTrackerResetIter(EnemyPositionTracker* tracker, float radius);
extern Instance* ENEMY_PosTrackerGetNext(EnemyPositionTracker* tracker);
extern void ENEMY_SendAlarmToAllies(Instance* instance, Instance* target,
                                    const cdc::Vector3& pos, const cdc::Vector3& sensePos,
                                    bool isEnemy, bool loud);

namespace {

constexpr float kPi       = 3.14159274f;
constexpr float kTwoPi    = 6.28318548f;
constexpr float kInvTwoPi = 0.159154937f;
constexpr float kDegToRad = 0.0174532924f;
constexpr float kBlockedCylRadiusSq = 102400.0f; // 320^2
constexpr float kShootThroughDist   = 1000.0f;
constexpr float kDefaultSenseZ      = 400.0f;

inline cdc::Vector3 MakeVec3(float x, float y, float z)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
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

inline float Dot3(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline cdc::Vector3 Cross3(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return MakeVec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x);
}

inline void ClearSenseSlot(EnemySense& s)
{
    s.m_target = nullptr;
    s.m_flags.ClearAll();
    s.m_position = MakeVec3(0.0f, 0.0f, 0.0f);
    s.m_sensePosition = MakeVec3(0.0f, 0.0f, 0.0f);
    s.m_streamUnit = 0;
    if (s.m_handle.m_list) {
        s.m_handle.m_list->Remove(&s);
    }
}

inline cdc::Euler AnglesFromTo(const cdc::Vector3& from, const cdc::Vector3& to)
{
    cdc::Euler e;
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float dz = to.z - from.z;
    float dist2D = std::sqrt(dx * dx + dy * dy);
    e.x = std::atan2(dz, dist2D);
    e.y = 0.0f;
    e.z = std::atan2(dy, dx) - (kPi * 0.5f);
    e.w = 0.0f;
    return e;
}

inline bool CheckFiringLineProbe(const cdc::Vector3& start, const cdc::Vector3& end,
                                 Instance* self, Instance* target)
{
    LineProbeResult res;
    if (!MULTIBODY_LineProbe(0x45ac1983u, start, end, res, self)) {
        return true;
    }
    if (res.hitType != 2) {
        return false;
    }
    void** owner = MULTIBODY_GetGeomOwner(res.hitGeom);
    if (!owner) {
        return false;
    }
    return (*owner == target);
}

} // namespace

// 0x004bf530 (PDB: 0x004c10a0)
bool OBJ_IsBreakable(Instance* instance)
{
    if (OBJ_IsObjectType(instance, 0x0b) != 0) {
        return true;
    }
    if (OBJ_IsObjectType(instance, 0x0f) != 0) {
        return true;
    }
    if (OBJ_IsObjectType(instance, 0x1c) != 0) {
        return true;
    }
    return false;
}

// 0x004bf570 (PDB: 0x004c10e0)
void EnemySensesControl::Init(Instance* inst)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    m_currentSensesData = const_cast<void*>(
        EnemyObjectDataControl::GetEnemyObjectSensesData(ed->m_objectDataControl.m_objectData));
}

// 0x004bf5a0 (PDB: 0x004c1110)
EnemySense* EnemySensesControl::GetSenseModify(Instance* target)
{
    for (int i = 0; i < 12; ++i) {
        if (m_enemySenseList[i].m_target == target) {
            return &m_enemySenseList[i];
        }
    }
    return nullptr;
}

EnemySense* EnemySensesControl::FindSense(Instance* target)
{
    return GetSenseModify(target);
}

// 0x004bf5d0 (PDB: 0x004c1140)
bool EnemySense::Smell(float dist)
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    const EnemyObjectSensesData* senses =
        static_cast<const EnemyObjectSensesData*>(ed->m_sensesControl.m_currentSensesData);
    return static_cast<float>(senses->m_scentRadius) > dist;
}

// 0x004bf610 (PDB: 0x004c1180)
void EnemySense::UpdatePosition(const cdc::Vector3& pos, const cdc::Vector3& sensePos)
{
    m_position = pos;
    m_sensePosition = sensePos;
    m_streamUnit = m_target->currentStreamUnitID;
}

// 0x004bf660 (PDB: 0x004c11d0)
void EnemySense::SetPositionInfo(const cdc::Vector3& sensePos, bool detected)
{
    if (detected) {
        m_lastDetected = g_enemyCurrentTime;
        m_lastDetectedPosition = m_target->position;
        m_lastDetectedSensePosition = m_sensePosition;
    } else {
        m_lastNotDetected = g_enemyCurrentTime;
        EnemyTime grace = m_lastDetected;
        grace.AddTime(10);
        if (g_enemyCurrentTime.m_time[1] > grace.m_time[1] ||
            (g_enemyCurrentTime.m_time[1] == grace.m_time[1] &&
             g_enemyCurrentTime.m_time[0] > grace.m_time[0])) {
            return;
        }
    }
    m_position = m_target->position;
    m_sensePosition = sensePos;
    m_streamUnit = m_target->currentStreamUnitID;
}

// 0x004bf760 (PDB: 0x004c12d0)
bool EnemySenseHandle::Verify() const
{
    if (!m_sense || !m_sense->m_target) {
        return false;
    }
    if (m_sense->m_target->instanceID != m_sense->m_targetID) {
        return false;
    }
    return (m_sense->m_target->instanceID == m_instanceID);
}

// 0x004bf7d0 (PDB: 0x004c1310)
bool ENEMY_CloserThanReplace(const cdc::Vector3& a, const cdc::Vector3& b, float& best)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float distSq2D = dx * dx + dy * dy;
    if (distSq2D < best) {
        best = distSq2D;
        return true;
    }
    return false;
}

// 0x004bf840 (PDB: 0x004c1380)
EnemySense* EnemySensesControl::AddToSenses(Instance* target)
{
    Instance* owner = m_enemySenseList[0].m_instance;

    // First look for an empty slot
    for (int i = 0; i < 12; ++i) {
        if (m_enemySenseList[i].m_target == nullptr) {
            if (ENEMY_AddToProcessList(owner, &m_enemySenseList[i], static_cast<EnemyProcessListType>(2))) {
                m_enemySenseList[i].m_target = target;
                if (target) {
                    m_enemySenseList[i].m_targetID = target->instanceID;
                }
                m_enemySenseList[i].m_flags.ClearAll();
                m_enemySenseList[i].m_position = MakeVec3(0.0f, 0.0f, 0.0f);
                m_enemySenseList[i].m_sensePosition = MakeVec3(0.0f, 0.0f, 0.0f);
                m_enemySenseList[i].m_streamUnit = 0;
                return &m_enemySenseList[i];
            }
            break;
        }
    }

    // All slots full — evict farthest (allies get +0x40000000 bias so allies are evicted first)
    EnemySense* victim = nullptr;
    int worstScore = 0;
    for (int i = 0; i < 12; ++i) {
        Instance* t = m_enemySenseList[i].m_target;
        if (!t) {
            continue;
        }
        float dx = owner->position.x - t->position.x;
        float dy = owner->position.y - t->position.y;
        int score = static_cast<int>(std::sqrt(dx * dx + dy * dy));
        if (m_enemySenseList[i].m_flags.IsFlagOn(SENSE_FLAG_ALLY)) {
            score += 0x40000000;
        }
        if (score > worstScore) {
            worstScore = score;
            victim = &m_enemySenseList[i];
        }
    }

    if (!victim) {
        return nullptr;
    }

    victim->m_target = target;
    if (target) {
        victim->m_targetID = target->instanceID;
    }
    victim->m_flags.ClearAll();
    victim->m_position = MakeVec3(0.0f, 0.0f, 0.0f);
    victim->m_sensePosition = MakeVec3(0.0f, 0.0f, 0.0f);
    victim->m_streamUnit = 0;
    return victim;
}

// 0x004bf9a0 (PDB: 0x004c14e0)
bool EnemySensesControl::HasAlly() const
{
    for (int i = 0; i < 12; ++i) {
        const EnemySense& s = m_enemySenseList[i];
        if (!s.m_target) {
            continue;
        }
        if (!s.m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED_CURIOUS) ||
            !s.m_flags.IsFlagOn(SENSE_FLAG_ALLY) ||
            !s.m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED)) {
            continue;
        }
        if (s.m_target->instanceID != s.m_targetID) {
            continue;
        }
        unsigned int hp = INSTANCE_Query(s.m_target, 0x1du);
        if (static_cast<float>(hp) > 0.0f) {
            return true;
        }
    }
    return false;
}

// 0x004bfa20 (PDB: 0x004c1560)
cdc::Vector3 EnemySensesControl::GetSensePosition(Instance* inst)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    const EnemyObjectJointData* jointData = static_cast<const EnemyObjectJointData*>(
        EnemyObjectDataControl::GetEnemyObjectJointData(ed->m_objectDataControl.m_objectData));
    if (jointData && inst->object && inst->object->modelList) {
        int jointIdx = jointData->m_sensesJoint;
        const uint8_t* model = reinterpret_cast<const uint8_t*>(
            inst->object->modelList[inst->currentBaseModel]);
        int numSegments = 0;
        std::memcpy(&numSegments, model + 0x04, sizeof(int));
        if (jointIdx < numSegments && inst->matrix) {
            const cdc::Vector& c3 = inst->matrix[jointIdx].col3;
            return MakeVec3(c3.x, c3.y, c3.z);
        }
    }
    return inst->position;
}

// 0x004bfab0 (PDB: 0x004c15f0)
bool EnemySensesControl::BlockedByNonEnemy(const EnemySense* sense) const
{
    Instance* owner = m_enemySenseList[0].m_instance;
    cdc::Vector3 eye = GetSensePosition(owner);
    cdc::Vector3 toTarget = MakeVec3(
        sense->m_sensePosition.x - eye.x,
        sense->m_sensePosition.y - eye.y,
        sense->m_sensePosition.z - eye.z);
    float targetDistSq = Dot3(toTarget, toTarget);
    float thresh = targetDistSq * kBlockedCylRadiusSq;

    for (int i = 0; i < 12; ++i) {
        const EnemySense* other = &m_enemySenseList[i];
        if (other == sense || !other->m_target) {
            continue;
        }
        if (!other->m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED_CURIOUS) ||
            other->m_flags.IsFlagOn(SENSE_FLAG_ENEMY) ||
            !other->m_flags.IsFlagOn(SENSE_FLAG_SEEN)) {
            continue;
        }

        cdc::Vector3 toOther = MakeVec3(
            other->m_sensePosition.x - eye.x,
            other->m_sensePosition.y - eye.y,
            other->m_sensePosition.z - eye.z);
        if (Dot3(toOther, toTarget) <= 0.0f) {
            continue;
        }
        cdc::Vector3 cross = Cross3(toOther, toTarget);
        if (Dot3(cross, cross) <= thresh) {
            return true;
        }
    }
    return false;
}

// 0x004bfc30 (PDB: 0x004c1770)
bool EnemySensesControl::IsNearAlly(const EnemySense* sense, float radius) const
{
    float radiusSq = radius * radius;
    const cdc::Vector3& targetPos = sense->m_sensePosition;

    for (int i = 0; i < 12; ++i) {
        const EnemySense* other = &m_enemySenseList[i];
        if (other == sense || !other->m_target) {
            continue;
        }
        if (other->m_target->instanceID != other->m_targetID) {
            continue;
        }
        if (!other->m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED_CURIOUS) ||
            !other->m_flags.IsFlagOn(SENSE_FLAG_ALLY) ||
            !other->m_flags.IsFlagOn(SENSE_FLAG_DETECTED)) {
            continue;
        }
        float dx = other->m_sensePosition.x - targetPos.x;
        float dy = other->m_sensePosition.y - targetPos.y;
        if (dx * dx + dy * dy < radiusSq) {
            return true;
        }
    }
    return false;
}

// 0x004bfd00 (PDB: 0x004c1840)
bool EnemySense::See(BaseInstance** outBlocker, cdc::Vector3* outHitPos,
                     bool* outCurious, bool* outSeen,
                     const cdc::Vector3& eyePos, const cdc::Vector3& targetPos,
                     const cdc::Euler& relAngles, float dist)
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    const EnemyObjectSensesData* senses =
        static_cast<const EnemyObjectSensesData*>(ed->m_sensesControl.m_currentSensesData);

    float absYaw   = std::fabs(relAngles.z);
    float absPitch = std::fabs(relAngles.x);

    bool curiousInCone = false;
    bool normalInCone  = false;

    if (outCurious) {
        int16_t cRad  = (senses->m_curiousSightRadius != -1) ? senses->m_curiousSightRadius : senses->m_sightRadius;
        int16_t cArc  = (senses->m_curiousSightArc != -1)    ? senses->m_curiousSightArc    : senses->m_sightArc;
        int16_t cElev = (senses->m_curiousSightElevation != -1) ? senses->m_curiousSightElevation : senses->m_sightElevation;
        if (static_cast<float>(cRad) > dist &&
            absYaw <= static_cast<float>(cArc) * kDegToRad &&
            absPitch < static_cast<float>(cElev) * kDegToRad) {
            curiousInCone = true;
        }
    }

    if (outSeen) {
        if (static_cast<float>(senses->m_sightRadius) > dist &&
            absYaw <= static_cast<float>(senses->m_sightArc) * kDegToRad &&
            absPitch < static_cast<float>(senses->m_sightElevation) * kDegToRad) {
            normalInCone = true;
        } else if (static_cast<float>(senses->m_closeSightRadius) > dist &&
                   absYaw <= static_cast<float>(senses->m_closeSightArc) * kDegToRad &&
                   absPitch < static_cast<float>(senses->m_closeSightElevation) * kDegToRad) {
            normalInCone = true;
        }
    }

    if (!normalInCone && !curiousInCone) {
        if (outBlocker) *outBlocker = nullptr;
        if (outHitPos)  *outHitPos  = eyePos;
        if (outCurious) *outCurious = false;
        if (outSeen)    *outSeen    = false;
        return false;
    }

    // Allies bypass raycast obstruction test
    if (m_flags.IsFlagOn(SENSE_FLAG_ALLY)) {
        if (outHitPos)  *outHitPos  = targetPos;
        if (outCurious) *outCurious = curiousInCone;
        if (outSeen)    *outSeen    = normalInCone;
        return true;
    }

    if (outBlocker) *outBlocker = nullptr;
    if (outHitPos)  *outHitPos  = targetPos;
    if (outCurious) *outCurious = curiousInCone;
    if (outSeen)    *outSeen    = normalInCone;

    if (ed->m_sensesControl.m_canTrackWithoutSight) {
        return true;
    }
    if (senses && senses->m_alwaysSees != 0) {
        return true;
    }

    LegacyCollideInfo colInfo;
    std::memset(&colInfo, 0, sizeof(colInfo));
    colInfo.startPoint = eyePos;
    colInfo.endPoint   = targetPos;
    MULTIBODY_LegacyLineProbe(0x45ac1983u, &colInfo, m_instance);

    if (colInfo.hitInstance != nullptr && colInfo.hitInstance != m_target) {
        if (outBlocker) *outBlocker = colInfo.hitInstance;
        if (outHitPos)  *outHitPos  = colInfo.endPoint;
        return false;
    }
    return true;
}

// 0x004c0080 (PDB: 0x004c1bc0)
bool EnemySense::Hear(const cdc::Euler& relAngles, float dist)
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    const EnemyObjectSensesData* senses =
        static_cast<const EnemyObjectSensesData*>(ed->m_sensesControl.m_currentSensesData);

    if (static_cast<float>(senses->m_soundRadius) <= dist) {
        return false;
    }
    if (std::fabs(relAngles.z) > static_cast<float>(senses->m_soundArc) * kDegToRad) {
        return false;
    }
    if (std::fabs(relAngles.x) > static_cast<float>(senses->m_soundElevation) * kDegToRad) {
        return false;
    }
    return true;
}

// 0x004c0120 (PDB: 0x004c1c60)
void EnemySense::SetKnownInfo()
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    const int* allegiances = static_cast<const int*>(
        EnemyObjectDataControl::GetEnemyObjectAllegiances(ed->m_objectDataControl.m_objectData));

    m_flags.FlagOff(SENSE_FLAG_ENEMY);
    m_flags.FlagOff(SENSE_FLAG_ALLY);
    if (!allegiances) {
        return;
    }

    int targetFaction = static_cast<int>(INSTANCE_Query(m_target, 0xcau));
    // First 8 ints = enemy factions, next 8 ints = ally factions
    for (int i = 0; i < 8; ++i) {
        if (allegiances[i] == targetFaction) {
            m_flags.FlagOn(SENSE_FLAG_ENEMY);
        } else if (allegiances[i + 8] == targetFaction) {
            m_flags.FlagOn(SENSE_FLAG_ALLY);
        }
    }
}

// 0x004c01f0 (PDB: 0x004c1d30)
void EnemySense::SetUncertainInfo(const cdc::Vector3& pos, const cdc::Vector3& sensePos, bool isEnemy)
{
    m_flags.FlagOn(SENSE_FLAG_WASDETECTED);
    m_flags.FlagOn(SENSE_FLAG_WASDETECTED_CURIOUS);
    if (isEnemy) {
        m_flags.FlagOn(SENSE_FLAG_ENEMY);
    }
    m_position = pos;
    m_sensePosition = sensePos;
    m_streamUnit = m_target->currentStreamUnitID;
    SetKnownInfo();
}

// 0x004c0270 (PDB: 0x004c1db0)
bool EnemySense::IsNearAlly(float radius) const
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    return ed->m_sensesControl.IsNearAlly(this, radius);
}

// 0x004c0290 (PDB: 0x004c1dd0)
EnemySensesControl::EnemySensesControl(Instance* inst)
    : m_canTrackWithoutSight(false)
    , m_widenWFLC(false)
    , m_pad862(0)
    , m_currentSensesData(nullptr)
{
    m_complete = true;
    m_cost = 1.0f;
    for (int i = 0; i < 12; ++i) {
        m_enemySenseList[i].m_instance = inst;
        m_enemySenseList[i].m_target = nullptr;
        m_enemySenseList[i].m_flags.ClearAll();
        m_enemySenseList[i].m_blocker = nullptr;
        m_enemySenseList[i].m_position = MakeVec3(0.0f, 0.0f, 0.0f);
        m_enemySenseList[i].m_sensePosition = MakeVec3(0.0f, 0.0f, 0.0f);
        m_enemySenseList[i].m_streamUnit = 0;
        m_enemySenseList[i].m_cost = 1.0f;
    }
    ENEMY_AddToProcessList(inst, this, kEnemyProcList_Senses);
}

EnemySensesControl::~EnemySensesControl() = default;
EnemySense::~EnemySense() = default;

// 0x004c03a0 (PDB: 0x004c1ee0)
void EnemySensesControl::RemoveAll()
{
    for (int i = 0; i < 12; ++i) {
        ClearSenseSlot(m_enemySenseList[i]);
    }
}

// 0x004c0400 (PDB: 0x004c1f40)
void EnemySensesControl::RemoveAllEnemies()
{
    for (int i = 0; i < 12; ++i) {
        if (m_enemySenseList[i].m_flags.IsFlagOn(SENSE_FLAG_ENEMY)) {
            ClearSenseSlot(m_enemySenseList[i]);
        }
    }
}

// 0x004c0460 (PDB: 0x004c1fa0)
const EnemySense* EnemySensesControl::GetNearestEnemyCommon(int maxAge, bool includeCurious)
{
    Instance* owner = m_enemySenseList[0].m_instance;
    EnemySense* bestNotLost = nullptr;
    EnemySense* bestLost = nullptr;
    float bestNotLostDistSq = 1.0e30f; // 0x7149f2ca
    float bestLostDistSq    = 1.0e30f;

    for (int i = 0; i < 12; ++i) {
        EnemySense* s = &m_enemySenseList[i];
        if (!s->m_target) {
            continue;
        }
        if (!s->m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED_CURIOUS) ||
            !s->m_flags.IsFlagOn(SENSE_FLAG_ENEMY)) {
            continue;
        }
        if (!s->m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED) && !includeCurious) {
            continue;
        }

        EnemyTime expiry = s->m_lastDetected;
        expiry.AddTime(maxAge);
        if (g_enemyCurrentTime.m_time[1] > expiry.m_time[1] ||
            (g_enemyCurrentTime.m_time[1] == expiry.m_time[1] &&
             g_enemyCurrentTime.m_time[0] >= expiry.m_time[0])) {
            continue;
        }

        if (s->m_flags.IsFlagOn(SENSE_FLAG_WASLOST)) {
            if (ENEMY_CloserThanReplace(s->m_sensePosition, owner->position, bestLostDistSq)) {
                bestLost = s;
            }
        } else {
            if (ENEMY_CloserThanReplace(s->m_sensePosition, owner->position, bestNotLostDistSq)) {
                bestNotLost = s;
            }
        }
    }

    if (bestNotLost) {
        if (bestNotLost->m_target && bestNotLost->m_target->instanceID == bestNotLost->m_targetID) {
            return bestNotLost;
        }
        ClearSenseSlot(*bestNotLost);
    }

    if (bestLost) {
        if (bestLost->m_target && bestLost->m_target->instanceID == bestLost->m_targetID) {
            return bestLost;
        }
        ClearSenseSlot(*bestLost);
    }

    return nullptr;
}

// 0x004c0610 (PDB: 0x004c2150)
void EnemySensesControl::AddInstance(Instance* target, const cdc::Vector3& pos,
                                     const cdc::Vector3& sensePos, bool isEnemy)
{
    EnemySense* s = GetSenseModify(target);
    if (!s) {
        s = AddToSenses(target);
    }
    if (!s) {
        return;
    }

    bool detected = s->m_flags.IsFlagOn(SENSE_FLAG_DETECTED);
    bool detectedCurious = s->m_flags.IsFlagOn(SENSE_FLAG_DETECTED_CURIOUS);
    if ((!detected && !detectedCurious) ||
        (detectedCurious && !s->m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED))) {
        s->SetUncertainInfo(pos, sensePos, isEnemy);
    }
}

// 0x004c0680 (PDB: 0x004c21c0)
void EnemySensesControl::ResetAsUncertain(const EnemySense* sense, const cdc::Vector3& pos,
                                          bool isEnemy)
{
    EnemySense* s = const_cast<EnemySense*>(sense);
    s->m_flags.ClearAll();
    s->m_streamUnit = 0;
    s->m_position = MakeVec3(0.0f, 0.0f, 0.0f);
    s->m_sensePosition = MakeVec3(0.0f, 0.0f, 0.0f);

    cdc::Vector3 sensePos = pos;
    sensePos.z += kDefaultSenseZ;
    s->SetUncertainInfo(pos, sensePos, isEnemy);
}

// 0x004c06f0 (PDB: 0x004c2230)
void EnemySensesControl::UpdateSensesPosition()
{
    for (int i = 0; i < 12; ++i) {
        EnemySense& s = m_enemySenseList[i];
        if (!s.m_target || s.m_target->instanceID != s.m_targetID) {
            continue;
        }
        if (!s.m_flags.IsFlagOn(SENSE_FLAG_ENEMY)) {
            continue;
        }

        bool detected = s.m_flags.IsFlagOn(SENSE_FLAG_DETECTED);
        if (!detected) {
            EnemyTime grace = s.m_lastDetected;
            grace.AddTime(10);
            if (g_enemyCurrentTime.m_time[1] < grace.m_time[1] ||
                (g_enemyCurrentTime.m_time[1] == grace.m_time[1] &&
                 g_enemyCurrentTime.m_time[0] <= grace.m_time[0])) {
                continue;
            }
        }

        if (detected) {
            cdc::Vector3 sensePos;
            cdc::Matrix* mat = reinterpret_cast<cdc::Matrix*>(INSTANCE_Query(s.m_target, 0x0bu));
            if (mat) {
                sensePos = MakeVec3(mat->col3.x, mat->col3.y, mat->col3.z - 100.0f);
            } else {
                sensePos = MakeVec3(s.m_target->position.x,
                                    s.m_target->position.y,
                                    s.m_target->position.z + kDefaultSenseZ);
            }
            s.UpdatePosition(s.m_target->position, sensePos);
        } else {
            if (s.m_blocker && s.m_blocker->instanceID == s.m_blockerID) {
                cdc::Vector3 newSensePos = MakeVec3(
                    s.m_blocker->position.x + s.m_blockerOffset.x,
                    s.m_blocker->position.y + s.m_blockerOffset.y,
                    s.m_blocker->position.z + s.m_blockerOffset.z);
                cdc::Vector3 delta = MakeVec3(
                    s.m_position.x - s.m_sensePosition.x,
                    s.m_position.y - s.m_sensePosition.y,
                    s.m_position.z - s.m_sensePosition.z);
                cdc::Vector3 newPos = MakeVec3(
                    newSensePos.x - delta.x,
                    newSensePos.y - delta.y,
                    newSensePos.z - delta.z);
                s.UpdatePosition(newPos, newSensePos);
            } else if (s.m_flags.IsFlagOn(SENSE_FLAG_ISLOST)) {
                s.m_blocker = nullptr;
            }
        }
    }
}

// 0x004c0880 (PDB: 0x004c23c0)
void EnemySensesPositionUpdate::Update()
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    ed->m_sensesControl.UpdateSensesPosition();
}

// 0x004c08a0 (PDB: 0x004c23e0)
void EnemySensesControl::Update()
{
    Instance* owner = m_enemySenseList[0].m_instance;
    EnemyData* ed = static_cast<EnemyData*>(owner->extraData);

    const void* combatSenses =
        EnemyObjectDataControl::GetEnemyObjectCombatSensesData(ed->m_objectDataControl.m_objectData);
    if (GetNearestEnemyCommon(0x7fffffff, false) != nullptr && combatSenses != nullptr) {
        m_currentSensesData = const_cast<void*>(combatSenses);
    } else {
        m_currentSensesData = const_cast<void*>(
            EnemyObjectDataControl::GetEnemyObjectSensesData(ed->m_objectDataControl.m_objectData));
    }

    const EnemyObjectSensesData* senses = static_cast<const EnemyObjectSensesData*>(m_currentSensesData);
    float maxRadius = static_cast<float>(senses->m_curiousSightRadius);
    if (static_cast<float>(senses->m_sightRadius) > maxRadius) {
        maxRadius = static_cast<float>(senses->m_sightRadius);
    }
    if (static_cast<float>(senses->m_soundRadius) > maxRadius) {
        maxRadius = static_cast<float>(senses->m_soundRadius);
    }
    if (static_cast<float>(senses->m_scentRadius) > maxRadius) {
        maxRadius = static_cast<float>(senses->m_scentRadius);
    }

    ENEMY_PosTrackerResetIter(&ed->m_posTracker, maxRadius);
    while (Instance* cand = ENEMY_PosTrackerGetNext(&ed->m_posTracker)) {
        if (GetSenseModify(cand) != nullptr) {
            continue;
        }
        if (INSTANCE_Query(cand, 0xcau) == 0) {
            continue;
        }
        if (cand->iflags & 0x800) {
            continue;
        }
        AddToSenses(cand);
    }

    // Notify player whether this enemy currently senses them as an enemy
    if (!ed->m_flags.IsFlagOn(2)) {
        bool hasPlayer = false;
        for (int i = 0; i < 12; ++i) {
            if (m_enemySenseList[i].m_flags.IsFlagOn(SENSE_FLAG_ENEMY) &&
                m_enemySenseList[i].m_target == g_playerInstance) {
                hasPlayer = true;
                break;
            }
        }
        if (hasPlayer && !ed->m_flags.IsFlagOn(1)) {
            INSTANCE_Post(g_playerInstance, 0x0100006a, 1);
            ed->m_flags.FlagOn(1);
        } else if (!hasPlayer && ed->m_flags.IsFlagOn(1)) {
            INSTANCE_Post(g_playerInstance, 0x0100006a, 0);
            ed->m_flags.FlagOff(1);
        }
    }
}

// 0x004c0a80 (PDB: 0x004c25c0)
bool EnemySensesControl::SeenByAlly(const EnemySense* sense) const
{
    Instance* target = sense->m_target;
    for (int i = 0; i < 12; ++i) {
        const EnemySense* ally = &m_enemySenseList[i];
        if (ally == sense || !ally->m_target) {
            continue;
        }
        if (ally->m_target->instanceID != ally->m_targetID) {
            continue;
        }
        if (!ally->m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED_CURIOUS) ||
            !ally->m_flags.IsFlagOn(SENSE_FLAG_ALLY) ||
            !ally->m_flags.IsFlagOn(SENSE_FLAG_SEEN)) {
            continue;
        }
        if (!ally->m_target->object || !(ally->m_target->object->oflags2 & 0x100000)) {
            continue;
        }
        EnemyData* allyED = static_cast<EnemyData*>(ally->m_target->extraData);
        const EnemySense* allyTarget = allyED->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
        if (allyTarget && allyTarget->m_flags.IsFlagOn(SENSE_FLAG_SEEN) && allyTarget->m_target == target) {
            return true;
        }
    }
    return false;
}

// 0x004c0b30 (PDB: 0x004c2670)
bool EnemySense::CheckIfSeenByAlly() const
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    return ed->m_sensesControl.SeenByAlly(this);
}

// 0x004c0b50 (PDB: 0x004c2690)
void EnemySense::Update()
{
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);

    // Validate target instance
    if (!m_target || m_target->instanceID != m_targetID) {
        ClearSenseSlot(*this);
        return;
    }

    bool wasDetectedBefore = m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED);

    cdc::Vector3 eyePos = EnemySensesControl::GetSensePosition(m_instance);
    cdc::Vector3 targetSensePos;
    cdc::Matrix* mat = reinterpret_cast<cdc::Matrix*>(INSTANCE_Query(m_target, 0x0bu));
    if (mat) {
        targetSensePos = MakeVec3(mat->col3.x, mat->col3.y, mat->col3.z - 100.0f);
    } else {
        targetSensePos = MakeVec3(m_target->position.x,
                                  m_target->position.y,
                                  m_target->position.z + kDefaultSenseZ);
    }

    cdc::Euler relAngles = AnglesFromTo(eyePos, targetSensePos);
    relAngles.x = WrapAngleSigned(relAngles.x);
    relAngles.z = WrapAngleSigned(relAngles.z - m_instance->rotation.z);

    SetKnownInfo();

    // Clear per-frame firing-line flags
    m_flags.FlagOff(SENSE_FLAG_CENTERFIRINGLINECLEAR);
    m_flags.FlagOff(SENSE_FLAG_WIDELEFTFIRINGLINECLEAR);
    m_flags.FlagOff(SENSE_FLAG_WIDERIGHTFIRINGLINECLEAR);
    m_flags.FlagOff(SENSE_FLAG_LEFTFIRINGLINECLEAR);
    m_flags.FlagOff(SENSE_FLAG_RIGHTFIRINGLINECLEAR);

    float dist = cdc::Dist3(eyePos, targetSensePos);

    BaseInstance* blocker = nullptr;
    cdc::Vector3 hitPos = eyePos;
    bool seenCurious = false;
    bool seenNormal = false;
    bool doFiringLines = false;
    cdc::Vector3 fireTargetPos = eyePos;

    if (See(&blocker, &hitPos, &seenCurious, &seenNormal, eyePos, targetSensePos, relAngles, dist)) {
        if (seenCurious) {
            m_flags.FlagOn(SENSE_FLAG_WASDETECTED_CURIOUS);
            m_flags.FlagOn(SENSE_FLAG_DETECTED_CURIOUS);
            m_flags.FlagOn(SENSE_FLAG_SEEN_CURIOUS);
        }
        if (seenNormal) {
            m_flags.FlagOn(SENSE_FLAG_WASDETECTED);
            m_flags.FlagOn(SENSE_FLAG_DETECTED);
            m_flags.FlagOn(SENSE_FLAG_SEEN);
            m_flags.FlagOn(SENSE_FLAG_WASSEEN);
        }
        m_flags.FlagOff(SENSE_FLAG_WASLOST);
        m_flags.FlagOff(SENSE_FLAG_ISLOST);
        SetPositionInfo(targetSensePos, true);
        m_flags.FlagOff(SENSE_FLAG_BEHINDSHOOTHROUGH);
        if (m_flags.IsFlagOn(SENSE_FLAG_ENEMY)) {
            m_flags.FlagOn(SENSE_FLAG_CENTERFIRINGLINECLEAR);
            fireTargetPos = targetSensePos;
            doFiringLines = true;
        }
    } else {
        m_flags.FlagOff(SENSE_FLAG_SEEN);
        m_flags.FlagOff(SENSE_FLAG_SEEN_CURIOUS);
        m_lastNotSeen = g_enemyCurrentTime;

        if (Hear(relAngles, dist) || Smell(dist) ||
            (m_flags.IsFlagOn(SENSE_FLAG_ENEMY) && CheckIfSeenByAlly())) {
            m_flags.FlagOn(SENSE_FLAG_WASDETECTED_CURIOUS);
            m_flags.FlagOn(SENSE_FLAG_WASDETECTED);
            m_flags.FlagOn(SENSE_FLAG_DETECTED);
            m_flags.FlagOn(SENSE_FLAG_DETECTED_CURIOUS);
            m_flags.FlagOff(SENSE_FLAG_WASLOST);
            m_flags.FlagOff(SENSE_FLAG_ISLOST);
        } else {
            m_flags.FlagOff(SENSE_FLAG_DETECTED);
            m_flags.FlagOff(SENSE_FLAG_DETECTED_CURIOUS);
            m_flags.FlagOff(SENSE_FLAG_SEEN);
            m_flags.FlagOff(SENSE_FLAG_SEEN_CURIOUS);
        }

        SetPositionInfo(targetSensePos, m_flags.IsFlagOn(SENSE_FLAG_DETECTED));

        if (m_flags.IsFlagOn(SENSE_FLAG_ENEMY) && m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED)) {
            cdc::Vector3 lastKnownPos = m_sensePosition;
            cdc::Euler lastAngles = AnglesFromTo(eyePos, lastKnownPos);
            lastAngles.x = WrapAngleSigned(lastAngles.x);
            lastAngles.z = WrapAngleSigned(lastAngles.z - m_instance->rotation.z);
            float lastDist = cdc::Dist3(eyePos, lastKnownPos);

            bool lastSeen = false;
            bool canSeeLast = See(&blocker, &hitPos, nullptr, &lastSeen,
                                  eyePos, lastKnownPos, lastAngles, lastDist);
            if (canSeeLast || cdc::Dist3(hitPos, eyePos) > kShootThroughDist) {
                m_flags.FlagOn(SENSE_FLAG_CENTERFIRINGLINECLEAR);
                fireTargetPos = lastKnownPos;
                doFiringLines = true;
            } else if (lastSeen) {
                fireTargetPos = lastKnownPos;
                doFiringLines = true;
            }

            if (!m_flags.IsFlagOn(SENSE_FLAG_DETECTED)) {
                if (canSeeLast) {
                    m_flags.FlagOn(SENSE_FLAG_ISLOST);
                    m_flags.FlagOn(SENSE_FLAG_WASLOST);
                } else {
                    m_flags.FlagOff(SENSE_FLAG_ISLOST);
                }
            }

            m_flags.FlagOff(SENSE_FLAG_BEHINDSHOOTHROUGH);
            if (blocker) {
                Instance* bInst = static_cast<Instance*>(blocker);
                if (!(bInst->iflags & 0x400000) &&
                    bInst->object && (bInst->object->oflags & 0x20000000) &&
                    (OBJ_IsBreakable(bInst) || INSTANCE_Query(bInst, 0x13fu) != 0) &&
                    cdc::Dist3(hitPos, lastKnownPos) < kShootThroughDist &&
                    cdc::Dist3(eyePos, hitPos) > kShootThroughDist) {
                    m_flags.FlagOn(SENSE_FLAG_BEHINDSHOOTHROUGH);
                }
            }
        }
    }

    // Track moving blocker offset
    if (blocker) {
        Instance* bInst = static_cast<Instance*>(blocker);
        if (!bInst->object || !(bInst->object->oflags2 & 0x100000)) {
            m_blocker = blocker;
            m_blockerID = blocker->instanceID;
            m_blockerOffset = MakeVec3(
                m_sensePosition.x - blocker->position.x,
                m_sensePosition.y - blocker->position.y,
                m_sensePosition.z - blocker->position.z);
        }
    } else {
        m_blocker = nullptr;
        m_blockerID = 0;
        m_blockerOffset = MakeVec3(0.0f, 0.0f, 0.0f);
    }

    // Firing-line lateral probes (left/right + wide left/right)
    if (doFiringLines) {
        m_flags.FlagOn(SENSE_FLAG_DOFIRINGLINECLEAR);
        cdc::Vector3 dir = MakeVec3(
            fireTargetPos.x - eyePos.x,
            fireTargetPos.y - eyePos.y,
            fireTargetPos.z - eyePos.z);
        cdc::Vector3 up = MakeVec3(0.0f, 0.0f, 1.0f);
        cdc::Vector3 side = Cross3(dir, up);
        float sideLen = std::sqrt(Dot3(side, side));
        float dirLen  = std::sqrt(Dot3(dir, dir));
        if (sideLen > 1e-6f && dirLen > 1e-6f) {
            dir.x = (dir.x / dirLen) * 1000.0f;
            dir.y = (dir.y / dirLen) * 1000.0f;
            dir.z = (dir.z / dirLen) * 1000.0f;

            side.x = (side.x / sideLen) * 80.0f;
            side.y = (side.y / sideLen) * 80.0f;
            side.z = (side.z / sideLen) * 80.0f;

            // Left firing line (+side)
            cdc::Vector3 lStart = MakeVec3(eyePos.x + side.x, eyePos.y + side.y, eyePos.z + side.z);
            cdc::Vector3 lEnd   = MakeVec3(lStart.x + dir.x,  lStart.y + dir.y,  lStart.z + dir.z);
            if (CheckFiringLineProbe(lStart, lEnd, m_instance, m_target)) {
                m_flags.FlagOn(SENSE_FLAG_LEFTFIRINGLINECLEAR);
            }

            // Right firing line (-side)
            cdc::Vector3 rStart = MakeVec3(eyePos.x - side.x, eyePos.y - side.y, eyePos.z - side.z);
            cdc::Vector3 rEnd   = MakeVec3(rStart.x + dir.x,  rStart.y + dir.y,  rStart.z + dir.z);
            if (CheckFiringLineProbe(rStart, rEnd, m_instance, m_target)) {
                m_flags.FlagOn(SENSE_FLAG_RIGHTFIRINGLINECLEAR);
            }

            // Wide firing lines (scale by 2.0 if m_widenWFLC, else 1.5)
            float wideScale = ed->m_sensesControl.m_widenWFLC ? 2.0f : 1.5f;
            side.x *= wideScale;
            side.y *= wideScale;
            side.z *= wideScale;

            cdc::Vector3 wlStart = MakeVec3(eyePos.x + side.x, eyePos.y + side.y, eyePos.z + side.z);
            cdc::Vector3 wlEnd   = MakeVec3(wlStart.x + dir.x, wlStart.y + dir.y, wlStart.z + dir.z);
            if (CheckFiringLineProbe(wlStart, wlEnd, m_instance, m_target)) {
                m_flags.FlagOn(SENSE_FLAG_WIDELEFTFIRINGLINECLEAR);
            }

            cdc::Vector3 wrStart = MakeVec3(eyePos.x - side.x, eyePos.y - side.y, eyePos.z - side.z);
            cdc::Vector3 wrEnd   = MakeVec3(wrStart.x + dir.x, wrStart.y + dir.y, wrStart.z + dir.z);
            if (CheckFiringLineProbe(wrStart, wrEnd, m_instance, m_target)) {
                m_flags.FlagOn(SENSE_FLAG_WIDERIGHTFIRINGLINECLEAR);
            }
        }
    } else {
        m_flags.FlagOff(SENSE_FLAG_DOFIRINGLINECLEAR);
    }

    if (ed->m_sensesControl.BlockedByNonEnemy(this)) {
        m_flags.FlagOn(SENSE_FLAG_BLOCKEDBYNONENEMY);
    } else {
        m_flags.FlagOff(SENSE_FLAG_BLOCKEDBYNONENEMY);
    }

    // First-time detection of an enemy triggers an alarm to nearby allies
    if (m_flags.IsFlagOn(SENSE_FLAG_ENEMY) && !wasDetectedBefore && m_flags.IsFlagOn(SENSE_FLAG_WASDETECTED)) {
        ENEMY_SendAlarmToAllies(m_instance, m_target, m_position, m_sensePosition, true, false);
    }
}
