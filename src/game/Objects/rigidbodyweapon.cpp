#include "game/Objects/rigidbodyweapon.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/state.h"
#include <cstring>

// External subsystem helpers
// 0x004ac8b0 (PDB: 0x004ae450 / ?ENEMY_ReplaceOldestInDropObjectTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_ReplaceOldestInDropObjectTracker(Instance* instance);
// 0x004ac8d0 (PDB: 0x004ae470 / ?ENEMY_RemoveFromDropObjectTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveFromDropObjectTracker(Instance* instance);
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
extern void INSTANCE_UnlinkFromParent(BaseInstance* instance);
// 0x00456ad0 (PDB: 0x004581a0 / ?INSTANCE_DynamicLinkToParentMarker@@YAXPAUInstance@@0H@Z)
extern void INSTANCE_DynamicLinkToParentMarker(Instance* child, Instance* parent, int markerID);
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
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00553550 (PDB: 0x00555640 / ?MULTIBODY_RemoveInstanceFromRigidBodySystem@@YAXPAUBaseInstance@@@Z)
extern void MULTIBODY_RemoveInstanceFromRigidBodySystem(BaseInstance* instance);
// 0x005556a0 (PDB: 0x00557790 / ?MULTIBODY_CreateBodyFromModel@@YA_NPAUBaseInstance@@HPBURigidBodyProp@@PAVMatrix@cdc@@@Z)
extern bool MULTIBODY_CreateBodyFromModel(BaseInstance* instance, int modelIndex, const RigidBodyProp* prop, cdc::Matrix* initialMat);

namespace {

static constexpr float kForceScale = 1.0f / 30.0f;

// Note: Retail trl.exe writes/reads an extra byte at +0x140 (`bKeepBodyOnSleep`) right after
// _WeaponData even though RBWEAPON_Init allocates 0x140 bytes. We wrap _WeaponData + 16-byte
// tail so C++ accesses remain well-defined and 16-byte aligned.
struct alignas(16) RBWeaponRuntimeData {
    _WeaponData base;
    bool bKeepBodyOnSleep;
};

static bool& KeepBodyFlag(Instance* instance)
{
    return static_cast<RBWeaponRuntimeData*>(instance->extraData)->bKeepBodyOnSleep;
}

static void HandleWeaponAnimAndTransfer(Instance* instance, Message* message)
{
    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(instance->data)->invProp;
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);
    if ((data->state.mode & 0x100000u) != 0) {
        const int anim = RBWEAPON_GetIdleAnim(instance);
        WEAPON_PlayAnimIfNeeded(instance, data, anim);
    }
    (void)invProp;
    (void)message;
}

static void DropToIdleOrOwned(Instance* instance, Message* message)
{
    const RBWeaponProp* rbProp = static_cast<const RBWeaponProp*>(instance->data);
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);
    Instance* prevOwner = data->mpOwner;

    if (instance->LinkParent != nullptr) {
        instance->iflags |= 0x4000000u;
        const cdc::Matrix& linkMat = instance->LinkParent->matrix[instance->ParentLinkNode];
        instance->initialPos = cdc::Vector3::Make(linkMat.col3.x, linkMat.col3.y, linkMat.col3.z);
    }

    if (instance->LinkParent != nullptr) {
        INSTANCE_UnlinkFromParent(instance);
        instance->iflags2 &= ~0x40u;
        OBJ_CollideWithAll(instance);
    }

    data->mpOwner = nullptr;
    if (rbProp->rigidBodyProp != nullptr && instance->body == nullptr) {
        MULTIBODY_CreateBodyFromModel(instance, instance->currentRenderModel, rbProp->rigidBodyProp, nullptr);
    }
    OBJ_TurnOnCollision(instance, 7);

    if (message->Data == 2) {
        OBJ_SwitchState(instance, RBWEAPON_Owned, 0);
        data->state.mode = (data->state.mode & ~0x90u) | 0x1000u;
        OBJ_TurnOffCollision(instance, 7);
    } else {
        OBJ_SwitchState(instance, RBWEAPON_Idle, 0);
    }

    if ((message->Data & 1) != 0) {
        data->state.mode |= 0x2000000u;
        const float fadeTime = rbProp->weaponProp.invProp.fFadeTime;
        data->state.fadeTimer = (fadeTime > 0.0f) ? static_cast<int>(fadeTime) : 0;
    }

    if (message->ID == 0x800008u && prevOwner != nullptr) {
        if ((static_cast<uint32_t>(INSTANCE_Query(prevOwner, 1)) & 0x300u) != 0) {
            data->uAmmoClip = rbProp->weaponProp.attr.uClipSize;
        }
    }
    ENEMY_ReplaceOldestInDropObjectTracker(instance);
}

} // namespace

