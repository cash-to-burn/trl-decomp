#include "game/Physics/MultibodyClient.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "game/anim/anim.h"
#include "game/camera/cameracollide.h"
#include "game/g2/quatg2.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/physicslegacy.h"
#include "game/player/markup.h"
#include "game/player/player.h"
#include "game/signal.h"

// External physics-sound & instance helpers referenced by MultibodyClient.obj
struct SoundContact {
    // 0x005c5cd0 (PDB: 0x005c8610 / ?ReactSound@SoundContact@@QAEXPBUContact@@@Z)
    void ReactSound(const Contact* contact);
};

struct PhysicsSoundSystem {
    // 0x005c7040 (PDB: 0x005c95f0 / ?NewContact@PhysicsSoundSystem@@QAEPAVSoundContact@@PBVBody@@0PAULayeredSound@@@Z)
    SoundContact* NewContact(const Body* b1, const Body* b2, LayeredSound* sound);
    // 0x005c90f0 (PDB: ?RemoveJoint@PhysicsSoundSystem@@QAEXPBVJoint@@@Z)
    void RemoveJoint(const Joint* joint);
    // 0x005c97d0 (PDB: ?Update@PhysicsSoundSystem@@QAEXM@Z)
    void Update(float dt);
};

struct MarkupManager {
    // 0x0045ef30 (PDB: 0x004606d0 / ?UpdateInstanceMarkup@MarkupManager@@QAEXPAVBaseInstance@@@Z)
    void UpdateInstanceMarkup(BaseInstance* instance);
};

extern PhysicsSoundSystem gPhysicsSoundSystem; // 0x0114d1a4
extern MarkupManager* g_markupManager;          // 0x01117484
extern InstanceList gInstanceList;              // 0x010c59e0
extern Instance* INSTANCE_GetFromBaseInstance(BaseInstance* base); // 0x004560a0 (PDB: 0x00457720)
extern void* EVENT_AllocateMonsterHitData(Instance* attacker, Instance* victim, int damage);
extern void RBUTIL_MarkerPos2World(BaseInstance* inst, HMarker* marker, cdc::Vector3* out);

// Globals defined in MultibodyClient.obj
MultibodySystem* gMultibodySystem = nullptr;            // 0x01116f50 (PDB: 0x0111a100)
cdc::Vector3 gLineProbeColor = cdc::Vector3::Make(1.0f, 0.0f, 0.0f); // 0x01116f60 (PDB: 0x0111a110)
MiniInstanceList gMiniInstanceList = {};
int gMiniInstanceIntroUniqueIDs[160] = {};
int gMiniInstanceStreamIDs[160] = {};

static char warning[512] = {};                          // PDB: warning
static int warningLife = 0;                             // PDB: warningLife
static bool doubleStep = false;                         // PDB: doubleStep
static float timer = 0.0f;                              // PDB: timer

namespace {

constexpr uint32_t kFlagNoPtCollide = 0x00020000u;
constexpr uint32_t kFlagIgnoreLineProbe = 0x20000000u;
constexpr float kFallbackInvalidMass = 666.0f;
constexpr float kFallbackInvalidInertia = 66611328.0f; // 0x4c7e0f10

inline const cdc::Vector3& AsVec3(const cdc::Vector& v)
{
    return reinterpret_cast<const cdc::Vector3&>(v);
}

inline RigidBodyProp* GetInstanceRigidBodyProp(BaseInstance* instance)
{
    if (instance == nullptr || instance->object == nullptr || instance->object->data == nullptr) {
        return nullptr;
    }
    if ((instance->object->oflags & 0x08000000) == 0) {
        return nullptr;
    }
    return reinterpret_cast<RigidBodyProp*>(instance->object->data);
}

inline const PhysCollideGameData* GetHPrimPhysCollideData(const HPrim* prim)
{
    if (prim == nullptr) {
        return nullptr;
    }
    switch (prim->type) {
    case 0:
        return prim->data.hsphere ? &prim->data.hsphere->physCollide : nullptr;
    case 1:
        return prim->data.hbox ? &prim->data.hbox->physCollide : nullptr;
    case 2:
        return prim->data.hcapsule ? &prim->data.hcapsule->physCollide : nullptr;
    default:
        return nullptr;
    }
}

inline const GameplayGameData* GetHPrimGameplayData(const HPrim* prim)
{
    if (prim == nullptr) {
        return nullptr;
    }
    switch (prim->type) {
    case 0:
        return prim->data.hsphere ? &prim->data.hsphere->gameplay : nullptr;
    case 1:
        return prim->data.hbox ? &prim->data.hbox->gameplay : nullptr;
    case 2:
        return prim->data.hcapsule ? &prim->data.hcapsule->gameplay : nullptr;
    default:
        return nullptr;
    }
}

inline uint8_t GetHPrimSubFlags(const HPrim* prim)
{
    if (prim == nullptr) {
        return 0;
    }
    switch (prim->type) {
    case 0:
        return prim->data.hsphere ? prim->data.hsphere->flags : 0;
    case 1:
        return prim->data.hbox ? prim->data.hbox->flags : 0;
    case 2:
        return prim->data.hcapsule ? prim->data.hcapsule->flags : 0;
    default:
        return 0;
    }
}

inline void SetNoPtCollideFlag(BaseInstance* root, bool enable)
{
    if (root == nullptr) {
        return;
    }
    if (enable) {
        root->iflags2 |= kFlagNoPtCollide;
    } else {
        root->iflags2 &= ~kFlagNoPtCollide;
    }
}

// 0x00450380 (PDB: AlwaysReturnFalseNearCallback)
static bool AlwaysReturnFalseNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    (void)g1;
    (void)g2;
    return false;
}

// 0x00551950 (PDB: DefaultVsGroundNearCallback)
static bool DefaultVsGroundNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    (void)g2;
    return g1 != nullptr && (g1->GetFlags() & Geometry::COLLIDE_MESH) != 0;
}

// 0x00551970 (PDB: HPrimVsGroundNearCallback)
static bool HPrimVsGroundNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    (void)g2;
    if (g1 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd = static_cast<const GeometryClientData*>(g1->GetClientData());
    if (gcd == nullptr || gcd->prim == nullptr) {
        return (g1->GetFlags() & Geometry::COLLIDE_MESH) != 0;
    }
    return (gcd->prim->withFlags & 0x01u) != 0;
}

// 0x005519b0 (PDB: PlayerVsGroundNearCallback)
static bool PlayerVsGroundNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    (void)g2;
    return g1 != nullptr && (g1->GetFlags() & Geometry::COLLIDE_MESH) != 0;
}

// 0x005519e0 (PDB: EnemyVsGroundNearCallback)
static bool EnemyVsGroundNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    (void)g2;
    return g1 != nullptr && (g1->GetFlags() & Geometry::COLLIDE_MESH) != 0;
}

// 0x00551a00 (PDB: InstanceAndHPrimTest)
// Reconstructed from near-callback callers & HPrim flag conventions (SecuROM-obfuscated stub)
static bool InstanceAndHPrimTest(BaseInstance* inst1, HPrim* prim1, BaseInstance* inst2, HPrim* prim2)
{
    if (inst1 == nullptr || inst2 == nullptr || inst1 == inst2) {
        return false;
    }
    if ((inst1->iflags2 & 0x20000000u) != 0 || (inst2->iflags2 & 0x20000000u) != 0) {
        return false;
    }
    if (prim1 != nullptr && prim2 != nullptr) {
        const bool match12 = (prim1->hpFlags & prim2->withFlags) != 0;
        const bool match21 = (prim2->hpFlags & prim1->withFlags) != 0;
        if (!match12 && !match21) {
            return false;
        }
    }
    return true;
}

// 0x00551ae0 (PDB: HPrimVsHPrimNearCallback)
static bool HPrimVsHPrimNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(g1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(g2->GetClientData());
    if (gcd1 == nullptr || gcd2 == nullptr) {
        return false;
    }
    return InstanceAndHPrimTest(gcd1->instance, gcd1->prim, gcd2->instance, gcd2->prim);
}

// 0x00551b60 (PDB: HPrimVsBodyNearCallback)
static bool HPrimVsBodyNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(g1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(g2->GetClientData());
    if (gcd1 == nullptr || gcd2 == nullptr || gcd1->instance == gcd2->instance) {
        return false;
    }
    return gcd1->prim == nullptr || (gcd1->prim->withFlags & 0x04u) != 0;
}

