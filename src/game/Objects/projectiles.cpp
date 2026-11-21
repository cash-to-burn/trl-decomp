#include "game/Objects/projectiles.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/player/player.h"
#include "game/state.h"
#include <cmath>
#include <cstring>

// External globals
extern GameTracker gameTrackerX;   // 0x010e52b0 (PDB: 0x010e7ff0)
extern Instance* s_playerInstance; // 0x010e52bc (PDB: 0x010e646c)

// External subsystem helpers
// 0x0045aaa0 (PDB: 0x0045b0d0 / ?LIGHT_KillDynamicLightInstanceFadeout@@YAXPAUInstance@@@Z)
extern void LIGHT_KillDynamicLightInstanceFadeout(Instance* instance);
// 0x004624b0 (PDB: 0x00463fa0 / ?PHYSICS_SetVAndAFromRot@@YAXPAUInstance@@PAVEuler@cdc@@MM@Z)
extern void PHYSICS_SetVAndAFromRot(Instance* instance, cdc::Euler* rot, float speed, float timeMult);
// 0x004bf530 (PDB: 0x004c10a0 / ?OBJ_IsBreakable@@YA_NPAUInstance@@@Z)
extern bool OBJ_IsBreakable(Instance* instance);
// 0x005317b0 (PDB: 0x00533490 / ?OBJ_CheckObject@@YAHPAUInstance@@@Z)
extern int OBJ_CheckObject(Instance* instance);
// 0x005317d0 (PDB: 0x005334b0 / ?OBJ_CheckFamily@@YAHPAUInstance@@G@Z)
extern int OBJ_CheckFamily(Instance* instance, uint16_t family);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531a90 (PDB: 0x00533770 / ?OBJ_TurnOnCollision@@YAXPAUInstance@@H@Z)
extern void OBJ_TurnOnCollision(Instance* instance, int mask);
// 0x00532000 (PDB: 0x00533cd0 / ?ObjectCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
extern void ObjectCollide(Instance* instance, GameTracker* gameTracker);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x00533020 (PDB: 0x00534cd0 / ?OBJ_SetTrackingThrowDirection@@YAXPAUInstance@@0M@Z)
extern void OBJ_SetTrackingThrowDirection(Instance* instance, Instance* target, float rate);
// 0x00533cf0 (PDB: 0x005359a0 / ?OBJ_Throw@@YAXPAUInstance@@PAUevObjectThrowData@@@Z)
extern void OBJ_Throw(Instance* instance, evObjectThrowData* throwData);

namespace {

static constexpr float kRotScaleInv360 = 0.00277777785f; // 1 / 360

void DestroyProjectile(Instance* instance)
{
    LIGHT_KillDynamicLightInstanceFadeout(instance);
    INSTANCE_KillInstance(instance);
}

} // namespace

// 0x00533f10 (PDB: 0x00535bc0 / ?PROJECTILE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PROJECTILE_Process(Instance* instance, GameTracker* gameTracker)
{
    const _ProjectileData* data = static_cast<const _ProjectileData*>(instance->extraData);
    if ((data->state.mode & 0x80000u) && (data->state.mode & 0x100000u)) {
        DestroyProjectile(instance);
        return;
    }

    G2EmulationInstancePlayAnimation(instance);
    PHYSICS_SetVAndAFromRot(instance, &instance->rotation, 0.0f, gameTracker->timeMult);
    INSTANCE_Post(instance, 0x100019, 0);
}

