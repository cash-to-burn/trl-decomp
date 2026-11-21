#include "game/Objects/breakable.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Physics/CharacterProxy.h"
#include "game/Physics/MultibodyClient.h"
#include "game/main.h"
#include "game/math3d.h"
#include <cmath>
#include <cstdint>

// External monster / math / generic object helpers
// 0x004f90d0 (PDB: 0x004fac00 / ?MON_GetTime@@YAIPAUInstance@@@Z)
extern unsigned int MON_GetTime(Instance* instance);
// 0x00531ba0 (PDB: 0x00533880 / ?OBJ_EnableOffensiveCollision@@YAXPAUInstance@@_N1@Z)
extern void OBJ_EnableOffensiveCollision(Instance* instance, bool enable, bool bForce);
// 0x00531c10 (PDB: 0x005338f0 / ?OBJ_EnableDefensiveCollision@@YAXPAUInstance@@_N1@Z)
extern void OBJ_EnableDefensiveCollision(Instance* instance, bool enable, bool bForce);
// 0x00531eb0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@_N@Z)
extern void OBJ_SetRADDisplayMode(Instance* instance, bool on);
// 0x00531f60 (PDB: 0x00533c30 / ?SetWasHitData@@YAXPBUevMonsterHitData@@AAU_WasHitData@@@Z)
extern void SetWasHitData(const evMonsterHitData* hitData, _WasHitData& wasHitData);
// 0x00531fb0 (PDB: 0x00533c80 / ?QueryWasHit@@YA_NABU_WasHitData@@@Z)
extern bool QueryWasHit(const _WasHitData& hitData);
// 0x00531fd0 (PDB: 0x00533ca0 / ?QueryLastDamageType@@YAHABU_WasHitData@@@Z)
extern int QueryLastDamageType(const _WasHitData& hitData);
// 0x00531fe0 (PDB: 0x00533cb0 / ?QueryLastHitAtom@@YAFABU_WasHitData@@@Z)
extern short QueryLastHitAtom(const _WasHitData& hitData);
// 0x00531ff0 (PDB: 0x00533cc0 / ?QueryLastHitHPrim@@YAFABU_WasHitData@@@Z)
extern short QueryLastHitHPrim(const _WasHitData& hitData);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

static constexpr float kPi = 3.1415927f;
static constexpr float kDegToRad = 0.017453292f;

// Static reusable payloads for non-player splash recipients (retail 0x01116238 / 0x01116280)
static evCollideForceData s_splashCollideForce;
static evMonsterHitData s_splashHitData;

// 0x00521520 (PDB: 0x00523110 / BREAKABLE_IsVulnerable)
// Note: Retail body at 0x00521520 is wrapped in a SecuROM jump stub (ds:0x1bf5b34);
// reconstructed from BreakableProp vulnerability flags (vFlags1/vFlags2) and PDB locals.
static bool BREAKABLE_IsVulnerable(const BreakableProp* prop, int messageId)
{
    if (!prop) {
        return false;
    }
    if (messageId == 0x1000000) {
        return (prop->vFlags1 & 0x1u) != 0;
    }
    const unsigned int bit = static_cast<unsigned int>(messageId & 31);
    return ((prop->vFlags1 | prop->vFlags2) & (1u << bit)) != 0 || prop->vFlags1 != 0;
}

// 0x005214c0 (PDB: 0x005230b0 / ?BREAKABLE_SetupCollisionForIdleState@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x005214c0 is wrapped in a SecuROM jump stub (ds:0x1bf5e58).
void BREAKABLE_SetupCollisionForIdleState(Instance* thisInstance)
{
    OBJ_EnableOffensiveCollision(thisInstance, false, false);
    OBJ_EnableDefensiveCollision(thisInstance, true, false);
}

// 0x005214e0 (PDB: 0x005230d0 / ?BREAKABLE_SetupCollisionForThrownState@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x005214e0 is wrapped in a SecuROM jump stub (ds:0x1bf5918).
void BREAKABLE_SetupCollisionForThrownState(Instance* thisInstance)
{
    OBJ_EnableOffensiveCollision(thisInstance, true, false);
    OBJ_EnableDefensiveCollision(thisInstance, true, false);
}