// 0x00551bb0 (PDB: PlayerVsBodyNearCallback)
static bool PlayerVsBodyNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(g1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(g2->GetClientData());
    if (gcd1 != nullptr && gcd2 != nullptr && gcd1->instance == gcd2->instance) {
        return false;
    }
    return true;
}

// 0x00551c20 (PDB: RagdollVsHPrimNearCallback)
static bool RagdollVsHPrimNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(g1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(g2->GetClientData());
    if (gcd1 != nullptr && gcd2 != nullptr && gcd1->instance == gcd2->instance) {
        return false;
    }
    return true;
}

// 0x00551c60 (PDB: RagdollVsRagdollNearCallback)
static bool RagdollVsRagdollNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    return g1->GetBody() != g2->GetBody();
}

// 0x00551c80 (PDB: HPrimVsPlayerNearCallback)
static bool HPrimVsPlayerNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(g1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(g2->GetClientData());
    if (gcd1 != nullptr && gcd2 != nullptr && gcd1->instance == gcd2->instance) {
        return false;
    }
    return gcd1 == nullptr || gcd1->prim == nullptr || (gcd1->prim->withFlags & 0x02u) != 0;
}

// 0x00551d10 (PDB: HPrimVsEnemyNearCallback)
static bool HPrimVsEnemyNearCallback(Mesh* mesh, Geometry* g1, Geometry* g2)
{
    (void)mesh;
    if (g1 == nullptr || g2 == nullptr) {
        return false;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(g1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(g2->GetClientData());
    if (gcd1 != nullptr && gcd2 != nullptr && gcd1->instance == gcd2->instance) {
        return false;
    }
    return gcd1 == nullptr || gcd1->prim == nullptr || (gcd1->prim->withFlags & 0x02u) != 0;
}

static void TriggerContactSound(Contact* contact, RigidBodyProp* prop1, RigidBodyProp* prop2)
{
    if (contact == nullptr) {
        return;
    }
    if (prop1 != nullptr && prop1->sound != nullptr) {
        if (SoundContact* sc = gPhysicsSoundSystem.NewContact(contact->body1, contact->body2, prop1->sound)) {
            sc->ReactSound(contact);
        }
    }
    if (prop2 != nullptr && prop2->sound != nullptr) {
        if (SoundContact* sc = gPhysicsSoundSystem.NewContact(contact->body1, contact->body2, prop2->sound)) {
            sc->ReactSound(contact);
        }
    }
}

// 0x00551db0 (PDB: HPrimVsBodyContactCallback)
static bool HPrimVsBodyContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd1 == nullptr || gcd2 == nullptr) {
        return true;
    }
    RigidBodyProp* prop1 = GetInstanceRigidBodyProp(gcd1->instance);
    RigidBodyProp* prop2 = GetInstanceRigidBodyProp(gcd2->instance);
    TriggerContactSound(contact, prop1, prop2);

    const int hp = GetHprimHitpoints(gcd1);
    if (hp > 0) {
        Contact2Damage(contact, hp, false);
    }
    return true;
}

// 0x00552090+ -> PDB: HPrimVsHPrimContactCallback
static bool HPrimVsHPrimContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd1 == nullptr || gcd2 == nullptr) {
        return true;
    }

    Instance* inst1 = INSTANCE_GetFromBaseInstance(gcd1->instance);
    Instance* inst2 = INSTANCE_GetFromBaseInstance(gcd2->instance);
    if (inst1 != nullptr && inst2 != nullptr && gcd1->prim != nullptr && gcd2->prim != nullptr) {
        const GameplayGameData* gp1 = GetHPrimGameplayData(gcd1->prim);
        const GameplayGameData* gp2 = GetHPrimGameplayData(gcd2->prim);
        if (gp1 != nullptr && gp1->damage > 0) {
            INSTANCE_Post(inst2, 0x1000017, static_cast<int>(gp1->damage));
        }
        if (gp2 != nullptr && gp2->damage > 0) {
            INSTANCE_Post(inst1, 0x1000017, static_cast<int>(gp2->damage));
        }
    }
    return true;
}

// 0x00552580 (PDB: AudioContactCallback)
static bool AudioContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    const GeometryClientData* gcd2 = contact->geometry2
        ? static_cast<const GeometryClientData*>(contact->geometry2->GetClientData())
        : nullptr;
    TriggerContactSound(
        contact,
        gcd1 ? GetInstanceRigidBodyProp(gcd1->instance) : nullptr,
        gcd2 ? GetInstanceRigidBodyProp(gcd2->instance) : nullptr);
    return true;
}

// 0x00552610 (PDB: DefaultVsGroundContactCallback)
// SecuROM-obfuscated stub: mirrors DefaultVsDefaultContactCallback against terrain
static bool DefaultVsGroundContactCallback(Contact* contact, int arg)
{
    AudioContactCallback(contact, arg);
    if (contact != nullptr && contact->geometry1 != nullptr) {
        const GeometryClientData* gcd = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
        if (gcd != nullptr) {
            const int hp = GetHprimHitpoints(gcd);
            if (hp > 0) {
                Contact2Damage(contact, hp, false);
            }
        }
    }
    return true;
}

// 0x00552670 (PDB: PlayerVsGroundContactCallback)
static bool PlayerVsGroundContactCallback(Contact* contact, int arg)
{
    (void)contact;
    (void)arg;
    return true;
}

// 0x00552690 (PDB: EnemyVsGroundContactCallback)
static bool EnemyVsGroundContactCallback(Contact* contact, int arg)
{
    (void)contact;
    (void)arg;
    return true;
}

// 0x00552800 (PDB: PlayerVsRigidBodyContactCallback)
static bool PlayerVsRigidBodyContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd2 == nullptr || gcd2->instance == nullptr) {
        return true;
    }
    if (Instance* inst2 = INSTANCE_GetFromBaseInstance(gcd2->instance)) {
        INSTANCE_Post(inst2, 0x100001c, reinterpret_cast<int>(contact->geometry1));
    }
    const int hp = GetHprimHitpoints(gcd2);
    if (hp > 0) {
        Contact2Damage(contact, hp, true);
    }
    return true;
}

// 0x005528e0 (PDB: EnemyVsRigidBodyContactCallback)
static bool EnemyVsRigidBodyContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd2 == nullptr || gcd2->instance == nullptr) {
        return true;
    }
    if (Instance* inst2 = INSTANCE_GetFromBaseInstance(gcd2->instance)) {
        INSTANCE_Post(inst2, 0x100001c, reinterpret_cast<int>(contact->geometry1));
    }
    const int hp = GetHprimHitpoints(gcd2);
    if (hp > 0) {
        Contact2Damage(contact, hp, true);
    }
    return true;
}

// 0x005529b0 (PDB: EnemyVsPlayerContactCallback)
static bool EnemyVsPlayerContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd1 == nullptr || gcd2 == nullptr) {
        return true;
    }
    Instance* inst1 = INSTANCE_GetFromBaseInstance(gcd1->instance);
    Instance* inst2 = INSTANCE_GetFromBaseInstance(gcd2->instance);
    if (inst1 != nullptr && inst2 != nullptr) {
        INSTANCE_Post(inst1, 0x100001c, reinterpret_cast<int>(inst2));
        INSTANCE_Post(inst2, 0x100001c, reinterpret_cast<int>(inst1));
    }
    return true;
}

// 0x00552b20 (PDB: RBGearContactCallback)
static bool RBGearContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    if (gcd1 == nullptr || gcd1->instance == nullptr) {
        return true;
    }
    if (Instance* inst1 = INSTANCE_GetFromBaseInstance(gcd1->instance)) {
        INSTANCE_Post(inst1, 0x1000007, reinterpret_cast<int>(contact));
    }
    return true;
}

// 0x00552bf0 (PDB: RBGearVsGroundContactCallback)
static bool RBGearVsGroundContactCallback(Contact* contact, int arg)
{
    return RBGearContactCallback(contact, arg);
}

// 0x00552c10 (PDB: RBGearVsHPrimContactCallback)
static bool RBGearVsHPrimContactCallback(Contact* contact, int arg)
{
    return RBGearContactCallback(contact, arg);
}

// 0x00552c30 (PDB: HPrimVsPlayerContactCallback)
static bool HPrimVsPlayerContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd1 != nullptr && gcd2 != nullptr && gcd1->prim != nullptr) {
        const GameplayGameData* gp = GetHPrimGameplayData(gcd1->prim);
        if (gp != nullptr && gp->damage > 0) {
            if (Instance* playerInst = INSTANCE_GetFromBaseInstance(gcd2->instance)) {
                INSTANCE_Post(playerInst, 0x1000017, static_cast<int>(gp->damage));
            }
        }
    }
    return true;
}

