#include "game/Objects/gear.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Objects/chuckable.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/camera/camera.h"
#include "game/camera/cameralook.h"
#include "game/g2/emulateg2.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include <cmath>
#include <cstring>

struct Font;
struct RigidBodyProp;
struct SoundContact;

namespace {
constexpr float kTwoPiF = 6.283185307179586f;
constexpr float kHalfPiF = 1.5707963267948966f;
constexpr int kGearDisplayFramesInit = 15;
constexpr float kGearPrintY = 400.0f;

float WrapAngleZeroToTwoPi(float angle)
{
    float wrapped = std::fmod(angle, kTwoPiF);
    if (wrapped < 0.0f) {
        wrapped += kTwoPiF;
    }
    return wrapped;
}
} // namespace

// External globals
extern Instance* s_playerInstance;     // 0x010e52bc (PDB: 0x010e646c)
extern float s_timeScale;              // 0x010e53d8
extern Player* gPlayer;                // 0x0111707c (PDB: 0x0111822c)
extern Camera theCamera;               // 0x010fc5a0 (PDB: 0x010fd7a0)
extern uint32_t g_gameFlags;           // 0x00f128c0 (gameTrackerX.gameFlags; 0x10000 = unlimited ammo/gear)
extern uint32_t g_uiDisplayFlags;      // 0x010e5370 (0x80000000 = binoculars RAD mode)
extern Font* g_mainFont;               // 0x0107f5c0
extern uint32_t* g_binocSfxTable;      // 0x0115073c (+0x14 activate SFX, +0x18 deactivate SFX)

// External subsystem helpers
// 0x004323e0 (PDB: 0x004336d0 / ?PrintCentered@Font@@QAEXPBDM_N@Z)
extern void FONT_PrintCentered(Font* font, const char* text, float y, bool shadowed);
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x00455430 (PDB: 0x00456a70 / ?INSTANCE_GetFromHandle@@YAPAUBaseInstance@@PAUInstanceHandle@@@Z)
extern BaseInstance* INSTANCE_GetFromHandle(InstanceHandle* handle);
// 0x00455450 (PDB: 0x00456a90 / ?INSTANCE_SetHandle@@YAXPAUInstanceHandle@@PAUBaseInstance@@@Z)
extern void INSTANCE_SetHandle(InstanceHandle* handle, BaseInstance* instance);
// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
extern void INSTANCE_UnlinkFromParent(BaseInstance* instance);
// 0x004567c0 (PDB: 0x00457e80 / ?INSTANCE_KillInstance@@YAXPAUInstance@@@Z)
extern void INSTANCE_KillInstance(Instance* instance);
// 0x00456ad0 (PDB: 0x004581a0 / ?INSTANCE_DynamicLinkToParentMarker@@YAXPAUInstance@@0H@Z)
extern void INSTANCE_DynamicLinkToParentMarker(Instance* child, Instance* parent, int markerID);
// 0x00458750 (PDB: 0x00459dd0 / ?INSTANCE_BirthObject@@YAPAUInstance@@PAU1@PAUObject@@HH@Z)
extern Instance* INSTANCE_BirthObject(Instance* parent, Object* obj, int modelNum, int flag);
// 0x0045aaa0 (PDB: 0x0045b0d0 / ?LIGHT_KillDynamicLightInstanceFadeout@@YAXPAUBaseInstance@@H@Z)
extern void LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* instance, int fadeFrames);
// 0x00461f40 (PDB: 0x00463730 / ?OBTABLE_FindObject@@YAPAUObject@@G@Z)
extern Object* OBTABLE_FindObject(uint16_t objectID);
// 0x004ac8d0 (PDB: 0x004ae470 / ?ENEMY_RemoveFromDropObjectTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveFromDropObjectTracker(Instance* instance);
// 0x004de8b0 (PDB: 0x004e0110 / ?G2EmulationInstanceSetAnimation@@YAXPAUInstance@@HHHH@Z)
extern void G2EmulationInstanceSetAnimation(Instance* instance, int section, int anim, int frame, int speed);
// 0x004dea10 (PDB: 0x004e0270 / ?G2EmulationInstanceSetMode@@YAXPAUInstance@@HH@Z)
extern void G2EmulationInstanceSetMode(Instance* instance, int section, int mode);
// 0x004debd0 (PDB: 0x004e0440 / ?G2EmulationInstanceInitSection@@YAXPAUInstance@@HHH@Z)
extern void G2EmulationInstanceInitSection(Instance* instance, int section, int anim, int firstSeg);
// 0x004dec00 (PDB: 0x004e0470 / ?G2EmulationInstanceSetTotalSections@@YAXPAUInstance@@H@Z)
extern void G2EmulationInstanceSetTotalSections(Instance* instance, int count);
// 0x004dec50 (PDB: 0x004e04c0 / ?G2EmulationInstanceSetCallback@@YAXPAUInstance@@HP6AHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z2@Z)
extern void G2EmulationInstanceSetCallback(
    Instance* instance,
    int section,
    int (*callback)(AnimProcessor*, int, G2AnimCallbackMsg, int, int, void*),
    void* callbackData);
