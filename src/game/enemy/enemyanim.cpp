#include "game/enemy/enemyanim.h"

#include <cmath>
#include <cstring>

#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/ragdoll/Ragdoll.h"
#include "game/Multibody/src/Body.h"
#include "game/Physics/CharacterProxy.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemymessage.h"
#include "game/enemy/enemyprocess.h"
#include "game/g2/emulateg2.h"
#include "game/g2/instncg2.h"
#include "game/instance.h"
#include "game/ragdoll.h"

// External globals & runtime helpers referenced by enemyanim.obj
extern float g_frameDelta;                           // 0x010e53d8
extern MultibodySystem* g_multibodySystem;           // 0x010f6fb0
extern EnemyTime g_enemyGlobalTime;                  // 0x00f16130

extern int INSTANCE_DefaultAnimCallback(
    AnimProcessor* ap,
    int sectionID,
    G2AnimCallbackMsg msg,
    int messageDataA,
    int messageDataB,
    void* callbackData);                             // 0x00456cc0

extern void INSTANCE_SoundEvent(Instance* inst, int soundID, int flags); // 0x00455130
extern void MULTIBODY_RemoveRagdoll(Instance* inst);                     // 0x00555dd0
extern int ENEMY_GetEnemyType(Instance* inst);

// 0x010fdd2c / 0x010fdd30 (PDB: EnemyAnimControl::s_ragdollOwnerCount / s_ragdollOwners)
int EnemyAnimControl::s_ragdollOwnerCount = 0;
Instance* EnemyAnimControl::s_ragdollOwners[3] = { nullptr, nullptr, nullptr };

// 0x00f01824: default 11-bone ragdoll table
static const signed char s_defaultRagdollBones[12] = {
    1, 3, 4, 12, 22, 13, 23, 32, 36, 33, 37, -1
};

// 0x00f01830: Rutland upper-body bone set
static const BoneSet s_rutlandUpperBodyBoneSet[] = {
    { 0.0f, 0, 10 },
    { 1.0f, 11, 77 },
    { 0.0f, 0xFFFFu, 0xFFFFu }
};

// 0x00f01848: Takamoto upper-body bone set
static const BoneSet s_takamotoUpperBodyBoneSet[] = {
    { 0.0f, 0, 2 },
    { 1.0f, 3, 68 },
    { 0.0f, 69, 77 },
    { 0.0f, 0xFFFFu, 0xFFFFu }
};

// 0x00f01868: ForceMonster / ForceMonsterRedux upper-body bone set
static const BoneSet s_forceMonsterUpperBodyBoneSet[] = {
    { 0.0f, 0, 1 },
    { 1.0f, 2, 39 },
    { 0.0f, 40, 47 },
    { 0.0f, 0xFFFFu, 0xFFFFu }
};

// 0x00f01888: Soldier upper-body bone set
static const BoneSet s_soldierUpperBodyBoneSet[] = {
    { 0.0f, 0, 1 },
    { 1.0f, 2, 30 },
    { 0.0f, 31, 39 },
    { 0.0f, 0xFFFFu, 0xFFFFu }
};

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

static inline cdc::Vector3 VecCross(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return cdc::Vector3::Make(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x);
}

static inline float VecLenSq(const cdc::Vector3& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

static inline bool VecIsZero(const cdc::Vector3& v)
{
    return std::fabs(v.x) < 1e-6f && std::fabs(v.y) < 1e-6f && std::fabs(v.z) < 1e-6f;
}

static inline cdc::Vector3 VecNormalizeSafe(const cdc::Vector3& v)
{
    float lenSq = VecLenSq(v);
    if (lenSq > 1e-12f) {
        float invLen = 1.0f / std::sqrt(lenSq);
        return VecScale(v, invLen);
    }
    return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
}

static inline cdc::Vector3 MatCol(const cdc::Matrix& m, int col)
{
    const cdc::Vector* cols = &m.col0;
    return cdc::Vector3::Make(cols[col].x, cols[col].y, cols[col].z);
}

static inline float MatElem(const cdc::Matrix& m, int col, int row)
{
    const cdc::Vector* cols = &m.col0;
    const float* f = &cols[col].x;
    return f[row];
}

static inline void SetMatElem(cdc::Matrix& m, int col, int row, float val)
{
    cdc::Vector* cols = &m.col0;
    float* f = &cols[col].x;
    f[row] = val;
}

static inline cdc::Matrix MatMul3x3(const cdc::Matrix& a, const cdc::Matrix& b)
{
    cdc::Matrix out;
    out.Identity();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            float v = MatElem(a, i, 0) * MatElem(b, 0, j) +
                      MatElem(a, i, 1) * MatElem(b, 1, j) +
                      MatElem(a, i, 2) * MatElem(b, 2, j);
            SetMatElem(out, i, j, v);
        }
    }
    return out;
}

