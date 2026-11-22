#include "game/Objects/rigidbodysimple.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Objects/rigidbodyutil.h"
#include "game/Physics/MultibodyClient.h"
#include "game/collide.h"
#include "game/instance.h"
#include "game/state.h"

#include <cstdint>

extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);

namespace {

static constexpr float kVelocityScale = 0.0333333351f; // 1 / 30 s (0x3d088889)

// 0x0053ac10 (PDB: 0x0053c980 / RIGIDBODYSIMPLE_Idle)
Message* RIGIDBODYSIMPLE_Idle(Instance* instance, Message* message)
{
    RigidBodySimpleData* data = static_cast<RigidBodySimpleData*>(instance->extraData);
    const int msgId = message->ID;

    switch (msgId) {
    case 0x4000a:
        STREAM_SetInstancePosition(instance, *reinterpret_cast<const cdc::Vector3*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x4000b:
        INSTANCE_SetRotation(instance, *reinterpret_cast<const cdc::Euler*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x40013:
    case 0x400a0: {
        const evHideAtomData* hideData =
            reinterpret_cast<const evHideAtomData*>(static_cast<uintptr_t>(message->Data));
        if (!hideData) {
            return nullptr;
        }
        Body* body = instance->body;
        if (hideData->bHide != 0) {
            instance->iflags2 |= 0x20000000;
            instance->iflags |= 0x40800;
            if (body) {
                for (Geometry* g = body->GetFirstGeometry(); g; g = body->GetNextGeometry(g)) {
                    g->SetFlags(0);
                }
            }
        } else {
            instance->iflags2 &= ~0x20000000;
            instance->iflags &= ~0x40800;
            if (body) {
                for (Geometry* g = body->GetFirstGeometry(); g; g = body->GetNextGeometry(g)) {
                    g->SetFlags(0xf);
                }
            }
        }
        return nullptr;
    }

    case 0x40084:
        OBJ_SetRADScanTarget(instance, message->Data != 0);
        return nullptr;

    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~2;
        return nullptr;

    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 2;
        return nullptr;

    case 0x800083: {
        Body* body = instance->body;
        if (!body) {
            return nullptr;
        }
        const evExternalForceData* forceData =
            reinterpret_cast<const evExternalForceData*>(static_cast<uintptr_t>(message->Data));
        const cdc::Vector3 point =
            forceData->vImpactPos.IsZero3() ? body->GetPosition() : forceData->vImpactPos;
        body->WakeUp();
        if (!forceData->vImpulse.IsZero3()) {
            body->AddImpulseForce(forceData->vImpulse, point);
        }
        if (!forceData->vForce.IsZero3()) {
            body->AddForce(forceData->vForce, point);
        }
        if (!forceData->vTorque.IsZero3()) {
            body->AddTorque(forceData->vTorque);
        }
        return nullptr;
    }

    case 0x800088:
        instance->iflags3 |= 2;
        return nullptr;

    case 0x800089:
        instance->iflags3 &= ~2;
        return nullptr;

    case 0x8000b0: {
        Body* body = instance->body;
        if (!body) {
            return nullptr;
        }
        const float* vec =
            reinterpret_cast<const float*>(static_cast<uintptr_t>(message->Data));
        const cdc::Vector3 vel = cdc::Vector3::Make(vec[0], vec[1], vec[2]);
        body->SetLinearVelocity(vel * kVelocityScale);
        return nullptr;
    }

    case 0x8000b1:
        if (instance->body) {
            if (message->Data) {
                instance->body->WakeUp();
            } else {
                instance->body->PutToSleep();
            }
        }
        return nullptr;

    case 0x800150:
        if (message->Data > -1 && message->Data < 7) {
            instance->iflags3 |= static_cast<int>((0u << message->Data) & 0xffffu);
        }
        return nullptr;

    case 0x800151:
        if (message->Data > -1 && message->Data < 7) {
            instance->iflags3 &= ~static_cast<int>((0u << message->Data) & 0xffffu);
        }
        return nullptr;

    case 0x800152:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x1000000:
        SetWasHitData(
            reinterpret_cast<const evMonsterHitData*>(static_cast<uintptr_t>(message->Data)),
            data->wasHitData);
        return nullptr;

    default:
        return message;
    }
}

} // namespace

// 0x0053ac00 (PDB: 0x0053c970 / ?RIGIDBODYSIMPLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYSIMPLE_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    OBJ_DisplayRADData(instance);
}

// 0x0053b090 (PDB: 0x0053ce80 / ?RIGIDBODYSIMPLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYSIMPLE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000) != 0) {
        return;
    }

    const RigidBodySimpleProp* prop = static_cast<const RigidBodySimpleProp*>(instance->data);
    RigidBodySimpleData* data = static_cast<RigidBodySimpleData*>(
        cdc::Alloc::Default()->Alloc(sizeof(RigidBodySimpleData), cdc::kMemTagDefault));
    instance->extraData = data;

    data->state.mode = 0x1001u;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, RIGIDBODYSIMPLE_Idle, 0u);

    data->wasHitData.lastHitTime = 0u;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;

    if (instance->body || instance->animatedGeoms) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }

    if (prop->rigidBodyProp && instance->object && (instance->object->oflags2 & 0x200000u) != 0u) {
        MULTIBODY_CreateBodyFromModel(instance, 0, prop->rigidBodyProp, nullptr);
    }

    instance->maxCheckeeDistance = 2048.0f;
    OBJ_InitRADData(instance);
}

