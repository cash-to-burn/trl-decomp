#include "game/Objects/ropeobj.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/collide.h"
#include "game/markup.h"
#include "game/player/player.h"
#include "game/state.h"
#include <cfloat>
#include <cmath>
#include <cstring>
#include <new>

// External generic object helpers (object.obj / instance.obj)
// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
extern void GenericProcessIntroData(Instance* instance, void* introData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, ObjStateHandler handler, unsigned int initMode);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x00531f80 (PDB: 0x00533c50 / ?SetWasHitData@@YAXPBUMessage@@AAU_WasHitData@@@Z)
extern void SetWasHitData(const Message* message, _WasHitData& hitData);
// 0x00531fb0 (PDB: 0x00533c80 / ?QueryWasHit@@YA_NABU_WasHitData@@@Z)
extern bool QueryWasHit(const _WasHitData& hitData);
// 0x00531fd0 (PDB: 0x00533ca0 / ?QueryLastDamageType@@YAHABU_WasHitData@@@Z)
extern int QueryLastDamageType(const _WasHitData& hitData);
// 0x00531fe0 (PDB: 0x00533cb0 / ?QueryLastHitAtom@@YAFABU_WasHitData@@@Z)
extern short QueryLastHitAtom(const _WasHitData& hitData);
// 0x00531ff0 (PDB: 0x00533cc0 / ?QueryLastHitHPrim@@YAFABU_WasHitData@@@Z)
extern short QueryLastHitHPrim(const _WasHitData& hitData);

static constexpr float kDefaultRopeLength = 4200.0f;
static constexpr float kRopePerturbMagnitude = 10.0f;
static constexpr float kSqrt2 = 1.414214f;

// 0x0053d1c0 (PDB: 0x0053f1c0 / ?ROPEOBJ_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
static Message* ROPEOBJ_Idle(Instance* instance, Message* message)
{
    RopeObjData* data = static_cast<RopeObjData*>(instance->extraData);
    switch (message->ID) {
    case 0x100007: {
        const evControlSaveDataData* saveWrap =
            reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const RopeObjSaveData* saveData =
            static_cast<const RopeObjSaveData*>(saveWrap->data);
        data->pendingRestoreData = *saveData;
        data->pendingRestore = true;
        return nullptr;
    }
    case 0x100008:
        if (data->rope) {
            data->rope->Relocate(*reinterpret_cast<const cdc::Vector3*>(message->Data));
        }
        return nullptr;
    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;
    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;
    case 0x800088:
        instance->iflags3 |= 0x2;
        return nullptr;
    case 0x800089:
        instance->iflags3 &= ~0x2;
        return nullptr;
    case 0x80008a:
        if (data->rope) {
            data->rope->DisconnectAnchor1();
        }
        data->flags |= 1;
        return nullptr;
    case 0x80008b:
        if (data->rope) {
            data->rope->DisconnectAnchor2();
        }
        data->flags |= 2;
        return nullptr;
    case 0x1000000:
        SetWasHitData(message, data->wasHitData);
        return nullptr;
    default:
        return message;
    }
}

