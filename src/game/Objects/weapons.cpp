#include "game/Objects/weapons.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Objects/chuckable.h"
#include "game/Objects/flammable.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/g2/quatg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/physicslegacy.h"
#include "game/state.h"
#include <algorithm>
#include <cmath>
#include <cstring>

struct StreamUnit;

// External globals
extern GameTracker gameTrackerX;   // 0x010e52b0 (PDB: 0x010e7ff0)
extern Instance* s_playerInstance; // 0x010e52bc (PDB: 0x010e646c)
extern float s_timeScale;          // 0x010e53d8

// External subsystem helpers
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x00455370 (PDB: 0x004569b0 / ?INSTANCE_FindIntroUniqueID@@YAPAUIntro@@HPAH@Z)
extern Intro* INSTANCE_FindIntroUniqueID(int uniqueID, int* outStreamUnitID);
// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
extern void INSTANCE_UnlinkFromParent(BaseInstance* instance);
// 0x00455ea0 (PDB: 0x00457520 / ?INSTANCE_HideUnhideDrawGroup@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_HideUnhideDrawGroup(Instance* instance, int group, int hide);
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x00456ad0 (PDB: 0x004581a0 / ?INSTANCE_DynamicLinkToParentMarker@@YAXPAUInstance@@0H@Z)
extern void INSTANCE_DynamicLinkToParentMarker(Instance* child, Instance* parent, int markerID);
// 0x00458750 (PDB: 0x00459dd0 / ?INSTANCE_BirthObject@@YAPAUInstance@@PAU1@PAUObject@@HH@Z)
extern Instance* INSTANCE_BirthObject(Instance* parent, Object* obj, int modelNum, int flag);
// 0x004ac8b0 (PDB: 0x004ae450 / ?ENEMY_ReplaceOldestInDropObjectTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_ReplaceOldestInDropObjectTracker(Instance* instance);
// 0x004ac8d0 (PDB: 0x004ae470 / ?ENEMY_RemoveFromDropObjectTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveFromDropObjectTracker(Instance* instance);
// 0x004bb170 (Enemy manager alarm broadcast)
extern void ENEMY_BroadcastAlarm(Instance* unused, int message, int data);
// 0x004deda0 (PDB: 0x004e0610 / ?G2EmulationInstanceQueryAnimation@@YAHPAUInstance@@H@Z)
extern int G2EmulationInstanceQueryAnimation(Instance* instance, int section);
// 0x00531580 (PDB: 0x00533260 / OBJ_StartBurning)
extern void OBJ_StartBurning(Instance* instance, void* flammableData);
// 0x005315b0 (PDB: 0x00533290 / OBJ_EndBurning)
extern void OBJ_EndBurning(Instance* instance, void* flammableData);
// 0x00531830 (PDB: 0x00533510 / ?OBJ_CheckAbility@@YAHPAUInstance@@G@Z)
extern int OBJ_CheckAbility(Instance* instance, uint16_t ability);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531980 (PDB: 0x00533660 / OBJ_CollideOnlyWithSpheresAndBoxes)
extern void OBJ_CollideOnlyWithSpheresAndBoxes(Instance* instance);
// 0x005319c0 (PDB: 0x005336a0 / OBJ_CollideWithAll)
extern void OBJ_CollideWithAll(Instance* instance);
// 0x00531a00 (PDB: 0x005336e0 / OBJ_TurnOffCollision)
extern void OBJ_TurnOffCollision(Instance* instance, int mask);
// 0x00531a90 (PDB: 0x00533770 / ?OBJ_TurnOnCollision@@YAXPAUInstance@@H@Z)
extern void OBJ_TurnOnCollision(Instance* instance, int mask);
// 0x00531dd0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@W4ERAD_Display@@@Z)
#include "game/Objects/objects.h"
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00532a40 (PDB: 0x005346f0 / ?ObjectProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
extern void ObjectProcess(Instance* instance, GameTracker* gameTracker);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x00533170 (PDB: 0x00534e20 / ?OBJ_Realign@@YAMPAUInstance@@@Z)
extern float OBJ_Realign(Instance* instance);
// 0x0054b1a0 (PDB: 0x0054d1a0 / ?WATERVOLUME_AddBuoyancyForce@@YAXPAUInstance@@@Z)
extern void WATERVOLUME_AddBuoyancyForce(Instance* instance);
// 0x005a58c0 (PDB: 0x005a77e0 / ?playerCombatAllowed@@YA_NXZ)
extern bool playerCombatAllowed();
// 0x005c03a0 (PDB: 0x005c2b30 / ?SAVE_Instance@@YAXPAUInstance@@PAUStreamUnit@@@Z)
extern void SAVE_Instance(Instance* instance, StreamUnit* unit);
// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);
// Note: STREAM_GetLevelWithID(int) is declared in game/Stream/stream.h.
// 0x00425390 (PDB: 0x00424400 / COLLIDE_MoveAllTransformsf)
// Declared in collide.h; COLLIDE_SetDynamicWorldPosMarker and COLLIDE_InsertDynamicWorldPosMarker also in collide.h.

namespace {

static constexpr float kPi = 3.1415927f;
static constexpr float kDegToRad = 0.017453292f;
static constexpr float kRandAngleScale = 0.00019175345f; // (2*PI) / 32768
static constexpr float kZeroFloat = 0.0f;
static constexpr float kNegativeThirty = -30.0f;

static void ApplyIflags3Message(Instance* instance, uint32_t msgId, int bitIndex)
{
    if (bitIndex <= -1 || bitIndex >= 7) {
        return;
    }
    const uint32_t mask = static_cast<uint32_t>(static_cast<uint16_t>(1u << bitIndex));
    if (msgId == 0x800150u) {
        instance->iflags3 |= mask;
    } else if (msgId == 0x800151u) {
        instance->iflags3 &= ~mask;
    }
}

static bool TryFireSingleWeapon(Instance* instance, _WeaponData* data, const _InvItemProp* invProp, SingleFireDataBlock* fireBlock)
{
    if (data->uAmmoClip == 0) {
        if (data->mpOwner != s_playerInstance || !playerCombatAllowed()) {
            WEAPON_RequestReload(instance);
            return false;
        }
    }

    const int useAnim = fireBlock->bAltProjectile ? static_cast<int>(invProp->iUseAnim2) : static_cast<int>(invProp->iUseAnim);
    if (useAnim != -1) {
        G2EmulationInstanceSetMode(instance, 0, 1);
        G2EmulationInstanceSetAnimation(instance, 0, useAnim, 0, 0);
        data->state.mode &= ~0x100000u;
        data->iCurrentAnim = static_cast<int8_t>(useAnim);
    }

    WEAPON_FireSingle(instance, fireBlock);
    return true;
}

static cdc::Vector3 ComputeRotatedRay(const cdc::Vector3& dir, const cdc::Vector3& axis, float angleRad)
{
    cdc::Quat rotQuat;
    rotQuat.Build(axis, angleRad);
    return rotQuat.Rotate(dir);
}

static void DetachFromParentForDrop(Instance* instance)
{
    if (instance->LinkParent != nullptr) {
        const cdc::Matrix& linkMat = instance->LinkParent->matrix[instance->ParentLinkNode];
        const cdc::Vector3 parentWorld = cdc::Vector3::Make(linkMat.col3.x, linkMat.col3.y, linkMat.col3.z);
        const cdc::Vector3 delta = instance->position - parentWorld;

        INSTANCE_UnlinkFromParent(instance);
        instance->iflags2 &= ~0x40u;
        OBJ_CollideWithAll(instance);

        if (instance->LinkParent != nullptr) {
            instance->iflags |= 0x4000000u;
            const cdc::Matrix& newLinkMat = instance->LinkParent->matrix[instance->ParentLinkNode];
            instance->initialPos = cdc::Vector3::Make(newLinkMat.col3.x, newLinkMat.col3.y, newLinkMat.col3.z);
        }
        instance->vel += delta;
        COLLIDE_MoveAllTransformsf(instance, delta);
    }
}

static void ConfigureInitHModelAndRAD(Instance* instance, _WeaponData* data, const _WeaponProp* prop, bool insertLaserSightMarker)
{
    data->realignData.upAxis = 255;
    data->realignData.flatAxis = 0;

    data->uAmmoClip = prop->attr.uClipSize;
    data->mpProjectile = nullptr;
    data->bContactDamage = false;
    data->clothList = nullptr;

    data->bulletStrikeHmarkerID = COLLIDE_InsertDynamicWorldPosMarker(instance, instance->position);
    if (insertLaserSightMarker) {
        data->laserSightHmarkerID = COLLIDE_InsertDynamicWorldPosMarker(instance, instance->position);
    }

    if (instance->object->maxCheckeeDistance > kZeroFloat) {
        instance->maxCheckeeDistance = instance->object->maxCheckeeDistance;
    } else if (instance->maxCheckDistance > kZeroFloat) {
        instance->maxCheckeeDistance = instance->maxCheckDistance;
    } else {
        instance->maxCheckeeDistance = 2048.0f;
    }

    OBJ_InitRADData(instance);
}

} // namespace

void WEAPON_InitCommonData(Instance* instance, _WeaponData* data, const _WeaponProp* prop, int idleAnim, bool insertLaserSightMarker)
{
    instance->iflags2 = (instance->iflags2 & ~0x40u) | 0x110u;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const uint16_t numSegments = *reinterpret_cast<const uint16_t*>(
        reinterpret_cast<const uint8_t*>(instance->object->modelList[instance->currentRenderModel]) + 4);
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(numSegments - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);

    data->iCurrentAnim = -1;
    if (idleAnim != -1) {
        G2EmulationInstanceSetAnimation(instance, 0, idleAnim, 0, 0);
        data->iCurrentAnim = static_cast<int8_t>(idleAnim);
    }
    G2EmulationInstanceSetMode(instance, 0, 1);

    ConfigureInitHModelAndRAD(instance, data, prop, insertLaserSightMarker);
}

void WEAPON_PlayAnimIfNeeded(Instance* instance, _WeaponData* data, int anim)
{
    if (anim != -1 && G2EmulationInstanceQueryAnimation(instance, 0) != anim) {
        G2EmulationInstanceSetMode(instance, 0, 1);
        G2EmulationInstanceSetAnimation(instance, 0, anim, 0, 0);
        data->state.mode &= ~0x100000u;
        data->iCurrentAnim = static_cast<int8_t>(anim);
    }
}

Message* WEAPON_HandleCommonDefaultMessage(Instance* instance, Message* message, bool* outHandled)
{
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);
    const _WeaponProp* prop = static_cast<const _WeaponProp*>(instance->data);

    *outHandled = true;
    switch (message->ID) {
    case 0x40003u: {
        const cdc::Euler* rot = reinterpret_cast<const cdc::Euler*>(message->Data);
        G2EmulationSetInterpController_Vector(
            instance,
            0,
            static_cast<int>(rot->x),
            reinterpret_cast<cdc::Vector3*>(const_cast<float*>(&rot->y)),
            static_cast<int>(*reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(rot) + 12)),
            static_cast<int>(*reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(rot) + 16)));
        data->state.mode &= ~0x100000u;
        return nullptr;
    }

    case 0x4000au:
        STREAM_SetInstancePosition(instance, *reinterpret_cast<const cdc::Vector3*>(message->Data));
        return nullptr;

    case 0x4000bu:
        INSTANCE_SetRotation(instance, *reinterpret_cast<const cdc::Euler*>(message->Data));
        return nullptr;

    case 0x40017u:
        instance->iflags |= 0x20u;
        return nullptr;

    case 0x40084u:
        OBJ_SetRADDisplayMode(instance, static_cast<ERAD_Display>(message->Data));
        return nullptr;

    case 0x100007u: {
        const uint32_t msgMode = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(message->Data) + 4);
        data->state.mode = *reinterpret_cast<const uint32_t*>(msgMode);
        if (OBJ_CheckAbility(instance, 0x20u) != 0) {
            void* flammableData = reinterpret_cast<void*>(INSTANCE_Query(instance, 0x33u));
            if ((data->state.mode & 0x10000u) != 0) {
                OBJ_StartBurning(instance, flammableData);
            } else {
                OBJ_EndBurning(instance, flammableData);
            }
        }
        return nullptr;
    }

    case 0x100008u: {
        _GravitateData* grav = reinterpret_cast<_GravitateData*>(INSTANCE_Query(instance, 0x34u));
        if (grav != nullptr) {
            grav->initPos += *reinterpret_cast<const cdc::Vector3*>(&message->Data);
        }
        return nullptr;
    }

    case 0x800021u:
        instance->iflags &= ~0x800u;
        instance->iflags2 &= ~0x2u;
        if (data->uAmmoClip == 0) {
            WEAPON_RequestReload(instance);
        }
        return nullptr;

    case 0x800022u:
        instance->iflags2 |= 0x2u;
        instance->iflags |= 0x800u;
        return nullptr;

    case 0x800041u:
        if (OBJ_CheckAbility(instance, 0x4000u) != 0) {
            INSTANCE_UnlinkFromParent(instance);
            if (STREAM_GetLevelWithID(instance->introUniqueID) != nullptr) {
                int streamUnitId = 0;
                Intro* intro = INSTANCE_FindIntroUniqueID(instance->introNum, &streamUnitId);
                STREAM_SetInstancePosition(instance, intro->position);
                INSTANCE_SetRotation(instance, intro->rotation);
                instance->introUniqueID = static_cast<int32_t>(instance->introData ? *reinterpret_cast<const uint16_t*>(instance->introData) : 0);
                data->state.mode &= ~0x80000000u;
                data->state.fadeTimer = 0;
                return nullptr;
            }
            instance->iflags2 |= 0x4u;
            SAVE_Instance(instance, nullptr);
        }
        instance->iflags |= 0x20u;
        return nullptr;

    case 0x800120u:
        TryFireSingleWeapon(instance, data, &prop->invProp, reinterpret_cast<SingleFireDataBlock*>(message->Data));
        return nullptr;

    case 0x800121u: {
        const cdc::Vector3* impactPos = reinterpret_cast<const cdc::Vector3*>(reinterpret_cast<const uint8_t*>(message->Data) + 0x10);
        COLLIDE_SetDynamicWorldPosMarker(instance, data->bulletStrikeHmarkerID, *impactPos);
        return nullptr;
    }

    case 0x80012cu:
        COLLIDE_SetDynamicWorldPosMarker(
            instance,
            data->laserSightHmarkerID,
            *reinterpret_cast<const cdc::Vector3*>(message->Data));
        return nullptr;

    case 0x800150u:
    case 0x800151u:
        ApplyIflags3Message(instance, message->ID, message->Data);
        return nullptr;

    case 0x800152u:
        instance->iflags3 &= 0xfe03ffffu;
        return nullptr;

    default:
        *outHandled = false;
        return message;
    }
}

