#include "game/enemy/enemyhelper.h"

#include <cmath>
#include <cstring>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/gameloop.h"

// External engine & enemy subsystem symbols resolved across TUs
struct AnimFragment;
struct BarkCollection;
struct LineProbeResult {
    cdc::Vector3 hitPos;
    cdc::Vector3 hitNormal;
    BaseInstance* hitInstance;
    uint32_t data[8];
};

extern Instance* g_playerInstance; // 0x010e52bc (gameTrackerX.playerInstance)

// State singletons (resolved in enemystateb.obj)
extern EnemyState g_enemyPanicBackupState; // 0x010fe2e8
extern EnemyState g_enemyPanicLookState;   // 0x010fe2c8
extern EnemyState g_enemySidestepState;    // 0x010fe308

extern bool ENEMY_SwitchStateInternal(EnemyStateControl* ctrl, Instance* instance,
                                      EnemyState& state, int msgType, const void* data);
extern bool ENEMY_RequestPanicDive(float dir, Instance* instance, const Instance* source,
                                   const EnemyObjectPanicData* obPanicData, float panicAngle);
extern void ENEMY_PlayBark(Instance* instance, int priority, const BarkCollection& barks);

extern void SAVE_MarkDeadDead(Instance* instance);
extern void SAVE_DoInstanceDeadDead(Instance* instance);
extern AnimFragment* G2Instance_GetKeylist(BaseInstance* instance, int animID);
extern Object* OBTABLE_FindObject(int objectID);
extern int INSTANCE_GetMarkerMatrix(Instance* instance, int markerID, cdc::Matrix* outMat, int flags);
extern Instance* INSTANCE_BirthObject(int streamUnitID, const cdc::Vector3* pos,
                                      const cdc::Euler* rot, void* introData,
                                      Object* object, int introID, int flags);
extern void* INSTANCE_QueryEx(BaseInstance* instance, int queryType, void* data);
extern void INSTANCE_Post(Instance* instance, int message, intptr_t data);
extern bool MULTIBODY_LineProbe(uint32_t mask, const cdc::Vector3& start,
                                const cdc::Vector3& end, LineProbeResult& result,
                                BaseInstance* ignore);

// EnemyGrounding::SetInstanceOffset (defined in enemymove.cpp)
extern void ENEMY_GroundingSetInstanceOffset(EnemyGrounding* grounding, BaseInstance* parent,
                                             const cdc::Vector3& offset, const cdc::Euler& rot);

// Static LCG seed at 0x010e591c (shared game random)
extern uint32_t g_enemyRandSeed;

namespace {

constexpr float kPi        = 3.14159274f;
constexpr float kTwoPi     = 6.28318548f;
constexpr float kHalfPi    = 1.57079637f;
constexpr float kInvTwoPi  = 0.159154937f;
constexpr float kDegToRad  = 0.0174532924f;
constexpr float kRandTwoPi = 0.000191753454f; // 2*pi / 32767
constexpr float kRandTwo   = 6.10370189e-05f; // 2 / 32767

inline cdc::Vector3 MakeVec3(float x, float y, float z)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
}

inline int EnemyRand15()
{
    g_enemyRandSeed = g_enemyRandSeed * 0x41c64e6du + 0x3039u;
    return static_cast<int>((g_enemyRandSeed >> 16) & 0x7fffu);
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

inline float ClampFloat(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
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

inline float AngleFromPosToPos(const cdc::Vector3& from, const cdc::Vector3& to)
{
    return std::atan2(to.y - from.y, to.x - from.x) - kHalfPi;
}

inline void InitVehicleIntroData(EnemyIntroDataTag* tag, int subType)
{
    std::memset(reinterpret_cast<uint8_t*>(tag) + 0x1c, 0, 0x2e);
    const float kHuge = 1.0e9f; // 0x4e6e6b28
    std::memcpy(reinterpret_cast<uint8_t*>(tag) + 0x04, &kHuge, sizeof(float));
    std::memcpy(reinterpret_cast<uint8_t*>(tag) + 0x08, &kHuge, sizeof(float));
    uint32_t flags = 0x30000000u;
    std::memcpy(reinterpret_cast<uint8_t*>(tag) + 0x34, &flags, sizeof(uint32_t));
    reinterpret_cast<uint8_t*>(tag)[0x0c] = 0;
    tag->type = 0x0f;
    std::memcpy(reinterpret_cast<uint8_t*>(tag) + 0x30, &subType, sizeof(int));
}

inline cdc::Vector3 ComputeTraversalOffset(const EnemyTime& startTime,
                                           int16_t width, int16_t period,
                                           const cdc::Vector3& targetPos,
                                           Instance* instance)
{
    cdc::Vector3 offset = MakeVec3(0.0f, 0.0f, 0.0f);
    if (width <= 0 || period <= 0) {
        return offset;
    }

    float phase = g_enemyCurrentTime.MultAfter(startTime, static_cast<float>(period * 2));
    cdc::Vector3 delta = MakeVec3(
        targetPos.x - instance->position.x,
        targetPos.y - instance->position.y,
        targetPos.z - instance->position.z);

    // Perpendicular in XY plane: (-delta.y, delta.x, 0)
    cdc::Vector3 perp = MakeVec3(-delta.y, delta.x, 0.0f);
    float len = std::sqrt(perp.x * perp.x + perp.y * perp.y);
    if (len > 1e-6f) {
        perp.x /= len;
        perp.y /= len;
    }

    float scale = std::cos(phase * kTwoPi) * static_cast<float>(width);
    offset.x = perp.x * scale;
    offset.y = perp.y * scale;
    offset.z = 0.0f;
    offset.w = 0.0f;
    return offset;
}

} // namespace

// 0x004b1430 (PDB: 0x004b2fa0)
bool ENEMY_SwitchState(Instance* instance, EnemyState& state, const EnemyPanicSwitchData& data)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    return ENEMY_SwitchStateInternal(&ed->m_stateControl, instance, state, 0x11, &data);
}