// 0x00552cd0 (PDB: HPrimVsEnemyContactCallback)
static bool HPrimVsEnemyContactCallback(Contact* contact, int arg)
{
    (void)arg;
    if (contact == nullptr || contact->geometry1 == nullptr || contact->geometry2 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    const GeometryClientData* gcd2 = static_cast<const GeometryClientData*>(contact->geometry2->GetClientData());
    if (gcd1 != nullptr && gcd2 != nullptr && gcd1->prim != nullptr) {
        const GameplayGameData* gp = GetHPrimGameplayData(gcd1->prim);
        if (gp != nullptr && gp->damage > 0) {
            if (Instance* enemyInst = INSTANCE_GetFromBaseInstance(gcd2->instance)) {
                INSTANCE_Post(enemyInst, 0x1000017, static_cast<int>(gp->damage));
            }
        }
    }
    return true;
}

// 0x00552d50 (PDB: RagdollContactCallback)
static bool RagdollContactCallback(Contact* contact, int arg)
{
    return AudioContactCallback(contact, arg);
}

// 0x00552d60 (PDB: MULTIBODY_LimitCallback)
static void MULTIBODY_LimitCallback(const LimitReport& report)
{
    (void)report;
}

// 0x00552d70 (PDB: MULTIBODY_JointDestructionCallback)
static void MULTIBODY_JointDestructionCallback(const Joint* joint)
{
    if (joint != nullptr) {
        gPhysicsSoundSystem.RemoveJoint(joint);
    }
}

// 0x00553630 (PDB: SetNoPtCollideInFamily)
static void SetNoPtCollideInFamily(BaseInstance* root)
{
    SetNoPtCollideFlag(root, true);
}

// 0x00553670 (PDB: ResetNoPtCollideInFamily)
static void ResetNoPtCollideInFamily(BaseInstance* root)
{
    SetNoPtCollideFlag(root, false);
}

// 0x00553ae0 (PDB: HPrimVsGroundContactCallback)
static bool HPrimVsGroundContactCallback(Contact* contact, int arg)
{
    AudioContactCallback(contact, arg);
    if (contact == nullptr || contact->geometry1 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    if (gcd != nullptr) {
        const int hp = GetHprimHitpoints(gcd);
        if (hp > 0) {
            Contact2Damage(contact, hp, false);
        }
    }
    return true;
}

// 0x00553c60 (PDB: DefaultVsDefaultContactCallback)
static bool DefaultVsDefaultContactCallback(Contact* contact, int arg)
{
    AudioContactCallback(contact, arg);
    if (contact == nullptr || contact->geometry1 == nullptr) {
        return true;
    }
    const GeometryClientData* gcd = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    if (gcd != nullptr) {
        const int hp = GetHprimHitpoints(gcd);
        if (hp > 0) {
            Contact2Damage(contact, hp, false);
        }
    }
    return true;
}

// 0x00554130 (PDB: RBGearVsDefaultContactCallback)
static bool RBGearVsDefaultContactCallback(Contact* contact, int arg)
{
    return RBGearContactCallback(contact, arg);
}

} // namespace

// 0x00553870 (PDB: 0x00555a90 / ?RemoveGeom@AnimatedGeoms@@QAEXH@Z)
void AnimatedGeoms::RemoveGeom(int index)
{
    if (index < 0 || index >= numGeoms) {
        return;
    }
    for (int i = index; i < numGeoms - 1; ++i) {
        geom[i] = geom[i + 1];
        segment[i] = segment[i + 1];
    }
    --numGeoms;
}

void AnimatedGeoms::AddGeom(Geometry* g, short seg)
{
    if (numGeoms >= 32 || g == nullptr) {
        return;
    }
    geom[numGeoms] = g;
    segment[numGeoms] = static_cast<int8_t>(seg);
    ++numGeoms;
}

// 0x005561e0 (PDB: 0x005582d0 / ?UpdateGeomTransforms@AnimatedGeoms@@QAEXPAVBaseInstance@@@Z)
void AnimatedGeoms::UpdateGeomTransforms(BaseInstance* instance)
{
    if (instance == nullptr || (instance->iflags2 & 0x00010000u) != 0) {
        return;
    }

    for (int i = 0; i < numGeoms; ++i) {
        Geometry* g = geom[i];
        if (g == nullptr) {
            continue;
        }
        const int segIdx = static_cast<int>(segment[i]);
        const cdc::Matrix* curMatrices = instance->matrix;
        const cdc::Matrix* oldMatrices = instance->oldMatrix ? instance->oldMatrix : curMatrices;
        if (curMatrices == nullptr) {
            continue;
        }

        const int geomType = g->GetType();
        const GeometryClientData* gcd = static_cast<const GeometryClientData*>(g->GetClientData());
        if (gcd == nullptr || gcd->prim == nullptr) {
            continue;
        }

        if (geomType == Geometry::Sphere) {
            const HSphere* hs = gcd->prim->data.hsphere;
            if (hs == nullptr) {
                continue;
            }
            const cdc::Vector3 localPos = cdc::Vector3::Make(
                static_cast<float>(hs->pos[0]),
                static_cast<float>(hs->pos[1]),
                static_cast<float>(hs->pos[2]));
            const cdc::Vector worldOld = cdc::Mul3x4(oldMatrices[segIdx], localPos);
            const cdc::Vector worldCur = cdc::Mul3x4(curMatrices[segIdx], localPos);
            g->SetRelativePosition(AsVec3(worldOld));
            g->MoveTo(AsVec3(worldCur));
        } else if (geomType == Geometry::Box) {
            const HBox* hb = gcd->prim->data.hbox;
            if (hb == nullptr) {
                continue;
            }
            const cdc::Vector worldOld = cdc::Mul3x4(oldMatrices[segIdx], hb->pos);
            const cdc::Vector worldCur = cdc::Mul3x4(curMatrices[segIdx], hb->pos);
            g->SetRelativePosition(AsVec3(worldOld));

            cdc::Quat segQuat;
            segQuat.Build(curMatrices[segIdx]);
            const cdc::Quat worldQuat = cdc::QuatMul(segQuat, hb->quat);
            g->SetRelativeQuaternion(worldQuat);
            g->MoveTo(AsVec3(worldCur));
            (void)AsVec3(worldCur);
        } else if (geomType == Geometry::Capsule) {
            const HCapsule* hc = gcd->prim->data.hcapsule;
            if (hc == nullptr) {
                continue;
            }
            const cdc::Vector worldOld = cdc::Mul3x4(oldMatrices[segIdx], hc->pos);
            const cdc::Vector worldCur = cdc::Mul3x4(curMatrices[segIdx], hc->pos);
            g->SetRelativePosition(AsVec3(worldOld));

            cdc::Quat segQuat;
            segQuat.Build(curMatrices[segIdx]);
            const cdc::Quat worldQuat = cdc::QuatMul(segQuat, hc->quat);
            g->SetRelativeQuaternion(worldQuat);
            g->MoveTo(AsVec3(worldCur));
        }
    }
}

// 0x00552090 (PDB: 0x00554090)
float MULTIBODY_ComputeApproxImpulse(const Contact* contact)
{
    if (contact == nullptr) {
        return 0.0f;
    }
    const float vn = cdc::Dot3(contact->velocity, contact->cp.normal);
    if (vn >= 0.0f) {
        return 0.0f;
    }

    float invMassSum = 0.0f;
    if (contact->body1 != nullptr) {
        invMassSum += contact->body1->GetInvMass();
    }
    if (contact->body2 != nullptr) {
        invMassSum += contact->body2->GetInvMass();
    }
    if (invMassSum <= 1.0e-6f) {
        return 0.0f;
    }
    return (-vn * (1.0f + contact->restitution)) / invMassSum;
}

// 0x005526c0 (PDB: 0x005546c0)
// SecuROM-obfuscated stub: returns hitpoints byte from HPrim gameplay data
unsigned char GetHprimHitpoints(const GeometryClientData* gcd)
{
    if (gcd == nullptr || gcd->prim == nullptr) {
        return 0;
    }
    const GameplayGameData* gp = GetHPrimGameplayData(gcd->prim);
    return gp != nullptr ? gp->damage : 0;
}

// 0x00552700 (PDB: 0x00554700)
void Contact2Damage(Contact* contact, int hitpoints, bool arg2)
{
    (void)arg2;
    if (contact == nullptr || hitpoints <= 0 || contact->geometry1 == nullptr) {
        return;
    }
    const GeometryClientData* gcd1 = static_cast<const GeometryClientData*>(contact->geometry1->GetClientData());
    if (gcd1 == nullptr || gcd1->instance == nullptr) {
        return;
    }
    RigidBodyProp* prop = GetInstanceRigidBodyProp(gcd1->instance);
    if (prop == nullptr || prop->damageFactor <= 0.0f) {
        return;
    }
    const float impulse = MULTIBODY_ComputeApproxImpulse(contact);
    const float dmg = impulse * prop->damageFactor;
    if (dmg > static_cast<float>(hitpoints)) {
        if (Instance* inst = INSTANCE_GetFromBaseInstance(gcd1->instance)) {
            INSTANCE_Post(inst, 0x1000017, static_cast<int>(dmg));
        }
    }
}

// 0x00552e70 (PDB: 0x00554e70)
void MULTIBODY_PrintWarning(const char* fmt, ...)
{
    if (fmt == nullptr) {
        return;
    }
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(warning, sizeof(warning), fmt, args);
    va_end(args);
    warningLife = 120;
}

// 0x00552ea0 (PDB: 0x00554ea0)
// SecuROM-obfuscated stub: ticks down diagnostic warning timer
void UpdateWarning(void)
{
    if (warningLife > 0) {
        --warningLife;
        if (warningLife == 0) {
            warning[0] = '\0';
        }
    }
}

// 0x00552f00 (PDB: 0x00554f00)
void MULTIBODY_Destroy(void)
{
    if (gMultibodySystem != nullptr) {
        MultibodySystem::Destroy(gMultibodySystem);
        gMultibodySystem = nullptr;
    }
}

// 0x00552f30 (PDB: 0x00554f30)
void MULTIBODY_Throw(Body* body, float speed)
{
    if (body == nullptr || s_playerInstance == nullptr) {
        return;
    }
    const cdc::Vector3 pos = body->GetPosition();
    const cdc::Vector3 playerPos = s_playerInstance->position;
    cdc::Vector3 dir = cdc::Vector3::Make(pos.x - playerPos.x, pos.y - playerPos.y, 0.0f);
    if (!dir.IsZero3()) {
        dir.Normalize3();
    } else {
        dir = cdc::Vector3::Make(0.0f, 1.0f, 0.0f);
    }
    cdc::Vector3 vel;
    vel.x = dir.x * speed;
    vel.y = dir.y * speed;
    vel.z = speed * 0.25f;
    vel.w = 0.0f;
    body->WakeUp();
    body->SetLinearVelocity(vel);
}

// 0x00553150 (PDB: 0x00555150)
bool ExplosionVsMeshCallback(Mesh* mesh, void* clientData)
{
    (void)mesh;
    (void)clientData;
    return true;
}

// 0x00553170 (PDB: 0x00555170)
// SecuROM-obfuscated stub: dispatches explosion/external force to matching target
void MULTIBODY_ApplyExternalForces(
    unsigned int flags,
    BaseInstance* instance,
    Instance* targetInstance,
    const cdc::Vector3* v1,
    const cdc::Vector3* v2,
    const cdc::Vector3* v3,
    const cdc::Vector3* v4)
{
    (void)v3;
    (void)v4;
    if (instance == nullptr || instance->body == nullptr || v1 == nullptr || v2 == nullptr) {
        return;
    }
    (void)flags;
    (void)targetInstance;
    instance->body->WakeUp();
    instance->body->AddImpulseForce(*v2, *v1);
}

// 0x005531d0 (PDB: 0x005551d0)
// SecuROM-obfuscated stub: initializes body & attached geometries from RigidBodyProp
void MULTIBODY_InitBodyProperties(Body* body, const RigidBodyProp* prop)
{
    if (body == nullptr || prop == nullptr) {
        return;
    }
    body->SetLinearDamping(prop->linearDrag);
    body->SetAngularDamping(prop->angularDrag);
    body->SetContactRank(prop->contactRank);

    if ((prop->flags & RigidBodyProp::autoSleepFlag) != 0) {
        SleepProperties sp;
        sp.linearThreshold = prop->sleepLinearThreshold;
        sp.angularThreshold = prop->sleepAngularThreshold;
        body->SetSleepProperties(sp);
    }

    for (Geometry* g = body->GetFirstGeometry(); g != nullptr; g = body->GetNextGeometry(g)) {
        g->SetFriction(prop->friction);
        g->SetRestitution(prop->restitution);
    }

    if ((prop->flags & RigidBodyProp::startSleepingFlag) != 0) {
        body->PutToSleep();
    } else {
        body->WakeUp();
    }
}

// 0x00555240 (PDB)
void MULTIBODY_SyncBodyProperties(Body* body, const RigidBodyProp* prop)
{
    MULTIBODY_InitBodyProperties(body, prop);
}

// 0x00553240 (PDB: 0x00555330)
Geometry* MULTIBODY_CreateGeometryFromHPrim(
    HPrim* prim,
    const cdc::Vector3* comOffset,
    const RigidBodyProp* prop,
    BaseInstance* instance)
{
    if (gMultibodySystem == nullptr || prim == nullptr) {
        return nullptr;
    }

    const cdc::Vector3 offset = comOffset != nullptr ? *comOffset : cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    Geometry* g = nullptr;

    if (prim->type == 0 && prim->data.hsphere != nullptr) {
        const HSphere* hs = prim->data.hsphere;
        g = gMultibodySystem->CreateGeometry();
        if (g == nullptr) {
            return nullptr;
        }
        g->SetSphere(static_cast<float>(hs->radius));
        const cdc::Vector3 relPos = cdc::Vector3::Make(
            static_cast<float>(hs->pos[0]) - offset.x,
            static_cast<float>(hs->pos[1]) - offset.y,
            static_cast<float>(hs->pos[2]) - offset.z);
        g->SetRelativePosition(relPos);
    } else if (prim->type == 1 && prim->data.hbox != nullptr) {
        const HBox* hb = prim->data.hbox;
        g = gMultibodySystem->CreateGeometry();
        if (g == nullptr) {
            return nullptr;
        }
        g->SetBox(hb->width);
        const cdc::Vector3 relPos = cdc::Vector3::Make(
            hb->pos.x - offset.x,
            hb->pos.y - offset.y,
            hb->pos.z - offset.z);
        g->SetRelativePosition(relPos);
        g->SetRelativeQuaternion(hb->quat);
    } else if (prim->type == 2 && prim->data.hcapsule != nullptr) {
        const HCapsule* hc = prim->data.hcapsule;
        g = gMultibodySystem->CreateGeometry();
        if (g == nullptr) {
            return nullptr;
        }
        g->SetCapsule(static_cast<float>(hc->radius), static_cast<float>(hc->length));
        const cdc::Vector3 relPos = cdc::Vector3::Make(
            hc->pos.x - offset.x,
            hc->pos.y - offset.y,
            hc->pos.z - offset.z);
        g->SetRelativePosition(relPos);
        g->SetRelativeQuaternion(hc->quat);
    }

    if (g == nullptr) {
        return nullptr;
    }

    GeometryClientData* gcd = new GeometryClientData();
    gcd->instance = instance;
    gcd->prim = prim;
    gcd->bone = nullptr;
    gcd->proxy = nullptr;
    g->SetClientData(gcd);

    if (prop != nullptr) {
        g->SetFriction(prop->friction);
        g->SetRestitution(prop->restitution);
    }

    const short category = (prim->withFlags != 0) ? 1 : 0;
    g->SetCategory(category);
    return g;
}

// 0x00553440 (PDB: 0x00555530)
// SecuROM-obfuscated stub: attaches all HPrims in hmodel to body
void MULTIBODY_AddGeometriesToBody(
    Body* body,
    const HModel* hmodel,
    const cdc::Vector3* comOffset,
    const RigidBodyProp* prop,
    BaseInstance* instance)
{
    MULTIBODY_AddGeometriesToBody(body, hmodel, -1, comOffset, prop, instance);
}

// 0x00553490 (PDB: 0x00555580)
void MULTIBODY_AddGeometriesToBody(
    Body* body,
    const HModel* hmodel,
    int segment,
    const cdc::Vector3* comOffset,
    const RigidBodyProp* prop,
    BaseInstance* instance)
{
    if (body == nullptr || hmodel == nullptr || hmodel->hPrimList == nullptr) {
        return;
    }
    for (int i = 0; i < hmodel->numHPrims; ++i) {
        HPrim* prim = &hmodel->hPrimList[i];
        if (segment >= 0 && static_cast<int>(prim->segment) != segment) {
            continue;
        }
        if (Geometry* g = MULTIBODY_CreateGeometryFromHPrim(prim, comOffset, prop, instance)) {
            body->AttachGeometry(g);
        }
    }
}

// 0x005534f0 (PDB: 0x005555e0)
void MULTIBODY_RemoveBodyFromRigidBodySystem(Body* body)
{
    if (body == nullptr || gMultibodySystem == nullptr) {
        return;
    }
    Geometry* g = body->GetFirstGeometry();
    while (g != nullptr) {
        Geometry* next = body->GetNextGeometry(g);
        GeometryClientData* gcd = static_cast<GeometryClientData*>(g->GetClientData());
        if (gcd != nullptr) {
            delete gcd;
            g->SetClientData(nullptr);
        }
        gMultibodySystem->DestroyGeometry(g);
        g = next;
    }
    gMultibodySystem->DestroyBody(body);
}

// 0x00553550 (PDB: 0x00555640)
void MULTIBODY_RemoveInstanceFromRigidBodySystem(BaseInstance* instance)
{
    if (instance == nullptr) {
        return;
    }
    if (instance->body != nullptr) {
        MULTIBODY_RemoveBodyFromRigidBodySystem(instance->body);
        instance->body = nullptr;
    }
    if (instance->animatedGeoms != nullptr && gMultibodySystem != nullptr) {
        AnimatedGeoms* ag = instance->animatedGeoms;
        for (int i = 0; i < ag->numGeoms; ++i) {
            Geometry* g = ag->geom[i];
            if (g != nullptr) {
                GeometryClientData* gcd = static_cast<GeometryClientData*>(g->GetClientData());
                if (gcd != nullptr) {
                    delete gcd;
                    g->SetClientData(nullptr);
                }
                gMultibodySystem->DestroyGeometry(g);
            }
        }
        delete ag;
        instance->animatedGeoms = nullptr;
    }
}

// 0x005536b0 (PDB: 0x005557a0)
bool LineProbeCulling(Geometry* geom, void* clientData)
{
    if (geom == nullptr || clientData == nullptr) {
        return false;
    }
    const LineProbeContext* ctx = static_cast<const LineProbeContext*>(clientData);
    const GeometryClientData* gcd = static_cast<const GeometryClientData*>(geom->GetClientData());
    if (gcd != nullptr && gcd->instance != nullptr) {
        if ((gcd->instance->iflags2 & kFlagNoPtCollide) != 0) {
            return false;
        }
        if ((ctx->flags & 0x00000080u) != 0 && gcd->instance == s_playerInstance) {
            return false;
        }
    }
    return (geom->GetFlags() & Geometry::COLLIDE_PROBES) != 0;
}

// 0x00553910 (PDB: 0x00555a00)
bool LineProbeVsMeshCallback(Mesh* mesh, void* clientData)
{
    (void)mesh;
    (void)clientData;
    return true;
}

// 0x005539f0 (PDB: 0x00555ae0)
void MULTIBODY_UpdateInstanceMatrices(BaseInstance* instance, const cdc::Matrix* mat)
{
    if (instance == nullptr || mat == nullptr || instance->matrix == nullptr) {
        return;
    }
    const int rootIdx = static_cast<int>(instance->rootMatrix);
    instance->matrix[rootIdx] = *mat;
}

// 0x00553d90 (PDB: 0x00555e80)
float MULTIBODY_ComputeImpulse(const Contact* contact)
{
    if (contact == nullptr) {
        return 0.0f;
    }
    const float vn = cdc::Dot3(contact->velocity, contact->cp.normal);
    if (vn >= 0.0f) {
        return 0.0f;
    }

    float denom = 0.0f;
    if (contact->body1 != nullptr) {
        const Body* b1 = contact->body1;
        const cdc::Vector3 r1 = cdc::Vector3::Make(
            contact->cp.position.x - b1->GetPosition().x,
            contact->cp.position.y - b1->GetPosition().y,
            contact->cp.position.z - b1->GetPosition().z);
        cdc::Vector3 r1xN;
        cdc::Cross3(&r1xN, r1, contact->cp.normal);
        const cdc::Vector invIr1xN = cdc::Mul3x3(b1->GetInvI(), r1xN);
        cdc::Vector3 ang1;
        cdc::Cross3(&ang1, AsVec3(invIr1xN), r1);
        denom += b1->GetInvMass() + cdc::Dot3(ang1, contact->cp.normal);
    }

    if (contact->body2 != nullptr) {
        const Body* b2 = contact->body2;
        const cdc::Vector3 r2 = cdc::Vector3::Make(
            contact->cp.position.x - b2->GetPosition().x,
            contact->cp.position.y - b2->GetPosition().y,
            contact->cp.position.z - b2->GetPosition().z);
        cdc::Vector3 r2xN;
        cdc::Cross3(&r2xN, r2, contact->cp.normal);
        const cdc::Vector invIr2xN = cdc::Mul3x3(b2->GetInvI(), r2xN);
        cdc::Vector3 ang2;
        cdc::Cross3(&ang2, AsVec3(invIr2xN), r2);
        denom += b2->GetInvMass() + cdc::Dot3(ang2, contact->cp.normal);
    }

    if (denom <= 1.0e-6f) {
        return 0.0f;
    }
    return (-vn * (1.0f + contact->restitution)) / denom;
}

// 0x00554140 (PDB: 0x00556230)
void MULTIBODY_Init(void)
{
    if (gMultibodySystem != nullptr) {
        return;
    }

    MultibodySize size = {};
    size.numBodies = 128;
    size.numGeometries = 384;
    size.numJoints = 128;
    size.numContactPoints = 512;
    size.numPairsPerGeometry = 16;
    size.numMeshCollections = 32;
    size.numMeshesPerCollection = 64;

    gMultibodySystem = MultibodySystem::Create(size);
    if (gMultibodySystem == nullptr) {
        return;
    }

    gMultibodySystem->SetGravity(cdc::Vector3::Make(0.0f, 0.0f, -980.0f));
    gMultibodySystem->SetStepIterations(10);
    gMultibodySystem->SetContactSoftness(0.001f);
    gMultibodySystem->SetBaumgarte(0.2f);
    gMultibodySystem->SetCollisionThreshold(0.5f);
    gMultibodySystem->SetBoundaryThickness(0.5f);
    gMultibodySystem->SetContactTolerance(0.5f);
    gMultibodySystem->SetSleepDelay(0.5f);
    gMultibodySystem->SetLimitCallback(MULTIBODY_LimitCallback);
    gMultibodySystem->SetJointDestructionCallback(MULTIBODY_JointDestructionCallback);

    for (int i = 0; i < 8; ++i) {
        gMultibodySystem->SetNearCallback(i, i, AlwaysReturnFalseNearCallback);
    }
    gMultibodySystem->SetNearCallback(0, 0, DefaultVsGroundNearCallback);
    gMultibodySystem->SetNearCallback(1, 0, HPrimVsGroundNearCallback);
    gMultibodySystem->SetNearCallback(2, 0, PlayerVsGroundNearCallback);
    gMultibodySystem->SetNearCallback(3, 0, EnemyVsGroundNearCallback);
    gMultibodySystem->SetNearCallback(1, 1, HPrimVsHPrimNearCallback);
    gMultibodySystem->SetNearCallback(1, 4, HPrimVsBodyNearCallback);
    gMultibodySystem->SetNearCallback(2, 4, PlayerVsBodyNearCallback);
    gMultibodySystem->SetNearCallback(5, 1, RagdollVsHPrimNearCallback);
    gMultibodySystem->SetNearCallback(5, 5, RagdollVsRagdollNearCallback);
    gMultibodySystem->SetNearCallback(1, 2, HPrimVsPlayerNearCallback);
    gMultibodySystem->SetNearCallback(1, 3, HPrimVsEnemyNearCallback);

    gMultibodySystem->SetContactCallback(0, 0, DefaultVsGroundContactCallback);
    gMultibodySystem->SetContactCallback(1, 0, HPrimVsGroundContactCallback);
    gMultibodySystem->SetContactCallback(2, 0, PlayerVsGroundContactCallback);
    gMultibodySystem->SetContactCallback(3, 0, EnemyVsGroundContactCallback);
    gMultibodySystem->SetContactCallback(4, 4, DefaultVsDefaultContactCallback);
    gMultibodySystem->SetContactCallback(1, 4, HPrimVsBodyContactCallback);
    gMultibodySystem->SetContactCallback(1, 1, HPrimVsHPrimContactCallback);
    gMultibodySystem->SetContactCallback(2, 4, PlayerVsRigidBodyContactCallback);
    gMultibodySystem->SetContactCallback(3, 4, EnemyVsRigidBodyContactCallback);
    gMultibodySystem->SetContactCallback(3, 2, EnemyVsPlayerContactCallback);
    gMultibodySystem->SetContactCallback(6, 0, RBGearVsGroundContactCallback);
    gMultibodySystem->SetContactCallback(6, 1, RBGearVsHPrimContactCallback);
    gMultibodySystem->SetContactCallback(6, 4, RBGearVsDefaultContactCallback);
    gMultibodySystem->SetContactCallback(1, 2, HPrimVsPlayerContactCallback);
    gMultibodySystem->SetContactCallback(1, 3, HPrimVsEnemyContactCallback);
    gMultibodySystem->SetContactCallback(5, 0, RagdollContactCallback);
    gMultibodySystem->SetContactCallback(5, 4, AudioContactCallback);
}

// 0x005546e0 (PDB: 0x005567d0)
void MULTIBODY_Step(float dt)
{
    if (gMultibodySystem == nullptr || dt <= 0.0f) {
        return;
    }

    UpdateWarning();

    gMultibodySystem->SetDrawContactPoints((g_gameTracker.debugFlags3 & 0x00000100u) != 0);
    gMultibodySystem->SetDrawLineProbes((g_gameTracker.debugFlags4 & 0x00800000u) != 0, gLineProbeColor);

    if (doubleStep) {
        const float halfDt = dt * 0.5f;
        gMultibodySystem->Step(halfDt, true);
        gMultibodySystem->Step(halfDt, true);
    } else {
        gMultibodySystem->Step(dt, true);
    }

    timer += dt;
    gPhysicsSoundSystem.Update(dt);

    MULTIBODY_UpdateInstancesFromBodies();
    MULTIBODY_UpdateMiniInstancesFromBodies();
}

// 0x00554860 (PDB: 0x00556950)
void MULTIBODY_ExplosionToGeom(
    Instance* attacker,
    Geometry* geom,
    const cdc::Vector3* origin,
    float radius,
    float strength,
    float damage,
    unsigned int flags,
    unsigned int collideMask)
{
    (void)collideMask;
    if (geom == nullptr || origin == nullptr || radius <= 0.0f) {
        return;
    }

    Body* body = geom->GetBody();
    if (body == nullptr) {
        return;
    }

    const cdc::Vector3 geomPos = geom->GetPosition();
    cdc::Vector3 delta = cdc::Vector3::Make(
        geomPos.x - origin->x,
        geomPos.y - origin->y,
        geomPos.z - origin->z);
    const float dist = delta.Len3();
    if (dist > radius) {
        return;
    }

    float falloff = 1.0f - (dist / radius);
    if (falloff < 0.0f) {
        falloff = 0.0f;
    }

    if (!delta.IsZero3()) {
        delta.Normalize3();
    } else {
        delta = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
    }

    float factor = 1.0f;
    const GeometryClientData* gcd = static_cast<const GeometryClientData*>(geom->GetClientData());
    if (gcd != nullptr && gcd->prim != nullptr) {
        if (const PhysCollideGameData* pcd = GetHPrimPhysCollideData(gcd->prim)) {
            if (pcd->explosionFactor != 0) {
                factor = static_cast<float>(pcd->explosionFactor) * 0.01f;
            }
        }
    }

    const float mag = strength * falloff * factor;
    cdc::Vector3 impulse = cdc::Vector3::Make(delta.x * mag, delta.y * mag, delta.z * mag);
    body->WakeUp();
    body->AddImpulseForce(impulse, geomPos);

    if (damage > 0.0f && gcd != nullptr && gcd->instance != nullptr) {
        MULTIBODY_ApplyExternalForces(flags, gcd->instance, attacker, &geomPos, &impulse, origin, &delta);
    }
}

// 0x00554bd0 (PDB: 0x00556cc0)
void MULTIBODY_ExplosionToTarget(
    Instance* attacker,
    BaseInstance* target,
    const cdc::Vector3* origin,
    float radius,
    float strength,
    float damage,
    unsigned int flags,
    unsigned int collideMask)
{
    if (target == nullptr || target->body == nullptr || origin == nullptr) {
        return;
    }
    for (Geometry* g = target->body->GetFirstGeometry(); g != nullptr; g = target->body->GetNextGeometry(g)) {
        MULTIBODY_ExplosionToGeom(attacker, g, origin, radius, strength, damage, flags, collideMask);
    }
}

// 0x00554ce0 (PDB: 0x00556dd0)
void MULTIBODY_Explosion(
    Instance* attacker,
    const cdc::Vector3* origin,
    float radius,
    float strength,
    float damage,
    unsigned int flags,
    unsigned int collideMask)
{
    if (gMultibodySystem == nullptr || origin == nullptr || radius <= 0.0f) {
        return;
    }
    const cdc::Vector3 lo = cdc::Vector3::Make(origin->x - radius, origin->y - radius, origin->z - radius);
    const cdc::Vector3 hi = cdc::Vector3::Make(origin->x + radius, origin->y + radius, origin->z + radius);
    Geometry* geoms[64] = {};
    const int count = gMultibodySystem->QueryBox(lo, hi, geoms, 64);
    for (int i = 0; i < count; ++i) {
        MULTIBODY_ExplosionToGeom(attacker, geoms[i], origin, radius, strength, damage, flags, collideMask);
    }
}

// 0x00554dd0 (PDB: 0x00556ec0)
void MULTIBODY_CalcMassPropertiesFromHPrim(const HPrim* prim, MassProperties* mp)
{
    if (prim == nullptr || mp == nullptr) {
        return;
    }
    mp->SetZero();

    float mass = 10.0f;
    if (const PhysCollideGameData* pcd = GetHPrimPhysCollideData(prim)) {
        if (pcd->mass > 0) {
            mass = static_cast<float>(pcd->mass);
        }
    }

    if (prim->type == 0 && prim->data.hsphere != nullptr) {
        const HSphere* hs = prim->data.hsphere;
        mp->SetSphere(mass, static_cast<float>(hs->radius));
        mp->Translate(cdc::Vector3::Make(
            static_cast<float>(hs->pos[0]),
            static_cast<float>(hs->pos[1]),
            static_cast<float>(hs->pos[2])));
    } else if (prim->type == 1 && prim->data.hbox != nullptr) {
        const HBox* hb = prim->data.hbox;
        mp->SetBox(mass, hb->width);
        cdc::Matrix rotMat;
        rotMat.Build(hb->quat);
        mp->Rotate(rotMat);
        mp->Translate(hb->pos);
    } else if (prim->type == 2 && prim->data.hcapsule != nullptr) {
        const HCapsule* hc = prim->data.hcapsule;
        mp->SetCapsule(mass, static_cast<float>(hc->radius), static_cast<float>(hc->length));
        cdc::Matrix rotMat;
        rotMat.Build(hc->quat);
        mp->Rotate(rotMat);
        mp->Translate(hc->pos);
    }
}

// 0x00554fc0 (PDB: 0x005570b0)
// SecuROM-obfuscated stub: sums MassProperties across all HPrims in hmodel
void MULTIBODY_CalcMassPropertiesFromHModel(const HModel* hmodel, MassProperties* mp)
{
    MULTIBODY_CalcMassPropertiesFromHModel(hmodel, -1, mp);
}

// 0x00555000 (PDB: 0x005570f0)
// SecuROM-obfuscated stub: sums MassProperties for matching segment in hmodel
void MULTIBODY_CalcMassPropertiesFromHModel(const HModel* hmodel, int segment, MassProperties* mp)
{
    if (mp == nullptr) {
        return;
    }
    mp->SetZero();
    if (hmodel == nullptr || hmodel->hPrimList == nullptr) {
        return;
    }
    for (int i = 0; i < hmodel->numHPrims; ++i) {
        const HPrim* prim = &hmodel->hPrimList[i];
        if (segment >= 0 && static_cast<int>(prim->segment) != segment) {
            continue;
        }
        MassProperties part;
        MULTIBODY_CalcMassPropertiesFromHPrim(prim, &part);
        mp->Add(part);
    }
}

// 0x00555050 (PDB: 0x00557140)
void MULTIBODY_RemoveHPrimFromRigidBodySystem(BaseInstance* instance, HPrim* prim)
{
    if (instance == nullptr || prim == nullptr || gMultibodySystem == nullptr) {
        return;
    }
    if (instance->body != nullptr) {
        Geometry* g = instance->body->GetFirstGeometry();
        while (g != nullptr) {
            Geometry* next = instance->body->GetNextGeometry(g);
            GeometryClientData* gcd = static_cast<GeometryClientData*>(g->GetClientData());
            if (gcd != nullptr && gcd->prim == prim) {
                delete gcd;
                g->SetClientData(nullptr);
                gMultibodySystem->DestroyGeometry(g);
            }
            g = next;
        }
    }
    if (instance->animatedGeoms != nullptr) {
        AnimatedGeoms* ag = instance->animatedGeoms;
        for (int i = ag->numGeoms - 1; i >= 0; --i) {
            Geometry* g = ag->geom[i];
            if (g != nullptr) {
                GeometryClientData* gcd = static_cast<GeometryClientData*>(g->GetClientData());
                if (gcd != nullptr && gcd->prim == prim) {
                    delete gcd;
                    g->SetClientData(nullptr);
                    gMultibodySystem->DestroyGeometry(g);
                    ag->RemoveGeom(i);
                }
            }
        }
    }
}

// 0x00555130 (PDB: 0x00557220)
void MULTIBODY_InitBodyPosition(Body* body, const MassProperties* mp, const BaseInstance* instance)
{
    if (body == nullptr || mp == nullptr || instance == nullptr) {
        return;
    }
    cdc::Matrix mat;
    mat.Build_XYZOrder(instance->rotation);
    mat.SetTrans(instance->position);

    const cdc::Vector worldCom = cdc::Mul3x4(mat, mp->center);
    body->SetPosition(AsVec3(worldCom));

    cdc::Quat q;
    q.Build(mat);
    body->SetQuaternion(q);
}

// 0x005551d0 (PDB: 0x005572c0)
void MULTIBODY_InitBodyPosition(Body* body, const MassProperties* mp, const BaseInstance* instance, int segment)
{
    if (body == nullptr || mp == nullptr || instance == nullptr || instance->matrix == nullptr) {
        return;
    }
    const cdc::Matrix& segMat = instance->matrix[segment];
    const cdc::Vector worldCom = cdc::Mul3x4(segMat, mp->center);
    body->SetPosition(AsVec3(worldCom));

    cdc::Quat q;
    q.Build(segMat);
    body->SetQuaternion(q);
}

// 0x00555260 (PDB: 0x00557350)
void MULTIBODY_CreateAnimatedGeomsFromModel(BaseInstance* instance, int modelIndex, const RigidBodyProp* prop)
{
    if (instance == nullptr || instance->hModelList == nullptr || gMultibodySystem == nullptr) {
        return;
    }
    const HModel& hmodel = instance->hModelList[modelIndex];
    if (hmodel.hPrimList == nullptr || hmodel.numHPrims <= 0) {
        return;
    }
    if (instance->animatedGeoms == nullptr) {
        instance->animatedGeoms = new AnimatedGeoms();
        std::memset(instance->animatedGeoms, 0, sizeof(AnimatedGeoms));
    }

    const cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < hmodel.numHPrims; ++i) {
        HPrim* prim = &hmodel.hPrimList[i];
        if (Geometry* g = MULTIBODY_CreateGeometryFromHPrim(prim, &zero, prop, instance)) {
            instance->animatedGeoms->AddGeom(g, static_cast<short>(prim->segment));
        }
    }
    if (instance->matrix != nullptr) {
        instance->animatedGeoms->UpdateGeomTransforms(instance);
    }
}