static inline cdc::Quat QuatFromMatrix(const cdc::Matrix& m)
{
    cdc::Quat q;
    float m00 = MatElem(m, 0, 0), m01 = MatElem(m, 0, 1), m02 = MatElem(m, 0, 2);
    float m10 = MatElem(m, 1, 0), m11 = MatElem(m, 1, 1), m12 = MatElem(m, 1, 2);
    float m20 = MatElem(m, 2, 0), m21 = MatElem(m, 2, 1), m22 = MatElem(m, 2, 2);
    float trace = m00 + m11 + m22;
    if (trace > 0.0f) {
        float s = std::sqrt(trace + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (m12 - m21) / s;
        q.y = (m20 - m02) / s;
        q.z = (m01 - m10) / s;
    } else if (m00 > m11 && m00 > m22) {
        float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        q.w = (m12 - m21) / s;
        q.x = 0.25f * s;
        q.y = (m01 + m10) / s;
        q.z = (m20 + m02) / s;
    } else if (m11 > m22) {
        float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        q.w = (m20 - m02) / s;
        q.x = (m01 + m10) / s;
        q.y = 0.25f * s;
        q.z = (m12 + m21) / s;
    } else {
        float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        q.w = (m01 - m10) / s;
        q.x = (m20 + m02) / s;
        q.y = (m12 + m21) / s;
        q.z = 0.25f * s;
    }
    return q;
}

static inline cdc::Matrix MatrixFromQuat(const cdc::Quat& q)
{
    float xx = q.x * q.x;
    float yy = q.y * q.y;
    float zz = q.z * q.z;
    float xy = q.x * q.y;
    float xz = q.x * q.z;
    float yz = q.y * q.z;
    float wx = q.w * q.x;
    float wy = q.w * q.y;
    float wz = q.w * q.z;

    cdc::Matrix m;
    m.Identity();
    SetMatElem(m, 0, 0, 1.0f - 2.0f * (yy + zz));
    SetMatElem(m, 0, 1, 2.0f * (xy + wz));
    SetMatElem(m, 0, 2, 2.0f * (xz - wy));
    SetMatElem(m, 1, 0, 2.0f * (xy - wz));
    SetMatElem(m, 1, 1, 1.0f - 2.0f * (xx + zz));
    SetMatElem(m, 1, 2, 2.0f * (yz + wx));
    SetMatElem(m, 2, 0, 2.0f * (xz + wy));
    SetMatElem(m, 2, 1, 2.0f * (yz - wx));
    SetMatElem(m, 2, 2, 1.0f - 2.0f * (xx + yy));
    return m;
}

static inline cdc::Quat QuatSlerp(const cdc::Quat& a, const cdc::Quat& b, float t)
{
    float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    cdc::Quat b2 = b;
    if (dot < 0.0f) {
        dot = -dot;
        b2.x = -b2.x;
        b2.y = -b2.y;
        b2.z = -b2.z;
        b2.w = -b2.w;
    }
    cdc::Quat out;
    if (dot > 0.9995f) {
        out.x = a.x + t * (b2.x - a.x);
        out.y = a.y + t * (b2.y - a.y);
        out.z = a.z + t * (b2.z - a.z);
        out.w = a.w + t * (b2.w - a.w);
    } else {
        float theta0 = std::acos(dot);
        float theta = theta0 * t;
        float sinTheta0 = std::sin(theta0);
        float s0 = std::sin(theta0 - theta) / sinTheta0;
        float s1 = std::sin(theta) / sinTheta0;
        out.x = s0 * a.x + s1 * b2.x;
        out.y = s0 * a.y + s1 * b2.y;
        out.z = s0 * a.z + s1 * b2.z;
        out.w = s0 * a.w + s1 * b2.w;
    }
    float len = std::sqrt(out.x * out.x + out.y * out.y + out.z * out.z + out.w * out.w);
    if (len > 1e-6f) {
        float inv = 1.0f / len;
        out.x *= inv;
        out.y *= inv;
        out.z *= inv;
        out.w *= inv;
    }
    return out;
}

static inline cdc::Quat QuatFromAxisAngle(const cdc::Vector3& axis, float angle)
{
    float half = 0.5f * angle;
    float s = std::sin(half);
    cdc::Quat q;
    q.x = axis.x * s;
    q.y = axis.y * s;
    q.z = axis.z * s;
    q.w = std::cos(half);
    return q;
}

// 0x0048e930 (PDB: 0x00490440 / ?IsIdentity@Quat@cdc@@QBE_NXZ)
static bool QuatIsIdentity(const cdc::Quat& q)
{
    return std::fabs(q.x) < 1e-4f &&
           std::fabs(q.y) < 1e-4f &&
           std::fabs(q.z) < 1e-4f &&
           std::fabs(std::fabs(q.w) - 1.0f) < 1e-4f;
}

// 0x0048e290 (PDB: 0x0048fda0 / EnemyObjectDataControl::GetEnemyObjectCharacterProxyData)
const void* EnemyObjectDataControl::GetEnemyObjectCharacterProxyData(const void* objData)
{
    return GetInheritedField(objData, 0x3c);
}

// 0x0048e2a0 (PDB: 0x0048fdb0 / RagdollClient::SetRootOffset2)
void RagdollClient::SetRootOffset2(const cdc::Vector3& offset)
{
    m_rootOffset2 = offset;
}

// 0x004b7ce0 (PDB: 0x004b9850 / RagdollClient::SetRootOffset1)
void RagdollClient::SetRootOffset1(const cdc::Vector3& offset)
{
    m_rootOffset1 = offset;
}

// 0x0048e980 (PDB: 0x00490490 / RagdollClient::RagdollClient)
RagdollClient::RagdollClient(const signed char* boneList)
    : m_boneCount(0)
    , m_bones(nullptr)
    , pad0f8{}
    , m_rootOffset1(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_rootOffset2(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_ragdoll(nullptr)
    , pad124{}
{
    std::memset(m_geometryClientData, 0, sizeof(m_geometryClientData));

    int count = 0;
    if (boneList) {
        while (boneList[count] >= 0) {
            ++count;
        }
    }
    m_boneCount = count;

    if (count > 0) {
        m_bones = static_cast<RagdollClientBone*>(
            cdc::Alloc::Default()->Alloc(static_cast<size_t>(count) * sizeof(RagdollClientBone), cdc::kMemTagDefault));
        if (m_bones) {
            for (int i = 0; i < count; ++i) {
                m_bones[i].segment = static_cast<int>(boneList[i]);
                std::memset(m_bones[i].pad04, 0, sizeof(m_bones[i].pad04));
                m_bones[i].offset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            }
        }
    }
}

// 0x0048e2d0 (PDB: 0x0048fde0 / ENEMY_AnimCallback)
int ENEMY_AnimCallback(
    AnimProcessor* ap,
    int sectionID,
    G2AnimCallbackMsg msg,
    int messageDataA,
    int messageDataB,
    void* callbackData)
{
    Instance* inst = static_cast<Instance*>(callbackData);
    if (!inst || !inst->extraData) {
        return INSTANCE_DefaultAnimCallback(ap, sectionID, msg, messageDataA, messageDataB, callbackData);
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    switch (msg) {
        case G2ANIM_MSG_DONE:
            ed->m_animControl.m_flags.FlagOn(10);
            break;
        case G2ANIM_MSG_LOOPPOINT:
            ed->m_animControl.m_flags.FlagOn(11);
            break;
        case G2ANIM_MSG_SEGCTRLR_INTERPDONE:
            break;
        case G2ANIM_MSG_SECTION_INTERPDONE:
            ed->m_animControl.m_flags.FlagOn(8);
            break;
        default:
            break;
    }

    return INSTANCE_DefaultAnimCallback(ap, sectionID, msg, messageDataA, messageDataB, callbackData);
}

// 0x0048e420 (PDB: 0x0048ff30 / ENEMY_SecondAnimCallback)
int ENEMY_SecondAnimCallback(
    AnimProcessor* ap,
    int sectionID,
    G2AnimCallbackMsg msg,
    int messageDataA,
    int messageDataB,
    void* callbackData)
{
    Instance* inst = static_cast<Instance*>(callbackData);
    if (!inst || !inst->extraData) {
        return INSTANCE_DefaultAnimCallback(ap, sectionID, msg, messageDataA, messageDataB, callbackData);
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    switch (msg) {
        case G2ANIM_MSG_DONE:
            ed->m_animControl.m_flags.FlagOn(12);
            break;
        case G2ANIM_MSG_LOOPPOINT:
            ed->m_animControl.m_flags.FlagOn(13);
            break;
        case G2ANIM_MSG_SECTION_INTERPDONE:
            ed->m_animControl.m_flags.FlagOn(9);
            break;
        default:
            break;
    }

    return INSTANCE_DefaultAnimCallback(ap, sectionID, msg, messageDataA, messageDataB, callbackData);
}

// 0x0048e540 (PDB: 0x00490050 / EnemyAnimControl::CleanupEnemyAnimControl)
void EnemyAnimControl::CleanupEnemyAnimControl(Instance* inst)
{
    DetachEnemyControllers(inst);
    m_anim[0] = nullptr;
    m_anim[1] = nullptr;
    m_newanim[0] = nullptr;
    m_newanim[1] = nullptr;
}

// 0x0048e570 (PDB: 0x00490080 / EnemyAnimControl::DetachEnemyControllers)
void EnemyAnimControl::DetachEnemyControllers(Instance* inst)
{
    if (!inst || !inst->animComponent || !inst->animComponent->mAnimProcessor) {
        return;
    }

    AnimProcessor* ap = inst->animComponent->mAnimProcessor;
    static const int kSegments[] = { 1, 2, 3, 4, 12, 22 };
    for (int i = 0; i < 6; ++i) {
        if (ap->DoesControllerExist(kSegments[i], G2ANIM_CTRLRTYPE_ADD_WORLDROT)) {
            ap->DetachControllerFromSeg(kSegments[i], G2ANIM_CTRLRTYPE_ADD_WORLDROT);
        }
        if (ap->DoesControllerExist(kSegments[i], G2ANIM_CTRLRTYPE_ADD_LOCALROT)) {
            ap->DetachControllerFromSeg(kSegments[i], G2ANIM_CTRLRTYPE_ADD_LOCALROT);
        }
    }
    m_flags.FlagOff(5);
}

// 0x0048e610 (PDB: 0x00490120 / EnemyAnimControl::GetUpperBodyBoneSet)
const BoneSet* EnemyAnimControl::GetUpperBodyBoneSet(Instance* inst) const
{
    int enemyType = ENEMY_GetEnemyType(inst);
    switch (enemyType) {
        case 0:
            return s_soldierUpperBodyBoneSet;
        case 3:
        case 7:
            return s_forceMonsterUpperBodyBoneSet;
        case 4:
            return s_takamotoUpperBodyBoneSet;
        case 6:
            return s_rutlandUpperBodyBoneSet;
        default:
            return nullptr;
    }
}

// 0x0048e670 (PDB: 0x00490180 / EnemyAnimControl::SetRagdollParams)
void EnemyAnimControl::SetRagdollParams(
    Instance* inst,
    RagdollParams* params,
    const RagdollParamsObjectDataMain& data)
{
    params->m_multibody = g_multibodySystem;
    params->m_sleepProps.autoSleep = (data.m_autoSleep != 0);
    params->m_sleepProps.angularThreshold = data.m_angularThreshold;
    params->m_sleepProps.linearThreshold = data.m_linearThreshold;
    params->m_restitution = data.m_restitution;
    params->m_angularDamping = data.m_angularDamping;
    params->m_linearDamping = data.m_linearDamping;
    params->m_iterations = data.m_iterations;
    params->m_inertiaScale = data.m_inertiaScale;
    params->m_geometryCategory = 0x100u;
    params->m_clientData = inst;
}

// 0x0048e6d0 (PDB: 0x004901e0 / EnemyAnimControl::GetRagdollBoneParams)
const RagdollBoneParams* EnemyAnimControl::GetRagdollBoneParams(
    const RagdollParamsObjectDataMain& data,
    int bone)
{
    for (int i = 0; i < data.m_ragdollBoneParamsCount; ++i) {
        if (static_cast<int>(data.m_ragdollBoneParams[i].m_bone) == bone) {
            return &data.m_ragdollBoneParams[i];
        }
    }
    return nullptr;
}

// 0x0048e700 (PDB: 0x00490210 / EnemyAnimControl::ApplyImpulseToRagdoll)
void EnemyAnimControl::ApplyImpulseToRagdoll(
    Instance* inst,
    const cdc::Vector3& pos,
    const cdc::Vector3& impulse)
{
    if (!inst || !inst->multibodyRagdoll || !inst->multibodyRagdoll->m_ragdoll) {
        return;
    }

    Ragdoll* ragdoll = inst->multibodyRagdoll->m_ragdoll;
    cdc::Vector3 applyPos = pos;
    if (VecIsZero(pos)) {
        if (ragdoll->GetNumBones() > 0 && ragdoll->GetBone(0)->m_body) {
            applyPos = ragdoll->GetBone(0)->m_body->GetPosition();
        } else {
            applyPos = inst->position;
        }
    }

    cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    ragdoll->Impulse(applyPos, impulse, zero, zero);
}

// 0x0048e820 (PDB: 0x00490330 / EnemyAnimControl::ApplyExplosionToRagdoll)
void EnemyAnimControl::ApplyExplosionToRagdoll(
    Instance* inst,
    const cdc::Vector3& pos,
    float radius,
    float magnitude)
{
    if (!inst || !inst->multibodyRagdoll || !inst->multibodyRagdoll->m_ragdoll) {
        return;
    }

    Ragdoll* ragdoll = inst->multibodyRagdoll->m_ragdoll;
    cdc::Vector3 applyPos = pos;
    if (VecIsZero(pos)) {
        if (ragdoll->GetNumBones() > 0 && ragdoll->GetBone(0)->m_body) {
            applyPos = ragdoll->GetBone(0)->m_body->GetPosition();
        } else {
            applyPos = inst->position;
        }
    }

    ragdoll->Explosion(applyPos, radius, magnitude);
}

// 0x0048e910 (PDB: 0x00490420 / EnemyAnimControl::ResetLastAnimUpdateTime)
void EnemyAnimControl::ResetLastAnimUpdateTime()
{
    m_lastAnimUpdateTime = g_enemyGlobalTime;
}

// 0x0048ea60 (PDB: 0x00490570 / EnemyAnimControl::TiltCallback)
unsigned int EnemyAnimControl::TiltCallback(
    AnimController* ac,
    G2AnimSegValue* segVal,
    cdc::Matrix* parentMat,
    cdc::Matrix* segMat,
    void* data)
{
    (void)ac;
    (void)segVal;
    (void)parentMat;

    Instance* inst = static_cast<Instance*>(data);
    if (!inst || !inst->extraData || !segMat) {
        return 0;
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed->m_animControl.m_flags.IsFlagOn(7)) {
        return 0;
    }

    cdc::Vector3 up = ed->m_grounding.m_slideNormal;
    if (VecLenSq(up) < 1e-6f) {
        return 0;
    }
    up = VecNormalizeSafe(up);

    cdc::Vector3 zAxis = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
    float cosAngle = VecDot(zAxis, up);
    if (cosAngle > 0.9999f) {
        return 0;
    }
    if (cosAngle < -1.0f) {
        cosAngle = -1.0f;
    }

    cdc::Vector3 axis = VecNormalizeSafe(VecCross(zAxis, up));
    if (VecLenSq(axis) < 1e-6f) {
        return 0;
    }

    float angle = std::acos(cosAngle);
    cdc::Quat q = QuatFromAxisAngle(axis, angle);
    cdc::Matrix rotMat = MatrixFromQuat(q);
    cdc::Matrix res = MatMul3x3(*segMat, rotMat);
    res.col3 = segMat->col3;
    *segMat = res;
    return 1;
}

// 0x0048ef30 (PDB: 0x00490a40 / EnemyAnimControl::Update)
void EnemyAnimControl::Update(Instance* inst)
{
    if (!inst || !inst->animComponent) {
        return;
    }

    AnimComponent* comp = inst->animComponent;
    int procCount = comp->mAnimProcessorCount;
    for (int i = 0; i < procCount && i < 2; ++i) {
        AnimProcessor* ap = comp->mAnimProcessor + i;
        if (!ap) {
            continue;
        }

        if (m_newanim[i]) {
            const uint8_t* animData = static_cast<const uint8_t*>(m_newanim[i]);
            uint16_t animId = *reinterpret_cast<const uint16_t*>(animData + 0x00);
            uint16_t startFrame = *reinterpret_cast<const uint16_t*>(animData + 0x10);
            uint16_t speedRaw = *reinterpret_cast<const uint16_t*>(animData + 0x12);
            uint8_t interpFrames = *(animData + 0x15);
            uint8_t flagsByte = *(animData + 0x1e);

            AnimFragment* keylist = G2Instance_GetKeylist(inst, static_cast<int>(animId));
            if (keylist) {
                if (interpFrames > 0) {
                    ap->InterpToKeylistFrame(
                        keylist,
                        static_cast<int>(animId),
                        static_cast<int>(startFrame),
                        static_cast<float>(interpFrames) * (1.0f / 30.0f),
                        nullptr,
                        nullptr);
                } else {
                    ap->SwitchToKeylist(keylist, static_cast<int>(animId), nullptr, nullptr);
                }
            }

            if ((flagsByte & 0x80u) != 0) {
                ap->SetLooping();
            } else {
                ap->SetNoLooping();
            }

            ap->SetSpeedAdjustment(static_cast<float>(speedRaw) * (1.0f / 4096.0f));

            if (i == 1) {
                const BoneSet* bs = GetUpperBodyBoneSet(inst);
                if (bs) {
                    ap->mBoneSet = bs;
                    ap->mLayerWeight = 1.0f;
                } else {
                    ap->mLayerWeight = 0.0f;
                }
            }

            m_anim[i] = m_newanim[i];
            m_newanim[i] = nullptr;
        } else if (m_anim[i] && m_flags.IsFlagOn(i)) {
            if (!m_flags.IsFlagOn(i + 12) && !m_flags.IsFlagOn(i + 14)) {
                ap->SetPaused();
                m_flags.FlagOn(i + 14);
            }
            if (i == 1) {
                ap->mLayerWeight = 0.0f;
            }
            m_anim[i] = m_newanim[i];
            m_newanim[i] = nullptr;
        }

        if (m_flags.IsFlagOn(i + 12) && m_flags.IsFlagOn(i + 14)) {
            ap->SetUnpaused();
            m_flags.FlagOff(i + 14);
        }
    }

    m_flags.FlagOff(0);
    m_flags.FlagOff(1);
    m_flags.FlagOff(12);
    m_flags.FlagOff(13);

    uint64_t curT = static_cast<uint64_t>(g_enemyGlobalTime.m_time[0]) |
                    (static_cast<uint64_t>(g_enemyGlobalTime.m_time[1]) << 32);
    uint64_t prevT = static_cast<uint64_t>(m_lastAnimUpdateTime.m_time[0]) |
                     (static_cast<uint64_t>(m_lastAnimUpdateTime.m_time[1]) << 32);
    float dtSec = (curT >= prevT) ? (static_cast<float>(curT - prevT) * 0.001f) : 0.0f;
    if (dtSec > 1.0f) {
        dtSec = 1.0f;
    }
    m_updateTime = dtSec;
    m_lastAnimUpdateTime = g_enemyGlobalTime;

    // Update arm adjustment and look-at blend factors
    if (m_aimArmBlendDelta != 0.0f) {
        m_aimArmBlendFactor += m_aimArmBlendDelta * m_updateTime;
        if (m_aimArmBlendFactor >= 1.0f) {
            m_aimArmBlendFactor = 1.0f;
            m_aimArmBlendDelta = 0.0f;
        } else if (m_aimArmBlendFactor <= 0.0f) {
            m_aimArmBlendFactor = 0.0f;
            m_aimArmBlendDelta = 0.0f;
        }
    }
    if (m_lookAtBlendDelta != 0.0f) {
        m_lookAtBlendFactor += m_lookAtBlendDelta * m_updateTime;
        if (m_lookAtBlendFactor >= 1.0f) {
            m_lookAtBlendFactor = 1.0f;
            m_lookAtBlendDelta = 0.0f;
        } else if (m_lookAtBlendFactor <= 0.0f) {
            m_lookAtBlendFactor = 0.0f;
            m_lookAtBlendDelta = 0.0f;
        }
    }
}

// 0x0048f220 (PDB: 0x00490d30 / EnemyAnimControl::GetBindPosePos)
cdc::Vector3 EnemyAnimControl::GetBindPosePos(Model* model, int segIdx) const
{
    cdc::Vector3 pos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    if (!model || !model->segmentList) {
        return pos;
    }

    const uint8_t* segBase = reinterpret_cast<const uint8_t*>(model->segmentList);
    while (segIdx >= 0) {
        const uint8_t* seg = segBase + static_cast<size_t>(segIdx) * 0x40u;
        const cdc::Vector3* offset = reinterpret_cast<const cdc::Vector3*>(seg + 0x20);
        pos = VecAdd(pos, *offset);
        segIdx = *reinterpret_cast<const int*>(seg + 0x38);
    }
    return pos;
}

// 0x0048f280 (PDB: 0x00490d90 / ComputeLinearVelocity)
static cdc::Vector3 ComputeLinearVelocity(Instance* inst, int segA, int segB)
{
    if (!inst || !inst->matrix || !inst->oldMatrix) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    float dt = g_frameDelta;
    if (dt <= 1e-6f) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    const cdc::Matrix* cur = inst->matrix;
    const cdc::Matrix* old = inst->oldMatrix;
    cdc::Vector3 vA = VecScale(VecSub(MatCol(cur[segA], 3), MatCol(old[segA], 3)), 1.0f / dt);
    cdc::Vector3 vB = VecScale(VecSub(MatCol(cur[segB], 3), MatCol(old[segB], 3)), 1.0f / dt);
    return VecScale(VecAdd(vA, vB), 0.5f);
}

// 0x0048f350 (PDB: 0x00490e60 / ComputeAngularVelocity)
static cdc::Vector3 ComputeAngularVelocity(Instance* inst, int segA, int segB)
{
    if (!inst || !inst->matrix || !inst->oldMatrix) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    float dt = g_frameDelta;
    if (dt <= 1e-6f) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    const cdc::Matrix* cur = inst->matrix;
    const cdc::Matrix* old = inst->oldMatrix;

    cdc::Vector3 pOldA = MatCol(old[segA], 3);
    cdc::Vector3 pOldB = MatCol(old[segB], 3);
    cdc::Vector3 pCurA = MatCol(cur[segA], 3);
    cdc::Vector3 pCurB = MatCol(cur[segB], 3);

    cdc::Vector3 midOld = VecScale(VecAdd(pOldA, pOldB), 0.5f);
    cdc::Vector3 rOld = VecSub(pOldA, midOld);
    cdc::Vector3 midCur = VecScale(VecAdd(pCurA, pCurB), 0.5f);
    cdc::Vector3 rCur = VecSub(pCurA, midCur);

    cdc::Vector3 rAvg = VecScale(VecAdd(rOld, rCur), 0.5f);
    float rAvgLenSq = VecLenSq(rAvg);
    if (rAvgLenSq <= 1e-6f) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }

    cdc::Vector3 vRel = VecScale(VecSub(rCur, rOld), 1.0f / dt);
    return VecScale(VecCross(rAvg, vRel), 1.0f / rAvgLenSq);
}

// 0x0048f4b0 (PDB: 0x00490fc0 / EnemyAnimControl::ActivateArmAdjustment)
void EnemyAnimControl::ActivateArmAdjustment(unsigned int durationMs)
{
    m_flags.FlagOn(3);
    if (durationMs > 0) {
        m_aimArmBlendDelta = 1000.0f / static_cast<float>(durationMs);
    } else {
        m_aimArmBlendFactor = 1.0f;
        m_aimArmBlendDelta = 0.0f;
    }
}

// 0x0048f4f0 (PDB: 0x00491000 / EnemyAnimControl::DeactivateArmAdjustment)
void EnemyAnimControl::DeactivateArmAdjustment()
{
    m_flags.FlagOff(3);
}

// 0x0048f500 (PDB: 0x00491010 / EnemyAnimControl::ActivateLookAt)
void EnemyAnimControl::ActivateLookAt(unsigned int durationMs)
{
    m_flags.FlagOn(4);
    if (durationMs > 0) {
        m_lookAtBlendDelta = 1000.0f / static_cast<float>(durationMs);
    } else {
        m_lookAtBlendFactor = 1.0f;
        m_lookAtBlendDelta = 0.0f;
    }
}

// 0x0048f540 (PDB: 0x00491050 / EnemyAnimControl::DeactivateLookAt)
void EnemyAnimControl::DeactivateLookAt()
{
    m_flags.FlagOff(4);
}

// 0x0048f550 (PDB: 0x00491060 / EnemyAnimControl::GetAimAdjustedForwardVector)
void EnemyAnimControl::GetAimAdjustedForwardVector(cdc::Vector3* outVec, Instance* inst)
{
    if (!outVec || !inst || !inst->matrix) {
        return;
    }

    cdc::Vector3 fwd = MatCol(inst->matrix[0], 1);
    if (m_flags.IsFlagOn(2) && !VecIsZero(m_aimPos)) {
        cdc::Vector3 toAim = VecSub(m_aimPos, inst->position);
        float lenSq = VecLenSq(toAim);
        if (lenSq > 1e-6f) {
            fwd = VecScale(toAim, 1.0f / std::sqrt(lenSq));
        }
    }
    *outVec = fwd;
}

// 0x0048f600 (PDB: 0x00491110 / EnemyAnimControl::GetArmAdjustedForwardVector)
void EnemyAnimControl::GetArmAdjustedForwardVector(cdc::Vector3& outVec, Instance* inst)
{
    if (!inst || !inst->matrix) {
        outVec = cdc::Vector3::Make(0.0f, 1.0f, 0.0f);
        return;
    }
    outVec = MatCol(inst->matrix[0], 1);
}

// 0x0048f650 (PDB: 0x00491160 / EnemyAnimControl::ApplyAimAnim)
unsigned int EnemyAnimControl::ApplyAimAnim(
    AnimController* ac,
    G2AnimSegValue* segVal,
    cdc::Matrix* parentMat,
    cdc::Matrix* segMat,
    const cdc::Vector3& aimPos,
    void* data)
{
    (void)ac;
    (void)segVal;
    (void)parentMat;

    Instance* inst = static_cast<Instance*>(data);
    if (!inst || !inst->extraData || !segMat) {
        return 0;
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    cdc::Vector3 segPos = MatCol(*segMat, 3);
    cdc::Vector3 toTarget = VecSub(aimPos, segPos);
    if (VecLenSq(toTarget) < 1e-6f) {
        return 0;
    }

    toTarget = VecNormalizeSafe(toTarget);
    cdc::Vector3 curFwd = VecNormalizeSafe(MatCol(*segMat, 1));

    float dot = VecDot(curFwd, toTarget);
    if (dot > 1.0f) {
        dot = 1.0f;
    } else if (dot < -1.0f) {
        dot = -1.0f;
    }

    float angle = std::acos(dot);
    if (angle < 1e-4f) {
        return 0;
    }

    cdc::Vector3 axis = VecNormalizeSafe(VecCross(curFwd, toTarget));
    if (VecLenSq(axis) < 1e-6f) {
        return 0;
    }

    float blend = ed->m_animControl.m_aimInterp;
    if (blend <= 0.0f) {
        blend = 1.0f;
    }

    cdc::Quat q = QuatFromAxisAngle(axis, angle * blend);
    cdc::Matrix rotMat = MatrixFromQuat(q);
    cdc::Matrix res = MatMul3x3(*segMat, rotMat);
    res.col3 = segMat->col3;
    *segMat = res;
    return 1;
}

// 0x0048f950 (PDB: 0x00491460 / EnemyAnimControl::AimAnimBikerCallback)
unsigned int EnemyAnimControl::AimAnimBikerCallback(
    AnimController* ac,
    G2AnimSegValue* segVal,
    cdc::Matrix* parentMat,
    cdc::Matrix* segMat,
    void* data)
{
    Instance* inst = static_cast<Instance*>(data);
    if (!inst || !inst->extraData) {
        return 0;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed->m_animControl.m_flags.IsFlagOn(2)) {
        return 0;
    }
    return ApplyAimAnim(ac, segVal, parentMat, segMat, ed->m_animControl.m_aimPos, data);
}

// 0x0048faa0 (PDB: 0x004915b0 / EnemyAnimControl::AimAnimJeepDriverCallback)
unsigned int EnemyAnimControl::AimAnimJeepDriverCallback(
    AnimController* ac,
    G2AnimSegValue* segVal,
    cdc::Matrix* parentMat,
    cdc::Matrix* segMat,
    void* data)
{
    Instance* inst = static_cast<Instance*>(data);
    if (!inst || !inst->extraData) {
        return 0;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed->m_animControl.m_flags.IsFlagOn(2)) {
        return 0;
    }
    return ApplyAimAnim(ac, segVal, parentMat, segMat, ed->m_animControl.m_aimPos, data);
}

// 0x0048fbf0 (PDB: 0x00491700 / EnemyAnimControl::LookAtCallback)
unsigned int EnemyAnimControl::LookAtCallback(
    AnimController* ac,
    G2AnimSegValue* segVal,
    cdc::Matrix* parentMat,
    cdc::Matrix* segMat,
    void* data)
{
    (void)ac;
    (void)segVal;
    (void)parentMat;

    Instance* inst = static_cast<Instance*>(data);
    if (!inst || !inst->extraData || !segMat) {
        return 0;
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    EnemyAnimControl& ctrl = ed->m_animControl;
    if (!ctrl.m_flags.IsFlagOn(4) && ctrl.m_lookAtBlendFactor <= 0.0f) {
        return 0;
    }

    cdc::Vector3 headPos = MatCol(*segMat, 3);
    cdc::Vector3 toTarget = VecSub(ctrl.m_aimPos2, headPos);
    if (VecLenSq(toTarget) < 1e-6f) {
        return 0;
    }

    toTarget = VecNormalizeSafe(toTarget);
    cdc::Vector3 curFwd = VecNormalizeSafe(MatCol(*segMat, 1));

    float dot = VecDot(curFwd, toTarget);
    if (dot > 1.0f) {
        dot = 1.0f;
    } else if (dot < -1.0f) {
        dot = -1.0f;
    }

    float angle = std::acos(dot);
    constexpr float kMaxLookAngle = 1.0471976f; // 60 degrees
    if (angle > kMaxLookAngle) {
        angle = kMaxLookAngle;
    }

    cdc::Vector3 axis = VecNormalizeSafe(VecCross(curFwd, toTarget));
    if (VecLenSq(axis) < 1e-6f) {
        return 0;
    }

    float blend = ctrl.m_lookAtBlendFactor;
    if (blend <= 0.0f) {
        return 0;
    }

    cdc::Quat q = QuatFromAxisAngle(axis, angle * blend);
    if (QuatIsIdentity(q)) {
        return 0;
    }

    cdc::Matrix rotMat = MatrixFromQuat(q);
    cdc::Matrix res = MatMul3x3(*segMat, rotMat);
    res.col3 = segMat->col3;
    *segMat = res;
    return 1;
}

// 0x0048ff40 (PDB: 0x00491a50 / EnemyAnimControl::TorsoAimCallback)
unsigned int EnemyAnimControl::TorsoAimCallback(
    AnimController* ac,
    G2AnimSegValue* segVal,
    cdc::Matrix* parentMat,
    cdc::Matrix* segMat,
    void* data)
{
    (void)ac;
    (void)segVal;
    (void)parentMat;

    Instance* inst = static_cast<Instance*>(data);
    if (!inst || !inst->extraData || !segMat) {
        return 0;
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    EnemyAnimControl& ctrl = ed->m_animControl;
    if (!ctrl.m_flags.IsFlagOn(2) && !ctrl.m_flags.IsFlagOn(3)) {
        return 0;
    }

    cdc::Vector3 segPos = MatCol(*segMat, 3);
    cdc::Vector3 toAim = VecSub(ctrl.m_aimPos, segPos);
    if (VecLenSq(toAim) < 1e-6f) {
        return 0;
    }

    toAim = VecNormalizeSafe(toAim);
    cdc::Vector3 curFwd = VecNormalizeSafe(MatCol(*segMat, 1));

    float dot = VecDot(curFwd, toAim);
    if (dot > 1.0f) {
        dot = 1.0f;
    } else if (dot < -1.0f) {
        dot = -1.0f;
    }

    float angle = std::acos(dot);
    constexpr float kMaxTorsoAngle = 1.2217305f; // 70 degrees
    if (angle > kMaxTorsoAngle) {
        angle = kMaxTorsoAngle;
    }

    cdc::Vector3 axis = VecNormalizeSafe(VecCross(curFwd, toAim));
    if (VecLenSq(axis) < 1e-6f) {
        return 0;
    }

    cdc::Quat targetQ = QuatFromAxisAngle(axis, angle);
    float blend = ctrl.m_flags.IsFlagOn(3) ? ctrl.m_aimArmBlendFactor : ctrl.m_aimInterp;
    if (blend <= 0.0f) {
        return 0;
    }
    if (blend > 1.0f) {
        blend = 1.0f;
    }

    cdc::Quat interpQ = QuatSlerp(ctrl.m_lastInterpQuat, targetQ, blend);
    ctrl.m_lastDiffQuat = targetQ;
    ctrl.m_lastInterpQuat = interpQ;

    if (QuatIsIdentity(interpQ)) {
        return 0;
    }

    cdc::Matrix rotMat = MatrixFromQuat(interpQ);
    cdc::Matrix res = MatMul3x3(*segMat, rotMat);
    res.col3 = segMat->col3;
    *segMat = res;
    return 1;
}

// 0x00490460 (PDB: 0x00491f70 / EnemyAnimControl::EnemyAnimControl)
EnemyAnimControl::EnemyAnimControl(Instance* inst)
    : m_anim{ nullptr, nullptr }
    , m_newanim{ nullptr, nullptr }
    , m_lastAnimUpdateTime()
    , m_flags()
    , m_pad1c(0)
    , m_aimPos(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_aimPos2(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_rotPos(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
    , m_lastDiffQuat()
    , m_lastInterpQuat()
    , m_aimInterp(0.0f)
    , m_aimAngleOffset(0.0f)
    , m_aimAngleOffset2(0.0f)
    , m_updateTime(0.0f)
    , m_aimArmBlendFactor(0.0f)
    , m_lookAtBlendFactor(0.0f)
    , m_aimArmBlendDelta(0.0f)
    , m_lookAtBlendDelta(0.0f)
{
    m_lastDiffQuat.x = 0.0f; m_lastDiffQuat.y = 0.0f; m_lastDiffQuat.z = 0.0f; m_lastDiffQuat.w = 1.0f;
    m_lastInterpQuat.x = 0.0f; m_lastInterpQuat.y = 0.0f; m_lastInterpQuat.z = 0.0f; m_lastInterpQuat.w = 1.0f;
    m_lastAnimUpdateTime = g_enemyGlobalTime;
    if (inst && inst->animComponent && inst->animComponent->mAnimProcessor) {
        AnimProcessor* ap0 = &inst->animComponent->mAnimProcessor[0];
        ap0->SetCallback(ENEMY_AnimCallback, inst);
        if (inst->animComponent->mAnimProcessorCount > 1) {
            AnimProcessor* ap1 = &inst->animComponent->mAnimProcessor[1];
            ap1->SetCallback(ENEMY_SecondAnimCallback, inst);
        }
    }
}

// 0x004905e0 (PDB: 0x004920f0 / EnemyAnimControl::AttachEnemyControllers)
bool EnemyAnimControl::AttachEnemyControllers(Instance* inst)
{
    if (!inst || !inst->animComponent || !inst->animComponent->mAnimProcessor) {
        return false;
    }
    if (m_flags.IsFlagOn(5)) {
        return true;
    }

    AnimProcessor* ap = inst->animComponent->mAnimProcessor;
    int enemyType = ENEMY_GetEnemyType(inst);

    // Attach tilt controller to root/pelvis (segment 1)
    ap->AttachControllerToSeg(1, G2ANIM_CTRLRTYPE_ADD_WORLDROT);
    ap->SetController_Function(1, G2ANIM_CTRLRTYPE_ADD_WORLDROT, TiltCallback, inst);
    ap->EnableController(1, G2ANIM_CTRLRTYPE_ADD_WORLDROT);

    if (enemyType == 0 || enemyType == 4 || enemyType == 6) {
        // Torso aim controller (segment 3)
        ap->AttachControllerToSeg(3, G2ANIM_CTRLRTYPE_ADD_WORLDROT);
        ap->SetController_Function(3, G2ANIM_CTRLRTYPE_ADD_WORLDROT, TorsoAimCallback, inst);
        ap->EnableController(3, G2ANIM_CTRLRTYPE_ADD_WORLDROT);

        // Head look-at controller (segment 4)
        ap->AttachControllerToSeg(4, G2ANIM_CTRLRTYPE_ADD_WORLDROT);
        ap->SetController_Function(4, G2ANIM_CTRLRTYPE_ADD_WORLDROT, LookAtCallback, inst);
        ap->EnableController(4, G2ANIM_CTRLRTYPE_ADD_WORLDROT);
    }

    m_flags.FlagOn(5);
    return true;
}

// 0x004908d0 (PDB: 0x004923e0 / EnemyAnimControl::DeactivateRagdoll)
void EnemyAnimControl::DeactivateRagdoll(Instance* inst, bool removeFromList)
{
    if (!inst) {
        return;
    }

    if (inst->multibodyRagdoll) {
        MULTIBODY_RemoveRagdoll(inst);
        inst->multibodyRagdoll = nullptr;
    }

    if (removeFromList) {
        for (int i = 0; i < s_ragdollOwnerCount; ++i) {
            if (s_ragdollOwners[i] == inst) {
                for (int j = i; j < s_ragdollOwnerCount - 1; ++j) {
                    s_ragdollOwners[j] = s_ragdollOwners[j + 1];
                }
                --s_ragdollOwnerCount;
                s_ragdollOwners[s_ragdollOwnerCount] = nullptr;
                break;
            }
        }
    }

    m_flags.FlagOff(6);
}

// 0x004909a0 (PDB: 0x004924b0 / EnemyAnimControl::ActivateRagdoll)
bool EnemyAnimControl::ActivateRagdoll(Instance* inst)
{
    if (!inst || !inst->extraData || !inst->object || !inst->matrix || !g_multibodySystem) {
        return false;
    }
    if (inst->multibodyRagdoll) {
        return true;
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    int enemyType = ENEMY_GetEnemyType(inst);
    int maxRagdolls = (enemyType == 2 || ed->m_objectDataControl.m_age == 9) ? 3 : 2;

    while (s_ragdollOwnerCount >= maxRagdolls) {
        Instance* oldest = s_ragdollOwners[0];
        if (oldest && oldest->extraData) {
            static_cast<EnemyData*>(oldest->extraData)->m_animControl.DeactivateRagdoll(oldest, true);
        } else {
            for (int j = 0; j < s_ragdollOwnerCount - 1; ++j) {
                s_ragdollOwners[j] = s_ragdollOwners[j + 1];
            }
            --s_ragdollOwnerCount;
            s_ragdollOwners[s_ragdollOwnerCount] = nullptr;
        }
    }

    Model* model = nullptr;
    if (inst->object->modelList && inst->currentBaseModel >= 0) {
        model = inst->object->modelList[inst->currentBaseModel];
    }
    if (!model) {
        return false;
    }

    // Check data-driven ragdoll params on EnemyObjectCharacterProxyData
    const uint8_t* proxyData = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectCharacterProxyData(ed->m_objectDataControl.m_objectData));
    const RagdollParamsObjectDataMain* rdData = nullptr;
    if (proxyData) {
        rdData = *reinterpret_cast<const RagdollParamsObjectDataMain* const*>(proxyData + 0x24);
    }

    const signed char* boneTable = (rdData && rdData->m_boneTable) ? rdData->m_boneTable : s_defaultRagdollBones;

    void* rcMem = cdc::Alloc::Default()->Alloc(sizeof(RagdollClient), cdc::kMemTagDefault);
    if (!rcMem) {
        return false;
    }
    RagdollClient* rc = new (rcMem) RagdollClient(boneTable);

    void* rdMem = cdc::Alloc::Default()->Alloc(sizeof(Ragdoll), cdc::kMemTagDefault);
    if (!rdMem) {
        return false;
    }
    Ragdoll* ragdoll = new (rdMem) Ragdoll();
    rc->m_ragdoll = ragdoll;

    RagdollParams params;
    if (rdData) {
        SetRagdollParams(inst, &params, *rdData);
    } else {
        params.m_multibody = g_multibodySystem;
        params.m_sleepProps.autoSleep = true;
        params.m_sleepProps.angularThreshold = 0.25f;
        params.m_sleepProps.linearThreshold = 10.0f;
        params.m_restitution = 0.2f;
        params.m_angularDamping = 0.5f;
        params.m_linearDamping = 0.1f;
        params.m_iterations = 8;
        params.m_inertiaScale = 2.0f;
        params.m_geometryCategory = 0x100u;
        params.m_clientData = inst;
    }
    ragdoll->Init(params);

    cdc::Vector3 posePos[Ragdoll::MAX_BONES];
    cdc::Quat poseRot[Ragdoll::MAX_BONES];
    int boneIndexMap[Ragdoll::MAX_BONES];
    for (int i = 0; i < Ragdoll::MAX_BONES; ++i) {
        boneIndexMap[i] = -1;
    }

    auto addFallbackBone = [&](int slot, int segA, int segB, int parentSlot,
                               float mass, float radius, float buoyancy, float mu,
                               RagdollBone::JointType jtype,
                               const cdc::Vector3& axis1, float cone, float low1, float high1, float friction,
                               bool useHeadOffsets,
                               const cdc::Vector3& offsetA, const cdc::Vector3& offsetB,
                               bool zeroAngVel) -> bool {
        RagdollBone rb;
        rb.m_parent = (parentSlot >= 0) ? boneIndexMap[parentSlot] : -1;
        rb.m_mass = mass;
        rb.m_radius = radius;
        rb.m_buoyancyFactor = buoyancy;
        rb.m_mu = mu;
        rb.m_jointType = jtype;

        cdc::Vector3 p1 = GetBindPosePos(model, segA);
        cdc::Vector3 p2 = useHeadOffsets ? VecAdd(p1, offsetA) : GetBindPosePos(model, segB);
        if (useHeadOffsets) {
            p1 = VecAdd(p1, offsetA);
            p2 = VecAdd(p1, offsetB);
        }

        rb.m_endPoint1 = p1;
        rb.m_endPoint2 = p2;
        rb.m_jointPosition = p1;
        rb.m_jointAxis1 = VecNormalizeSafe(axis1);
        rb.m_coneAngle = cone;
        rb.m_low1 = low1;
        rb.m_high1 = high1;
        rb.m_jointFriction = friction;
        rb.m_linearVelocity = ComputeLinearVelocity(inst, segA, segB);
        rb.m_angularVelocity = zeroAngVel
            ? cdc::Vector3::Make(0.0f, 0.0f, 0.0f)
            : ComputeAngularVelocity(inst, segA, segB);

        GeometryClientData* gcd = &rc->m_geometryClientData[slot];
        gcd->instance = inst;
        gcd->prim = nullptr;
        rb.m_bodyClientData = inst;
        rb.m_geometryClientData = gcd;

        int added = ragdoll->AddBone(rb);
        if (added == -1) {
            return false;
        }
        boneIndexMap[slot] = added;
        gcd->bone = ragdoll->GetBone(added);

        posePos[slot] = MatCol(inst->matrix[segA], 3);
        poseRot[slot] = QuatFromMatrix(inst->matrix[segA]);

        if (slot == 0) {
            rc->SetRootOffset1(p1);
            rc->SetRootOffset2(VecScale(VecSub(p2, p1), 0.5f));
        }
        return true;
    };

    bool ok = true;
    if (rdData && rdData->m_ragdollBoneParamsCount > 0) {
        int count = rdData->m_ragdollBoneParamsCount;
        if (count > Ragdoll::MAX_BONES) {
            count = Ragdoll::MAX_BONES;
        }
        for (int i = 0; i < count; ++i) {
            const RagdollBoneParams& bp = rdData->m_ragdollBoneParams[i];
            RagdollBone rb;
            int parentIdx = -1;
            if (bp.m_parent) {
                for (int j = 0; j < i; ++j) {
                    if (&rdData->m_ragdollBoneParams[j] == bp.m_parent) {
                        parentIdx = boneIndexMap[j];
                        break;
                    }
                }
            }
            rb.m_parent = parentIdx;
            rb.m_mass = rdData->m_totalMass * (static_cast<float>(bp.m_massPercent) * 0.01f);
            rb.m_radius = bp.m_radius * rdData->m_radiusScale;
            rb.m_mu = bp.m_mu;
            rb.m_jointType = static_cast<RagdollBone::JointType>(bp.m_jointType);

            cdc::Vector3 p1 = VecAdd(
                GetBindPosePos(model, static_cast<int>(bp.m_endPosBone1)),
                cdc::Vector3::Make(bp.m_endPosOffset1X, bp.m_endPosOffset1Y, bp.m_endPosOffset1Z));
            cdc::Vector3 p2 = VecAdd(
                GetBindPosePos(model, static_cast<int>(bp.m_endPosBone2)),
                cdc::Vector3::Make(bp.m_endPosOffset2X, bp.m_endPosOffset2Y, bp.m_endPosOffset2Z));

            rb.m_endPoint1 = p1;
            rb.m_endPoint2 = p2;
            rb.m_jointPosition = p1;
            rb.m_jointAxis1 = VecNormalizeSafe(cdc::Vector3::Make(bp.m_jointAxis1X, bp.m_jointAxis1Y, bp.m_jointAxis1Z));
            rb.m_jointAxis2 = VecNormalizeSafe(cdc::Vector3::Make(bp.m_jointAxis2X, bp.m_jointAxis2Y, bp.m_jointAxis2Z));
            rb.m_coneAngle = bp.m_coneAngle;
            rb.m_low1 = bp.m_jointLow1;
            rb.m_high1 = bp.m_jointHigh1;
            rb.m_low2 = bp.m_jointLow2;
            rb.m_high2 = bp.m_jointHigh2;
            rb.m_jointFriction = bp.m_jointFriction;
            rb.m_linearVelocity = ComputeLinearVelocity(inst, static_cast<int>(bp.m_endPosBone1), static_cast<int>(bp.m_endPosBone2));
            rb.m_angularVelocity = ComputeAngularVelocity(inst, static_cast<int>(bp.m_endPosBone1), static_cast<int>(bp.m_endPosBone2));

            GeometryClientData* gcd = &rc->m_geometryClientData[i];
            gcd->instance = inst;
            gcd->prim = nullptr;
            rb.m_bodyClientData = inst;
            rb.m_geometryClientData = gcd;

            int added = ragdoll->AddBone(rb);
            if (added == -1) {
                ok = false;
                break;
            }
            boneIndexMap[i] = added;
            gcd->bone = ragdoll->GetBone(added);

            int seg = static_cast<int>(bp.m_bone);
            posePos[i] = MatCol(inst->matrix[seg], 3);
            poseRot[i] = QuatFromMatrix(inst->matrix[seg]);

            if (i == 0) {
                rc->SetRootOffset1(p1);
                rc->SetRootOffset2(VecScale(VecSub(p2, p1), 0.5f));
            }
        }
    } else {
        // Default 11-bone humanoid ragdoll (exact parameters from retail 0x004910e0..0x004925fc)
        const cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        ok = ok && addFallbackBone(0,  1,  3, -1,  8.25f, 45.0f,  2.75f, 0.30f, RagdollBone::NoJointType,       cdc::Vector3::Make(0.0f, 0.0f, 1.0f),   0.0f,       0.0f,        0.0f,        0.0f,   false, zero, zero, false);
        ok = ok && addFallbackBone(1,  3,  4,  0, 10.45f, 45.0f,  2.00f, 0.30f, RagdollBone::ShoulderJointType, cdc::Vector3::Make(0.0f, -0.2f, 1.0f),  0.523599f, -0.785398f,   0.785398f, 200.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(2,  4,  4,  1,  4.40f, 33.0f,  1.00f, 0.20f, RagdollBone::ShoulderJointType, cdc::Vector3::Make(0.0f, 0.3f, 1.0f),   0.349066f, -0.349066f,   0.349066f,  50.0f, true,  cdc::Vector3::Make(0.0f, 0.0f, 10.0f), cdc::Vector3::Make(0.0f, 0.0f, 40.0f), true);
        ok = ok && addFallbackBone(3, 12, 13,  1,  3.85f, 21.0f,  4.00f, 0.05f, RagdollBone::ShoulderJointType, cdc::Vector3::Make(0.5f, -0.5f, -0.5f), 1.221730f, -1.570796f,   1.221730f,  80.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(4, 22, 23,  1,  3.85f, 21.0f,  4.00f, 0.05f, RagdollBone::ShoulderJointType, cdc::Vector3::Make(-0.5f, -0.5f, -0.5f),1.221730f, -1.221730f,   1.570796f,  80.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(5, 13, 14,  3,  2.20f, 18.0f, 10.00f, 0.20f, RagdollBone::RevoluteJointType, cdc::Vector3::Make(0.0f, 0.0f, 1.0f),   0.0f,      -2.181662f,  -0.0872665f, 40.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(6, 23, 24,  4,  2.20f, 18.0f, 10.00f, 0.20f, RagdollBone::RevoluteJointType, cdc::Vector3::Make(0.0f, 0.0f, 1.0f),   0.0f,       0.0872665f,  2.181662f,  40.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(7, 32, 33,  0,  6.05f, 27.0f,  1.00f, 0.20f, RagdollBone::ShoulderJointType, cdc::Vector3::Make(0.05f, -0.4f, -0.5f),0.610865f, -1.047198f,   0.349066f,  80.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(8, 36, 37,  0,  6.05f, 27.0f,  1.00f, 0.20f, RagdollBone::ShoulderJointType, cdc::Vector3::Make(-0.05f,-0.4f, -0.5f),0.610865f, -0.349066f,   1.047198f,  80.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(9, 33, 34,  7,  3.85f, 24.0f,  5.00f, 0.20f, RagdollBone::RevoluteJointType, cdc::Vector3::Make(1.0f, 0.0f, 0.0f),   0.0f,      -0.174533f,   1.919862f,  50.0f, false, zero, zero, false);
        ok = ok && addFallbackBone(10,37, 38,  8,  3.85f, 24.0f,  5.00f, 0.20f, RagdollBone::RevoluteJointType, cdc::Vector3::Make(-1.0f, 0.0f, 0.0f),  0.0f,      -1.919862f,   0.174533f,  50.0f, false, zero, zero, false);
    }

    if (!ok) {
        ragdoll->~Ragdoll();
        cdc::Alloc::Default()->Free(ragdoll);
        if (rc->m_bones) {
            cdc::Alloc::Default()->Free(rc->m_bones);
        }
        cdc::Alloc::Default()->Free(rc);
        return false;
    }

    ragdoll->SetPose(posePos, poseRot);
    inst->multibodyRagdoll = rc;

    if (s_ragdollOwnerCount < 3) {
        s_ragdollOwners[s_ragdollOwnerCount++] = inst;
    }

    m_flags.FlagOn(6);
    return true;
}