// 0x004b1470 (PDB: 0x004b2fe0)
bool ENEMY_SwitchState(Instance* instance, EnemyState& state, const EnemySidestepSwitchData& data)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    return ENEMY_SwitchStateInternal(&ed->m_stateControl, instance, state, 0x12, &data);
}

// 0x004b14b0 (PDB: 0x004b3020)
bool ENEMY_InRange(const cdc::Vector3& pos, const cdc::Vector3& dir,
                   const cdc::Vector3& right, const cdc::Vector3& targetPos,
                   const EnemyJeepRange& range)
{
    cdc::Vector3 diff = MakeVec3(
        targetPos.x - pos.x,
        targetPos.y - pos.y,
        targetPos.z - pos.z);

    float angle = WrapAngleSigned(AngleFromPosToPos(dir, diff));
    float distSq = Dot3(diff, diff);
    float sideDot = Dot3(right, diff);

    float arcStart, arcEnd, nearSq, farSq;
    if (sideDot <= 0.0f) {
        arcStart = static_cast<float>(range.m_leftStart) * kDegToRad;
        arcEnd   = static_cast<float>(range.m_leftEnd)   * kDegToRad;
        nearSq   = static_cast<float>(static_cast<int>(range.m_leftNear) * static_cast<int>(range.m_leftNear));
        farSq    = static_cast<float>(static_cast<int>(range.m_leftFar)  * static_cast<int>(range.m_leftFar));
    } else {
        arcStart = static_cast<float>(range.m_rightStart) * kDegToRad;
        arcEnd   = static_cast<float>(range.m_rightEnd)   * kDegToRad;
        nearSq   = static_cast<float>(static_cast<int>(range.m_rightNear) * static_cast<int>(range.m_rightNear));
        farSq    = static_cast<float>(static_cast<int>(range.m_rightFar)  * static_cast<int>(range.m_rightFar));
    }

    return (angle >= arcStart && angle <= arcEnd && distSq >= nearSq && distSq <= farSq);
}

// 0x004b1660 (PDB: 0x004b31d0)
bool ENEMY_InRange_NoArcs(const cdc::Vector3& pos, const cdc::Vector3& targetPos,
                          const EnemyRange& range)
{
    float dx = targetPos.x - pos.x;
    float dy = targetPos.y - pos.y;
    float dz = targetPos.z - pos.z;
    float dist2D = std::sqrt(dx * dx + dy * dy);

    if (dist2D < static_cast<float>(range.m_rangeFront)) {
        return false;
    }
    if (dist2D > static_cast<float>(range.m_rangeBack)) {
        return false;
    }
    if (dz < static_cast<float>(range.m_heightBottom)) {
        return false;
    }
    if (dz > static_cast<float>(range.m_heightTop)) {
        return false;
    }
    return true;
}