// 0x004dedc0 (PDB: 0x004e0630 / ?G2EmulationInstancePlayAnimation@@YAXPAUInstance@@@Z)
extern void G2EmulationInstancePlayAnimation(Instance* instance);
// 0x00531800 (PDB: 0x005334e0 / ?OBJ_CheckObjectFamily@@YAHPAUObject@@G@Z)
extern int OBJ_CheckObjectFamily(Object* object, uint16_t family);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531a00 (PDB: 0x005336e0 / OBJ_TurnOffCollision)
extern void OBJ_TurnOffCollision(Instance* instance, int mask);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x00532a40 (PDB: 0x005346f0 / ?ObjectProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
extern void ObjectProcess(Instance* instance, GameTracker* gameTracker);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x005a1d00 (PDB: 0x005a45d0 / ?playerInvUpdateUIGearAmmo@@YAXXZ)
extern void playerInvUpdateUIGearAmmo(void);
// 0x005c5530 (PDB: 0x005c7430 / ?DYNSFX_StartSfx@@YAXI@Z)
extern void DYNSFX_StartSfx(unsigned int sfxID);

// Module globals (gear.obj)
// PDB: 0x00f199c8 / Retail: 0x00f17030
_GearFunctions GEAR_FUNC[7] = {
    { "",                GEAR_Process,           GEAR_Default,           GEAR_Query },
    { "Binoculars",      GEAR_BinocularsProcess, GEAR_BinocularsMessage, nullptr },
    { "Flare",           nullptr,                GEAR_FlareMessage,      nullptr },
    { "Healthpack",      nullptr,                GEAR_HealthPackMessage, nullptr },
    { "Grappling Gun",   nullptr,                GEAR_GrappleMessage,    nullptr },
    { "Sticky Bomb",     GEAR_StickyBombProcess, GEAR_StickyBombMessage, nullptr },
    { "Electronic Tool", nullptr,                nullptr,                nullptr },
};

// PDB / Retail: 0x011162e8
InstanceHandle sGearStickyBombs[5] = {};
// PDB / Retail: 0x01116310
InstanceHandle sGearFlares[2] = {};
// PDB / Retail: 0x01116320
int sFlareIndex = 0;
// PDB / Retail: 0x01116324
int sStickyBombIndex = 0;
// PDB / Retail: 0x01116328
int gear_display_frames = 0;

namespace {

// Play an animation only if valid (`> -1` as signed char), clearing the AnimFinished bit (0x100000).
void GEAR_PlayAnim(Instance* instance, _GearData* data, int8_t anim, bool loop)
{
    if (static_cast<int>(anim) <= -1) {
        return;
    }

    data->iCurrentAnim = anim;
    data->state.mode &= ~0x100000u;
    if (loop) {
        OBJ_PlayAnimLoop(instance, static_cast<uint8_t>(anim));
    } else {
        OBJ_PlayAnimOnce(instance, static_cast<uint8_t>(anim));
    }
}

void GEAR_CreatePickupRigidBody(Instance* instance, const _GearProp* prop)
{
    if (prop->rigidBodyProp == nullptr || instance->object == nullptr || (instance->object->oflags2 & 0x200000u) == 0) {
        return;
    }

    MULTIBODY_CreateBodyFromModel(instance, 0, prop->rigidBodyProp, nullptr);
    Body* body = instance->body;
    if (body != nullptr) {
        for (Geometry* geom = body->GetFirstGeometry(); geom != nullptr; geom = body->GetNextGeometry(geom)) {
            geom->SetCategory(9);
            geom->SetFlags(0x1f);
        }
        body->WakeUp();
    }
}

void GEAR_KillHandleInstance(InstanceHandle* handle, bool clearHandle)
{
    BaseInstance* inst = INSTANCE_GetFromHandle(handle);
    if (inst != nullptr && (inst->iflags & 0x400000u) == 0) {
        INSTANCE_KillInstance(static_cast<Instance*>(inst));
    }
    if (clearHandle) {
        INSTANCE_SetHandle(handle, nullptr);
    }
}

bool GEAR_TryUseQuantity(_GearData* data, const _GearProp* prop)
{
    if (data->quantityCurrent == 0 && (g_gameFlags & 0x10000u) == 0) {
        return false;
    }

    data->refreshFrames = static_cast<float>(prop->refreshFrames);
    if (data->quantityCurrent > 0) {
        --data->quantityCurrent;
    }
    return true;
}

} // namespace

// 0x0052ce80 (PDB: 0x0052eb30 / ?GEAR_Query@@YAIPAUInstance@@I@Z)
unsigned int GEAR_Query(Instance* instance, unsigned int query)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);
    const _InvItemProp* invProp = &prop->invProp;

    if (prop->gearCodeIdentity < 7) {
        auto queryFn = GEAR_FUNC[prop->gearCodeIdentity].queryFunc;
        if (queryFn != nullptr && queryFn != &GEAR_Query) {
            return queryFn(instance, query);
        }
    }

    switch (query) {
    case 0x2f:
        return reinterpret_cast<unsigned int>(invProp);

    case 0x32:
        if (invProp != nullptr && (invProp->uFireType == 2 || invProp->uFireType == 3)) {
            return reinterpret_cast<unsigned int>(INSTANCE_GetFromHandle(&data->relatedInstance));
        }
        return 0;

    case 0x49:
        return data->bInPickupState ? 1u : 0u;

    case 0x4a:
        return static_cast<unsigned int>(static_cast<int>(data->quantityCurrent));

    case 0x55:
        if (instance->LinkParent != nullptr ||
            ((instance->iflags & 0x800u) != 0 && (instance->iflags2 & 0x20000000u) != 0)) {
            return 1;
        }
        return 0;

    case 0x91:
        return static_cast<unsigned int>(static_cast<int>(invProp->iUseAnim));

    case 0x128:
        return (data->refreshFrames > 0.0f) ? 1u : 0u;

    case 0x129:
        return ((data->flags & 0xd300u) != 0) ? 1u : 0u;

    case 0x12b:
        if ((prop->flags & 0x4000u) != 0) {
            return static_cast<unsigned int>(static_cast<int>(data->fToggleCharge * 100.0f));
        }
        return 0;

    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0052d0c0 (PDB: 0x0052ed70 / ?GEAR_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GEAR_Process(Instance* instance, GameTracker* gameTracker)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    if (instance->body != nullptr && instance->body->IsSleeping() && data->iLastCollCat == 0) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }

    if (data->refreshFrames > 0.0f) {
        if (data->refreshFrames > s_timeScale) {
            data->refreshFrames -= s_timeScale;
        } else {
            data->refreshFrames = 0.0f;
        }
    }

    if (gear_display_frames > 0 && gPlayer != nullptr &&
        static_cast<int>(prop->invProp.iInvSlot) == static_cast<int>(gPlayer->iCurItem)) {
        FONT_PrintCentered(g_mainFont, GEAR_FUNC[prop->gearCodeIdentity].name, kGearPrintY, false);
        --gear_display_frames;
    }

    if (prop->gearCodeIdentity < 7) {
        auto procFn = GEAR_FUNC[prop->gearCodeIdentity].processFunc;
        if (procFn != nullptr && procFn != &GEAR_Process) {
            procFn(instance, gameTracker);
        }
    }

    if ((prop->flags & 0x4000u) != 0) {
        if ((data->flags & 0x4000u) != 0) {
            if (prop->iToggleDrainTime > 0) {
                data->fToggleCharge -= gameTracker->timeMult / static_cast<float>(prop->iToggleDrainTime);
                if (data->fToggleCharge <= 0.0f) {
                    data->fToggleCharge = 0.0f;
                    INSTANCE_Post(instance, 0x800124, 0);
                }
            }
        } else if (data->fToggleCharge < 1.0f && prop->iToggleChargeTime > 0) {
            data->fToggleCharge += gameTracker->timeMult / static_cast<float>(prop->iToggleChargeTime);
            if (data->fToggleCharge >= 1.0f) {
                data->fToggleCharge = 1.0f;
            }
        }
    }

    INSTANCE_Post(instance, 0x100019, 0);

    if ((data->state.mode & 0x100000u) == 0) {
        G2EmulationInstancePlayAnimation(instance);
    } else if (data->iCurrentAnim == prop->invProp.iDestructAnim) {
        INSTANCE_KillInstance(instance);
    }

    ObjectProcess(instance, gameTracker);
}