// 0x0054c2e0 (PDB: 0x0054e2e0 / ?WEAPON_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WEAPON_Collide(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    CollideInfo* collideInfo = instance->collideInfo;
    Instance* hitInst = static_cast<Instance*>(collideInfo->inst1);
    if ((hitInst->iflags & 0x400000u) != 0) {
        return;
    }

    const _WeaponData* data = static_cast<const _WeaponData*>(instance->extraData);
    if (!data->bContactDamage) {
        return;
    }

    const _WeaponProp* prop = static_cast<const _WeaponProp*>(instance->data);
    const int hitData = SetMonsterHitData(
        data->mpOwner,
        nullptr,
        nullptr,
        prop->attr.fDamage,
        0,
        0,
        nullptr,
        -1,
        static_cast<int>(prop->attr.eDamageType),
        static_cast<int>(prop->invProp.iInvSlot),
        -1,
        0,
        nullptr,
        nullptr,
        -1,
        -1,
        static_cast<DamageCategory>(0),
        nullptr,
        false);
    INSTANCE_Post(hitInst, 0x1000000, hitData);

    const float throwDir = instance->rotation.z;
    const float throwEnergy = static_cast<float>(prop->invProp.uThrowEnergy);
    const float throwAngle = static_cast<float>(prop->invProp.uThrowAngle);
    const int forceData = SetCollideForceData(
        instance,
        throwEnergy,
        throwDir,
        throwAngle,
        -1,
        0u,
        0,
        0,
        0,
        0.125f,
        400.0f,
        400.0f,
        0.25f,
        32000.0f,
        -32000.0f,
        32000.0f,
        0,
        0);
    INSTANCE_Post(hitInst, 0x200007, forceData);
}