// 0x004b1720 (PDB: 0x004b3290)
bool ENEMY_InRange(const cdc::Vector3& pos, const cdc::Euler& rot,
                   const cdc::Vector3& targetPos, const EnemyRange& range)
{
    if (!ENEMY_InRange_NoArcs(pos, targetPos, range)) {
        return false;
    }

    float relAngle = WrapAngleSigned(AngleFromPosToPos(pos, targetPos) - rot.z);
    float arcStart = static_cast<float>(range.m_arcStart) * kDegToRad;
    float arcEnd   = static_cast<float>(range.m_arcEnd)   * kDegToRad;

    if (arcStart <= arcEnd) {
        if (relAngle >= arcStart && relAngle <= arcEnd) {
            return true;
        }
    }
    if (arcStart > arcEnd) {
        if (relAngle >= arcStart || relAngle <= arcEnd) {
            return true;
        }
    }
    return false;
}

// 0x004b1820 (PDB: 0x004b3390)
EnemyAttackDirection ENEMY_GetAttackDirection(Instance* instance, const cdc::Vector3& targetPos)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    const void* bikerData = EnemyObjectDataControl::GetEnemyObjectBikerAttackData(ed->m_objectDataControl.m_objectData);
    float angle = WrapAngleSigned(AngleFromPosToPos(instance->position, targetPos));

    const uint8_t* raw = static_cast<const uint8_t*>(bikerData);
    int16_t leftStart, leftEnd, rightStart, rightEnd;
    std::memcpy(&leftStart,  raw + 0xce, sizeof(int16_t));
    std::memcpy(&leftEnd,    raw + 0xc4, sizeof(int16_t));
    std::memcpy(&rightStart, raw + 0xca, sizeof(int16_t));
    std::memcpy(&rightEnd,   raw + 0xc8, sizeof(int16_t));

    if (angle >= static_cast<float>(leftStart) * kDegToRad &&
        angle <= static_cast<float>(leftEnd) * kDegToRad) {
        return EAD_LEFT;
    }
    if (angle >= static_cast<float>(rightStart) * kDegToRad &&
        angle <= static_cast<float>(rightEnd) * kDegToRad) {
        return EAD_RIGHT;
    }
    return EAD_COUNT;
}

// 0x004b1920 (PDB: 0x004b3490)
void ENEMY_KillEnemy(Instance* instance)
{
    SAVE_MarkDeadDead(instance);
    SAVE_DoInstanceDeadDead(instance);
    instance->iflags |= 0x20;
}

// 0x004b1950 (PDB: 0x004b34c0)
void ENEMY_StartPanic(float dir, Instance* instance, const Instance* source,
                      const EnemyObjectPanicData* obPanicData, float panicAngle)
{
    int roll = EnemyRand15() % 100;
    int diveChance = obPanicData->m_diveChance;

    if (roll < diveChance) {
        if (!ENEMY_RequestPanicDive(dir, instance, source, obPanicData, panicAngle)) {
            return;
        }
    } else {
        int backupChance = obPanicData->m_backupChance;
        if (roll <= diveChance + backupChance) {
            int sign = ((EnemyRand15() * 2) % 2) - 1;
            EnemyPanicSwitchData sw;
            sw.m_obPanicData = obPanicData;
            sw.m_dir = dir + static_cast<float>(sign) * panicAngle * kDegToRad;
            sw.m_leftRight = 0;
            EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
            ENEMY_SwitchStateInternal(&ed->m_stateControl, instance, g_enemyPanicBackupState, 0x11, &sw);
        } else if (roll <= diveChance + backupChance + obPanicData->m_lookChance) {
            int sign = ((EnemyRand15() * 2) % 2) - 1;
            EnemyPanicSwitchData sw;
            sw.m_obPanicData = obPanicData;
            sw.m_dir = dir + static_cast<float>(sign) * panicAngle * kDegToRad;
            sw.m_leftRight = 0;
            ENEMY_SwitchState(instance, g_enemyPanicLookState, sw);
        } else {
            return;
        }
    }

    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    const uint8_t* barkCollection = static_cast<const uint8_t*>(ed->m_barksData.m_barks);
    const uint8_t* barkPriorities = static_cast<const uint8_t*>(ed->m_barksData.m_barksMain);
    if (barkCollection && barkPriorities) {
        int16_t priority = 0;
        std::memcpy(&priority, barkPriorities + 0x12, sizeof(int16_t));
        ENEMY_PlayBark(instance, priority,
                       *reinterpret_cast<const BarkCollection*>(barkCollection + 0x3c));
    }
}

// 0x004b1b00 (PDB: 0x004b3670)
bool ENEMY_IsPosInMoveLimits(Instance* instance, const cdc::Vector3& pos, const cdc::Vector3& targetPos)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    if (!ed->m_combat.InMovePosLimits(pos, targetPos)) {
        return false;
    }
    if (!ed->m_attackWave.InMovePosLimits(instance, pos, targetPos)) {
        return false;
    }
    if (!ed->m_fireTeam.InMovePosLimits(pos)) {
        return false;
    }
    return true;
}