// 0x00533f70 (PDB: 0x00535c20 / ?PROJECTILE_Query@@YAIPAUInstance@@I@Z)
unsigned int PROJECTILE_Query(Instance* instance, unsigned int query)
{
    const __ProjectileProp* prop = static_cast<const __ProjectileProp*>(instance->data);
    _ProjectileData* data = static_cast<_ProjectileData*>(instance->extraData);
    __Projectile* projectile = &prop->data[data->type];

    switch (query) {
    case 0x04u:
        return 8u;
    case 0x2eu:
        return 0u;
    case 0x30u:
        return reinterpret_cast<unsigned int>(projectile->weapon);
    case 0x31u:
        return reinterpret_cast<unsigned int>(&data->throwData);
    case 0x33u: {
        const _ObjWeaponAttributes* weapon = static_cast<const _ObjWeaponAttributes*>(projectile->weapon);
        return weapon ? reinterpret_cast<unsigned int>(weapon->light) : 0u;
    }
    case 0x3bu:
        return reinterpret_cast<unsigned int>(projectile);
    case 0x64u:
        return 2u;
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x00534070 (PDB: 0x00535d20 / PROJECTILE_Fly)
Message* PROJECTILE_Fly(Instance* instance, Message* message)
{
    _ProjectileData* data = static_cast<_ProjectileData*>(instance->extraData);
    _ThrowData* throwData = reinterpret_cast<_ThrowData*>(static_cast<uintptr_t>(INSTANCE_Query(instance, 0x31u)));

    switch (message->ID) {
    case 0x4000e:
    case 0x4004a:
        DestroyProjectile(instance);
        return nullptr;

    case 0x100001:
    case 0x800010:
        return nullptr;

    case 0x100019:
        if (throwData->force && throwData->trackingTimer > 0.0f) {
            OBJ_SetTrackingThrowDirection(instance, throwData->force, throwData->damageMult);
            throwData->trackingTimer -= gameTrackerX.timeMult;
        }

        if (throwData->throwFlags & 1u) {
            const cdc::Vector3 vel = instance->vel;
            instance->rotation.x = MATH3D_ElevationFromVector(&vel) + throwData->initialXRot;
            instance->rotation.y = 0.0f;
            instance->rotation.z = MATH3D_AngleFromVector(&vel);
            MATH3D_ZYXtoXYZf(&instance->rotation);
        } else {
            instance->rotation.x += throwData->xRotVel;
            instance->rotation.y += throwData->yRotVel;
            instance->rotation.z += throwData->zRotVel;
        }

        data->timer -= gameTrackerX.timeMult;
        if (data->timer <= 0.0f) {
            DestroyProjectile(instance);
        }
        return nullptr;

    default:
        return message;
    }
}

// 0x005341d0 (PDB: 0x00535e80 / PROJECTILE_GetObliqueDirection)
int PROJECTILE_GetObliqueDirection(Instance* instance, cdc::Vector3* outDir)
{
    const float vx = instance->vel.x;
    const float vy = instance->vel.y;
    if (vx == 0.0f && vy == 0.0f) {
        *outDir = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        return 0;
    }

    const float absX = std::fabs(vx);
    const float absY = std::fabs(vy);
    outDir->z = 0.0f;

    if (absX > absY) {
        outDir->x = (vx >= 0.0f) ? 4096.0f : -4096.0f;
        outDir->y = 0.0f;
        return (absX * 0.5f <= absY) ? 1 : 0;
    }

    outDir->x = 0.0f;
    outDir->y = (vy >= 0.0f) ? 4096.0f : -4096.0f;
    return (absY * 0.5f <= absX) ? 1 : 0;
}

// 0x00534300 (PDB: 0x00535fb0 / PROJECTILE_Idle)
Message* PROJECTILE_Idle(Instance* instance, Message* message)
{
    const __ProjectileProp* prop = static_cast<const __ProjectileProp*>(instance->data);
    const _ProjectileData* data = static_cast<const _ProjectileData*>(instance->extraData);

    switch (message->ID) {
    case 0x4000e:
    case 0x4004a:
        instance->iflags |= 0x20;
        return nullptr;

    case 0x100001:
        return nullptr;

    case 0x800010: {
        evObjectThrowData* throwData = reinterpret_cast<evObjectThrowData*>(message->Data);
        if (throwData->speed == 0.0f) {
            throwData->speed = prop->data[data->type].speed;
        }
        OBJ_TurnOnCollision(instance, 7);
        OBJ_Throw(instance, throwData);
        OBJ_SwitchState(instance, PROJECTILE_Fly, 0u);
        return nullptr;
    }

    default:
        return message;
    }
}

// 0x00534390 (PDB: 0x00536040 / ?PROJECTILE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PROJECTILE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (instance->iflags & 0x20000) {
        return;
    }

    _ProjectileData* data = static_cast<_ProjectileData*>(
        cdc::Alloc::Default()->Alloc(sizeof(_ProjectileData), cdc::kMemTagDefault));
    instance->extraData = data;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));
    G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
    G2EmulationInstanceSetMode(instance, 0, 2);
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);

    instance->iflags |= 0x40;
    instance->iflags2 |= 0x20000;

    std::memset(data, 0, sizeof(_ProjectileData));
    OBJ_SwitchState(instance, PROJECTILE_Idle, 0u);
    data->gravData.linkAnim = 0xff;
    data->gravData.linkAnimMode = 0;

    instance->maxVel.x = 2000.0f;
    instance->maxVel.y = 2000.0f;
    instance->maxVel.z = 2000.0f;

    if (instance->parent) {
        instance->noCollideInstance = instance->parent;
    }
}