// 0x0052d2a0 (PDB: 0x0052ef50 / GEAR_ThrowProjectile)
// Retail binary wraps this entry with a SecuROM anti-tamper VM stub (`jmp *0x1bf5ae8`) that reads
// `data->pOwnerInst`'s active inventory attach/aim segment (`bSegmentFromPlayer`) and routes
// through `CHUCKABLE_FireProjectile` / player detach helpers.
Instance* GEAR_ThrowProjectile(
    Instance* instance,
    int bSegmentFromPlayer,
    cdc::Vector3* pDir,
    float fSpeed,
    float fDamage,
    int iDamageType,
    float fLifetime,
    int iWeapon)
{
    (void)bSegmentFromPlayer;
    if (instance == nullptr || pDir == nullptr) {
        return nullptr;
    }

    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);
    const _InvItemProp* invProp = &prop->invProp;

    return CHUCKABLE_FireProjectile(
        data->pOwnerInst,
        instance,
        pDir,
        invProp->iReadyAttachR,
        invProp->uProjectileID,
        fSpeed,
        invProp->fProjectileGravity,
        iDamageType,
        invProp->uSplashRadius,
        invProp->uThrowEnergy,
        invProp->uThrowAngle,
        fDamage,
        static_cast<int>(invProp->uFireType),
        false,
        fLifetime,
        nullptr,
        invProp->fProjectileTrackingAccel,
        static_cast<int16_t>(iWeapon),
        -1,
        -1,
        invProp->uFireType == 2);
}

// 0x0052d3a0 (PDB: 0x0052f050 / GEAR_StickyBombProcess)
void GEAR_StickyBombProcess(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    if (data->gearSpecificFloat > 0.0f) {
        data->gearSpecificFloat -= s_timeScale;
        if (data->gearSpecificFloat <= 0.0f) {
            data->gearSpecificFloat = 0.0f;
        }
    }
}

// 0x0052d3e0 (PDB: 0x0052f090 / GEAR_BinocularsProcess)
void GEAR_BinocularsProcess(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    Instance* prevTarget = static_cast<Instance*>(INSTANCE_GetFromHandle(&data->relatedInstance));
    Instance* newTarget = nullptr;

    if ((data->flags & 0x0200u) != 0) {
        cdc::Vector3 ray = cdc::Vector3::Make(0.0f, prop->gearSpecificValue, 0.0f, 0.0f);
        cdc::Quat camQuat(theCamera.core.Rotation);
        ray = camQuat.Rotate(ray);

        PCollideInfo cinfo;
        std::memset(&cinfo, 0, sizeof(cinfo));
        cinfo.startPoint = theCamera.targetPos;
        cinfo.endPoint = theCamera.targetPos + ray;
        cinfo.collideType = 0x0f;
        cinfo.instance = instance;

        MULTIBODY_LegacyLineProbe(0x85ac1983u, &cinfo, data->pOwnerInst);

        if (cinfo.type == 1 || cinfo.type == 5 || cinfo.type == 10) {
            BaseInstance* hitInst = cinfo.inst;
            if ((hitInst->iflags & 0x400000u) != 0) {
                hitInst = hitInst->owner;
            }
            newTarget = static_cast<Instance*>(hitInst);
        }

        if (newTarget != prevTarget) {
            data->flags &= ~0x0100u;
            INSTANCE_SetHandle(&data->relatedInstance, newTarget);
            if (prevTarget != nullptr) {
                INSTANCE_Post(prevTarget, 0x40084, 0);
            }
            if (newTarget != nullptr) {
                INSTANCE_Post(newTarget, 0x40084, 1);
            }
        }
    } else if (prevTarget != nullptr) {
        INSTANCE_Post(prevTarget, 0x40084, 0);
        INSTANCE_SetHandle(&data->relatedInstance, nullptr);
    }
}