// 0x004b1b60 (PDB: 0x004b36d0)
bool ENEMY_IsPosInMoveLimits(Instance* instance, const cdc::Vector3& pos)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    const EnemySense* nearest = ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
    cdc::Vector3 targetPos = nearest ? nearest->m_position : instance->position;
    return ENEMY_IsPosInMoveLimits(instance, pos, targetPos);
}

// 0x004b1bd0 (PDB: 0x004b3740)
bool ENEMY_HasMeleeAttack(Instance* instance)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    const void* objData = ed->m_objectDataControl.m_objectData;
    const uint8_t* deep  = static_cast<const uint8_t*>(EnemyObjectDataControl::GetEnemyObjectDeepAttackData(objData));
    const uint8_t* sweep = static_cast<const uint8_t*>(EnemyObjectDataControl::GetEnemyObjectSweepAttackData(objData));
    const uint8_t* melee = static_cast<const uint8_t*>(EnemyObjectDataControl::GetEnemyObjectMeleeAttackData(objData));

    int total = 0;
    if (deep)  { int16_t c = 0; std::memcpy(&c, deep  + 0x1c, sizeof(int16_t)); total += c; }
    if (sweep) { int16_t c = 0; std::memcpy(&c, sweep + 0x1c, sizeof(int16_t)); total += c; }
    if (melee) { int16_t c = 0; std::memcpy(&c, melee + 0x1c, sizeof(int16_t)); total += c; }
    return total > 0;
}

// 0x004b1c50 (PDB: 0x004b37c0)
int GetPathSide(const cdc::Vector3* moveDir, const Instance* instance, const Instance* target)
{
    if (moveDir) {
        float len = std::sqrt(Dot3(*moveDir, *moveDir));
        if (len > 1.0f) {
            cdc::Vector3 norm = MakeVec3(
                moveDir->x / len,
                moveDir->y / len,
                moveDir->z / len);
            cdc::Vector3 toInst = MakeVec3(
                instance->position.x - target->position.x,
                instance->position.y - target->position.y,
                instance->position.z - target->position.z);
            cdc::Vector3 cross = Cross3(toInst, norm);
            return (cross.z > 0.0f) ? 1 : -1;
        }
    }
    return ((EnemyRand15() & 1) * 2) - 1;
}

// 0x004b1d50 (PDB: 0x004b38c0)
void ENEMY_CreateJeepDriverIntroData(EnemyIntroDataTag* tag)
{
    InitVehicleIntroData(tag, 0x0c);
}

// 0x004b1db0 (PDB: 0x004b3920)
void ENEMY_CreateJeepGunnerIntroData(EnemyIntroDataTag* tag)
{
    InitVehicleIntroData(tag, 0x0b);
}

// 0x004b1e10 (PDB: 0x004b3980)
void ENEMY_CreateMeatTurretIntroData(EnemyIntroDataTag* tag)
{
    InitVehicleIntroData(tag, 0x0a);
}

// 0x004b1e70 (PDB: 0x004b39e0)
void ENEMY_CreateBikerIntroData(EnemyIntroDataTag* tag)
{
    InitVehicleIntroData(tag, 0x09);
}

// 0x004b1ed0 (PDB: 0x004b3a40)
void ENEMY_SetParent(Instance* instance, BaseInstance* parent, Instance* target)
{
    cdc::Vector3 offset = MakeVec3(
        target->position.x - parent->position.x,
        target->position.y - parent->position.y,
        target->position.z - parent->position.z);
    EnemyData* ed = static_cast<EnemyData*>(target->extraData);
    ENEMY_GroundingSetInstanceOffset(&ed->m_grounding, parent, offset, parent->rotation);
    INSTANCE_Post(instance, 0x100012, reinterpret_cast<intptr_t>(target));
}

// 0x004b1f30 (PDB: 0x004b3aa0)
bool IsValidTurnAnim(const Instance* instance, int animID)
{
    AnimFragment* frag = G2Instance_GetKeylist(const_cast<Instance*>(instance), animID);
    if (!frag) {
        return false;
    }
    const float* quat = reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(frag) + 0x0c);
    float magSq = quat[0] * quat[0] + quat[1] * quat[1] + quat[2] * quat[2];
    return magSq > 0.0001f;
}