// 0x0053c1f0 (PDB: 0x0053e150 / ?RBWEAPON_GetIdleAnim@@YAHPAUInstance@@@Z)
int RBWEAPON_GetIdleAnim(Instance* instance)
{
    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(instance->data)->invProp;
    const _WeaponData* data = static_cast<const _WeaponData*>(instance->extraData);
    return data->useReadyAnimForIdle
        ? static_cast<int>(invProp->iReadyAnim)
        : static_cast<int>(invProp->iIdleAnim);
}

// 0x0053c220 (PDB: 0x0053e180 / RBWEAPON_Default)
Message* RBWEAPON_Default(Instance* instance, Message* message)
{
    switch (message->ID) {
    case 0x800083u: {
        Body* body = instance->body;
        if (body == nullptr) {
            return nullptr;
        }
        const cdc::Vector3* vecs = reinterpret_cast<const cdc::Vector3*>(message->Data);
        cdc::Vector3 basePos = vecs[0].IsZero3() ? body->GetPosition() : vecs[0];
        body->WakeUp();
        if (!vecs[1].IsZero3()) {
            body->AddImpulseForce(vecs[1], basePos);
        }
        if (!vecs[2].IsZero3()) {
            body->AddForce(vecs[2], basePos);
        }
        if (!vecs[3].IsZero3()) {
            body->AddTorque(vecs[3]);
        }
        return nullptr;
    }

    case 0x80008cu:
        KeepBodyFlag(instance) = (message->Data != 0);
        return nullptr;

    case 0x8000b1u: {
        Body* body = instance->body;
        if (body != nullptr) {
            if (message->Data != 0) {
                body->WakeUp();
            } else {
                body->PutToSleep();
            }
        }
        return nullptr;
    }

    default: {
        bool handled = false;
        Message* ret = WEAPON_HandleCommonDefaultMessage(instance, message, &handled);
        return handled ? nullptr : ret;
    }
    }
}

// 0x0053c810 (PDB: 0x0053e810 / RBWEAPON_Idle)
Message* RBWEAPON_Idle(Instance* instance, Message* message)
{
    const RBWeaponProp* rbProp = static_cast<const RBWeaponProp*>(instance->data);
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    switch (message->ID) {
    case 0x100001u: {
        const int anim = RBWEAPON_GetIdleAnim(instance);
        WEAPON_PlayAnimIfNeeded(instance, data, anim);
        if (instance->body != nullptr && instance->body->IsSleeping() && !KeepBodyFlag(instance)) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        return nullptr;
    }

    case 0x100004u:
        data->bInPickupState = false;
        return nullptr;

    case 0x100019u:
        HandleWeaponAnimAndTransfer(instance, message);
        if ((data->state.mode & 0x200000u) != 0) {
            // Re-enable pickup state when settled
            data->bInPickupState = true;
        }
        return nullptr;

    case 0x800002u: {
        if (instance->LinkParent != nullptr) {
            INSTANCE_UnlinkFromParent(instance);
        }
        if (instance->body != nullptr) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        const int* attachParams = reinterpret_cast<const int*>(message->Data);
        data->mpOwner = reinterpret_cast<Instance*>(attachParams[4]);
        INSTANCE_DynamicLinkToParentMarker(instance, data->mpOwner, attachParams[3]);
        OBJ_SwitchState(instance, RBWEAPON_Owned, 0);
        ENEMY_RemoveFromDropObjectTracker(instance);
        return nullptr;
    }

    case 0x800008u:
        return nullptr;

    case 0x80004bu:
        if (rbProp->weaponProp.invProp.iIdleAnim != -1) {
            WEAPON_PlayAnimIfNeeded(instance, data, RBWEAPON_GetIdleAnim(instance));
        }
        data->mpOwner = reinterpret_cast<Instance*>(message->Data);
        return nullptr;

    case 0x8000b0u: {
        Body* body = instance->body;
        if (body != nullptr) {
            const cdc::Vector3 scaledForce = (*reinterpret_cast<const cdc::Vector3*>(message->Data)) * kForceScale;
            body->WakeUp();
            body->AddForce(scaledForce);
        }
        return nullptr;
    }

    case 0x4000001u:
        OBJ_SwitchState(instance, RBWEAPON_Idle, 0);
        return nullptr;

    default:
        return RBWEAPON_Default(instance, message);
    }
}