// 0x0052d5b0 (PDB: 0x0052f260 / GEAR_LaunchProjectile)
Instance* GEAR_LaunchProjectile(
    Instance* instance,
    const cdc::Vector3* rvTargetPos,
    Instance* target,
    float fSpeed,
    float fDamage,
    int16_t iDamageType,
    float fLifetime,
    int iLeadTargetID)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    const _InvItemProp* invProp = &prop->invProp;
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    if (invProp->uFireType != 2) {
        return nullptr;
    }

    cdc::Vector3 delta = *rvTargetPos - instance->position;
    float distSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    float distRatio = std::sqrt(distSq) / invProp->fProjectileDistance;

    cdc::Vector3 clampedTarget = *rvTargetPos;
    if (distRatio > 1.0f) {
        clampedTarget = instance->position + (delta / distRatio);
    }

    int launchMarker = static_cast<int>(invProp->uProjectileAttach);
    if (invProp->iInvSlot == 2) {
        if ((gPlayer->uCombatFlags & 0x800u) != 0 && data->pOwnerInst != nullptr &&
            data->pOwnerInst->animComponent != nullptr &&
            data->pOwnerInst->animComponent->mAnimProcessor != nullptr &&
            (data->pOwnerInst->animComponent->mAnimProcessor->mFlags & 0x2000u) == 0) {
            launchMarker = -static_cast<int>(invProp->iReadyAttachL);
        } else {
            launchMarker = -static_cast<int>(invProp->iReadyAttachR);
        }
    }

    // Retail calls CHUCKABLE_FireProjectile with `launchMarker` in slot 4 (`objectId`) and
    // `uProjectileID` in slot 5 (`modelIndex`), passing `target` in slot 16 (`fixedDir` in chuckable.h).
    (void)iDamageType;
    Instance* projectile = CHUCKABLE_FireProjectile(
        data->pOwnerInst,
        instance,
        &clampedTarget,
        launchMarker,
        static_cast<int>(invProp->uProjectileID),
        fSpeed,
        invProp->fProjectileGravity,
        static_cast<int>(iDamageType),
        static_cast<int>(invProp->uSplashRadius),
        static_cast<int>(invProp->uThrowEnergy),
        static_cast<int>(invProp->uThrowAngle),
        fDamage,
        static_cast<int>(invProp->uFireType),
        false,
        fLifetime,
        reinterpret_cast<cdc::Vector3*>(target),
        invProp->fProjectileTrackingAccel,
        static_cast<int16_t>(iLeadTargetID),
        -1,
        -1,
        invProp->uFireType == 2);

    INSTANCE_SetHandle(&data->relatedInstance, projectile);
    return projectile;
}