// 0x005344a0 (PDB: 0x00536150 / ?PROJECTILE_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PROJECTILE_Collide(Instance* instance, GameTracker* gameTracker)
{
    CollideInfo* collideInfo = instance->collideInfo;
    Instance* hitInst = static_cast<Instance*>(collideInfo->inst1);
    if (hitInst->iflags & 0x400000) {
        return;
    }

    _ProjectileData* data = static_cast<_ProjectileData*>(instance->extraData);
    const __ProjectileProp* prop = static_cast<const __ProjectileProp*>(instance->data);
    const __Projectile* projectile = &prop->data[data->type];

    _ThrowData* throwData = reinterpret_cast<_ThrowData*>(static_cast<uintptr_t>(INSTANCE_Query(instance, 0x31u)));
    if (throwData) {
        throwData->force = nullptr;
    }

    bool isTerrainHit = false;
    bool allowCollide = true;

    if (collideInfo->type1 == 3) {
        isTerrainHit = true;
    } else if (collideInfo->type1 == 1) {
        const HPrim* prim = static_cast<const HPrim*>(collideInfo->prim1);
        if (prim->type == 9 || prim->type == 7) {
            return;
        }
    }

    if (hitInst == instance->parent || (hitInst->object->oflags & 0x80000)) {
        allowCollide = false;
    }

    if (isTerrainHit || allowCollide) {
        COLLIDE_SegmentCollisionOff(instance, 0);
        if (projectile->endAnim != -1) {
            data->state.mode |= 0x1001u;
            if (data->state.mode & 0x80000u) {
                return;
            }
            OBJ_SwitchState(instance, PROJECTILE_Idle, 0u);
            G2EmulationInstanceSetAnimation(instance, 0, projectile->endAnim, 0, 0);
            G2EmulationInstanceSetMode(instance, 0, 1);
            data->state.mode |= 0x81001u;
            instance->animComponent->mAnimProcessor->GetKeylist();
        }
    }

    ObjectCollide(instance, gameTracker);

    if (!instance->parent) {
        return;
    }

    if (isTerrainHit) {
        COLLIDE_SetTerrainGroupFlag(collideInfo, 0x400);
    } else if (hitInst != instance->parent) {
        if (OBJ_CheckObject(hitInst) || OBJ_IsBreakable(hitInst) || OBJ_CheckFamily(hitInst, 2)) {
            const float damage = throwData->damageMult * projectile->damage;
            const int hitDataOffset = SetMonsterHitData(
                instance,
                instance,
                nullptr,
                damage,
                projectile->knockbackDist,
                projectile->knockbackFrames,
                nullptr,
                -1,
                projectile->attackType,
                0,
                -1,
                0,
                nullptr,
                nullptr,
                -1,
                -1,
                static_cast<DamageCategory>(0),
                nullptr,
                false);
            INSTANCE_Post(hitInst, 0x1000000, hitDataOffset);

            if (projectile->hitFXID != 0) {
                INSTANCE_Post(hitInst, 0x40046, projectile->hitFXID);
            }

            if (projectile->throwenergy > 0) {
                const float theta = MATH3D_AngleFromVector(&instance->vel);
                const int forceOffset = SetCollideForceData(
                    instance,
                    static_cast<float>(projectile->throwenergy),
                    theta,
                    static_cast<float>(projectile->throwangle) * kRotScaleInv360,
                    -1,
                    static_cast<unsigned int>(static_cast<int>(projectile->throwType)),
                    0,
                    0,
                    1,
                    static_cast<float>(projectile->searchangle) * kRotScaleInv360,
                    static_cast<float>(projectile->searchenergy),
                    static_cast<float>(projectile->searchthrowenergy),
                    static_cast<float>(projectile->searchelevation) * kRotScaleInv360,
                    static_cast<float>(projectile->searchtop),
                    static_cast<float>(projectile->searchbottom),
                    static_cast<float>(projectile->searchwidth),
                    0,
                    0);
                INSTANCE_Post(hitInst, 0x200007, forceOffset);
            }

            hitInst->iflags |= 0x80000000u;
        } else {
            if (instance->parent == s_playerInstance && hitInst->introUniqueID != s_playerInstance->attachedID) {
                cdc::Vector3 obliqueDir;
                PROJECTILE_GetObliqueDirection(instance, &obliqueDir);
            }
            hitInst->iflags |= 0x80000000u;
        }
    }

    if (allowCollide) {
        if (projectile->endAnim == -1) {
            DestroyProjectile(instance);
        } else {
            instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            instance->accl = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        }
    }
}