// 0x0054c3e0 (PDB: 0x0054e3e0 / WEAPON_PreLaunchProjectile)
void WEAPON_PreLaunchProjectile(Instance* instance, bool bAltProjectile)
{
    if (instance->LinkParent != nullptr && false) {
        // Guard against already-created pending projectile
    }
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);
    if (data->mpProjectile != nullptr) {
        return;
    }

    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(instance->data)->invProp;
    const int attachMarker = bAltProjectile
        ? static_cast<int>(invProp->uProjectileAttach2)
        : static_cast<int>(invProp->uProjectileAttach);
    const int projID = bAltProjectile
        ? static_cast<int>(invProp->uProjectileID2)
        : static_cast<int>(invProp->uProjectileID);

    data->mpProjectile = CHUCKABLE_CreateProjectile(instance, -attachMarker, projID);
    if (data->mpProjectile == nullptr) {
        return;
    }

    data->mpProjectile->parent = data->mpOwner;

    evObjectThrowData* throwData = static_cast<evObjectThrowData*>(CIRC_Alloc(sizeof(evObjectThrowData)));
    std::memset(throwData, 0, sizeof(evObjectThrowData));

    throwData->data.direction = cdc::Euler{};
    throwData->spinType = 1;

    uint16_t splashRad = 0;
    float projDist = 0.0f;
    uint16_t throwEnergy = 0;
    uint8_t throwAngle = 0;
    if (!bAltProjectile) {
        splashRad = invProp->uSplashRadius;
        projDist = invProp->fProjectileDistance;
        throwEnergy = invProp->uThrowEnergy;
        throwAngle = invProp->uThrowAngle;
    } else {
        splashRad = invProp->uSplashRadius2;
        projDist = invProp->fProjectileDistance2;
        throwEnergy = invProp->uThrowEnergy2;
        throwAngle = invProp->uThrowAngle2;
    }

    throwData->speed = projDist;
    throwData->gravity = data->fDamage;
    throwData->initialXRot = static_cast<float>(splashRad);
    throwData->damageMult = 1.0f;
    throwData->zVel = static_cast<float>(invProp->iInvSlot);
    throwData->trackingTime = -1;
    throwData->flyAnimIdx = -1;

    // Preserve throwEnergy/throwAngle packed shorts matching retail evObjectThrowData layout
    reinterpret_cast<uint16_t*>(throwData)[0x2a] = throwEnergy;
    reinterpret_cast<uint16_t*>(throwData)[0x29] = throwAngle;

    INSTANCE_Post(data->mpProjectile, 0x80005b, reinterpret_cast<int>(throwData));
}