// 0x0053cbf0 (PDB: 0x0053ebf0 / RBWEAPON_Owned)
Message* RBWEAPON_Owned(Instance* instance, Message* message)
{
    const _InvItemProp* invProp = &static_cast<const _WeaponProp*>(instance->data)->invProp;
    _WeaponData* data = static_cast<_WeaponData*>(instance->extraData);

    switch (message->ID) {
    case 0x100001u:
        WEAPON_PlayAnimIfNeeded(instance, data, RBWEAPON_GetIdleAnim(instance));
        data->state.mode |= 0x1000u;
        return nullptr;

    case 0x100004u:
        return nullptr;

    case 0x100019u:
        HandleWeaponAnimAndTransfer(instance, message);
        return nullptr;

    case 0x200005u:
        WEAPON_SetContactCollision(instance, false);
        return nullptr;

    case 0x200006u:
        WEAPON_SetContactCollision(instance, true);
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

    case 0x800008u:
        DropToIdleOrOwned(instance, message);
        return nullptr;

    case 0x800127u:
        WEAPON_Reload(instance, reinterpret_cast<uint16_t*>(message->Data));
        return nullptr;

    case 0x80012au:
        data->useReadyAnimForIdle = false;
        WEAPON_PlayAnimIfNeeded(instance, data, RBWEAPON_GetIdleAnim(instance));
        return nullptr;

    case 0x80012bu:
        data->useReadyAnimForIdle = true;
        WEAPON_PlayAnimIfNeeded(instance, data, RBWEAPON_GetIdleAnim(instance));
        return nullptr;

    case 0x4000001u:
        OBJ_SwitchState(instance, RBWEAPON_Idle, 0);
        return nullptr;

    default:
        return RBWEAPON_Default(instance, message);
    }
    (void)invProp;
}

// 0x0053cfd0 (PDB: 0x0053efd0 / ?RBWEAPON_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RBWEAPON_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000u) != 0) {
        ENEMY_RemoveFromDropObjectTracker(instance);
        return;
    }

    const RBWeaponProp* rbProp = static_cast<const RBWeaponProp*>(instance->data);
    RBWeaponRuntimeData* rbData = static_cast<RBWeaponRuntimeData*>(
        cdc::Alloc::Default()->Alloc(sizeof(RBWeaponRuntimeData), cdc::kMemTagDefault));
    instance->extraData = rbData;
    std::memset(rbData, 0, sizeof(RBWeaponRuntimeData));
    _WeaponData* data = &rbData->base;

    if (rbProp->rigidBodyProp != nullptr) {
        Object* obj = instance->object;
        if ((obj->oflags2 & 0x200000u) != 0) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
    }

    OBJ_SwitchState(instance, RBWEAPON_Idle, 0);
    WEAPON_InitCommonData(instance, data, &rbProp->weaponProp, RBWEAPON_GetIdleAnim(instance), true);
}

// 0x0054cee0 (PDB: 0x0054eee0 / ?RBWEAPON_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RBWEAPON_Process(Instance* instance, GameTracker* gameTracker)
{
    WEAPON_Process(instance, gameTracker);
}