// 0x0053d2c0 (PDB: 0x0053f2c0 / ?ROPEOBJ_Query@@YAIPAUInstance@@I@Z)
unsigned int ROPEOBJ_Query(Instance* instance, unsigned int query)
{
    RopeObjData* data = static_cast<RopeObjData*>(instance->extraData);
    switch (query) {
    case 0x01:
        return 0x20u;
    case 0x17: {
        evControlSaveDataData* storage =
            gSaveDataWorkSpace.GetStorage(static_cast<int>(sizeof(RopeObjSaveData)));
        RopeObjSaveData* saveData = static_cast<RopeObjSaveData*>(storage->data);
        saveData->state.mode = 0;
        saveData->saveFlags = 0;
        saveData->state.mode = data->state.mode;
        saveData->saveFlags = data->flags;
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(storage));
    }
    case 0x52:
        return 0u;
    case 0xd5:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(data->rope));
    case 0xeb:
        return static_cast<unsigned int>(QueryWasHit(data->wasHitData));
    case 0xec:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));
    case 0xed:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitAtom(data->wasHitData)));
    case 0xee:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitHPrim(data->wasHitData)));
    case 0x148:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(data->markup));
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0053d500 (PDB: 0x0053f500 / ?ROPEOBJ_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void ROPEOBJ_ProcessIntroData(Instance* instance, void* introData)
{
    GenericProcessIntroData(instance, introData);
}

// 0x0053d510 (PDB: 0x0053f510 / ?ROPEOBJ_GetAtom@@YAPAUBaseInstance@@PAUInstance@@PAURopeObjIntroData@@_N@Z)
// Note: Retail body at 0x0053d510 is wrapped in a SecuROM jump stub; reconstructed from
// PDB parameters (attachInst, introData, bTop), RIGIDBODYCOMPOUND_Query (0x130/0x131), and
// ROPEOBJ_CreateRope call sites (which require returned atom->body != nullptr).
static BaseInstance* ROPEOBJ_GetAtom(
    Instance* attachInst,
    RopeObjIntroData* introData,
    bool bTop)
{
    if (attachInst->body != nullptr) {
        return attachInst;
    }

    const int numAtoms = static_cast<int>(INSTANCE_Query(attachInst, 0x130));
    BaseInstance** atoms = reinterpret_cast<BaseInstance**>(
        static_cast<uintptr_t>(INSTANCE_Query(attachInst, 0x131)));
    const int modelIndex = bTop
        ? static_cast<int>(introData->topConnectModelIndex)
        : static_cast<int>(introData->bottomConnectModelIndex);

    if (atoms != nullptr && modelIndex >= 0 && modelIndex < numAtoms &&
        atoms[modelIndex] != nullptr && atoms[modelIndex]->body != nullptr) {
        return atoms[modelIndex];
    }

    return nullptr;
}

// 0x0053d570 (PDB: 0x0053f570 / ?ROPEOBJ_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ROPEOBJ_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (!(instance->iflags & 0x20000)) {
        instance->maxCheckeeDistance = -1.0f;

        RopeObjData* data = static_cast<RopeObjData*>(
            cdc::Alloc::Default()->Alloc(sizeof(RopeObjData), cdc::kMemTagDefault));
        std::memset(data, 0, sizeof(RopeObjData));

        data->wasHitData.lastHitTime = 0;
        data->wasHitData.lastHitType = 0;
        data->wasHitData.iLastHitAtom = -1;
        data->wasHitData.iLastHitHPrim = -1;

        instance->extraData = data;
        data->state.mode = 0x1001;
        data->state.handler = nullptr;

        gMarkUpDetector->AssociateInstance(instance, &data->markup);
        OBJ_SwitchState(instance, ROPEOBJ_Idle, 0);
    } else {
        RopeObjData* data = static_cast<RopeObjData*>(instance->extraData);
        if (gPlayer != nullptr && gPlayer->jumpTargetInst == instance) {
            gPlayer->jumpTargetInst = nullptr;
        }
        if (data->markup != nullptr) {
            gMarkUpDetector->DisAssociateInstance(instance, data->markup);
            data->markup = nullptr;
        }
        if (data->rope != nullptr) {
            data->rope->~Rope();
            cdc::Alloc::Default()->Free(data->rope);
            data->rope = nullptr;
        }
    }
}

// 0x0053d660 (PDB: 0x0053f660 / ?ROPEOBJ_GetAtomAnchor@@YA?AVVector3@cdc@@PAUBaseInstance@@H@Z)
static cdc::Vector3 ROPEOBJ_GetAtomAnchor(BaseInstance* atom, int markerIndex)
{
    BaseInstance* owner = atom->owner ? atom->owner : atom;
    const int numModels = static_cast<int>(owner->object->numModels);
    for (int i = 0; i < numModels; ++i) {
        const HModel& hmodel = owner->hModelList[i];
        for (int j = 0; j < hmodel.numHPrims; ++j) {
            const HPrim& prim = hmodel.hPrimList[j];
            if (prim.type == 8 && prim.data.hmarker->index == markerIndex) {
                const HMarker* marker = prim.data.hmarker;
                cdc::Vector3 p = cdc::Vector3::Make(marker->px, marker->py, marker->pz, 0.0f);
                cdc::Matrix A;
                A.Build_XYZOrder(atom->rotation);
                A.col3.x = atom->position.x;
                A.col3.y = atom->position.y;
                A.col3.z = atom->position.z;
                return cdc::Mul3x4(A, p);
            }
        }
    }
    return atom->position;
}