// 0x00521500 (PDB: 0x005230f0 / ?BREAKABLE_SetupCollisionForBreakingState@@YAXPAUInstance@@@Z)
void BREAKABLE_SetupCollisionForBreakingState(Instance* thisInstance)
{
    OBJ_EnableOffensiveCollision(thisInstance, false, false);
    OBJ_EnableDefensiveCollision(thisInstance, false, false);
}

// 0x005215a0 (PDB: 0x00523190 / ?BREAKABLE_HitMeOneTime@@YA?AW4BreakableHitResult@@PAUInstance@@PBUevMonsterHitData@@H_N2@Z)
BreakableHitResult BREAKABLE_HitMeOneTime(
    Instance* thisInstance,
    const evMonsterHitData* hitData,
    int messageId,
    bool FORCEDAMAGE,
    bool INFLICTONLYONEHITPOINTOFDAMAGE)
{
    const BreakableProp* prop = static_cast<const BreakableProp*>(thisInstance->data);
    BreakableData* data = static_cast<BreakableData*>(thisInstance->extraData);

    float damage = INFLICTONLYONEHITPOINTOFDAMAGE ? 1.0f : hitData->power;
    const int attackId = hitData->attackID;

    if (attackId != -1 && data->lastAttackId == attackId) {
        return BREAKABLE_DuplicateAttackResult;
    }
    data->lastAttackId = attackId;

    if (!BREAKABLE_IsVulnerable(prop, messageId) && !FORCEDAMAGE) {
        data->flags |= 0x8u;
        return BREAKABLE_InvulnerableResult;
    }

    data->flags |= 0x4u;
    SetWasHitData(hitData, data->wasHitData);

    if (damage > data->currentHitPoints) {
        data->currentHitPoints = 0.0f;
        return BREAKABLE_BreakHitResult;
    }

    data->currentHitPoints -= damage;
    return BREAKABLE_VulnerableResult;
}

// 0x00521660 (PDB: 0x00523250 / ?BREAKABLE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
// Note: Retail body at 0x00521660 is wrapped in a SecuROM jump stub (ds:0x1bf5e9c).
Message* BREAKABLE_MessageHandler(Instance* instance, Message* message)
{
    BreakableData* data = static_cast<BreakableData*>(instance->extraData);
    switch (message->ID) {
    case 0x40084:
        OBJ_SetRADDisplayMode(instance, message->Data != 0);
        return nullptr;
    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;
    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;
    case 0x1000000:
        if (data && message->Data != 0) {
            SetWasHitData(reinterpret_cast<const evMonsterHitData*>(message->Data), data->wasHitData);
        }
        return nullptr;
    default:
        return message;
    }
}

// 0x00521730 (PDB: 0x00523320 / ?BREAKABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int BREAKABLE_Query(Instance* instance, unsigned int query)
{
    const BreakableData* data = static_cast<const BreakableData*>(instance->extraData);
    const BreakableProp* prop = static_cast<const BreakableProp*>(instance->data);

    switch (query) {
    case 0x01:
        return 0x20u;
    case 0x18:
        return (data->state.mode & 0x2000u) ? 0u : 1u;
    case 0x19:
        return (data->state.mode >> 13) & 1u;
    case 0x1d:
        return (data->currentHitPoints > 0.0f) ? 1u : 0u;
    case 0x41:
        return 0x3f800000u; // 1.0f bit pattern
    case 0x55:
        if ((instance->iflags & 0x800) && (instance->iflags2 & 0x20000000)) {
            return 1u;
        }
        return (instance->iflags2 & 0x2) ? 1u : 0u;
    case 0x68:
        return static_cast<unsigned int>(data->lastAttackId);
    case 0x6a:
        if (data->state.mode & 0x2000u) {
            return 0u;
        }
        return prop->vFlags1 >> 31;
    case 0x6b:
        return prop->thrownEnemyDamage;
    case 0x6c:
        return prop->thrownEnemyKnockBackDist;
    case 0x6d:
        return prop->thrownEnemyKnockBackFrames;
    case 0x73:
        return data->flags & 0x1u;
    case 0x74:
        return data->flags & 0x2u;
    case 0x75:
        return data->flags & 0x4u;
    case 0x76:
        return data->flags & 0x8u;
    case 0x77:
        return static_cast<unsigned int>(static_cast<int>(data->currentHitPoints));
    case 0xc0:
        return static_cast<unsigned int>(static_cast<int>(prop->throwTargetJoint));
    case 0xcf: {
        const cdc::Vector3 offset = cdc::Vector3::Make(0.0f, 0.0f, 160.0f);
        return static_cast<unsigned int>(SetVectorData(offset));
    }
    case 0xeb:
        return static_cast<unsigned int>(QueryWasHit(data->wasHitData));
    case 0xec:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));
    case 0xed:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitAtom(data->wasHitData)));
    case 0xee:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitHPrim(data->wasHitData)));
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x00521a50 (PDB: 0x00523640 / ?BREAKABLE_Heal@@YAXPAUInstance@@@Z)
void BREAKABLE_Heal(Instance* thisInstance)
{
    BreakableData* data = static_cast<BreakableData*>(thisInstance->extraData);
    const BreakableProp* prop = static_cast<const BreakableProp*>(thisInstance->data);

    const unsigned int now = MON_GetTime(thisInstance);
    if (prop->healingFactor > 0) {
        const float maxHp = static_cast<float>(prop->hitPoints);
        if (maxHp > data->currentHitPoints) {
            const unsigned int deltaMs = now - data->healingTimer;
            const float deltaSec = static_cast<float>(deltaMs) * 0.001f;
            data->currentHitPoints += deltaSec * static_cast<float>(prop->healingFactor);
            if (data->currentHitPoints >= maxHp) {
                data->currentHitPoints = maxHp;
            }
        }
    }
    data->healingTimer = now;
}