// 0x0052d720 (PDB: 0x0052f3d0 / GEAR_Default)
Message* GEAR_Default(Instance* instance, Message* message)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    switch (message->ID) {
    case 0x40017:
        instance->iflags |= 0x20u;
        return nullptr;

    case 0x40070:
    case 0x800127: {
        data->quantityCurrent = static_cast<int16_t>(
            data->quantityCurrent + prop->quantityPickup);
        if (data->quantityCurrent > prop->quantityMax) {
            data->quantityCurrent = prop->quantityMax;
        }
        playerInvUpdateUIGearAmmo();
        return nullptr;
    }

    case 0x40075:
        if (message->Data == 0) {
            data->flags &= ~0x4200u;
        } else {
            gear_display_frames = kGearDisplayFramesInit;
        }
        return nullptr;

    case 0x40076: {
        int16_t qty = static_cast<int16_t>(message->Data);
        if (qty != 0) {
            if (qty > prop->quantityMax) {
                qty = prop->quantityMax;
            }
            data->quantityCurrent = qty;
            playerInvUpdateUIGearAmmo();
        }
        return nullptr;
    }

    case 0x800002: {
        const int* attachParams = reinterpret_cast<const int*>(message->Data);
        if (instance->LinkParent != nullptr) {
            INSTANCE_UnlinkFromParent(instance);
        }
        data->pOwnerInst = reinterpret_cast<Instance*>(attachParams[4]);
        INSTANCE_DynamicLinkToParentMarker(instance, data->pOwnerInst, attachParams[3]);
        if (data->pOwnerInst != nullptr && (INSTANCE_Query(data->pOwnerInst, 1) & 0x300u) != 0) {
            data->quantityCurrent = -1;
        }
        if (instance->body != nullptr) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        GEAR_PlayAnim(instance, data, prop->invProp.iIdleAnim, true);
        data->bInPickupState = false;
        ENEMY_RemoveFromDropObjectTracker(instance);
        return nullptr;
    }

    case 0x800003: {
        const int* attachParams = reinterpret_cast<const int*>(message->Data);
        if (instance->LinkParent != nullptr) {
            INSTANCE_UnlinkFromParent(instance);
        }
        INSTANCE_DynamicLinkToParentMarker(instance, data->pOwnerInst, attachParams[3]);
        return nullptr;
    }

    case 0x800008: {
        INSTANCE_UnlinkFromParent(instance);
        instance->iflags2 &= ~0x40u;
        if (data->pOwnerInst != nullptr) {
            if ((INSTANCE_Query(data->pOwnerInst, 1) & 0x300u) != 0) {
                data->quantityCurrent = prop->quantityPickup;
            }
            data->pOwnerInst = nullptr;
        }
        GEAR_PlayAnim(instance, data, prop->invProp.iLandAnim, false);
        GEAR_CreatePickupRigidBody(instance, prop);
        data->bInPickupState = true;
        return nullptr;
    }

    case 0x800021:
        instance->iflags2 &= ~0x2u;
        instance->iflags &= ~0x800u;
        return nullptr;

    case 0x800022:
        instance->iflags2 |= 0x2u;
        instance->iflags |= 0x800u;
        return nullptr;

    case 0x800083: {
        Body* body = instance->body;
        if (body == nullptr) {
            return nullptr;
        }
        const cdc::Vector3* forceData = reinterpret_cast<const cdc::Vector3*>(message->Data);
        cdc::Vector3 bodyPos;
        if (!forceData[0].IsZero3()) {
            bodyPos = forceData[0];
        } else {
            bodyPos = body->GetPosition();
        }
        body->WakeUp();
        if (!forceData[1].IsZero3()) {
            body->AddForce(forceData[1], bodyPos);
        }
        if (!forceData[2].IsZero3()) {
            body->AddForce(forceData[2], bodyPos);
        }
        if (!forceData[3].IsZero3()) {
            body->AddTorque(forceData[3]);
        }
        return nullptr;
    }

    case 0x80008c:
        data->iLastCollCat = static_cast<int8_t>(message->Data);
        return nullptr;

    case 0x8000b0: {
        Body* body = instance->body;
        if (body == nullptr) {
            return nullptr;
        }
        const cdc::Vector3* velIn = reinterpret_cast<const cdc::Vector3*>(message->Data);
        cdc::Vector3 scaledVel(*velIn);
        scaledVel *= (1.0f / 30.0f);
        body->SetLinearVelocity(scaledVel);
        return nullptr;
    }

    case 0x8000b1: {
        Body* body = instance->body;
        if (body == nullptr) {
            return nullptr;
        }
        if (message->Data != 0) {
            body->WakeUp();
        } else {
            body->PutToSleep();
        }
        return nullptr;
    }

    case 0x800120: {
        if (data->refreshFrames > 0.0f) {
            return nullptr;
        }
        if (data->quantityCurrent == 0 && (g_gameFlags & 0x10000u) == 0) {
            return nullptr;
        }
        if ((prop->flags & 0x4000u) != 0) {
            if (message->Data == 1) {
                data->flags |= 0x4000u;
            } else {
                data->flags ^= 0x4000u;
            }
        }
        if ((prop->flags & 0x0100u) != 0) {
            data->flags ^= 0x0100u;
        }

        if (prop->invProp.uFireType == 2) {
            const SingleFireDataBlock* fire = reinterpret_cast<const SingleFireDataBlock*>(message->Data);
            data->flags |= 0x1000u;
            GEAR_LaunchProjectile(
                instance,
                &fire->vTargetPos,
                fire->targetInst,
                static_cast<float>(prop->invProp.uProjectileSpeed),
                fire->fDamage,
                static_cast<int16_t>(fire->iDamageType),
                fire->lifetime,
                -1);
        } else if (prop->invProp.uFireType == 3) {
            SingleFireDataBlock* fire = reinterpret_cast<SingleFireDataBlock*>(message->Data);
            data->flags |= 0x1000u;
            cdc::Vector3* dirPtr = fire->hasTargetPos ? &fire->vTargetPos : nullptr;
            GEAR_ThrowProjectile(
                instance,
                reinterpret_cast<int>(fire->targetInst),
                dirPtr,
                fire->fThrowVelocity,
                fire->fDamage,
                fire->iDamageType,
                fire->lifetime,
                -1);
        }

        if ((prop->flags & 0x0200u) != 0) {
            data->flags |= 0x0200u;
        }

        data->refreshFrames = static_cast<float>(prop->refreshFrames);
        if (data->quantityCurrent > 0) {
            --data->quantityCurrent;
            playerInvUpdateUIGearAmmo();
        }

        if ((prop->flags & 0x4000u) != 0 && (data->flags & 0x4000u) == 0) {
            if (static_cast<int>(prop->invProp.iTurnOffAnim) > -1) {
                GEAR_PlayAnim(instance, data, prop->invProp.iTurnOffAnim, false);
                return nullptr;
            }
            GEAR_PlayAnim(instance, data, prop->invProp.iIdleAnim, true);
            return nullptr;
        }

        if (static_cast<int>(prop->invProp.iUseAnim) > -1) {
            GEAR_PlayAnim(instance, data, prop->invProp.iUseAnim, false);
        }
        return nullptr;
    }

    case 0x800124:
        if ((prop->flags & 0x4000u) != 0) {
            data->flags &= ~0x4000u;
        }
        if ((prop->flags & 0x0100u) != 0) {
            data->flags &= ~0x0100u;
        }
        if (static_cast<int>(prop->invProp.iTurnOffAnim) > -1) {
            GEAR_PlayAnim(instance, data, prop->invProp.iTurnOffAnim, false);
        } else {
            GEAR_PlayAnim(instance, data, prop->invProp.iIdleAnim, true);
        }
        return nullptr;

    case 0x2000001:
        if (data->bInPickupState) {
            data->bInPickupState = false;
            if (static_cast<int>(prop->invProp.iDestructAnim) > -1) {
                GEAR_PlayAnim(instance, data, prop->invProp.iDestructAnim, false);
            } else {
                INSTANCE_KillInstance(instance);
            }
        }
        return nullptr;

    case 0x8000000:
        if (data->iCurrentAnim == prop->invProp.iUseAnim &&
            static_cast<int>(prop->invProp.iOnIdleAnim) > -1) {
            GEAR_PlayAnim(instance, data, prop->invProp.iOnIdleAnim, true);
        } else {
            GEAR_PlayAnim(instance, data, prop->invProp.iIdleAnim, true);
        }
        return nullptr;

    case 0x20000064:
    case 0x200000dd:
    case 0x200000de:
    case 0x200000df:
    case 0x200000e0:
    case 0x200000e1:
        if ((prop->flags & 0x0200u) != 0) {
            data->flags &= ~0x0200u;
        }
        return nullptr;

    default:
        return message;
    }
}