// 0x0053d7d0 (PDB: 0x0053f7d0 / ?ROPEOBJ_CreateRope@@YAXPAUInstance@@@Z)
void ROPEOBJ_CreateRope(Instance* instance)
{
    RopeObjData* data = static_cast<RopeObjData*>(instance->extraData);
    RopeObjProp* prop = static_cast<RopeObjProp*>(instance->data);
    if (data->rope != nullptr) {
        return;
    }

    RopeObjIntroData* introData = nullptr;
    if (instance->intro != nullptr && instance->intro->data != nullptr) {
        introData = reinterpret_cast<RopeObjIntroData*>(instance->intro->data + 1);
    }

    BaseInstance* atom1 = nullptr;
    BaseInstance* atom2 = nullptr;
    cdc::Vector3 x1;
    cdc::Quat q1;
    cdc::Vector3 x2;
    cdc::Quat q2;

    if (introData != nullptr) {
        RopeParameters params;
        params.body1 = nullptr;
        params.body2 = nullptr;
        params.object = nullptr;
        params.introRenderParams = nullptr;
        params.objectRenderParams = nullptr;
        params.sound = nullptr;

        switch (introData->topConnectType) {
        case ROPEOBJ_Body: {
            if (introData->topConnectInstance == 0) {
                return;
            }
            Instance* attachInst = INSTANCE_Find(static_cast<int>(introData->topConnectInstance));
            if (attachInst == nullptr) {
                return;
            }
            atom1 = ROPEOBJ_GetAtom(attachInst, introData, true);
            if (atom1 == nullptr) {
                return;
            }
            params.body1 = atom1->body;
            x1 = atom1->body->GetPosition();
            q1 = atom1->body->GetQuaternion();

            const Intro* atomIntro = atom1->owner ? atom1->owner->intro : atom1->intro;
            atom1->position = atomIntro->position;
            atom1->rotation = atomIntro->rotation;
            MULTIBODY_UpdateBodyFromInstance(atom1->body, atom1);

            params.anchor1 = ROPEOBJ_GetAtomAnchor(
                atom1, static_cast<int>(introData->topConnectModelMarkerIndex));
            params.ground1 = false;
            break;
        }
        case ROPEOBJ_Air:
            params.ground1 = false;
            params.anchor1 = instance->position;
            params.body1 = nullptr;
            break;
        case ROPEOBJ_Ground:
        default:
            params.ground1 = true;
            params.anchor1 = instance->position;
            params.body1 = nullptr;
            break;
        }

        switch (introData->bottomConnectType) {
        case ROPEOBJ_Body: {
            if (introData->bottomConnectInstance == 0) {
                return;
            }
            Instance* attachInst = INSTANCE_Find(static_cast<int>(introData->bottomConnectInstance));
            if (attachInst == nullptr) {
                return;
            }
            atom2 = ROPEOBJ_GetAtom(attachInst, introData, false);
            if (atom2 == nullptr) {
                return;
            }
            params.body2 = atom2->body;
            x2 = atom2->body->GetPosition();
            q2 = atom2->body->GetQuaternion();

            const Intro* atomIntro = atom2->owner ? atom2->owner->intro : atom2->intro;
            atom2->position = atomIntro->position;
            atom2->rotation = atomIntro->rotation;
            MULTIBODY_UpdateBodyFromInstance(atom2->body, atom2);

            params.anchor2 = ROPEOBJ_GetAtomAnchor(
                atom2, static_cast<int>(introData->bottomConnectModelMarkerIndex));
            params.ground2 = false;
            break;
        }
        case ROPEOBJ_Air: {
            params.anchor2 = instance->position - cdc::Vector3::Make(0.0f, 0.0f, kDefaultRopeLength);
            if (introData->bottomConnectInstance != 0) {
                Intro* botIntro = INSTANCE_FindIntroUniqueID(
                    static_cast<int>(introData->bottomConnectInstance), nullptr);
                if (botIntro != nullptr) {
                    params.anchor2 = botIntro->position;
                }
            }
            params.ground2 = false;
            params.body2 = nullptr;
            break;
        }
        case ROPEOBJ_Ground:
        default: {
            params.anchor2 = instance->position - cdc::Vector3::Make(0.0f, 0.0f, kDefaultRopeLength);
            if (introData->bottomConnectInstance != 0) {
                Intro* botIntro = INSTANCE_FindIntroUniqueID(
                    static_cast<int>(introData->bottomConnectInstance), nullptr);
                if (botIntro != nullptr) {
                    params.anchor2 = botIntro->position;
                }
            }
            params.ground2 = true;
            params.body2 = nullptr;
            break;
        }
        }

        params.gravity = (introData->gravity == -1.0f) ? prop->gravity : introData->gravity;
        params.linearDensity = (introData->linearDensity == -1.0f) ? prop->linearDensity : introData->linearDensity;
        params.windVelocity = (introData->windVelocity == -1.0f) ? prop->windVelocity : introData->windVelocity;
        params.softness = (introData->softness == -1.0f) ? prop->softness : introData->softness;
        params.minClimbOffset = (introData->minClimbOffset == -1.0f) ? prop->minClimbOffset : introData->minClimbOffset;
        params.maxClimbOffset = (introData->maxClimbOffset == -1.0f) ? prop->maxClimbOffset : introData->maxClimbOffset;
        params.damping = (introData->damping == -1.0f) ? prop->damping : introData->damping;
        params.dampingRampStart = (introData->dampingRampStart == -1.0f) ? prop->dampingRampStart : introData->dampingRampStart;
        params.dampingRampEnd = (introData->dampingRampEnd == -1.0f) ? prop->dampingRampEnd : introData->dampingRampEnd;
        params.lateralDamping = (introData->lateralDamping == -1.0f) ? prop->lateralDamping : introData->lateralDamping;

        params.object = instance->object;
        params.introRenderParams = &introData->renderParams;
        params.objectRenderParams = &prop->renderParams;
        params.ropeCameraDTPID = introData->ropeCameraDTPID;
        params.ropeCameraOverridesMovement = (introData->ropeCameraOverridesMovement != 0);
        params.sound = prop->sound;
        params.soundInputMin = introData->soundInputMin;
        params.soundInputMax = introData->soundInputMax;

        void* mem = cdc::Alloc::Default()->Alloc(sizeof(Rope), cdc::kMemTagDefault);
        data->rope = mem ? new (mem) Rope() : nullptr;
        data->rope->Init(params);

        if (introData->collisionPlaneInstance0 != 0) {
            Intro* cpIntro = INSTANCE_FindIntroUniqueID(
                static_cast<int>(introData->collisionPlaneInstance0), nullptr);
            if (cpIntro != nullptr) {
                cdc::Matrix markerMat;
                markerMat.Build_XYZOrder(cpIntro->rotation);
                cdc::Vector3 zAxis = cdc::Vector3::Make(
                    markerMat.col2.x, markerMat.col2.y, markerMat.col2.z, markerMat.col2.w);
                zAxis.Normalize3();
                const float offset = cdc::Dot3(cpIntro->position, zAxis);
                data->rope->AddCollisionPlane(zAxis, offset);
            }
        }

        if (introData->collisionPlaneInstance1 != 0) {
            Intro* cpIntro = INSTANCE_FindIntroUniqueID(
                static_cast<int>(introData->collisionPlaneInstance1), nullptr);
            if (cpIntro != nullptr) {
                cdc::Matrix markerMat;
                markerMat.Build_XYZOrder(cpIntro->rotation);
                cdc::Vector3 zAxis = cdc::Vector3::Make(
                    markerMat.col2.x, markerMat.col2.y, markerMat.col2.z, markerMat.col2.w);
                zAxis.Normalize3();
                const float offset = cdc::Dot3(cpIntro->position, zAxis);
                data->rope->AddCollisionPlane(zAxis, offset);
            }
        }

        if (data->pendingRestore) {
            data->state.mode = data->pendingRestoreData.state.mode;
            data->flags = data->pendingRestoreData.saveFlags & 0xff;
            if (data->flags & 1) {
                data->rope->DisconnectAnchor1();
            }
            if (data->flags & 2) {
                data->rope->DisconnectAnchor2();
            }
            data->pendingRestore = false;
        }

        if (atom1 != nullptr) {
            atom1->body->SetPosition(x1);
            atom1->body->SetQuaternion(q1);
            MULTIBODY_UpdateInstanceFromBody(atom1, atom1->body);
        }
        if (atom2 != nullptr) {
            atom2->body->SetPosition(x2);
            atom2->body->SetQuaternion(q2);
            MULTIBODY_UpdateInstanceFromBody(atom2, atom2->body);
        }

        data->rope->Perturb(kRopePerturbMagnitude);
    } else {
        RopeParameters params;
        params.body1 = nullptr;
        params.body2 = nullptr;
        params.anchor1 = instance->position;
        params.anchor2 = instance->position - cdc::Vector3::Make(0.0f, 0.0f, kDefaultRopeLength, 0.0f);
        params.gravity = prop->gravity;
        params.damping = prop->damping;
        params.dampingRampStart = prop->dampingRampStart;
        params.dampingRampEnd = prop->dampingRampEnd;
        params.lateralDamping = prop->lateralDamping;
        params.minClimbOffset = prop->minClimbOffset;
        params.maxClimbOffset = prop->maxClimbOffset;
        params.linearDensity = prop->linearDensity;
        params.windVelocity = prop->windVelocity;
        params.softness = prop->softness;
        params.ground1 = true;
        params.ground2 = false;
        params.object = instance->object;
        params.introRenderParams = nullptr;
        params.objectRenderParams = &prop->renderParams;
        params.ropeCameraDTPID = 0;
        params.ropeCameraOverridesMovement = false;
        params.sound = prop->sound;

        void* mem = cdc::Alloc::Default()->Alloc(sizeof(Rope), cdc::kMemTagDefault);
        data->rope = mem ? new (mem) Rope() : nullptr;
        data->rope->Init(params);
        data->rope->Perturb(kRopePerturbMagnitude);
    }

    if (data->rope != nullptr && data->markup != nullptr) {
        const PlayerProp* playerProp = static_cast<const PlayerProp*>(s_playerInstance->data);
        if (data->rope->GetLength() < playerProp->oldData.Rope.minLength) {
            gMarkUpDetector->DisAssociateInstance(instance, data->markup);
            data->markup = nullptr;
        }
    }
}