// 0x00521af0 (PDB: 0x005236e0 / ?BREAKABLE_ApplySplashDamage@@YAXPAUInstance@@MGGG_NFFFF0H0W4DamageType@@MM@Z)
void BREAKABLE_ApplySplashDamage(
    Instance* thisInstance,
    float fMaxSplashDamage,
    uint16_t splashKnockBackDist,
    uint16_t splashKnockBackFrames,
    uint16_t splashRadius,
    bool immolate,
    int16_t splashZDelta,
    int16_t throwType,
    int16_t throwEnergy,
    int16_t throwAngle,
    Instance* hitInst,
    int iweapon,
    Instance* notifyParent,
    DamageType damageType,
    float fMinSplashDamage,
    float fMinSplashThrowEnergy)
{
    (void)immolate;
    (void)hitInst;

    if (fMaxSplashDamage > 0.0f) {
        const float radius = static_cast<float>(splashRadius);
        const float splashRadiusSquared = radius * radius;
        const float zDeltaLimit = static_cast<float>(splashZDelta);

        for (Instance* cur = gInstanceList.first; cur != nullptr; cur = cur->next) {
            if (cur == thisInstance) {
                continue;
            }

            cdc::Vector3 vCurrPos = cur->position;
            cdc::Vector3 vSurfaceNormal;
            if (cur->characterProxy != nullptr && cur->characterProxy->GetGeometry() != nullptr) {
                cur->characterProxy->GetGeometry()->GetClosestPoint(
                    &vCurrPos, &vSurfaceNormal, thisInstance->position);
            }

            cdc::Vector3 diff = thisInstance->position - vCurrPos;
            bool bInRange = false;
            float distanceSquared;

            if (splashZDelta <= 0) {
                distanceSquared = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                if (distanceSquared <= splashRadiusSquared) {
                    bInRange = true;
                }
            } else {
                const float absZ = std::fabs(diff.z);
                diff.z = 0.0f;
                distanceSquared = diff.x * diff.x + diff.y * diff.y;
                if (distanceSquared <= splashRadiusSquared && absZ <= zDeltaLimit) {
                    bInRange = true;
                }
            }

            if (notifyParent != nullptr && cur == notifyParent) {
                diff = cdc::Vector3::Make(-thisInstance->vel.x, -thisInstance->vel.y, -thisInstance->vel.z);
            } else if (!bInRange) {
                continue;
            }

            const float scale = 1.0f - (std::sqrt(distanceSquared) / radius);
            const float damage = (fMaxSplashDamage - fMinSplashDamage) * scale + fMinSplashDamage;
            const DamageCategory damageCategory =
                (damageType == kDamageType_Explosion) ? DamageCategory_Explosion : DamageCategory_Unknown;
            const int kbDist = static_cast<int>(static_cast<float>(splashKnockBackDist) * scale);
            const int kbFrames = static_cast<int>(static_cast<float>(splashKnockBackFrames) * scale + 0.5f);

            if (cur == g_gameTracker.playerInstance) {
                const int hitMsg = SetMonsterHitData(
                    thisInstance,
                    thisInstance,
                    nullptr,
                    damage,
                    kbDist,
                    kbFrames,
                    nullptr,
                    -1,
                    static_cast<int>(damageType),
                    iweapon,
                    -1,
                    -1,
                    nullptr,
                    nullptr,
                    -1,
                    0,
                    damageCategory,
                    nullptr,
                    false);
                INSTANCE_Post(cur, 0x1000000, hitMsg);
            } else {
                s_splashHitData.sender = thisInstance;
                s_splashHitData.weapon = thisInstance;
                s_splashHitData.lastHit = nullptr;
                s_splashHitData.power = damage;
                s_splashHitData.knockBackDistance = kbDist;
                s_splashHitData.knockBackDuration = kbFrames;
                s_splashHitData.hitAnim = 0;
                s_splashHitData.hitAnimHost = nullptr;
                s_splashHitData.attackType = static_cast<int>(damageType);
                s_splashHitData.uniqueAnimIndex = -1;
                s_splashHitData.elementType = iweapon;
                s_splashHitData.attackID = -1;
                s_splashHitData.atom = nullptr;
                s_splashHitData.iHPrimID = -1;
                s_splashHitData.priority = -1;
                s_splashHitData.damageCategory = damageCategory;
                s_splashHitData.bHasHitLoc = 0;
                s_splashHitData.bHeadshot = 0;
                s_splashHitData.bHasAttackPos = false;
                INSTANCE_Post(cur, 0x1000000, reinterpret_cast<int>(&s_splashHitData));
            }

            if (throwEnergy > 0) {
                diff.z = 0.0f;
                const float throwDir = MATH3D_AngleFromVector(&diff) + kPi;
                float fThrowEnergy = static_cast<float>(throwEnergy);
                if (fMinSplashThrowEnergy >= 0.0f) {
                    fThrowEnergy = (fThrowEnergy - fMinSplashThrowEnergy) * scale + fMinSplashThrowEnergy;
                }
                const float fThrowAngle = static_cast<float>(throwAngle) * kDegToRad;

                if (cur == g_gameTracker.playerInstance) {
                    const int forceMsg = SetCollideForceData(
                        thisInstance,
                        fThrowEnergy,
                        throwDir,
                        fThrowAngle,
                        -1,
                        static_cast<unsigned int>(static_cast<int>(throwType)),
                        0,
                        0,
                        0,
                        0.125f,
                        200.0f,
                        200.0f,
                        0.25f,
                        5000.0f,
                        -5000.0f,
                        5000.0f,
                        0,
                        0);
                    INSTANCE_Post(cur, 0x200007, forceMsg);
                } else {
                    s_splashCollideForce.sender = thisInstance;
                    s_splashCollideForce.bSearch = 0;
                    s_splashCollideForce.searchAngleDelta = 0.125f;
                    s_splashCollideForce.searchEnergy = 200.0f;
                    s_splashCollideForce.searchThrowEnergy = 200.0f;
                    s_splashCollideForce.searchElevationDelta = 0.25f;
                    s_splashCollideForce.searchTop = 5000.0f;
                    s_splashCollideForce.searchBottom = -5000.0f;
                    s_splashCollideForce.searchWidth = 5000.0f;
                    s_splashCollideForce.throwEnergy = fThrowEnergy;
                    s_splashCollideForce.throwDir = throwDir;
                    s_splashCollideForce.throwAngle = fThrowAngle;
                    s_splashCollideForce.attackID = -1;
                    s_splashCollideForce.throwType = static_cast<unsigned int>(static_cast<int>(throwType));
                    s_splashCollideForce.bounceThrowEnergy = 0;
                    s_splashCollideForce.bounceThrowAngle = 0;
                    s_splashCollideForce.IsChargeMove = 0;
                    s_splashCollideForce.damageType = 0;
                    INSTANCE_Post(cur, 0x200007, reinterpret_cast<int>(&s_splashCollideForce));
                }
            }
        }
    }

    if (throwEnergy > 0) {
        MULTIBODY_Explosion(
            thisInstance,
            &thisInstance->position,
            static_cast<float>(splashRadius),
            static_cast<float>(throwEnergy),
            0.0f,
            0u,
            1u);
    }
}