// 0x0052df40 (PDB: 0x0052fc20 / GEAR_Idle)
Message* GEAR_Idle(Instance* instance, Message* message)
{
    _GearData* data = static_cast<_GearData*>(instance->extraData);
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);

    if (message->ID == 0x100001) {
        GEAR_CreatePickupRigidBody(instance, prop);
        if (instance->body == nullptr && (message->Data & 1) != 0) {
            data->state.mode |= 0x2000000u;
            data->state.fadeTimer = (prop->invProp.fFadeTime > 0.0f) ? prop->invProp.fFadeTime : 0.0f;
        }
    }

    if (prop->gearCodeIdentity < 7) {
        auto msgFn = GEAR_FUNC[prop->gearCodeIdentity].messageFunc;
        if (msgFn != nullptr) {
            return msgFn(instance, message);
        }
    }
    return GEAR_Default(instance, message);
}

// 0x0052e050 (PDB: 0x0052fd30 / GEAR_BinocularsMessage)
Message* GEAR_BinocularsMessage(Instance* instance, Message* message)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    switch (message->ID) {
    case 0x40075:
        if (message->Data == 0) {
            data->flags &= ~0x4000u;
            data->refreshFrames = static_cast<float>(prop->refreshFrames);
            CAMERA_ResetStickyLookMode();
        } else {
            gear_display_frames = kGearDisplayFramesInit;
        }
        return nullptr;

    case 0x40089:
        data->flags &= ~0x4300u;
        g_uiDisplayFlags &= ~0x80000000u;
        return nullptr;

    case static_cast<int>(0x800000cbu):
        if ((data->flags & 0x0200u) != 0) {
            data->flags &= ~0x0200u;
            g_uiDisplayFlags &= ~0x80000000u;
            DYNSFX_StartSfx(g_binocSfxTable[0x18 / sizeof(uint32_t)]);
        } else {
            data->flags |= 0x0200u;
            g_uiDisplayFlags |= 0x80000000u;
            DYNSFX_StartSfx(g_binocSfxTable[0x14 / sizeof(uint32_t)]);
        }
        return nullptr;

    case 0x800120:
        if (GEAR_TryUseQuantity(data, prop)) {
            data->flags |= 0x4000u;
            if (data->quantityCurrent > 0) {
                playerInvUpdateUIGearAmmo();
            }
            data->gearSpecificInt = 0;
        }
        return nullptr;

    default:
        return GEAR_Default(instance, message);
    }
}

// 0x0052e1b0 (PDB: 0x0052fe90 / GEAR_FlareMessage)
Message* GEAR_FlareMessage(Instance* instance, Message* message)
{
    _GearData* data = static_cast<_GearData*>(instance->extraData);
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);

    switch (message->ID) {
    case 0x40080:
        GEAR_KillHandleInstance(&sGearFlares[sFlareIndex], true);
        GEAR_PlayAnim(instance, data, prop->invProp.iUseAnim, false);
        return nullptr;

    case static_cast<int>(0x80000064u):
    case static_cast<int>(0x800000e1u):
    case 0x800120: {
        SingleFireDataBlock* fire = reinterpret_cast<SingleFireDataBlock*>(message->Data);
        if (fire == nullptr) {
            return nullptr;
        }
        if (data->refreshFrames > 0.0f) {
            return nullptr;
        }
        if (!GEAR_TryUseQuantity(data, prop)) {
            return nullptr;
        }

        GEAR_KillHandleInstance(&sGearFlares[sFlareIndex], false);
        LIGHT_KillDynamicLightInstanceFadeout(instance, 0);
        data->flags |= 0x1000u;

        cdc::Vector3* dirPtr = fire->hasTargetPos ? &fire->vTargetPos : nullptr;
        Instance* spawned = GEAR_ThrowProjectile(
            instance,
            reinterpret_cast<int>(fire->targetInst),
            dirPtr,
            fire->fThrowVelocity,
            fire->fDamage,
            fire->iDamageType,
            -1.0f,
            -1);
        INSTANCE_SetHandle(&sGearFlares[sFlareIndex], spawned);
        sFlareIndex = (sFlareIndex + 1) % 2;
        return nullptr;
    }

    default:
        return GEAR_Default(instance, message);
    }
}