// 0x005556a0 (PDB: 0x00557790)
bool MULTIBODY_CreateBodyFromModel(
    BaseInstance* instance,
    int modelIndex,
    const RigidBodyProp* prop,
    cdc::Matrix* initialMat)
{
    if (instance == nullptr || instance->object == nullptr || instance->hModelList == nullptr ||
        gMultibodySystem == nullptr) {
        return false;
    }

    if (instance->body != nullptr) {
        MULTIBODY_RemoveBodyFromRigidBodySystem(instance->body);
        instance->body = nullptr;
    }

    Body* body = gMultibodySystem->CreateBody();
    if (body == nullptr) {
        instance->body = nullptr;
        return false;
    }
    body->SetClientData(instance);

    char bodyName[128] = {};
    const char* objName = instance->object->name ? instance->object->name : "unknown";
    if (std::strlen(objName) < sizeof(bodyName)) {
        std::snprintf(bodyName, sizeof(bodyName), "%s_%d", objName, static_cast<int>(instance->currentBaseModel));
    } else {
        std::snprintf(bodyName, sizeof(bodyName), "unnamed");
    }
    body->SetName(bodyName);

    const HModel* hmodel = &instance->hModelList[modelIndex];
    MassProperties mp;
    MULTIBODY_CalcMassPropertiesFromHModel(hmodel, &mp);
    if (!mp.CheckValidity()) {
        mp.mass = kFallbackInvalidMass;
        cdc::Matrix fallbackI;
        fallbackI.Identity();
        fallbackI *= kFallbackInvalidInertia;
        mp.I = fallbackI;
        mp.center = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    if (initialMat != nullptr) {
        mp.Rotate(*initialMat);
    }

    MULTIBODY_InitBodyPosition(body, &mp, instance);
    const cdc::Vector3 negCenter = mp.center * -1.0f;
    mp.Translate(negCenter);
    body->SetMassProperties(mp);

    if (prop != nullptr) {
        MULTIBODY_InitBodyProperties(body, prop);
        MULTIBODY_AddGeometriesToBody(body, hmodel, &negCenter, prop, instance);
    }

    instance->body = body;
    return true;
}

// 0x00555990 (PDB: 0x00557a80)
Body* MULTIBODY_CreateBodyFromBone(
    BaseInstance* instance,
    int modelIndex,
    int boneIndex,
    const RigidBodyProp* prop,
    cdc::Matrix* initialMat)
{
    if (instance == nullptr || instance->object == nullptr || instance->hModelList == nullptr ||
        gMultibodySystem == nullptr) {
        return nullptr;
    }

    Body* body = gMultibodySystem->CreateBody();
    if (body == nullptr) {
        instance->body = nullptr;
        return nullptr;
    }
    body->SetClientData(instance);

    char bodyName[128] = {};
    const char* objName = instance->object->name ? instance->object->name : "unknown";
    if (std::strlen(objName) < sizeof(bodyName)) {
        std::snprintf(bodyName, sizeof(bodyName), "%s_%d", objName, static_cast<int>(instance->currentBaseModel));
    } else {
        std::snprintf(bodyName, sizeof(bodyName), "unnamed");
    }
    body->SetName(bodyName);

    const HModel* hmodel = &instance->hModelList[modelIndex];
    MassProperties mp;
    MULTIBODY_CalcMassPropertiesFromHModel(hmodel, boneIndex, &mp);
    if (!mp.CheckValidity()) {
        mp.mass = kFallbackInvalidMass;
        cdc::Matrix fallbackI;
        fallbackI.Identity();
        fallbackI *= kFallbackInvalidInertia;
        mp.I = fallbackI;
        mp.center = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    if (initialMat != nullptr) {
        mp.Rotate(*initialMat);
    }

    MULTIBODY_InitBodyPosition(body, &mp, instance, boneIndex);
    const cdc::Vector3 negCenter = mp.center * -1.0f;
    mp.Translate(negCenter);
    body->SetMassProperties(mp);

    if (prop != nullptr) {
        MULTIBODY_InitBodyProperties(body, prop);
        MULTIBODY_AddGeometriesToBody(body, hmodel, boneIndex, &negCenter, prop, instance);
    }

    return body;
}

// 0x00555c10 (PDB: 0x00557d00)
void MULTIBODY_UpdateInstanceFromBody(BaseInstance* instance, const Body* body)
{
    if (instance == nullptr || body == nullptr || (instance->iflags & 0x00200000u) != 0) {
        return;
    }

    const cdc::Vector3 bodyPos = body->GetPosition();
    const cdc::Vector3 negPivot = cdc::Vector3::Make(
        -instance->centerOfMass.x,
        -instance->centerOfMass.y,
        -instance->centerOfMass.z);
    const cdc::Vector3 localPivotWorld = body->LocalToGlobalPoint(negPivot);
    const cdc::Vector3 negBodyPos = bodyPos * -1.0f;
    const cdc::Vector3 worldPos = cdc::Vector3::Make(
        localPivotWorld.x + negBodyPos.x + bodyPos.x,
        localPivotWorld.y + negBodyPos.y + bodyPos.y,
        localPivotWorld.z + negBodyPos.z + bodyPos.z);

    cdc::Matrix mat;
    mat.Build(body->GetQuaternion());
    mat.SetTrans(worldPos);
    instance->position = worldPos;

    _G2EulerAngles_Type g2Euler = {};
    G2EulerAngles_FromMatrixf(&g2Euler, &mat, 0x15);
    instance->rotation.x = g2Euler.x;
    instance->rotation.y = g2Euler.y;
    instance->rotation.z = g2Euler.z;
    instance->rotation.w = 0.0f;
}

// 0x00555d30 (PDB: 0x00557e20)
void MULTIBODY_UpdateBodyFromInstance(Body* body, const BaseInstance* instance)
{
    if (body == nullptr || instance == nullptr) {
        return;
    }

    cdc::Matrix mat;
    mat.Build_XYZOrder(instance->rotation);
    mat.SetTrans(instance->position);

    const cdc::Vector worldPos = cdc::Mul3x4(mat, instance->centerOfMass);
    body->SetPosition(AsVec3(worldPos));

    cdc::Quat q;
    q.Build(mat);
    body->SetQuaternion(q);
}

// 0x00555dd0 (PDB: 0x00557ec0)
bool MULTIBODY_LineProbe(
    unsigned int flags,
    const cdc::Vector3* start,
    const cdc::Vector3* end,
    LineProbeResult* result,
    BaseInstance* ignoreInstance)
{
    if (result == nullptr || start == nullptr || end == nullptr || gMultibodySystem == nullptr) {
        return false;
    }

    uint8_t meshMask = 0;
    if ((flags & 0x4000u) != 0) {
        meshMask = 0x02u;
    }
    if ((flags & 0x20000002u) != 0) {
        meshMask |= 0x01u;
    }

    if (ignoreInstance != nullptr) {
        SetNoPtCollideInFamily(ignoreInstance);
    }
    if (ignoreInstance == s_playerInstance && gPlayer != nullptr) {
        // Guard against sibling player attach objects if needed
        SetNoPtCollideInFamily(s_playerInstance);
    }

    LineProbeContext ctx = {};
    ctx.flags = flags;
    ctx.result.type = LineProbeResult::NoType;

    LineProbeReport report = {};
    if ((flags & 0x01u) != 0) {
        if ((flags & 0x20006006u) != 0) {
            if (gMultibodySystem->LineProbeMeshes(
                    &report,
                    *start,
                    *end,
                    LineProbeVsMeshCallback,
                    reinterpret_cast<void*>(static_cast<uintptr_t>(flags)),
                    meshMask)) {
                ctx.result.type = LineProbeResult::TerrainType;
                ctx.result.lineTerrainResult.face = report.face;
                ctx.result.lineTerrainResult.terrainGroup =
                    report.mesh ? reinterpret_cast<TerrainGroup*>(report.mesh->m_clientData) : nullptr;
                ctx.result.geom = nullptr;
                ctx.result.point = report.point;
                ctx.result.normal = report.normal;
            }
        }

        if ((flags & 0x00000380u) != 0) {
            const cdc::Vector3 probeEnd =
                (ctx.result.type == LineProbeResult::TerrainType) ? ctx.result.point : *end;
            if (gMultibodySystem->LineProbeGeometries(
                    &report, *start, probeEnd, SweepAndPrune::TEST_XY, LineProbeCulling, &ctx)) {
                ctx.result.type = LineProbeResult::GeometryType;
                ctx.result.lineTerrainResult.face = nullptr;
                ctx.result.lineTerrainResult.terrainGroup = nullptr;
                ctx.result.geom = report.geometry;
                ctx.result.point = report.point;
                ctx.result.normal = report.normal;
            }
        }
    }

    *result = ctx.result;

    if (ignoreInstance != nullptr) {
        ResetNoPtCollideInFamily(ignoreInstance);
    }
    if (ignoreInstance == s_playerInstance && gPlayer != nullptr) {
        ResetNoPtCollideInFamily(s_playerInstance);
    }

    return result->type != LineProbeResult::NoType;
}

// 0x00556060 (PDB: 0x00558150)
void MULTIBODY_LegacyLineProbe(unsigned int flags, PCollideInfo* info, BaseInstance* player)
{
    if (info == nullptr) {
        return;
    }

    LineProbeResult result;
    MULTIBODY_LineProbe(flags, &info->startPoint, &info->endPoint, &result, player);

    if (result.type == LineProbeResult::TerrainType) {
        info->inst = nullptr;
        info->geometry = nullptr;
        info->prim = result.lineTerrainResult.face;
        info->endPoint = result.point;
        info->worldNormal = result.normal;
        info->type = 3;
        info->segment = -1;
        info->terrainGroup = result.lineTerrainResult.terrainGroup;
        return;
    }

    if (result.type == LineProbeResult::GeometryType && result.geom != nullptr) {
        const GeometryClientData* gcd = static_cast<const GeometryClientData*>(result.geom->GetClientData());
        info->geometry = result.geom;
        if (gcd != nullptr) {
            const int gtype = result.geom->GetType();
            if (gtype == Geometry::Sphere) {
                info->type = 1;
            } else if (gtype == Geometry::Box) {
                info->type = 10;
            } else {
                info->type = 5;
            }
            info->inst = gcd->instance;
            info->prim = gcd->prim;
            info->segment = gcd->prim ? static_cast<int>(gcd->prim->segment) : -1;
            info->endPoint = result.point;
            info->worldNormal = result.normal;
            return;
        }
    }

    info->geometry = nullptr;
    info->type = 0;
    info->prim = nullptr;
    info->inst = nullptr;
    info->worldNormal = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
}

// 0x00556530 (PDB: 0x00558620)
void MULTIBODY_UpdateInstanceMatricesFromBody(BaseInstance* instance)
{
    if (instance == nullptr) {
        return;
    }
    if (instance == s_playerInstance && playerData != nullptr && instance->animComponent != nullptr) {
        AnimProcessor* proc = instance->animComponent->mAnimProcessor;
        if (proc != nullptr) {
            const uint8_t* pd = reinterpret_cast<const uint8_t*>(playerData);
            const int seg0 = *reinterpret_cast<const int*>(pd + 0x22c);
            const int seg1 = *reinterpret_cast<const int*>(pd + 0x228);
            const int seg2 = *reinterpret_cast<const int*>(pd + 0x21c);
            proc->InterpDisableController(seg0, 0x0e, 300.0f);
            proc->InterpDisableController(seg1, 0x0e, 300.0f);
            proc->InterpDisableController(seg2, 0x0e, 300.0f);
        }
    }
    if (Instance* inst = INSTANCE_GetFromBaseInstance(instance)) {
        INSTANCE_Post(inst, 0x00100009, 0);
    }
}

// 0x00556610 (PDB: 0x00558700)
void MULTIBODY_UpdateInstancesFromBodies(void)
{
    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        if (inst->body == nullptr || inst->body->IsSleeping()) {
            continue;
        }

        MULTIBODY_UpdateInstanceFromBody(inst, inst->body);

        cdc::Matrix mat;
        mat.Build_XYZOrder(inst->rotation);
        mat.SetTrans(inst->position);

        cdc::Matrix invMat;
        cdc::OrthonormalInverse3x4(&invMat, mat);
        cdc::Matrix finalMat;
        cdc::Mul4x4(&finalMat, invMat, mat);
        MULTIBODY_UpdateInstanceMatrices(inst, &finalMat);

        if (inst->object != nullptr && inst->object->modelList != nullptr && g_markupManager != nullptr) {
            const Model* model = inst->object->modelList[inst->rootMatrix];
            if (model != nullptr && model->numMarkUps != 0) {
                g_markupManager->UpdateInstanceMarkup(inst);
            }
        }
    }
}

// 0x00556780 (PDB: 0x00558870)
// SecuROM-obfuscated stub: mirrors MULTIBODY_UpdateInstancesFromBodies over gMiniInstanceList
void MULTIBODY_UpdateMiniInstancesFromBodies(void)
{
    for (BaseInstance* inst = gMiniInstanceList.first; inst != nullptr; inst = inst->next) {
        if (inst->body == nullptr || inst->body->IsSleeping()) {
            continue;
        }
        MULTIBODY_UpdateInstanceFromBody(inst, inst->body);

        cdc::Matrix mat;
        mat.Build_XYZOrder(inst->rotation);
        mat.SetTrans(inst->position);
        MULTIBODY_UpdateInstanceMatrices(inst, &mat);
    }
}