// 0x0054c4f0 (PDB: 0x0054e4f0 / ?WEAPON_Reload@@YAXPAUInstance@@PAG@Z)
void WEAPON_Reload(Instance* pInstance, uint16_t* puAmmoPool)
{
    _WeaponData* data = static_cast<_WeaponData*>(pInstance->extraData);
    const _WeaponProp* prop = static_cast<const _WeaponProp*>(pInstance->data);
    const uint8_t clipSize = prop->attr.uClipSize;

    if (puAmmoPool != nullptr) {
        uint8_t needed = static_cast<uint8_t>(clipSize - data->uAmmoClip);
        if (*puAmmoPool < needed) {
            needed = static_cast<uint8_t>(*puAmmoPool);
        }
        data->uAmmoClip = static_cast<uint8_t>(data->uAmmoClip + needed);
        *puAmmoPool = static_cast<uint16_t>(*puAmmoPool - needed);
    } else {
        data->uAmmoClip = clipSize;
    }
}

// 0x0054c550 (PDB: 0x0054e550 / ?WEAPON_RequestReload@@YAXPAUInstance@@@Z)
// Note: SecuROM VM-obfuscated in retail trl.exe; forwards reload request to weapon owner.
void WEAPON_RequestReload(Instance* pInstance)
{
    _WeaponData* data = static_cast<_WeaponData*>(pInstance->extraData);
    if (data->mpOwner != nullptr) {
        INSTANCE_Post(data->mpOwner, 0x800127, reinterpret_cast<int>(pInstance));
    }
}

// 0x0054c5c0 (PDB: 0x0054e5c0 / ?WEAPON_GetTotalAmmo@@YAHPAUInstance@@PAG@Z)
// Note: SecuROM VM-obfuscated in retail trl.exe; returns clip + reserve pool.
int WEAPON_GetTotalAmmo(Instance* pWeaponInst, uint16_t* puAmmoPool)
{
    const _WeaponData* data = static_cast<const _WeaponData*>(pWeaponInst->extraData);
    const _WeaponProp* prop = static_cast<const _WeaponProp*>(pWeaponInst->data);
    if ((prop->attr.flags & (1u << WEAPON_FLAG_UNLIMITED_AMMO)) != 0) {
        return -1;
    }
    return static_cast<int>(data->uAmmoClip) + (puAmmoPool != nullptr ? static_cast<int>(*puAmmoPool) : 0);
}

// 0x0054c600 (PDB: 0x0054e600 / ?WEAPON_SetContactCollision@@YAXPAUInstance@@_N@Z)
void WEAPON_SetContactCollision(Instance* pInstance, bool bOn)
{
    for (int seg = 32; seg > 0; --seg) {
        INSTANCE_HideUnhideDrawGroup(pInstance, seg, bOn ? 1 : 0);
    }
}