// 0x0052e370 (PDB: 0x00530050 / GEAR_HealthPackMessage)
Message* GEAR_HealthPackMessage(Instance* instance, Message* message)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    switch (message->ID) {
    case 0x800002:
        instance->iflags |= 0x800u;
        instance->iflags2 |= 0x2u;
        return GEAR_Default(instance, message);

    case 0x800008:
        instance->iflags &= ~0x800u;
        instance->iflags2 &= ~0x2u;
        return GEAR_Default(instance, message);

    case static_cast<int>(0x80000064u):
    case static_cast<int>(0x800000dfu):
    case 0x800120: {
        if (data->refreshFrames > 0.0f) {
            return nullptr;
        }
        if (INSTANCE_Query(s_playerInstance, 0x28) != 0) {
            return nullptr;
        }
        if (!GEAR_TryUseQuantity(data, prop)) {
            return nullptr;
        }
        if (data->quantityCurrent > 0) {
            playerInvUpdateUIGearAmmo();
        }
        INSTANCE_Post(s_playerInstance, 0x40040, static_cast<int>(prop->gearSpecificValue));
        GEAR_PlayAnim(instance, data, prop->invProp.iUseAnim, false);
        return nullptr;
    }

    default:
        return GEAR_Default(instance, message);
    }
}

// 0x0052e4b0 (PDB: 0x00530190 / GEAR_GrappleMessage)
Message* GEAR_GrappleMessage(Instance* instance, Message* message)
{
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    _GearData* data = static_cast<_GearData*>(instance->extraData);

    switch (message->ID) {
    case static_cast<int>(0x80000064u):
    case static_cast<int>(0x800000ddu):
        if (gPlayer != nullptr && gPlayer->iCurItem != EInvItem_Grapple) {
            INSTANCE_Post(s_playerInstance, 0x40075, EInvItem_Grapple);
        }
        return nullptr;

    case 0x800120: {
        const SingleFireDataBlock* fire = reinterpret_cast<const SingleFireDataBlock*>(message->Data);
        float speed = static_cast<float>(prop->invProp.uProjectileSpeed);
        if (gPlayer != nullptr && (gPlayer->uCombatFlags & 0x800u) != 0) {
            cdc::Vector3 delta = fire->vTargetPos - instance->position;
            speed = delta.Len3() * 0.5f;
        }

        data->flags |= 0x1000u;
        GEAR_LaunchProjectile(
            instance,
            &fire->vTargetPos,
            fire->targetInst,
            speed,
            fire->fDamage,
            static_cast<int16_t>(fire->iDamageType),
            -1.0f,
            static_cast<int>(fire->iLeadTargetID));
        data->refreshFrames = static_cast<float>(prop->refreshFrames);
        GEAR_PlayAnim(instance, data, prop->invProp.iUseAnim, false);
        return nullptr;
    }

    case 0x800124:
        if (data->pOwnerInst != nullptr) {
            INSTANCE_Post(data->pOwnerInst, 0x800087, 0);
        }
        return nullptr;

    default:
        return GEAR_Default(instance, message);
    }
}