// 0x0053b170 (PDB: 0x0053cf60 / ?RIGIDBODYSIMPLE_Query@@YAIPAUInstance@@I@Z)
unsigned int RIGIDBODYSIMPLE_Query(Instance* instance, unsigned int query)
{
    static cdc::Matrix s_queryMatrix; // 0x01116350
    const RigidBodySimpleData* data = static_cast<const RigidBodySimpleData*>(instance->extraData);
    const RigidBodySimpleProp* prop = static_cast<const RigidBodySimpleProp*>(instance->data);

    switch (query) {
    case 0x01u:
        return 0x20u;

    case 0x0cu:
        if (instance->body) {
            s_queryMatrix.Build(instance->body->GetQuaternion(), instance->body->GetPosition());
            return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&s_queryMatrix));
        }
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(instance->matrix));

    case 0x1du:
        return (instance->iflags2 & 2) ? 0u : 100u;

    case 0x52u:
    case 0x55u:
        return 0u;

    case 0xccu:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(prop->rigidBodyProp));

    case 0xcfu: {
        cdc::Vector3 relPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        if (instance->hModelList) {
            const HModel* hmodel = &instance->hModelList[instance->currentBaseModel];
            for (int i = 0; i < hmodel->numHPrims; ++i) {
                const HPrim* prim = &hmodel->hPrimList[i];
                if (prim->type == 1 && prim->data.hsphere && prim->data.hsphere->id == 2) {
                    const HSphere* sphere = prim->data.hsphere;
                    const cdc::Vector3 localPos = cdc::Vector3::Make(
                        static_cast<float>(sphere->pos[0]),
                        static_cast<float>(sphere->pos[1]),
                        static_cast<float>(sphere->pos[2]),
                        1.0f);
                    const cdc::Vector3 worldPos = cdc::Mul3x4(instance->matrix[0], localPos);
                    relPos = worldPos - instance->position;
                }
            }
        }
        return static_cast<unsigned int>(SetVectorData(relPos));
    }

    case 0xebu:
        return QueryWasHit(data->wasHitData) ? 1u : 0u;

    case 0xecu:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));

    case 0xedu:
        return static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));

    case 0xeeu:
        return static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));

    case 0xf0u:
        return (instance->body && instance->body->IsSleeping()) ? 1u : 0u;

    default:
        return ObjectQuery(instance, query);
    }
}