// 0x004b1fd0 (PDB: 0x004b3b40)
bool ENEMY_InRange(const cdc::Vector3& pos, const cdc::Vector3& forward,
                   const cdc::Vector3& right, const cdc::Vector3& up,
                   const cdc::Vector3& targetPos, const EnemyBikerRange& range)
{
    cdc::Vector3 diff = MakeVec3(
        targetPos.x - pos.x,
        targetPos.y - pos.y,
        targetPos.z - pos.z);

    float angle = WrapAngleSigned(AngleFromPosToPos(forward, targetPos));
    if (angle < static_cast<float>(range.m_arcEnd) * kDegToRad ||
        angle > static_cast<float>(range.m_arcStart) * kDegToRad) {
        return false;
    }

    float fwdDot = Dot3(forward, diff);
    float absY = std::fabs(diff.y);
    float fwdLimit = (fwdDot >= 0.0f)
        ? static_cast<float>(range.m_rangeFront)
        : static_cast<float>(range.m_rangeBack);
    if (absY > fwdLimit) {
        return false;
    }

    float rightDot = Dot3(right, diff);
    float absX = std::fabs(diff.x);
    float rightLimit = (rightDot >= 0.0f)
        ? static_cast<float>(range.m_rangeRight)
        : static_cast<float>(range.m_rangeLeft);
    if (absX > rightLimit) {
        return false;
    }

    float upDot = Dot3(up, diff);
    float absZ = std::fabs(diff.z);
    float upLimit = (upDot >= 0.0f)
        ? static_cast<float>(range.m_rangeBottom)
        : static_cast<float>(range.m_rangeTop);
    if (absZ > upLimit) {
        return false;
    }

    return true;
}

// 0x004b21c0 (PDB: 0x004b3d30)
Instance* ENEMY_BirthInstance(Instance* parent, int objectID, int markerOrSegment, int introID)
{
    Object* obj = OBTABLE_FindObject(objectID);
    if (!obj) {
        return nullptr;
    }

    cdc::Vector3 spawnPos = parent->position;
    if (markerOrSegment < 0) {
        cdc::Matrix mat;
        if (INSTANCE_GetMarkerMatrix(parent, -markerOrSegment, &mat, 0) != 0) {
            spawnPos = MakeVec3(mat.col3.x, mat.col3.y, mat.col3.z);
        }
    } else if (markerOrSegment > 0) {
        if (parent->matrix) {
            const cdc::Vector& c3 = parent->matrix[markerOrSegment].col3;
            spawnPos = MakeVec3(c3.x, c3.y, c3.z);
        }
    }

    Instance* born = INSTANCE_BirthObject(parent->currentStreamUnitID, &spawnPos, &parent->rotation,
                                          nullptr, obj, introID, 1);
    if (born) {
        born->iflags2 |= 0x20000;
    }
    return born;
}

// 0x004b2280 (PDB: 0x004b3df0)
cdc::Vector3 ENEMY_GetTargetOffset(const EnemyAttackData* attackData,
                                   const cdc::Vector3& targetPos, Instance* instance)
{
    if (!attackData || !attackData->m_obAttackData) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }
    const uint8_t* raw = static_cast<const uint8_t*>(attackData->m_obAttackData);
    int16_t width = 0, period = 0;
    std::memcpy(&width,  raw + 0x98, sizeof(int16_t));
    std::memcpy(&period, raw + 0x9a, sizeof(int16_t));
    return ComputeTraversalOffset(attackData->m_traversalFireStartTime, width, period, targetPos, instance);
}

// 0x004b23c0 (PDB: 0x004b3f30)
cdc::Vector3 ENEMY_GetTargetOffset(const EnemyBikerAttackData* attackData,
                                   const cdc::Vector3& targetPos, Instance* instance)
{
    if (!attackData || !attackData->m_obBikerAttackData) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }
    const uint8_t* raw = static_cast<const uint8_t*>(attackData->m_obBikerAttackData);
    int16_t width = 0, period = 0;
    std::memcpy(&width,  raw + 0xa4, sizeof(int16_t));
    std::memcpy(&period, raw + 0xa6, sizeof(int16_t));
    return ComputeTraversalOffset(attackData->m_traversalFireStartTime, width, period, targetPos, instance);
}

