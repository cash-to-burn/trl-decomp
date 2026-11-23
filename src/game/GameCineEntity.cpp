#include "game/GameCineEntity.h"
#include "game/Physics/MultibodyClient.h"
#include "game/camera/cameracollide.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/player/player.h"

extern void MULTIBODY_LegacyLineProbe(unsigned int flags, PCollideInfo* info, BaseInstance* player); // 0x00556060
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);                 // 0x005d3740

static constexpr float kPi = 3.1415927410125732f;   // 0x00effe58
static constexpr float kFloorProbeDepth = 65536.0f; // 0x00efe4f0

namespace cdc {

template <>
const char* CineEntityCreator<GameCineEntity>::s_name = "GameCineEntity"; // 0x00f1469c -> "GameCineEntity" (0x00effe44)

} // namespace cdc

GameCineEntity::GameCineEntity()
    : m_pInstance(nullptr)
    , m_floor(false)
    , m_animationControlled(false)
    , m_timeSinceAnimUpdate(0.0f)
    , m_noDeactivate(false)
    , m_firstMoveDone(false)
{
}

// 0x0044f4f0 (PDB: 0x00450880 / ??1GameCineEntity@@UAE@XZ)
GameCineEntity::~GameCineEntity()
{
    DeInit();
}

void GameCineEntity::DeInit()
{
    if (m_pInstance != nullptr) {
        INSTANCE_Post(m_pInstance, 0x4004a, 0);
        if (!m_noDeactivate) {
            m_pInstance->iflags2 &= ~0x80;
        }
        m_firstMoveDone = false;
    }
}

// 0x0044f3c0 (PDB: 0x00450750 / ?GetName@GameCineEntity@@UBEPBDXZ)
const char* GameCineEntity::GetName() const
{
    return cdc::CineEntityCreator<GameCineEntity>::s_name;
}

// 0x0044f050 (PDB: 0x004503a0 / ?Init@GameCineEntity@@UAE_NABUCineActor@cdc@@@Z)
bool GameCineEntity::Init(const cdc::CineActor& actor)
{
    const int id = actor.m_id;
    if (id == -1) {
        m_pInstance = s_playerInstance;
    } else if (id != 0) {
        m_pInstance = INSTANCE_Find(id);
    }

    if (m_pInstance != nullptr) {
        INSTANCE_Post(m_pInstance, 0x4004a, 1);
        m_noDeactivate = ((m_pInstance->iflags2 >> 7) & 1) != 0;
        m_pInstance->iflags2 |= 0x80;
    }

    m_firstMoveDone = false;
    return m_pInstance != nullptr;
}

// 0x0044f3d0 (PDB: 0x00450760 / ?SetPosition@GameCineEntity@@UAEXABVVector3@cdc@@@Z)
void GameCineEntity::SetPosition(const cdc::Vector3& pos)
{
    if (m_pInstance == nullptr) {
        return;
    }

    if (m_firstMoveDone) {
        m_pInstance->position = pos;
    } else {
        STREAM_SetInstancePosition(m_pInstance, pos);
        m_firstMoveDone = true;
    }

    if ((m_pInstance->object->oflags2 & 0x200000) != 0 && m_pInstance->animatedGeoms != nullptr) {
        m_pInstance->animatedGeoms->UpdateGeomTransforms(m_pInstance);
    }

    if (m_floor) {
        PCollideInfo collideInfo;
        collideInfo.inst = nullptr;
        collideInfo.collideType = 0x201;
        collideInfo.type = 0;
        collideInfo.instance = nullptr;
        collideInfo.startPoint = m_pInstance->position;
        collideInfo.endPoint = cdc::Vector3::Make(
            m_pInstance->position.x,
            m_pInstance->position.y,
            m_pInstance->position.z - kFloorProbeDepth,
            m_pInstance->position.w);

        MULTIBODY_LegacyLineProbe(3, &collideInfo, nullptr);
        if (collideInfo.type == 3) {
            m_pInstance->position = collideInfo.endPoint;
        }
    }
}

// 0x0044f0f0 (PDB: 0x00450440 / ?GetPosition@GameCineEntity@@UBE?AVVector3@cdc@@XZ)
cdc::Vector3 GameCineEntity::GetPosition() const
{
    if (m_pInstance != nullptr) {
        return m_pInstance->position;
    }
    return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
}

// 0x0044f180 (PDB: 0x004504d0 / ?SetRotation@GameCineEntity@@UAEXABVEuler@cdc@@@Z)
void GameCineEntity::SetRotation(const cdc::Euler& rot)
{
    if (m_pInstance != nullptr) {
        m_pInstance->rotation.x = rot.x;
        m_pInstance->rotation.y = rot.y;
        m_pInstance->rotation.z = rot.z + kPi;
        m_pInstance->rotation.w = 0.0f;
    }
}

// 0x0044f200 (PDB: 0x00450550 / ?GetRotation@GameCineEntity@@UBE?AVEuler@cdc@@XZ)
cdc::Euler GameCineEntity::GetRotation() const
{
    if (m_pInstance != nullptr) {
        return m_pInstance->rotation;
    }
    cdc::Euler zero;
    zero.SetZero();
    return zero;
}

// 0x0044f290 (PDB: 0x004505e0 / ?SetScale@GameCineEntity@@UAEXABVVector3@cdc@@@Z)
void GameCineEntity::SetScale(const cdc::Vector3& scale)
{
    if (m_pInstance != nullptr) {
        m_pInstance->scale = scale;
    }
}

// 0x0044f2c0 (PDB: 0x00450610 / ?GetScale@GameCineEntity@@UBE?AVVector3@cdc@@XZ)
cdc::Vector3 GameCineEntity::GetScale() const
{
    if (m_pInstance != nullptr) {
        return m_pInstance->scale;
    }
    return cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
}

// 0x0044f350 (PDB: 0x004506a0 / ?Hide@GameCineEntity@@UAEX_N@Z)
void GameCineEntity::Hide(bool hide)
{
    if (m_pInstance != nullptr) {
        if (hide) {
            m_pInstance->iflags |= 0x800;
        } else {
            m_pInstance->iflags &= ~0x800;
        }
    }
}

// 0x0044f550 (PDB: 0x004508e0 / ?RegisterGameCineEntities@@YAXXZ)
void RegisterGameCineEntities()
{
    cdc::RegisterCineEntity<GameCineEntity>();
}