// 0x0053e130 (PDB: 0x00540130 / ?ROPEOBJ_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ROPEOBJ_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    RopeObjData* data = static_cast<RopeObjData*>(instance->extraData);
    if (data->rope == nullptr) {
        ROPEOBJ_CreateRope(instance);
    }
    if (data->rope == nullptr) {
        return;
    }

    if (data->markup != nullptr) {
        const GlobalMarkupTuneData* tune = GetGlobalMarkupTuneData(MUD_FLAG_ROPE);
        const float loZ = tune->targetLoZRadius * kSqrt2;
        const float hiZ = tune->targetHiZRadius * kSqrt2;

        cdc::Vector3 p0;
        cdc::Vector3 p1;
        data->rope->GetMarkupEndPoints(&p0, &p1);

        const cdc::Vector3 d = p1 - p0;
        const float len = d.Len3();
        if (len > FLT_EPSILON && (len + hiZ + loZ) > FLT_EPSILON) {
            const float invLen = 1.0f / len;
            p0 = p0 - d * (invLen * hiZ);
            p1 = p1 + d * (invLen * loZ);

            const float r = tune->maxTargetXYRadius * kSqrt2;
            const cdc::Vector3 absExt = cdc::CompAbs(p1 - p0);

            const float dx2 = d.x * d.x;
            const float dy2 = d.y * d.y;
            const float dz2 = d.z * d.z;
            const cdc::Vector3 cylExt = cdc::Vector3::Make(
                std::sqrt(dy2 + dz2) * invLen * r,
                std::sqrt(dx2 + dz2) * invLen * r,
                std::sqrt(dx2 + dy2) * invLen * r);

            const cdc::Vector3 halfExtents = absExt * 0.5f + cylExt;
            const cdc::Vector3 center = (p0 + p1) * 0.5f;
            gMarkUpDetector->MoveBox(data->markup, center, halfExtents);
        }
    }

    data->rope->Process();
}