// 0x004b2500 (PDB: 0x004b4070)
cdc::Vector3 ENEMY_GetTargetOffset(const EnemyJeepDriverAttackData* attackData,
                                   const cdc::Vector3& targetPos, Instance* instance)
{
    if (!attackData || !attackData->m_obAttackData) {
        return MakeVec3(0.0f, 0.0f, 0.0f);
    }
    const uint8_t* raw = static_cast<const uint8_t*>(attackData->m_obAttackData);
    int16_t width = 0, period = 0;
    std::memcpy(&width,  raw + 0x6e, sizeof(int16_t));
    std::memcpy(&period, raw + 0x6c, sizeof(int16_t));
    return ComputeTraversalOffset(attackData->m_traversalFireStartTime, width, period, targetPos, instance);
}

// 0x004b2630 (PDB: 0x004b41a0)
bool ENEMY_GetTargetPosition(cdc::Vector3& outPos, Instance* instance,
                             const EnemySense* sense, const EnemyAttackData* attackData)
{
    int attackType = attackData ? attackData->m_type : 0;
    if (!sense || attackType < 0 || attackType > 5) {
        return false;
    }

    switch (attackType) {
    case 0:
    case 1:
    case 2:
        outPos = sense->m_sensePosition;
        break;
    case 3:
    case 4:
    case 5:
        outPos = sense->m_lastDetectedSensePosition;
        break;
    default:
        return false;
    }

    struct AimLagQuery {
        float aimLagMult;
        float aimLagTime;
    } queryData;

    queryData.aimLagMult = 1.0f;
    queryData.aimLagTime = 0.0f;
    if (attackData && attackData->m_obAttackData) {
        std::memcpy(&queryData.aimLagMult,
                    static_cast<const uint8_t*>(attackData->m_obAttackData) + 0x90,
                    sizeof(float));
    }

    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    std::memcpy(&queryData.aimLagTime,
                reinterpret_cast<const uint8_t*>(ed) + 0x2020,
                sizeof(float));

    const cdc::Vector3* lagOffset = static_cast<const cdc::Vector3*>(
        INSTANCE_QueryEx(sense->m_target, 0xd0, &queryData));

    cdc::Vector3 totalOffset = ENEMY_GetTargetOffset(attackData, outPos, instance);
    if (lagOffset) {
        totalOffset.x += lagOffset->x;
        totalOffset.y += lagOffset->y;
        totalOffset.z += lagOffset->z;
    }

    outPos.x += totalOffset.x;
    outPos.y += totalOffset.y;
    outPos.z += totalOffset.z;

    if (attackData && attackData->m_obAttackData) {
        float maxHeightDelta = 0.0f;
        std::memcpy(&maxHeightDelta,
                    static_cast<const uint8_t*>(attackData->m_obAttackData) + 0xa0,
                    sizeof(float));
        if (maxHeightDelta >= 0.0f) {
            outPos.z = ClampFloat(outPos.z,
                                  attackData->m_targetStartHeight - maxHeightDelta,
                                  attackData->m_targetStartHeight + maxHeightDelta);
        }
    }

    return true;
}

// 0x004b27d0 (PDB: 0x004b4340)
bool ENEMY_GetTargetPosition(cdc::Vector3& outPos, Instance* instance,
                             const EnemyBikerAttackData* attackData)
{
    if (!attackData->m_target.Verify()) {
        return false;
    }
    EnemySense* sense = attackData->m_target.m_sense;
    if (!sense) {
        return false;
    }

    outPos = g_playerInstance->position;
    cdc::Matrix* mat = reinterpret_cast<cdc::Matrix*>(INSTANCE_Query(g_playerInstance, 0x0bu));
    if (mat) {
        outPos = MakeVec3(mat->col3.x, mat->col3.y, mat->col3.z - 100.0f);
    }

    struct AimLagQuery {
        float aimLagMult;
        float aimLagTime;
    } queryData;

    queryData.aimLagMult = 1.0f;
    queryData.aimLagTime = 0.0f;
    if (attackData && attackData->m_obBikerAttackData) {
        std::memcpy(&queryData.aimLagMult,
                    static_cast<const uint8_t*>(attackData->m_obBikerAttackData) + 0x9c,
                    sizeof(float));
    }

    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    std::memcpy(&queryData.aimLagTime,
                reinterpret_cast<const uint8_t*>(ed) + 0x2020,
                sizeof(float));

    const cdc::Vector3* lagOffset = static_cast<const cdc::Vector3*>(
        INSTANCE_QueryEx(sense->m_target, 0xd0, &queryData));

    cdc::Vector3 totalOffset = ENEMY_GetTargetOffset(attackData, outPos, instance);
    if (lagOffset) {
        totalOffset.x += lagOffset->x;
        totalOffset.y += lagOffset->y;
        totalOffset.z += lagOffset->z;
    }

    outPos.x += totalOffset.x;
    outPos.y += totalOffset.y;
    outPos.z += totalOffset.z;

    if (attackData && attackData->m_obBikerAttackData) {
        float maxHeightDelta = 0.0f;
        std::memcpy(&maxHeightDelta,
                    static_cast<const uint8_t*>(attackData->m_obBikerAttackData) + 0xac,
                    sizeof(float));
        if (maxHeightDelta >= 0.0f) {
            outPos.z = ClampFloat(outPos.z,
                                  attackData->m_targetStartHeight - maxHeightDelta,
                                  attackData->m_targetStartHeight + maxHeightDelta);
        }
    }

    return true;
}