// 0x0052e620 (PDB: 0x00530300 / GEAR_StickyBombMessage)
Message* GEAR_StickyBombMessage(Instance* instance, Message* message)
{
    _GearData* data = static_cast<_GearData*>(instance->extraData);
    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);

    if (message->ID != static_cast<int>(0x80000064u) &&
        message->ID != static_cast<int>(0x800000deu) &&
        message->ID != 0x800120) {
        return GEAR_Default(instance, message);
    }

    // Second press while timer/pending flag (0x1000) active and arming delay elapsed: detonate all live bombs.
    if ((data->flags & 0x1000u) != 0 && data->gearSpecificFloat <= 0.0f) {
        data->flags &= ~0x1000u;
        data->refreshFrames = static_cast<float>(prop->refreshFrames);

        for (sStickyBombIndex = 0; sStickyBombIndex < 5; ++sStickyBombIndex) {
            BaseInstance* bomb = INSTANCE_GetFromHandle(&sGearStickyBombs[sStickyBombIndex]);
            if (bomb != nullptr && (bomb->iflags & 0x400000u) == 0) {
                INSTANCE_Post(static_cast<Instance*>(bomb), 0x800122, 0);
            }
            INSTANCE_SetHandle(&sGearStickyBombs[sStickyBombIndex], nullptr);
        }
        sStickyBombIndex = 0;
        return nullptr;
    }

    if (data->refreshFrames > 0.0f) {
        return nullptr;
    }
    if (!GEAR_TryUseQuantity(data, prop)) {
        return nullptr;
    }
    if (data->quantityCurrent > 0) {
        playerInvUpdateUIGearAmmo();
    }

    uint16_t* childList = instance->object ? static_cast<uint16_t*>(instance->object->childObjectList) : nullptr;
    if (childList != nullptr) {
        Instance* targetInst = nullptr;
        int16_t targetSeg = 0;

        if ((prop->flags & 0x0400u) != 0) {
            targetInst = playerGetVictim();
            if (targetInst != nullptr) {
                GetVectorData(INSTANCE_Query(targetInst, 0xcf));
                targetSeg = 1;
            }
        }

        Object* launchPropObj = nullptr;
        Object* bombObj = nullptr;
        int idx = 0;
        for (Object* obj = OBTABLE_FindObject(childList[0]); obj != nullptr; obj = OBTABLE_FindObject(childList[++idx])) {
            if (OBJ_CheckObjectFamily(obj, 0) != 0) {
                launchPropObj = obj;
            } else if (OBJ_CheckObjectFamily(obj, 0x15) != 0) {
                bombObj = obj;
            }
        }

        if (bombObj != nullptr) {
            GEAR_KillHandleInstance(&sGearStickyBombs[sStickyBombIndex], false);

            Instance* spawned = INSTANCE_BirthObject(instance, bombObj, 0, 1);
            if (spawned != nullptr) {
                spawned->vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
                spawned->accl = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            }

            INSTANCE_SetHandle(&sGearStickyBombs[sStickyBombIndex], spawned);
            sStickyBombIndex = (sStickyBombIndex + 1) % 5;
            INSTANCE_UnlinkFromParent(spawned);

            float angle = WrapAngleZeroToTwoPi(s_playerInstance->rotation.z - kHalfPiF);
            int throwMsg = 0;

            if (launchPropObj != nullptr) {
                const _GearProp* launchProp = static_cast<const _GearProp*>(launchPropObj->data);
                const uint32_t* launchRaw = reinterpret_cast<const uint32_t*>(launchPropObj->data);
                const float speed = static_cast<float>(prop->invProp.uProjectileSpeed);
                cdc::Vector3 throwVel = cdc::Vector3::Make(
                    std::cos(angle) * speed,
                    std::sin(angle) * speed,
                    speed * 0.5f,
                    0.0f);

                throwMsg = SetObjectChuckableThrowData(
                    s_playerInstance,
                    targetInst,
                    1,
                    &throwVel,
                    launchProp->invProp.fProjectileGravity,
                    *reinterpret_cast<const float*>(&launchRaw[0x7c / sizeof(uint32_t)]),
                    static_cast<int>(launchProp->invProp.uSplashRadius),
                    0,
                    0,
                    0,
                    0,
                    0.0f,
                    0,
                    targetSeg,
                    0,
                    0,
                    nullptr,
                    -1,
                    false,
                    1.0f,
                    0);
            } else {
                cdc::Vector3 throwVel = cdc::Vector3::Make(
                    std::cos(angle) * 60.0f,
                    std::sin(angle) * 60.0f,
                    30.0f,
                    0.0f);

                throwMsg = SetObjectChuckableThrowData(
                    s_playerInstance,
                    targetInst,
                    1,
                    &throwVel,
                    -5.72443f,
                    16000.0f,
                    0x500,
                    0,
                    0x500,
                    4,
                    0,
                    0.0f,
                    0,
                    targetSeg,
                    0,
                    0,
                    nullptr,
                    -1,
                    false,
                    1.0f,
                    0);
            }

            INSTANCE_Post(spawned, 0x80005b, throwMsg);
        }
    }

    data->flags |= 0x1000u;
    data->gearSpecificFloat = prop->gearSpecificValue;
    return nullptr;
}

// 0x0052ea10 (PDB: 0x005306f0 / ?GEAR_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GEAR_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    if ((instance->iflags & 0x20000u) != 0) {
        ENEMY_RemoveFromDropObjectTracker(instance);
        return;
    }

    const _GearProp* prop = static_cast<const _GearProp*>(instance->data);
    cdc::Alloc::Init();

    void* rawData = cdc::Alloc::Default()->Alloc(sizeof(_GearData), cdc::kMemTagDefault);
    std::memset(rawData, 0, sizeof(_GearData));
    _GearData* data = static_cast<_GearData*>(rawData);
    instance->extraData = data;

    GEAR_CreatePickupRigidBody(instance, prop);

    data->state.mode |= 0x1001u;
    OBJ_TurnOffCollision(instance, 7);
    OBJ_SwitchState(instance, &GEAR_Idle, 0);

    instance->iflags2 = (instance->iflags2 & ~0x40u) | 0x100u;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceInitSection(instance, 0, 0, static_cast<int>(model->numSegments) - 1);
    G2EmulationInstanceSetCallback(instance, 0, &OBJ_AnimCallback, instance);
    G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
    G2EmulationInstanceSetMode(instance, 0, 1);

    data->quantityCurrent = 0;
    data->refreshFrames = 0.0f;
    data->flags = 0;
    data->gearSpecificFloat = 0.0f;
    data->gearSpecificInt = 0;
    INSTANCE_SetHandle(&data->relatedInstance, nullptr);
    data->bInPickupState = true;
    data->fToggleCharge = 1.0f;
    data->quantityCurrent = (prop->quantityMax <= prop->quantityPickup)
        ? prop->quantityMax
        : prop->quantityPickup;

    playerInvUpdateUIGearAmmo();

    if (prop->invProp.iInvSlot == EInvItem_ManualLight) {
        for (int i = 0; i < 2; ++i) {
            INSTANCE_SetHandle(&sGearFlares[i], nullptr);
        }
        sFlareIndex = 0;
    } else if (prop->invProp.iInvSlot == EInvItem_StickyBombs) {
        for (int i = 0; i < 5; ++i) {
            INSTANCE_SetHandle(&sGearStickyBombs[i], nullptr);
        }
        sStickyBombIndex = 0;
    }

    if (static_cast<int>(prop->invProp.iLandAnim) > -1) {
        data->iCurrentAnim = prop->invProp.iLandAnim;
        OBJ_PlayAnimLoop(instance, static_cast<uint8_t>(prop->invProp.iLandAnim));
    } else if (static_cast<int>(prop->invProp.iIdleAnim) > -1) {
        data->iCurrentAnim = prop->invProp.iIdleAnim;
        OBJ_PlayAnimLoop(instance, static_cast<uint8_t>(prop->invProp.iIdleAnim));
    }
}