// 0x0054c670 (PDB: 0x0054e670 / ?WEAPON_Query@@YAIPAUInstance@@I@Z)
unsigned int WEAPON_Query(Instance* instance, unsigned int query)
{
    const _WeaponProp* prop = static_cast<const _WeaponProp*>(instance->data);
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    switch (query) {
    case 0x02u:
        return static_cast<unsigned int>(prop->prop.type);
    case 0x03u:
        return data->state.mode;
    case 0x04u:
        return static_cast<unsigned int>(prop->attr.iHeavyWeaponID);
    case 0x2eu:
        return static_cast<unsigned int>(prop->invProp.iInvSlot);
    case 0x2fu:
        return reinterpret_cast<unsigned int>(&prop->invProp);
    case 0x30u:
        return reinterpret_cast<unsigned int>(&prop->attr);
    case 0x32u:
        if (prop->invProp.uFireType == 2 || prop->invProp.uFireType == 3) {
            return reinterpret_cast<unsigned int>(data->mpProjectile);
        }
        return 0u;
    case 0x33u:
        return reinterpret_cast<unsigned int>(prop->attr.light);
    case 0x34u:
        return reinterpret_cast<unsigned int>(&data->gravData);
    case 0x3fu:
        return reinterpret_cast<unsigned int>(&data->realignData);
    case 0x49u:
        if ((prop->prop.version & 0x2000u) != 0) {
            return 0u;
        }
        return data->bInPickupState ? 1u : 0u;
    case 0x4au:
        return static_cast<unsigned int>(data->uAmmoClip);
    case 0x55u:
        return (instance->LinkParent != nullptr ||
                ((instance->iflags & 0x800u) != 0 && (instance->iflags2 & 0x20000000u) != 0))
            ? 1u
            : 0u;
    case 0x12cu:
        if (prop->analyzerBrief == 0) {
            return 0u;
        }
        return reinterpret_cast<unsigned int>(reinterpret_cast<const char* (*)(int)>(0x004e4050)(static_cast<int>(prop->analyzerBrief)));
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0054c910 (PDB: 0x0054e910 / WEAPON_AddJitter)
void WEAPON_AddJitter(Instance* pInstance, cdc::Vector3* vOrigin, cdc::Vector3* vDir, float fJitterArc)
{
    (void)pInstance;
    if (fJitterArc <= kZeroFloat) {
        return;
    }

    cdc::Vector3 ray = (*vDir) - (*vOrigin);
    const float rayLen = ray.Len3();
    ray.Normalize3();

    const float halfArcRad = (fJitterArc * 0.5f) * kDegToRad;
    const float randAlpha = (static_cast<float>(MATH3D_rand() & 0x7fff) * (1.0f / 32767.0f)) * halfArcRad;
    const float randTheta = static_cast<float>(MATH3D_rand() & 0x7fff) * kRandAngleScale;

    cdc::Vector3 perp;
    cdc::Cross3(&perp, cdc::Vector3::Make(0.0f, 0.0f, 1.0f), ray);
    if (perp.Len3Squared() < 0.0001f) {
        cdc::Cross3(&perp, cdc::Vector3::Make(1.0f, 0.0f, 0.0f), ray);
    }
    perp.Normalize3();

    const cdc::Vector3 tilted = ComputeRotatedRay(ray, perp, randAlpha);
    cdc::Vector3 jittered = ComputeRotatedRay(tilted, ray, randTheta);
    jittered.Normalize3();

    *vDir = (*vOrigin) + jittered * rayLen;
}

// 0x0054cb70 (PDB: 0x0054eb70 / WEAPON_FireProjectile)
void WEAPON_FireProjectile(
    Instance* pInstance,
    const cdc::Vector3* vTargetPos,
    Instance* pTargetInst,
    float fDamage,
    int iDamageType,
    float fInitVel,
    uint8_t launchHeight,
    uint8_t maxZVel,
    bool bAltProjectile)
{
    _WeaponData* data = static_cast<_WeaponData*>(pInstance->extraData);
    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(pInstance->data)->invProp;

    uint16_t splashRad = 0;
    float projGrav = 0.0f;
    float projDelay = 0.0f;
    float trackAccl = 0.0f;
    int16_t projAttach = 0;
    uint16_t projID = 0;

    if (!bAltProjectile) {
        splashRad = invProp->uSplashRadius;
        projGrav = invProp->fProjectileGravity;
        projDelay = invProp->fProjectileDelay;
        trackAccl = invProp->fProjectileTrackingAccel;
        projAttach = invProp->uProjectileAttach;
        projID = invProp->uProjectileID;
    } else {
        splashRad = invProp->uSplashRadius2;
        projGrav = invProp->fProjectileGravity2;
        projDelay = invProp->fProjectileDelay2;
        trackAccl = invProp->fProjectileTrackingAccel2;
        projAttach = invProp->uProjectileAttach2;
        projID = invProp->uProjectileID2;
    }

    data->vTargetPos = *vTargetPos;
    data->fDamage = fDamage;
    data->iDamageType = iDamageType;
    data->bAltProjectile = bAltProjectile;

    if (projDelay > kZeroFloat) {
        data->fProjectileDelay = projDelay;
        if (data->mpProjectile == nullptr) {
            WEAPON_PreLaunchProjectile(pInstance, bAltProjectile);
        }
        return;
    }

    cdc::Vector3 realTargetPos = *vTargetPos;
    CHUCKABLE_FireProjectile(
        pInstance,
        pTargetInst,
        &realTargetPos,
        projID,
        -projAttach,
        fInitVel,
        projGrav,
        static_cast<int>(launchHeight),
        static_cast<int>(maxZVel),
        static_cast<int>(splashRad),
        0,
        fDamage,
        iDamageType,
        false,
        0.0f,
        nullptr,
        trackAccl,
        0,
        0,
        0,
        false);
}

// 0x0054cd00 (PDB: 0x0054ed00 / ?WEAPON_LaunchProjectile@@YAXPAUInstance@@@Z)
void WEAPON_LaunchProjectile(Instance* pInstance)
{
    _WeaponData* data = static_cast<_WeaponData*>(pInstance->extraData);
    Instance* pProjInst = data->mpProjectile;
    if (pProjInst == nullptr) {
        return;
    }

    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(pInstance->data)->invProp;
    cdc::Vector3 vVelocity = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);

    if (data->mpOwner != nullptr) {
        if (data->mpOwner->body != nullptr) {
            vVelocity = data->mpOwner->body->GlobalPointVelocity(pProjInst->position);
        } else {
            vVelocity = data->vTargetPos - pProjInst->position;
        }
    }

    pProjInst->vel = vVelocity;
    (void)invProp;
    CHUCKABLE_LaunchProjectile(pProjInst);
    data->mpProjectile = nullptr;
}

// 0x0054cee0 (PDB: 0x0054eee0 / ?WEAPON_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WEAPON_Process(Instance* instance, GameTracker* gameTracker)
{
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    if (data->fProjectileDelay > kZeroFloat) {
        data->fProjectileDelay -= gameTracker->timeMult;
        if (data->fProjectileDelay <= kZeroFloat) {
            data->fProjectileDelay = 0.0f;
            WEAPON_LaunchProjectile(instance);
        }
    }

    if (data->state.fadeTimer != 0) {
        if (instance->iflags2 & 0x80u) {
            INSTANCE_Post(instance, 0x100019, 0);
        }
    }

    G2EmulationInstancePlayAnimation(instance);
    ObjectProcess(instance, gameTracker);
}

// 0x0054cfa0 (PDB: 0x0054efa0 / WEAPON_TraceFire)
void WEAPON_TraceFire(
    Instance* pInstance,
    STraceFireData* pTraceData,
    cdc::Vector3* pvDir,
    bool bAltProjectile)
{
    const _WeaponProp* pProp = static_cast<const _WeaponProp*>(pInstance->data);
    _WeaponData* pData = static_cast<_WeaponData*>(pInstance->extraData);

    const float projDist = bAltProjectile ? pProp->invProp.fProjectileDistance2 : pProp->invProp.fProjectileDistance;
    cdc::Vector3 vTargetRay = pTraceData->vTargetPos - pTraceData->attackPos;
    const float rayLen = vTargetRay.Len3();
    float rangePct = (projDist > kZeroFloat && rayLen > kZeroFloat) ? (rayLen / projDist) : 0.0f;
    if (rangePct > 1.0f) {
        rangePct = 1.0f;
    }

    *pvDir = vTargetRay;
    if (rayLen > 0.0001f) {
        *pvDir *= (projDist / rayLen);
    }

    PCollideInfo cinfo;
    std::memset(&cinfo, 0, sizeof(cinfo));
    cdc::Vector3 endPos = pTraceData->attackPos + (*pvDir);
    cinfo.endPoint = endPos;
    cinfo.startPoint = pTraceData->attackPos;

    MULTIBODY_LegacyLineProbe(0x472c19a3u, &cinfo, pData->mpOwner);

    if (cinfo.type != 0) {
        pTraceData->vBulletHit = cinfo.endPoint;
        pTraceData->m_hitInstance = static_cast<Instance*>(cinfo.inst);
        pTraceData->iHPrimID = static_cast<int8_t>(cinfo.segment);
        pTraceData->normal = cinfo.worldNormal;
        pTraceData->iHitMaterialType = static_cast<int8_t>(cinfo.collideType);
    } else {
        pTraceData->vBulletHit = endPos;
        pTraceData->vMissPos = endPos;
        pTraceData->m_hitInstance = nullptr;
        pTraceData->iHPrimID = -1;
        pTraceData->iHitMaterialType = -1;
    }

    pTraceData->vLineOfSight = *pvDir;
    (void)rangePct;
}

// 0x0054d390 (PDB: 0x0054f390 / ?WEAPON_FireSingle@@YAXPAUInstance@@PAUSingleFireDataBlock@@@Z)
void WEAPON_FireSingle(Instance* pInstance, SingleFireDataBlock* pSingleFireInputs)
{
    const _WeaponProp* pProp = static_cast<const _WeaponProp*>(pInstance->data);
    _WeaponData* pData = static_cast<_WeaponData*>(pInstance->extraData);

    if (pData->uAmmoClip > 0 && (pProp->attr.flags & (1u << WEAPON_FLAG_UNLIMITED_AMMO)) == 0) {
        --pData->uAmmoClip;
    }

    const int shotCount = std::max(1, static_cast<int>(pProp->attr.bulletsPerShot));
    for (int i = 0; i < shotCount; ++i) {
        cdc::Vector3 targetPos = pSingleFireInputs->vTargetPos;
        if (pProp->invProp.uFireType != 3) {
            WEAPON_AddJitter(pInstance, &pInstance->position, &targetPos, pSingleFireInputs->fJitterAngle);
        }

        if (pProp->invProp.uFireType == 2) {
            const uint16_t speed = pSingleFireInputs->bAltProjectile
                ? pProp->invProp.uProjectileSpeed2
                : pProp->invProp.uProjectileSpeed;
            WEAPON_FireProjectile(
                pInstance,
                &targetPos,
                pSingleFireInputs->targetInst,
                pSingleFireInputs->fDamage,
                pSingleFireInputs->iDamageType,
                static_cast<float>(speed),
                pSingleFireInputs->launchHeight,
                pSingleFireInputs->maxZVel,
                pSingleFireInputs->bAltProjectile);
            return;
        }

        if (pProp->invProp.uFireType == 3) {
            WEAPON_FireProjectile(
                pInstance,
                &targetPos,
                pSingleFireInputs->targetInst,
                pSingleFireInputs->fDamage,
                pSingleFireInputs->iDamageType,
                pSingleFireInputs->fThrowVelocity,
                pSingleFireInputs->launchHeight,
                pSingleFireInputs->maxZVel,
                pSingleFireInputs->bAltProjectile);
            return;
        }

        STraceFireData traceData;
        std::memset(&traceData, 0, sizeof(traceData));
        traceData.vTargetPos = targetPos;
        traceData.attackPos = pInstance->position;

        cdc::Vector3 rayDir;
        WEAPON_TraceFire(pInstance, &traceData, &rayDir, pSingleFireInputs->bAltProjectile);

        if (traceData.m_hitInstance != nullptr) {
            const float dist = (traceData.vBulletHit - traceData.attackPos).Len3();
            float damage = pSingleFireInputs->fDamage;
            int damageType = pSingleFireInputs->iDamageType;
            if (pProp->attr.fFarDamageDist > kZeroFloat && dist > pProp->attr.fFarDamageDist) {
                damage = pProp->attr.fFarDamage;
                damageType = static_cast<int>(pProp->attr.eFarDamageType);
            }

            const int hitData = SetMonsterHitData(
                pData->mpOwner,
                pInstance,
                nullptr,
                damage,
                0,
                0,
                nullptr,
                -1,
                damageType,
                static_cast<int>(pProp->invProp.iInvSlot),
                -1,
                0,
                &traceData.vBulletHit,
                nullptr,
                traceData.iHPrimID,
                -1,
                static_cast<DamageCategory>(0),
                &traceData.attackPos,
                pSingleFireInputs->bHeadshot);
            INSTANCE_Post(traceData.m_hitInstance, 0x1000000, hitData);

            const int strikeData = SetObjectBulletStrikeData(traceData.m_hitInstance, traceData.vBulletHit);
            INSTANCE_Post(pInstance, 0x800121, strikeData);
        } else {
            const int missData = SetObjectTargetMissedData(pInstance, traceData.vMissPos);
            INSTANCE_Post(pInstance, 0x800122, missData);
        }
    }

    if (pData->mpOwner != nullptr) {
        const int posData = SetPositionDataV4f(&pInstance->position);
        ENEMY_BroadcastAlarm(nullptr, 0x800105, posData);
    }
}

// 0x0054da80 (PDB: 0x0054fa80 / WEAPON_Default)
// Note: SecuROM VM-obfuscated in retail trl.exe; shares common message handling with RBWEAPON_Default.
Message* WEAPON_Default(Instance* instance, Message* message)
{
    bool handled = false;
    Message* ret = WEAPON_HandleCommonDefaultMessage(instance, message, &handled);
    return handled ? nullptr : ret;
}

// 0x0054ddf0 (PDB: 0x0054fdf0 / WEAPON_Fall)
Message* WEAPON_Fall(Instance* instance, Message* message)
{
    const _WeaponProp* prop = static_cast<const _WeaponProp*>(instance->data);
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    switch (message->ID) {
    case 0x100001u: {
        DetachFromParentForDrop(instance);
        OBJ_TurnOnCollision(instance, 7);
        COLLIDE_ResetCollisionFlag(instance, 0x20, 0x20);
        instance->accl.z = -3.0f;
        instance->cachedFace = nullptr;
        instance->cachedFaceTerrainGroup = nullptr;
        instance->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        data->state.mode = (data->state.mode & ~0x1000u) | 0x4u;
        data->realignData.upAxis = static_cast<int>(prop->invProp.fRealignUp);
        data->realignData.flatAxis = static_cast<int>(prop->invProp.fRealignFlat);
        data->realignData.length = prop->invProp.fLength;
        data->realignData.steps = 5.0f;
        data->realignData.step = 0.0f;
        data->mpOwner = nullptr;
        WEAPON_PlayAnimIfNeeded(instance, data, static_cast<int>(prop->invProp.iIdleAnim));
        data->bInPickupState = true;
        return nullptr;
    }

    case 0x100004u:
        data->bInPickupState = false;
        return nullptr;

    case 0x100019u:
        if ((data->state.mode & 0x200000u) != 0) {
            data->realignData.upAxis = static_cast<int>(prop->invProp.fRealignUp);
            data->realignData.flatAxis = static_cast<int>(prop->invProp.fRealignFlat);
            data->realignData.length = prop->invProp.fLength;
            data->realignData.steps = 5.0f;
            data->realignData.step = 0.0f;
            OBJ_TurnOffCollision(instance, 7);
            OBJ_SwitchState(instance, WEAPON_Idle, 0);
            data->state.mode = (data->state.mode & ~0x4u) | 0x1000u;
            if ((data->state.mode & 0x4u) == 0) {
                return nullptr;
            }
        } else if ((data->state.mode & 0x4u) == 0) {
            return nullptr;
        }
        PhysicsMove(instance, &instance->position, s_timeScale);
        return nullptr;

    case 0x4000001u:
        instance->accl.z = -3.0f;
        data->state.mode |= 0x4u;
        OBJ_Realign(instance);
        data->state.mode &= ~0x1000u;
        {
            const float diff = instance->position.z - instance->rotation.z;
            if (diff <= 1.0f && diff >= -1.0f && instance->vel.z < kNegativeThirty) {
                INSTANCE_Post(instance, 0x4010008, 0);
            }
        }
        return nullptr;

    case 0x4000004u:
        OBJ_TurnOffCollision(instance, 7);
        return nullptr;

    case 0x4010008u:
        if ((data->state.mode & 0x4u) != 0) {
            return nullptr;
        }
        instance->vel.x = 0.0f;
        instance->accl.z = 0.0f;
        data->state.mode = (data->state.mode & ~0x4u) | 0x201000u;
        instance->initialPos = instance->position;
        if (prop->invProp.iLandAnim != -1) {
            G2EmulationInstanceSetMode(instance, 0, 1);
            G2EmulationInstanceSetAnimation(instance, 0, static_cast<int>(prop->invProp.iLandAnim), 0, 0);
            data->state.mode &= ~0x100000u;
            data->iCurrentAnim = prop->invProp.iLandAnim;
        }
        return nullptr;

    case 0x800008u:
        return nullptr;

    default:
        return WEAPON_Default(instance, message);
    }
}

// 0x0054e1b0 (PDB: 0x005501b0 / WEAPON_Idle)
Message* WEAPON_Idle(Instance* instance, Message* message)
{
    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(instance->data)->invProp;
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    switch (message->ID) {
    case 0x100001u:
        WEAPON_PlayAnimIfNeeded(instance, data, static_cast<int>(invProp->iIdleAnim));
        data->state.mode &= ~0x1000u;
        data->bInPickupState = true;
        return nullptr;

    case 0x100004u:
        data->bInPickupState = false;
        return nullptr;

    case 0x100019u:
        if ((data->state.mode & 0x200000u) != 0) {
            OBJ_Realign(instance);
        }
        if ((data->state.mode & 0x100000u) != 0 && invProp->iIdleAnim != -1) {
            const int curAnim = G2EmulationInstanceQueryAnimation(instance, 0);
            if (curAnim == static_cast<int>(invProp->iUseAnim) || curAnim == static_cast<int>(invProp->iUseAnim2)) {
                G2EmulationInstanceSetMode(instance, 0, 1);
                G2EmulationInstanceSetAnimation(instance, 0, static_cast<int>(invProp->iIdleAnim), 0, 0);
                data->state.mode &= ~0x100000u;
                data->iCurrentAnim = invProp->iIdleAnim;
            }
        }
        return nullptr;

    case 0x200002u:
        OBJ_TurnOffCollision(instance, message->Data);
        return nullptr;

    case 0x200003u:
        OBJ_TurnOnCollision(instance, message->Data);
        return nullptr;

    case 0x20000bu:
        COLLIDE_SegmentCollisionOn(instance, message->Data);
        return nullptr;

    case 0x20000cu:
        COLLIDE_SegmentCollisionOff(instance, message->Data);
        return nullptr;

    case 0x800002u: {
        if (instance->LinkParent != nullptr) {
            INSTANCE_UnlinkFromParent(instance);
        }
        const int* attachParams = reinterpret_cast<const int*>(message->Data);
        data->mpOwner = reinterpret_cast<Instance*>(attachParams[4]);
        INSTANCE_DynamicLinkToParentMarker(instance, data->mpOwner, attachParams[3]);
        OBJ_SwitchState(instance, WEAPON_Owned, 0);
        ENEMY_RemoveFromDropObjectTracker(instance);
        return nullptr;
    }

    case 0x80004bu:
        if (invProp->iIdleAnim != -1) {
            WEAPON_PlayAnimIfNeeded(instance, data, static_cast<int>(invProp->iIdleAnim));
        }
        data->mpOwner = reinterpret_cast<Instance*>(message->Data);
        return nullptr;

    case 0x4000001u:
        OBJ_SwitchState(instance, WEAPON_Fall, 0);
        return nullptr;

    case 0x4010008u:
        return nullptr;

    default:
        return WEAPON_Default(instance, message);
    }
}

// 0x0054e440 (PDB: 0x00550440 / WEAPON_Owned)
Message* WEAPON_Owned(Instance* instance, Message* message)
{
    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(instance->data)->invProp;
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    switch (message->ID) {
    case 0x100001u:
        WEAPON_PlayAnimIfNeeded(instance, data, static_cast<int>(invProp->iIdleAnim));
        data->state.mode |= 0x1000u;
        return nullptr;

    case 0x100019u:
        if ((data->state.mode & 0x200000u) != 0) {
            OBJ_Realign(instance);
        }
        if ((data->state.mode & 0x100000u) != 0 && invProp->iIdleAnim != -1) {
            const int curAnim = G2EmulationInstanceQueryAnimation(instance, 0);
            if (curAnim == static_cast<int>(invProp->iUseAnim) || curAnim == static_cast<int>(invProp->iUseAnim2)) {
                G2EmulationInstanceSetMode(instance, 0, 1);
                G2EmulationInstanceSetAnimation(instance, 0, static_cast<int>(invProp->iIdleAnim), 0, 0);
                data->state.mode &= ~0x100000u;
                data->iCurrentAnim = invProp->iIdleAnim;
            }
        }
        return nullptr;

    case 0x200002u:
        OBJ_TurnOffCollision(instance, message->Data);
        return nullptr;

    case 0x200003u:
        OBJ_TurnOnCollision(instance, message->Data);
        return nullptr;

    case 0x200005u:
        WEAPON_SetContactCollision(instance, false);
        return nullptr;

    case 0x200006u:
        WEAPON_SetContactCollision(instance, true);
        return nullptr;

    case 0x20000bu:
        COLLIDE_SegmentCollisionOn(instance, message->Data);
        return nullptr;

    case 0x20000cu:
        COLLIDE_SegmentCollisionOff(instance, message->Data);
        return nullptr;

    case 0x800002u:
        return nullptr;

    case 0x800003u: {
        if (instance->LinkParent != nullptr) {
            INSTANCE_UnlinkFromParent(instance);
        }
        const int* attachParams = reinterpret_cast<const int*>(message->Data);
        INSTANCE_DynamicLinkToParentMarker(instance, data->mpOwner, attachParams[3]);
        return nullptr;
    }

    case 0x800008u: {
        if (instance->LinkParent != nullptr) {
            instance->iflags |= 0x4000000u;
            const cdc::Matrix& linkMat = instance->LinkParent->matrix[instance->ParentLinkNode];
            instance->initialPos = cdc::Vector3::Make(linkMat.col3.x, linkMat.col3.y, linkMat.col3.z);
        }
        HPrim* prim = reinterpret_cast<HPrim*>(INSTANCE_Query(instance, 0x31u));
        if (prim != nullptr) {
            prim->hpFlags &= 0xfffffffdu;
        }
        if (message->Data == 2) {
            OBJ_SwitchState(instance, WEAPON_Owned, 0);
            data->state.mode = (data->state.mode & ~0x90u) | 0x1000u;
            instance->accl.z = 0.0f;
            OBJ_TurnOffCollision(instance, 7);
        } else {
            OBJ_SwitchState(instance, WEAPON_Fall, 0);
        }
        if ((message->Data & 1) != 0) {
            data->state.mode |= 0x2000000u;
            data->state.fadeTimer = (invProp->fFadeTime > kZeroFloat) ? static_cast<int>(invProp->fFadeTime) : 0;
        }
        if (data->mpOwner != nullptr) {
            INSTANCE_Query(data->mpOwner, 1);
            if ((static_cast<uint32_t>(INSTANCE_Query(data->mpOwner, 1)) & 0x300u) != 0) {
                data->uAmmoClip = static_cast<const _WeaponProp*>(instance->data)->attr.uClipSize;
            }
        }
        ENEMY_ReplaceOldestInDropObjectTracker(instance);
        return nullptr;
    }

    case 0x800127u:
        WEAPON_Reload(instance, reinterpret_cast<uint16_t*>(message->Data));
        return nullptr;

    case 0x4000001u:
        OBJ_SwitchState(instance, WEAPON_Fall, 0);
        return nullptr;

    case 0x4010008u:
        return nullptr;

    default:
        return WEAPON_Default(instance, message);
    }
}

// 0x0054e7e0 (PDB: 0x005507e0 / ?WEAPON_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WEAPON_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000u) != 0) {
        ENEMY_RemoveFromDropObjectTracker(instance);
        return;
    }

    const _WeaponProp* prop = static_cast<const _WeaponProp*>(instance->data);
    _WeaponData* data = static_cast<_WeaponData*>(cdc::Alloc::Default()->Alloc(sizeof(_WeaponData), cdc::kMemTagDefault));
    instance->extraData = data;
    std::memset(data, 0, sizeof(_WeaponData));

    OBJ_SwitchState(instance, WEAPON_Owned, 0);
    OBJ_TurnOffCollision(instance, 7);
    OBJ_CollideOnlyWithSpheresAndBoxes(instance);
    WEAPON_InitCommonData(instance, data, prop, static_cast<int>(prop->invProp.iIdleAnim), false);
}