// 0x004b2930 (PDB: 0x004b44a0)
bool ENEMY_GetTargetPosition(cdc::Vector3& outPos, Instance* instance,
                             const EnemyJeepDriverAttackData* attackData)
{
    if (!attackData->m_target.Verify()) {
        return false;
    }
    EnemySense* sense = attackData->m_target.m_sense;
    if (!sense) {
        return false;
    }

    outPos = g_playerInstance->position;
    cdc::Matrix* mat = reinterpret_cast<cdc::Matrix*>(INSTANCE_Query(g_playerInstance, 0x0bu));
    if (mat) {
        outPos = MakeVec3(mat->col3.x, mat->col3.y, mat->col3.z - 100.0f);
    }

    struct AimLagQuery {
        float aimLagMult;
        float aimLagTime;
    } queryData;

    queryData.aimLagMult = 1.0f;
    queryData.aimLagTime = 0.0f;
    if (attackData && attackData->m_obAttackData) {
        std::memcpy(&queryData.aimLagMult,
                    static_cast<const uint8_t*>(attackData->m_obAttackData) + 0x70,
                    sizeof(float));
    }

    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    std::memcpy(&queryData.aimLagTime,
                reinterpret_cast<const uint8_t*>(ed) + 0x2020,
                sizeof(float));

    const cdc::Vector3* lagOffset = static_cast<const cdc::Vector3*>(
        INSTANCE_QueryEx(sense->m_target, 0xd0, &queryData));

    cdc::Vector3 totalOffset = ENEMY_GetTargetOffset(attackData, outPos, instance);
    if (lagOffset) {
        totalOffset.x += lagOffset->x;
        totalOffset.y += lagOffset->y;
        totalOffset.z += lagOffset->z;
    }

    outPos.x += totalOffset.x;
    outPos.y += totalOffset.y;
    outPos.z += totalOffset.z;

    if (attackData && attackData->m_obAttackData) {
        float maxHeightDelta = 0.0f;
        std::memcpy(&maxHeightDelta,
                    static_cast<const uint8_t*>(attackData->m_obAttackData) + 0x74,
                    sizeof(float));
        if (maxHeightDelta >= 0.0f) {
            outPos.z = ClampFloat(outPos.z,
                                  attackData->m_targetStartHeight - maxHeightDelta,
                                  attackData->m_targetStartHeight + maxHeightDelta);
        }
    }

    return true;
}

// 0x004b2a80 (PDB: 0x004b45f0)
bool DirProbe(cdc::Vector3& outOffset, float angle, float dist, const Instance* instance)
{
    // Rotate (0, -1, 0) around Z by `angle`, then scale by `dist`
    float c = std::cos(angle);
    float s = std::sin(angle);
    outOffset.x =  s * dist;
    outOffset.y = -c * dist;
    outOffset.z =  0.0f;
    outOffset.w =  0.0f;

    cdc::Vector3 start = MakeVec3(
        instance->position.x,
        instance->position.y,
        instance->position.z + 100.0f);
    cdc::Vector3 end = MakeVec3(
        start.x + outOffset.x,
        start.y + outOffset.y,
        start.z + outOffset.z);

    LineProbeResult result;
    return MULTIBODY_LineProbe(0x042c11ebu, start, end, result, nullptr);
}

// 0x004b2bc0 (PDB: 0x004b4730)
bool ENEMY_GetUnobstructedMoveDir(cdc::Vector3& outDir, int& outSide,
                                  const cdc::Vector3* prefDir,
                                  const Instance* instance, const Instance* target,
                                  float angleOffset, int minDist, int distVariance, int numDirs)
{
    outSide = GetPathSide(prefDir, instance, target);
    float baseAngle = AngleFromPosToPos(target->position, instance->position)
                    + static_cast<float>(outSide) * angleOffset;

    int randDist = minDist + (EnemyRand15() % (distVariance + 1));
    float probeDist = static_cast<float>(randDist);

    int maxSteps = (numDirs / 2) + 1;
    float angleStep = kTwoPi / static_cast<float>(numDirs);

    bool found = false;
    for (int i = 0; i < maxSteps && !found; ++i) {
        float stepOffset = static_cast<float>(i) * angleStep;
        float testAngle = WrapAngleSigned(baseAngle + stepOffset);
        found = !DirProbe(outDir, testAngle, probeDist, instance);

        if (!found && i > 0) {
            float testAngleNeg = WrapAngleSigned(baseAngle - stepOffset);
            found = !DirProbe(outDir, testAngleNeg, probeDist, instance);
        }
    }
    return found;
}

// 0x004b2d50 (PDB: 0x004b48c0)
bool ENEMY_RequestSidestep(Instance* instance, bool attackAfter)
{
    EnemyData* ed = static_cast<EnemyData*>(instance->extraData);
    const EnemySense* nearest = ed->m_sensesControl.GetNearestEnemyCommon(0x7fffffff, false);
    const void* sidestepData = EnemyObjectDataControl::GetEnemyObjectSidestepData(ed->m_objectDataControl.m_objectData);
    if (!sidestepData || !nearest) {
        return false;
    }

    cdc::Vector3 targetMoveDir;
    std::memcpy(&targetMoveDir, reinterpret_cast<const uint8_t*>(ed) + 0x1c10, sizeof(cdc::Vector3));

    int dist = 0;
    std::memcpy(&dist, sidestepData, sizeof(int));

    cdc::Vector3 moveDir = MakeVec3(0.0f, 0.0f, 0.0f);
    int side = 0;
    if (!ENEMY_GetUnobstructedMoveDir(moveDir, side, &targetMoveDir, instance,
                                      nearest->m_target, 0.0f, dist, 0, 1)) {
        return false;
    }

    float dirAngle = WrapAngleSigned(std::atan2(moveDir.y, moveDir.x) - kHalfPi);
    bool isLeft = (side < 0);

    const void* moveIntData = EnemyObjectDataControl::GetEnemyObjectMoveInterruptedData(ed->m_objectDataControl.m_objectData);
    int sidestepAttackType = 0;
    if (moveIntData) {
        std::memcpy(&sidestepAttackType, static_cast<const uint8_t*>(moveIntData) + 0x34, sizeof(int));
    }

    EnemySidestepSwitchData sw;
    sw.m_obSidestepData     = sidestepData;
    sw.m_dir                = dirAngle;
    sw.m_sidestepAttackType = sidestepAttackType;
    sw.m_isLeft             = isLeft;
    sw.m_attackAfter        = attackAfter;

    return ENEMY_SwitchState(instance, g_enemySidestepState, sw);
}

// 0x004b2ed0 (PDB: 0x004b4a40)
void ENEMY_GetRandomOffsetVector(cdc::Vector3* outVec, const cdc::Vector3& dir, float maxAngleDeg)
{
    // Build orthonormal basis aligned with `dir` using Z-up (0, 0, 1)
    cdc::Vector3 up = MakeVec3(0.0f, 0.0f, 1.0f);
    cdc::Vector3 fwd = dir;
    float fwdLen = std::sqrt(Dot3(fwd, fwd));
    if (fwdLen > 1e-6f) {
        fwd.x /= fwdLen; fwd.y /= fwdLen; fwd.z /= fwdLen;
    }

    cdc::Vector3 right = Cross3(fwd, up);
    float rLen = std::sqrt(Dot3(right, right));
    if (rLen > 1e-6f) {
        right.x /= rLen; right.y /= rLen; right.z /= rLen;
    } else {
        right = MakeVec3(1.0f, 0.0f, 0.0f);
    }
    cdc::Vector3 orthoUp = Cross3(right, fwd);

    float maxAngleRad = maxAngleDeg * kDegToRad;
    int r1 = EnemyRand15();
    int r2 = EnemyRand15();

    float pitch = static_cast<float>(r2) * maxAngleRad * kRandTwo - maxAngleRad;
    float roll  = static_cast<float>(r1) * kRandTwoPi;

    float sp = std::sin(pitch);
    float cp = std::cos(pitch);
    float sr = std::sin(roll);
    float cr = std::cos(roll);

    float lx = sp * sr;
    float ly = cp;
    float lz = sp * cr;

    outVec->x = right.x * lx + fwd.x * ly + orthoUp.x * lz;
    outVec->y = right.y * lx + fwd.y * ly + orthoUp.y * lz;
    outVec->z = right.z * lx + fwd.z * ly + orthoUp.z * lz;
    outVec->w = 0.0f;
}
