#include "game/Objects/vehicleobj.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/LineProbe.h"
#include "game/Multibody/src/MassProperties.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/input/inputsystem.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/playercntrl.h"
#include "game/state.h"

#include <cfloat>
#include <cmath>
#include <cstring>
#include <new>

namespace cdc {

struct Random {
    uint32_t m_index;
    uint32_t m_count;
    uint32_t m_state[624];

    // 0x005dbab0 (PDB: 0x005de500 / ?Next@Random@cdc@@QAEIXZ)
    uint32_t Next();

    static Random s_instance; // 0x00f18348
};

} // namespace cdc

// PDB: VehicleSound (TI: 0x7404, size: 0x90)
class alignas(16) VehicleSound {
public:
    uint8_t m_storage[0x90];

    // 0x005cad50 (PDB: 0x005cd830)
    VehicleSound(LayeredSound* sound, const char* name);

    // 0x005caff0 (PDB: 0x005cd830 / ?Stop@VehicleSound@@QAEXXZ, ??1VehicleSound@@QAE@XZ)
    ~VehicleSound();
    void Stop();

    // 0x005cb010 (PDB: 0x005cd850 / ?SetInputs@VehicleSound@@QAEXABUVehicleSoundReport@@@Z)
    void SetInputs(const VehicleSoundReport& report);

    // 0x005cae30 (PDB: 0x005cd670 / ?ApplyInputs@VehicleSound@@QAEXXZ)
    void ApplyInputs();
};
static_assert(sizeof(VehicleSound) == 0x90, "VehicleSound size mismatch");

// External object / instance / stream helpers
extern GameTracker gameTrackerX;
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);
// 0x005311c0 (PDB: 0x00532ea0 / ?OBJ_CheckLatentEffects@@YAXPAUInstance@@M@Z)
extern void OBJ_CheckLatentEffects(Instance* instance, float timeMult);
// 0x005313b0 (PDB: 0x00533090 / ?OBJ_TriggerHitReactionEffects@@YAXPAUBaseInstance@@HEHPAVVector3@cdc@@@Z)
extern void OBJ_TriggerHitReactionEffects(
    BaseInstance* instance,
    int effectType,
    uint8_t segment,
    int flags,
    cdc::Vector3* pos);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(
    AnimProcessor* anim,
    int sectionID,
    G2AnimCallbackMsg message,
    int messageDataA,
    int messageDataB,
    void* data);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, ObjStateHandler handler, unsigned int initMode);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x00531eb0 (PDB: 0x00533b80 / ?OBJ_SetRADScanTarget@@YAXPAUInstance@@_N@Z)
extern void OBJ_SetRADScanTarget(Instance* instance, bool enabled);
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
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00532410 (PDB: 0x005340e0 / ?OBJ_DisplayRADData@@YAXPAUInstance@@@Z)
extern void OBJ_DisplayRADData(Instance* instance);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

namespace {

constexpr float kPi180 = 0.017453292f;       // PI / 180 (0x3c8efa35)
constexpr float k180Pi = 57.295776f;         // 180 / PI (0x42652ee0)
constexpr float kConvertToMPH = 0.239679f;   // 0x3e756e4d
constexpr float kConvertFromMPH = 4.17225f;  // 0x4085831c
constexpr float kRandUnitScale = 2.3841858e-7f; // 2.0f / (1 << 23) (0x34800001)
constexpr float kRoofLightRadPerFrame = 0.17453292f; // 10 deg (0x3e32b8c2)
constexpr uint8_t kInvalidBone = 0xff;
constexpr uint8_t kGeomCategoryVehicle = 2;

inline float ClampFloat(float v, float lo, float hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

inline cdc::Vector3 ToVec3(const cdc::Vector& v)
{
    return cdc::Vector3::Make(v.x, v.y, v.z, 0.0f);
}

inline bool IsActionPressed(int actionId)
{
    const InputActionMapper* mapper = INPUT_instances[0]->m_pActionMapper;
    return (mapper->m_pActionResults[actionId].state & 4u) == 4u;
}

// 0x00547580 (PDB: 0x00549580 / ?VEHICLEOBJ_AttachControllers@@YAXPAUInstance@@@Z)
// Note: SecuROM-wrapped in retail; attaches local rotation controllers matching VEHICLEOBJ_AnimateControllers.
void VEHICLEOBJ_AttachControllers(Instance* instance)
{
    if (instance->animComponent == nullptr || instance->animComponent->mAnimProcessor == nullptr) {
        return;
    }

    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    AnimProcessor* anim = instance->animComponent->mAnimProcessor;

    if (prop->vehicleType == BikeVehicleType) {
        if (prop->bikeSteeringBone != kInvalidBone) {
            anim->AttachControllerToSeg(prop->bikeSteeringBone, 14);
        }
    } else if (prop->vehicleType == ForkliftVehicleType) {
        if (prop->forkliftLeftLeverBone != kInvalidBone) {
            anim->AttachControllerToSeg(prop->forkliftLeftLeverBone, 14);
        }
        if (prop->forkliftRightLeverBone != kInvalidBone) {
            anim->AttachControllerToSeg(prop->forkliftRightLeverBone, 14);
        }
    }
}

// 0x00547690 (PDB: 0x00549690 / ?VEHICLEOBJ_DetachControllers@@YAXPAUInstance@@@Z)
// Note: SecuROM-wrapped in retail; detaches controllers attached by VEHICLEOBJ_AttachControllers.
void VEHICLEOBJ_DetachControllers(Instance* instance)
{
    if (instance->animComponent == nullptr || instance->animComponent->mAnimProcessor == nullptr) {
        return;
    }

    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    AnimProcessor* anim = instance->animComponent->mAnimProcessor;

    if (prop->vehicleType == BikeVehicleType) {
        if (prop->bikeSteeringBone != kInvalidBone) {
            anim->DetachControllerFromSeg(prop->bikeSteeringBone, 14);
        }
    } else if (prop->vehicleType == ForkliftVehicleType) {
        if (prop->forkliftLeftLeverBone != kInvalidBone) {
            anim->DetachControllerFromSeg(prop->forkliftLeftLeverBone, 14);
        }
        if (prop->forkliftRightLeverBone != kInvalidBone) {
            anim->DetachControllerFromSeg(prop->forkliftRightLeverBone, 14);
        }
    }
}

// 0x00547730 (PDB: 0x00549730 / ?VEHICLEOBJ_AnimateControllers@@YAXPAUInstance@@@Z)
void VEHICLEOBJ_AnimateControllers(Instance* instance)
{
    AnimProcessor* anim = instance->animComponent->mAnimProcessor;
    const VehicleObjData* data = static_cast<const VehicleObjData*>(instance->extraData);
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    const float steeringAngle = data->vehicle->GetSteeringAngle();

    if (prop->vehicleType == BikeVehicleType &&
        prop->bikeSteeringBone != kInvalidBone &&
        prop->bikeFrontSuspensionBone != kInvalidBone) {
        const Model* baseModel = instance->object->modelList[instance->currentBaseModel];
        cdc::Vector3 axis = baseModel->segmentList[prop->bikeFrontSuspensionBone].pivot * -1.0f;
        if (!axis.IsZero3()) {
            axis.Normalize3();
            cdc::Quat q;
            q.Build(axis, steeringAngle);
            cdc::Euler euler(q);
            anim->SetController_Vector(prop->bikeSteeringBone, 14, &euler);
        }
    }

    if (prop->vehicleType == ForkliftVehicleType) {
        if (prop->forkliftLeftLeverBone != kInvalidBone) {
            cdc::Euler euler;
            euler.x = steeringAngle * -0.5f;
            euler.y = 0.0f;
            euler.z = 0.0f;
            euler.w = 0.0f;
            anim->SetController_Vector(prop->forkliftLeftLeverBone, 14, &euler);
        }
        if (prop->forkliftRightLeverBone != kInvalidBone) {
            cdc::Euler euler;
            euler.x = steeringAngle * 0.5f;
            euler.y = 0.0f;
            euler.z = 0.0f;
            euler.w = 0.0f;
            anim->SetController_Vector(prop->forkliftRightLeverBone, 14, &euler);
        }
    }
}

// 0x00547b50 (PDB: 0x00549b50 / ?VEHICLEOBJ_Collide@@YAXPAUContact@@H@Z)
void VEHICLEOBJ_Collide(Contact* contacts, int numContacts)
{
    Instance* instance = gPlayer->vehicle;
    if (instance == nullptr) {
        return;
    }

    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);
    if (data->vehicleState == VehicleObjState_Dead) {
        return;
    }

    Body* body = nullptr;
    float sign = 0.0f;
    if (contacts[0].body1 != nullptr && contacts[0].body1->GetClientData() == instance) {
        body = contacts[0].body1;
        sign = 1.0f;
    } else if (contacts[0].body2 != nullptr && contacts[0].body2->GetClientData() == instance) {
        body = contacts[0].body2;
        sign = -1.0f;
    } else {
        return;
    }

    if (body == nullptr) {
        return;
    }

    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    const float cosSlide = std::cos(prop->vehicleParams->slopeSlide * kPi180);

    float impulse = 0.0f;
    Contact* strongest = nullptr;
    if (numContacts <= 0) {
        return;
    }

    for (int i = 0; i < numContacts; ++i) {
        const float nz = contacts[i].cp.normal.z;
        if (nz >= -cosSlide && nz <= cosSlide) {
            const float imp = MULTIBODY_ComputeImpulse(&contacts[i]);
            if (std::fabs(imp) > std::fabs(impulse)) {
                impulse = imp;
                strongest = &contacts[i];
            }
        } else {
            contacts[i].friction = 0.0f;
            contacts[i].restitution = 0.0f;
        }
    }

    if (strongest == nullptr) {
        return;
    }

    const float magnitude = std::fabs(impulse);
    const float mass = body->GetMass();
    if (magnitude <= 5.0f * mass) {
        return;
    }

    const cdc::Vector3 velocityMPH =
        (strongest->cp.normal * impulse) * ((kConvertToMPH / mass) * sign);
    const float mph = velocityMPH.Len3();

    if (mph > prop->crashMPH) {
        for (int i = 0; i < numContacts; ++i) {
            contacts[i].friction = 0.0f;
            contacts[i].restitution = prop->crashRestitution;
        }

        OBJ_TriggerHitReactionEffects(instance, 0x6d, 0xff, 0, nullptr);
        data->mounted = false;
        data->vehicleState = VehicleObjState_Dead;
        data->vehicle->Die();

        Body* chassis = instance->body;
        for (Geometry* geom = chassis->GetFirstGeometry(); geom != nullptr; geom = chassis->GetNextGeometry(geom)) {
            geom->SetFriction(0.3f);
        }

        const cdc::Vector3 extraImpulse =
            cdc::Vector3::Make(0.0f, 0.0f, prop->crashVerticalImpulse, 0.0f);
        const float rx = static_cast<float>(cdc::Random::s_instance.Next() & 0x7fffffu) * kRandUnitScale - 1.0f;
        const float ry = static_cast<float>(cdc::Random::s_instance.Next() & 0x7fffffu) * kRandUnitScale - 1.0f;
        const cdc::Vector3 randOffset = cdc::Vector3::Make(rx, ry, 0.0f, 0.0f) * 200.0f;
        const cdc::Vector3 position = chassis->GetPosition() + randOffset;
        chassis->AddImpulseForce(extraImpulse, position);
        return;
    }

    const cdc::Vector3 bodyPos = body->GetPosition();
    for (int i = 0; i < numContacts; ++i) {
        const float nz = contacts[i].cp.normal.z;
        if (nz > -cosSlide && nz < cosSlide) {
            contacts[i].cp.position =
                bodyPos + (contacts[i].cp.position - bodyPos) * prop->vehicleParams->pingPongFactor;
        }
    }

    if (mph > prop->damageMinMPH) {
        cdc::Vector3* msgVel = static_cast<cdc::Vector3*>(CIRC_Alloc(sizeof(cdc::Vector3)));
        *msgVel = velocityMPH;
        INSTANCE_Post(
            static_cast<Instance*>(gameTrackerX.playerInstance),
            0x4000004,
            static_cast<int>(reinterpret_cast<uintptr_t>(msgVel)));
    }
}

// 0x00548040 (PDB: 0x0054a040 / ?VEHICLEOBJ_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* VEHICLEOBJ_MessageHandler(Instance* instance, Message* message)
{
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);

    switch (message->ID) {
    case 0x40003:
        GenericPlayHostAnimationData(
            reinterpret_cast<evActionPlayHostAnimationData*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x4000a:
        STREAM_SetInstancePosition(
            instance,
            *reinterpret_cast<const cdc::Vector3*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x4000b:
        INSTANCE_SetRotation(
            instance,
            *reinterpret_cast<const cdc::Euler*>(static_cast<uintptr_t>(message->Data)));
        return nullptr;

    case 0x4000e:
    case 0x4004a:
        if (message->Data != 0) {
            data->vehicleState = VehicleObjState_PuppetMode;
            VEHICLEOBJ_DetachControllers(instance);
            VehicleObjData* curData = static_cast<VehicleObjData*>(instance->extraData);
            if (curData->vehicle != nullptr) {
                delete curData->vehicle;
                curData->vehicle = nullptr;
            }
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        return nullptr;

    case 0x40017:
        data->mounted = false;
        if (data->vehicleState != VehicleObjState_Dead) {
            OBJ_TriggerHitReactionEffects(instance, 0x6c, 0xff, 0, nullptr);
        }
        data->vehicleState = VehicleObjState_Dead;
        data->vehicle->Die();
        for (Geometry* geom = instance->body->GetFirstGeometry();
             geom != nullptr;
             geom = instance->body->GetNextGeometry(geom)) {
            geom->SetFriction(0.3f);
        }
        return nullptr;

    case 0x4004b:
        gPlayer->interpoBlend->Deactivate(true);
        INSTANCE_Post(
            static_cast<Instance*>(gameTrackerX.playerInstance),
            0x4004b,
            static_cast<int>(reinterpret_cast<uintptr_t>(instance)));
        return nullptr;

    case 0x4004d: {
        const float speed = static_cast<float>(message->Data) * kConvertFromMPH;
        const cdc::Quat q = instance->body->GetQuaternion();
        const cdc::Vector3 forward = q.Rotate(cdc::Vector3::Make(0.0f, -1.0f, 0.0f, 0.0f));
        const cdc::Vector3 v = forward * speed;
        instance->body->SetLinearVelocity(v);
        return nullptr;
    }

    case 0x4004e:
        if (message->Data != 0) {
            if (!data->mounted) {
                OBJ_PlayAnimLoop(instance, prop->vehicleIdleAnim);
                data->vehicleState = VehicleObjState_Idle;
                data->vehicle->Mount();
                INSTANCE_Post(static_cast<Instance*>(gameTrackerX.playerInstance), 0x4004e, 0);
                data->mounted = true;
            }
        } else {
            if (data->mounted) {
                OBJ_PlayAnimOnce(instance, prop->vehicleDismountAnim);
                if (data->vehicleState != VehicleObjState_Dead) {
                    data->vehicleState = VehicleObjState_Dismount;
                    data->vehicle->Dismount();
                }
                data->mounted = false;
            }
        }
        return nullptr;

    case 0x40084:
        OBJ_SetRADScanTarget(instance, message->Data != 0);
        return nullptr;

    case 0x100019:
        return nullptr;

    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;

    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;

    case 0x800077:
        OBJ_PlayAnimOnce(instance, prop->vehicleMountAnim);
        data->vehicleState = VehicleObjState_Mount;
        return nullptr;

    case 0x800078:
        return nullptr;

    case 0x800083: {
        Body* body = instance->body;
        if (body != nullptr) {
            const evExternalForceData* forceData =
                reinterpret_cast<const evExternalForceData*>(static_cast<uintptr_t>(message->Data));
            const cdc::Vector3 vImpactPos =
                forceData->vImpactPos.IsZero3() ? body->GetPosition() : forceData->vImpactPos;
            body->WakeUp();
            if (!forceData->vImpulse.IsZero3()) {
                body->AddImpulseForce(forceData->vImpulse, vImpactPos);
            }
            if (!forceData->vForce.IsZero3()) {
                body->AddForce(forceData->vForce, vImpactPos);
            }
            if (!forceData->vTorque.IsZero3()) {
                body->AddTorque(forceData->vTorque);
            }
        }
        return nullptr;
    }

    case 0x800140:
        data->locked = (message->Data != 0);
        return nullptr;

    case 0x800141:
        data->engagementDir = static_cast<uint8_t>(message->Data);
        return nullptr;

    case 0x800150:
        if (message->Data >= 0 && message->Data < 7) {
            // Retail quirk: (uint16_t)0x40000 truncates to 0 before shifting left.
            const uint16_t mask = static_cast<uint16_t>(0x40000u) << message->Data;
            instance->iflags3 |= static_cast<int>(mask);
        }
        return nullptr;

    case 0x800151:
        if (message->Data >= 0 && message->Data < 7) {
            // Retail quirk: (uint16_t)0x40000 truncates to 0 before shifting left.
            const uint16_t mask = static_cast<uint16_t>(0x40000u) << message->Data;
            instance->iflags3 &= ~static_cast<int>(mask);
        }
        return nullptr;

    case 0x800152:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x800300: {
        const evContactNotifyData* contactData =
            reinterpret_cast<const evContactNotifyData*>(static_cast<uintptr_t>(message->Data));
        VEHICLEOBJ_Collide(contactData->contact, contactData->numContacts);
        return nullptr;
    }

    case 0x1000000:
        SetWasHitData(message, data->wasHitData);
        if (instance == gPlayer->vehicle) {
            const evMonsterHitData* hitData =
                reinterpret_cast<const evMonsterHitData*>(static_cast<uintptr_t>(message->Data));
            if (hitData->attackType != 8) {
                INSTANCE_Post(
                    static_cast<Instance*>(gameTrackerX.playerInstance),
                    0x1000000,
                    message->Data);
            }
        }
        return nullptr;

    case 0x8000000:
        switch (data->vehicleState) {
        case VehicleObjState_Mount:
            OBJ_PlayAnimLoop(instance, prop->vehicleIdleAnim);
            data->vehicleState = VehicleObjState_Idle;
            break;
        case VehicleObjState_Dismount:
            OBJ_PlayAnimLoop(instance, prop->vehicleUnmountedAnim);
            data->vehicleState = VehicleObjState_Unmounted;
            break;
        case VehicleObjState_Accelerating:
            OBJ_PlayAnimLoop(instance, prop->vehicleDriveAnim);
            data->vehicleState = VehicleObjState_Driving;
            break;
        default:
            break;
        }
        return nullptr;

    case 0x8000008: {
        const evAnimationInstanceSwitchData* animData =
            reinterpret_cast<const evAnimationInstanceSwitchData*>(
                static_cast<uintptr_t>(message->Data));
        G2EmulationInstanceSwitchAnimation(
            instance, animData->anim, animData->frame, animData->frames, animData->mode);
        return nullptr;
    }

    case 0x8000010:
        G2EmulationInstanceSetMode(instance, 0, message->Data);
        return nullptr;

    default:
        return message;
    }
}

// 0x00548a70 (PDB: 0x0054aa70 / ?VEHICLEOBJ_AnimateSegments@@YA_NPAUInstance@@PAVMatrix@cdc@@H@Z)
bool VEHICLEOBJ_AnimateSegments(Instance* instance, cdc::Matrix* R, int numMatrices)
{
    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);
    Vehicle* vehicle = data->vehicle;
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    const float steeringAngle = vehicle->GetSteeringAngle();
    const Model* renderModel = instance->object->modelList[instance->currentRenderModel];

    for (int i = 0; i < numMatrices; ++i) {
        R[i].BuildTranslation(renderModel->segmentList[i].pivot);
    }

    for (int i = 0; i < Vehicle::MAX_WHEELS; ++i) {
        const WheelProp* wp = prop->wheelProps[i];
        if (wp == nullptr || wp->boneId == kInvalidBone) {
            continue;
        }

        const Wheel* wheel = vehicle->GetWheel(i);
        cdc::Matrix& segMat = R[wp->boneId];
        cdc::Vector3 p = ToVec3(segMat.col3);

        if (prop->vehicleType == BikeVehicleType) {
            cdc::Quat qSpin;
            qSpin.Build(cdc::Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f), wheel->spinAngle);
            segMat.Build(qSpin, p);
        } else {
            cdc::Quat qSpin;
            qSpin.Build(cdc::Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f), wheel->spinAngle);
            cdc::Quat qw = qSpin;
            if ((wp->params.flags & WheelParams::STEER) != 0) {
                const float s = ((wp->params.flags & WheelParams::FRONT) != 0)
                    ? steeringAngle
                    : -steeringAngle;
                cdc::Quat qSteer;
                qSteer.Build(cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f), s);
                qw = cdc::QuatMul(qSteer, qSpin);
            }
            p = p + cdc::Vector3::Make(0.0f, 0.0f, wheel->initialLength - wheel->length, 0.0f);
            segMat.Build(qw, p);
        }
    }

    if (prop->vehicleType == BikeVehicleType) {
        const Model* baseModel = instance->object->modelList[instance->currentBaseModel];

        if (prop->bikeSteeringBone != kInvalidBone && prop->bikeFrontSuspensionBone != kInvalidBone) {
            cdc::Matrix& steerMat = R[prop->bikeSteeringBone];
            const cdc::Vector3 p = ToVec3(steerMat.col3);
            cdc::Vector3 axis = baseModel->segmentList[prop->bikeFrontSuspensionBone].pivot * -1.0f;
            if (!axis.IsZero3()) {
                axis.Normalize3();
                cdc::Quat q;
                q.Build(axis, steeringAngle);
                steerMat.Build(q, p);
            }
        }

        if (prop->bikeFrontSuspensionBone != kInvalidBone) {
            cdc::Matrix& frontMat = R[prop->bikeFrontSuspensionBone];
            const cdc::Vector3 d = ToVec3(frontMat.col3);
            const float absDz = std::fabs(d.z);
            if (absDz > FLT_EPSILON) {
                const Wheel* frontWheel = vehicle->GetWheel(0);
                const float scale = (frontWheel->length - frontWheel->initialLength) / absDz;
                const cdc::Vector3 p = d + d * scale;
                frontMat.col3.x = p.x;
                frontMat.col3.y = p.y;
                frontMat.col3.z = p.z;
            }
        }

        if (prop->bikeRearSuspensionBone != kInvalidBone) {
            cdc::Matrix& rearMat = R[prop->bikeRearSuspensionBone];
            const cdc::Vector3 p = ToVec3(rearMat.col3);
            const cdc::Vector3 d = baseModel->segmentList[prop->wheelProps[1]->boneId].pivot;
            const float len = d.Len3();
            if (len > FLT_EPSILON) {
                const float theta0 = std::atan2(d.z, d.y);
                const Wheel* rearWheel = vehicle->GetWheel(1);
                const float sinVal = ClampFloat(
                    (rearWheel->length - rearWheel->initialLength + d.z) / len,
                    -1.0f,
                    1.0f);
                const float deltaAngle = -(std::asin(sinVal) - theta0);
                cdc::Quat q;
                q.Build(cdc::Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f), deltaAngle);
                rearMat.Build(q, p);
            }
        }
    }

    if (prop->vehicleType == ForkliftVehicleType) {
        if (prop->forkliftBone != kInvalidBone) {
            cdc::Matrix& forkMat = R[prop->forkliftBone];
            if (data->auxJoint != nullptr) {
                const cdc::Vector3 p = ToVec3(forkMat.col3) +
                    cdc::Vector3::Make(0.0f, 0.0f, data->auxJoint->GetPrismaticTranslation(), 0.0f);
                forkMat.col3.x = p.x;
                forkMat.col3.y = p.y;
                forkMat.col3.z = p.z;
            }
        }

        if (prop->forkliftLeftLeverBone != kInvalidBone) {
            cdc::Matrix& leverMat = R[prop->forkliftLeftLeverBone];
            const cdc::Vector3 p = ToVec3(leverMat.col3);
            cdc::Quat q;
            q.Build(cdc::Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f), steeringAngle * -0.5f);
            leverMat.Build(q, p);
        }

        if (prop->forkliftRightLeverBone != kInvalidBone) {
            cdc::Matrix& leverMat = R[prop->forkliftRightLeverBone];
            const cdc::Vector3 p = ToVec3(leverMat.col3);
            cdc::Quat q;
            q.Build(cdc::Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f), steeringAngle * 0.5f);
            leverMat.Build(q, p);
        }

        if (prop->forkliftRoofLightBone != kInvalidBone) {
            cdc::Matrix& lightMat = R[prop->forkliftRoofLightBone];
            const cdc::Vector3 p = ToVec3(lightMat.col3);
            cdc::Quat q;
            q.Build(cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f), data->lightAngle);
            lightMat.Build(q, p);
            data->lightAngle += gameTrackerX.timeMult * kRoofLightRadPerFrame;
        }
    }

    return false;
}

// 0x00549450 (PDB: 0x0054b450 / ?VEHICLEOBJ_UpdatePose@@YAXPAUInstance@@@Z)
// Note: SecuROM-wrapped in retail; builds local segment matrices via VEHICLEOBJ_AnimateSegments
// and updates the instance's animated pose matrices.
void VEHICLEOBJ_UpdatePose(Instance* instance)
{
    if (instance->object == nullptr || instance->matrix == nullptr) {
        return;
    }

    const Model* model = instance->object->modelList[instance->currentRenderModel];
    if (model == nullptr) {
        return;
    }

    constexpr int kMaxVehicleSegments = 21;
    cdc::Matrix R[kMaxVehicleSegments];
    const int numMatrices =
        (model->numSegments < kMaxVehicleSegments) ? model->numSegments : kMaxVehicleSegments;
    VEHICLEOBJ_AnimateSegments(instance, R, numMatrices);

    if (instance->body != nullptr) {
        MULTIBODY_UpdateInstanceFromBody(instance, instance->body);
    }
    for (int i = 1; i < numMatrices; ++i) {
        const int parent = model->segmentList[i].parent;
        if (parent >= 0 && parent < numMatrices) {
            instance->matrix[i] = instance->matrix[parent] * R[i];
        } else {
            instance->matrix[i] = R[i];
        }
    }
}

// 0x00549510 (PDB: 0x0054b510 / ?VEHICLEOBJ_BuildFork@@YAXPAUInstance@@@Z)
void VEHICLEOBJ_BuildFork(Instance* instance)
{
    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    if (prop->forkliftBone == kInvalidBone) {
        return;
    }

    const HModel* hModel = instance->hModelList;
    for (int i = 0; i < hModel->numHPrims; ++i) {
        HPrim* prim = &hModel->hPrimList[i];
        if (prim->segment != prop->forkliftBone) {
            continue;
        }
        for (Geometry* geom = instance->body->GetFirstGeometry();
             geom != nullptr;
             geom = instance->body->GetNextGeometry(geom)) {
            GeometryClientData* gcd = static_cast<GeometryClientData*>(geom->GetClientData());
            if (gcd->prim == prim) {
                cdc::Alloc::Default()->Free(gcd);
                gMultibodySystem->DestroyGeometry(geom);
                break;
            }
        }
    }

    VEHICLEOBJ_UpdatePose(instance);

    Body* forkBody = MULTIBODY_CreateBodyFromBone(
        instance, 0, prop->forkliftBone, prop->rigidBodyProp, nullptr);
    Joint* forkJoint = nullptr;

    if (forkBody != nullptr) {
        MassProperties massProps;
        massProps.mass = forkBody->GetMass();
        massProps.I = forkBody->GetI();
        massProps.I *= 4.0f;
        forkBody->SetMassProperties(massProps);

        for (Geometry* geom = forkBody->GetFirstGeometry();
             geom != nullptr;
             geom = forkBody->GetNextGeometry(geom)) {
            geom->SetCategory(kGeomCategoryVehicle);
            geom->SetFriction(0.5f);
            geom->SetRestitution(0.0f);
        }

        forkJoint = gMultibodySystem->CreateJoint();
        if (forkJoint != nullptr) {
            const cdc::Vector3 upAxis = cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f);
            const cdc::Vector3 anchor = forkBody->GetPosition();
            forkJoint->SetPrismatic(instance->body, forkBody, anchor, upAxis);
            forkJoint->EnableMotor(0, true);
            forkJoint->SetMotorMaxForce(0, prop->forkliftMotorForce);
            forkJoint->SetMotor(0, 0.0f);
        }
    }

    data->auxBody = forkBody;
    data->auxJoint = forkJoint;
}

// 0x00549780 (PDB: 0x0054b780 / ?VEHICLEOBJ_SetupPhysics@@YAXPAUInstance@@@Z)
void VEHICLEOBJ_SetupPhysics(Instance* instance)
{
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    MULTIBODY_CreateBodyFromModel(instance, 0, prop->rigidBodyProp, nullptr);

    for (Geometry* geom = instance->body->GetFirstGeometry();
         geom != nullptr;
         geom = instance->body->GetNextGeometry(geom)) {
        geom->SetCategory(kGeomCategoryVehicle);
    }

    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);
    const cdc::Vector3 up = cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f);
    const cdc::Vector3 forward = cdc::Vector3::Make(0.0f, -1.0f, 0.0f, 0.0f);

    Vehicle* vehicle = nullptr;
    if (prop->vehicleType == BikeVehicleType) {
        void* mem = cdc::Alloc::Default()->Alloc(sizeof(Bike), cdc::kMemTagDefault);
        if (mem != nullptr) {
            vehicle = new (mem) Bike(gMultibodySystem, prop->vehicleParams, instance->body, up, forward);
        }
    } else {
        void* mem = cdc::Alloc::Default()->Alloc(sizeof(Vehicle), cdc::kMemTagDefault);
        if (mem != nullptr) {
            vehicle = new (mem) Vehicle(gMultibodySystem, prop->vehicleParams, instance->body, up, forward);
        }
    }

    data->vehicle = vehicle;
    vehicle->SetNearGeometryCallback(VEHICLEOBJ_LineProbeGeometryCulling, instance->body);
    vehicle->SetNearMeshCallback(VEHICLEOBJ_LineProbeMeshCulling, nullptr, 0xff);

    for (int i = 0; i < Vehicle::MAX_WHEELS; ++i) {
        const WheelProp* wp = prop->wheelProps[i];
        if (wp == nullptr) {
            continue;
        }

        const int rank = wp->sphereRank;
        const HModel* hModel = instance->hModelList;
        const HSphere* sphere = nullptr;
        const HMarker* hardPoint = nullptr;

        for (int p = 0; p < hModel->numHPrims; ++p) {
            const HPrim& prim = hModel->hPrimList[p];
            if (prim.type == 1) {
                const HSphere* hs = prim.data.hsphere;
                if (hs->id != 2 && static_cast<uint8_t>(hs->rank) == rank) {
                    sphere = hs;
                }
            } else if (prim.type == 8) {
                const HMarker* hm = prim.data.hmarker;
                if (hm->index == wp->hardPointMarkerId) {
                    hardPoint = hm;
                }
            }
        }

        if (sphere != nullptr && hardPoint != nullptr) {
            const cdc::Vector3 anchor = cdc::Vector3::Make(
                static_cast<float>(sphere->pos[0]),
                static_cast<float>(sphere->pos[1]),
                hardPoint->pz,
                0.0f) - instance->centerOfMass;
            const float initialLength = hardPoint->pz - static_cast<float>(sphere->pos[2]);
            const float radius = static_cast<float>(sphere->radius);
            vehicle->AddWheel(&wp->params, anchor, initialLength, radius);
        }
    }

    if (prop->vehicleType == ForkliftVehicleType) {
        VEHICLEOBJ_BuildFork(instance);
    }

    VEHICLEOBJ_AttachControllers(instance);
}

} // namespace

// 0x00547320 (PDB: 0x00549320 / ?VEHICLEOBJ_NearBodyCallback@@YA_NPAVMesh@@PAVGeometry@@1@Z)
bool VEHICLEOBJ_NearBodyCallback(Mesh* /*mesh*/, Geometry* g1, Geometry* g2)
{
    Geometry* vehGeom = nullptr;
    Geometry* otherGeom = nullptr;
    if (g1->GetCategory() == kGeomCategoryVehicle) {
        vehGeom = g1;
        otherGeom = g2;
    } else if (g2->GetCategory() == kGeomCategoryVehicle) {
        vehGeom = g2;
        otherGeom = g1;
    } else {
        return true;
    }

    if (vehGeom == nullptr || otherGeom == nullptr) {
        return true;
    }

    int otherRank = 0;
    const GeometryClientData* otherGcd =
        static_cast<const GeometryClientData*>(otherGeom->GetClientData());
    if (otherGcd != nullptr && otherGcd->prim != nullptr && otherGcd->prim->type == 5) {
        const HBox* hbox = otherGcd->prim->data.hbox;
        otherRank = static_cast<uint8_t>(hbox->rank);
    }

    int vehRank = 0;
    const GeometryClientData* vehGcd =
        static_cast<const GeometryClientData*>(vehGeom->GetClientData());
    if (vehGcd != nullptr && vehGcd->prim != nullptr && vehGcd->prim->type == 5) {
        const HBox* hbox = vehGcd->prim->data.hbox;
        vehRank = static_cast<uint8_t>(hbox->rank);
    }

    const Instance* vehInst = static_cast<const Instance*>(vehGcd->instance);
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(vehInst->data);
    if (prop->vehicleType == ForkliftVehicleType && otherRank == 44 && vehRank == otherRank) {
        return false;
    }

    return true;
}

// 0x005473c0 (PDB: 0x005493c0 / ?VEHICLEOBJ_NearPlayerCallback@@YA_NPAVMesh@@PAVGeometry@@1@Z)
bool VEHICLEOBJ_NearPlayerCallback(Mesh* /*mesh*/, Geometry* g1, Geometry* g2)
{
    Geometry* vehGeom = nullptr;
    Geometry* otherGeom = nullptr;
    if (g1->GetCategory() == kGeomCategoryVehicle) {
        vehGeom = g1;
        otherGeom = g2;
    } else if (g2->GetCategory() == kGeomCategoryVehicle) {
        vehGeom = g2;
        otherGeom = g1;
    }

    const uint8_t otherCat = otherGeom->GetCategory();
    void* vehClient = vehGeom->GetBody()->GetClientData();

    if (otherCat == 8) {
        if (vehClient == gPlayer->vehicle) {
            return false;
        }
    } else if (otherCat == 10) {
        if (otherGeom->GetBody() != nullptr) {
            const BaseInstance* otherInst =
                static_cast<const BaseInstance*>(otherGeom->GetBody()->GetClientData());
            if (vehClient == otherInst->LinkParent) {
                return false;
            }
        }
    }

    return true;
}

// 0x00547460 (PDB: 0x00549460 / ?VEHICLEOBJ_NearEnemyCallback@@YA_NPAVMesh@@PAVGeometry@@1@Z)
bool VEHICLEOBJ_NearEnemyCallback(Mesh* /*mesh*/, Geometry* g1, Geometry* g2)
{
    Geometry* vehGeom = nullptr;
    Geometry* otherGeom = nullptr;
    if (g1->GetCategory() == kGeomCategoryVehicle) {
        vehGeom = g1;
        otherGeom = g2;
    } else if (g2->GetCategory() == kGeomCategoryVehicle) {
        vehGeom = g2;
        otherGeom = g1;
    }

    const uint8_t otherCat = otherGeom->GetCategory();
    void* vehClient = vehGeom->GetBody()->GetClientData();

    if (otherCat == 10 && otherGeom->GetBody() != nullptr) {
        const BaseInstance* otherInst =
            static_cast<const BaseInstance*>(otherGeom->GetBody()->GetClientData());
        if (vehClient == otherInst->LinkParent) {
            return false;
        }
    }

    return true;
}

// 0x005474e0 (PDB: 0x005494e0 / ?VEHICLEOBJ_LineProbeGeometryCulling@@YA_NPAVGeometry@@PAX@Z)
bool VEHICLEOBJ_LineProbeGeometryCulling(Geometry* geometry, void* data)
{
    if (geometry->GetBody() == data) {
        return false;
    }

    const uint8_t cat = geometry->GetCategory();
    if (cat == 3) {
        return false;
    }

    if (cat == 4 || cat == 8 || cat == 10) {
        const GeometryClientData* gcd =
            static_cast<const GeometryClientData*>(geometry->GetClientData());
        if (gcd != nullptr) {
            if (gcd->prim != nullptr && (gcd->prim->hpFlags & 1u) == 0) {
                return false;
            }
            if (gcd->instance != nullptr) {
                if ((gcd->instance->iflags2 & 0x24000000) != 0) {
                    return false;
                }
                if ((gcd->instance->iflags & 0x40) != 0) {
                    return false;
                }
                if (gcd->instance == gameTrackerX.playerInstance) {
                    return false;
                }
            }
        }
    }

    return true;
}

// 0x00547560 (PDB: 0x00549560 / ?VEHICLEOBJ_LineProbeMeshCulling@@YA_NPAVMesh@@PAX@Z)
bool VEHICLEOBJ_LineProbeMeshCulling(Mesh* mesh, void* /*data*/)
{
    const TerrainGroup* tg = static_cast<const TerrainGroup*>(mesh->m_clientData);
    return (tg->flags & 2u) == 0;
}

// 0x005478e0 (PDB: 0x005498e0 / ?VEHICLEOBJ_Query@@YAIPAUInstance@@I@Z)
unsigned int VEHICLEOBJ_Query(Instance* instance, unsigned int query)
{
    const VehicleObjData* data = static_cast<const VehicleObjData*>(instance->extraData);
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);

    switch (query) {
    case 0x02:
        return 0x40000u;
    case 0x18:
        return ((data->state.mode >> 13) ^ 1u) & 1u;
    case 0x19:
        return (data->state.mode >> 13) & 1u;
    case 0x48:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&prop->engage));
    case 0x55:
        return 0u;
    case 0xcc:
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(prop->rigidBodyProp));
    case 0xd4:
        return static_cast<unsigned int>(data->mounted);
    case 0xeb:
        return static_cast<unsigned int>(QueryWasHit(data->wasHitData));
    case 0xec:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));
    case 0xed:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitAtom(data->wasHitData)));
    case 0xee:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitHPrim(data->wasHitData)));
    case 0x132:
        return static_cast<unsigned int>(!data->locked);
    case 0x133:
        if (data->vehicle != nullptr) {
            return static_cast<unsigned int>(static_cast<int>(data->vehicle->GetRelativeMPH()));
        }
        return 0u;
    case 0x134:
        return static_cast<unsigned int>(data->engagementDir);
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x00548760 (PDB: 0x0054a760 / ?VEHICLEOBJ_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void VEHICLEOBJ_Process(Instance* instance, GameTracker* /*gameTracker*/)
{
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);

    if (data->vehicleState == VehicleObjState_PuppetMode) {
        return;
    }

    G2EmulationInstancePlayAnimation(instance);
    OBJ_CheckLatentEffects(instance, gameTrackerX.timeMult);

    if ((data->state.mode & 0x100000u) != 0) {
        INSTANCE_Post(instance, 0x8000000, 0);
        data->state.mode &= ~0x100000u;
    }

    if (instance == gPlayer->vehicle && data->vehicleState == VehicleObjState_Dead) {
        INSTANCE_Post(static_cast<Instance*>(gameTrackerX.playerInstance), 0x40017, 0);
    }

    VEHICLEOBJ_AnimateControllers(instance);

    const uint8_t lastWheelContactBits = data->wheelContactBits;
    data->wheelContactBits = 0;

    int numWheelsOnGround = 0;
    float suspensionSpeed = 0.0f;

    for (int i = 0; i < data->vehicle->GetNumWheels(); ++i) {
        const Wheel* wheel = data->vehicle->GetWheel(i);
        if (wheel->contact) {
            ++numWheelsOnGround;
            if (instance->body->GetLinearVelocity().Len3() > 50.0f) {
                data->wheelContactBits |= static_cast<uint8_t>(1u << i);
            }
            if (wheel->suspensionSpeed < suspensionSpeed) {
                suspensionSpeed = wheel->suspensionSpeed;
            }
        }
    }

    if (suspensionSpeed < -prop->landingTrigger) {
        OBJ_TriggerHitReactionEffects(instance, 0x6e, 0xff, 0, nullptr);
    }

    if (numWheelsOnGround == 0) {
        OBJ_TriggerHitReactionEffects(instance, 0x73, 0xff, 0, nullptr);
    }

    const float steeringAngle = data->vehicle->GetSteeringAngle() * k180Pi;
    if (data->steeringAngle < prop->steeringTrigger && steeringAngle > prop->steeringTrigger) {
        OBJ_TriggerHitReactionEffects(instance, 0x6f, 0xff, 0, nullptr);
    } else if (data->steeringAngle > prop->steeringTrigger && steeringAngle < prop->steeringTrigger) {
        OBJ_TriggerHitReactionEffects(instance, 0x70, 0xff, 0, nullptr);
    } else if (data->steeringAngle > -prop->steeringTrigger && steeringAngle < -prop->steeringTrigger) {
        OBJ_TriggerHitReactionEffects(instance, 0x71, 0xff, 0, nullptr);
    } else if (data->steeringAngle < -prop->steeringTrigger && steeringAngle > -prop->steeringTrigger) {
        OBJ_TriggerHitReactionEffects(instance, 0x72, 0xff, 0, nullptr);
    }
    data->steeringAngle = steeringAngle;

    if (lastWheelContactBits != data->wheelContactBits) {
        for (int i = 0; i < data->vehicle->GetNumWheels(); ++i) {
            const unsigned int bit = 1u << i;
            if ((lastWheelContactBits & bit) != (data->wheelContactBits & bit)) {
                const int effectId = ((data->wheelContactBits & bit) != 0) ? (0x64 + i) : (0x68 + i);
                OBJ_TriggerHitReactionEffects(instance, effectId, 0xff, 0, nullptr);
            }
        }
    }

    OBJ_DisplayRADData(instance);
}

// 0x00549a70 (PDB: 0x0054ba70 / ?VEHICLEOBJ_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void VEHICLEOBJ_Init(Instance* instance, GameTracker* /*gameTracker*/)
{
    if ((instance->iflags & 0x20000) != 0) {
        if (gPlayer != nullptr && gPlayer->vehicle == instance) {
            INSTANCE_Post(static_cast<Instance*>(gameTrackerX.playerInstance), 0x4004c, 0);
        }

        VEHICLEOBJ_DetachControllers(instance);

        VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);
        if (data->sound != nullptr) {
            data->sound->~VehicleSound();
            cdc::Alloc::Default()->Free(data->sound);
            data->sound = nullptr;
        }
        if (data->vehicle != nullptr) {
            delete data->vehicle;
            data->vehicle = nullptr;
        }
        if (data->auxBody != nullptr) {
            MULTIBODY_RemoveBodyFromRigidBodySystem(data->auxBody);
            data->auxBody = nullptr;
            data->auxJoint = nullptr;
        }
        return;
    }

    VehicleObjData* data = static_cast<VehicleObjData*>(
        cdc::Alloc::Default()->Alloc(sizeof(VehicleObjData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(VehicleObjData));
    instance->extraData = data;

    data->mounted = false;
    data->locked = false;
    data->wheelContactBits = 0xff;
    data->wasHitData.lastHitTime = 0;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* renderModel = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(
        instance, 0, 0, static_cast<short>(renderModel->numSegments - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);

    if (instance->body != nullptr || instance->animatedGeoms != nullptr) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }

    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);
    OBJ_PlayAnimLoop(instance, prop->vehicleUnmountedAnim);
    data->vehicleState = VehicleObjState_Unmounted;

    VEHICLEOBJ_SetupPhysics(instance);

    void* soundMem = cdc::Alloc::Default()->Alloc(sizeof(VehicleSound), cdc::kMemTagDefault);
    if (soundMem != nullptr) {
        data->sound = new (soundMem) VehicleSound(prop->soundDrive, instance->object->name);
    } else {
        data->sound = nullptr;
    }

    data->state.mode = 0x1001;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, VEHICLEOBJ_MessageHandler, 0);
    instance->maxCheckeeDistance = 2048.0f;
    OBJ_InitRADData(instance);
}

// 0x00549c30 (PDB: 0x0054bc30 / ?VEHICLEOBJ_AdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void VEHICLEOBJ_AdditionalCollide(Instance* instance, GameTracker* /*gameTracker*/)
{
    VehicleObjData* data = static_cast<VehicleObjData*>(instance->extraData);
    const uint8_t vehicleState = data->vehicleState;
    if (vehicleState == VehicleObjState_PuppetMode) {
        return;
    }

    const float dt = (gameTrackerX.timeMult < 2.0f) ? gameTrackerX.timeMult : 2.0f;
    const Vehicle::State physState = data->vehicle->GetState();
    const VehicleObjProp* prop = static_cast<const VehicleObjProp*>(instance->data);

    if (gPlayer->vehicle == instance && vehicleState != VehicleObjState_Dead) {
        bool gas = false;
        bool brake = false;
        if (gPlayerControl_Enabled) {
            gas = IsActionPressed(INPUTACTION_VehicleGas);
            brake = IsActionPressed(INPUTACTION_VehicleBrake);
        }

        const float mph = data->vehicle->GetRelativeMPH();

        switch (vehicleState) {
        case VehicleObjState_Idle:
            switch (physState) {
            case Vehicle::Reversing:
                OBJ_PlayAnimLoop(instance, prop->vehicleReverseAnim);
                data->vehicleState = VehicleObjState_Reversing;
                break;
            case Vehicle::Coasting:
                OBJ_PlayAnimLoop(instance, prop->vehicleCoastAnim);
                data->vehicleState = VehicleObjState_Coasting;
                break;
            case Vehicle::Braking:
                OBJ_PlayAnimLoop(instance, prop->vehicleBrakeAnim);
                data->vehicleState = VehicleObjState_Braking;
                break;
            case Vehicle::Accelerating:
                if (mph < prop->vehicleParams->idleMPH) {
                    OBJ_PlayAnimOnce(instance, prop->vehicleAccelerateAnim);
                    data->vehicleState = VehicleObjState_Accelerating;
                } else {
                    OBJ_PlayAnimLoop(instance, prop->vehicleDriveAnim);
                    data->vehicleState = VehicleObjState_Driving;
                }
                break;
            default:
                break;
            }
            break;

        case VehicleObjState_Coasting:
            switch (physState) {
            case Vehicle::Reversing:
                OBJ_PlayAnimLoop(instance, prop->vehicleReverseAnim);
                data->vehicleState = VehicleObjState_Reversing;
                break;
            case Vehicle::Idle:
                OBJ_PlayAnimLoop(instance, prop->vehicleIdleAnim);
                data->vehicleState = VehicleObjState_Idle;
                break;
            case Vehicle::Braking:
                OBJ_PlayAnimLoop(instance, prop->vehicleBrakeAnim);
                data->vehicleState = VehicleObjState_Braking;
                break;
            case Vehicle::Accelerating:
                if (mph < prop->vehicleParams->idleMPH) {
                    OBJ_PlayAnimOnce(instance, prop->vehicleAccelerateAnim);
                    data->vehicleState = VehicleObjState_Accelerating;
                } else {
                    OBJ_PlayAnimLoop(instance, prop->vehicleDriveAnim);
                    data->vehicleState = VehicleObjState_Driving;
                }
                break;
            default:
                break;
            }
            break;

        case VehicleObjState_Driving:
            switch (physState) {
            case Vehicle::Reversing:
                OBJ_PlayAnimLoop(instance, prop->vehicleReverseAnim);
                data->vehicleState = VehicleObjState_Reversing;
                break;
            case Vehicle::Idle:
                OBJ_PlayAnimLoop(instance, prop->vehicleIdleAnim);
                data->vehicleState = VehicleObjState_Idle;
                break;
            case Vehicle::Coasting:
                OBJ_PlayAnimLoop(instance, prop->vehicleCoastAnim);
                data->vehicleState = VehicleObjState_Coasting;
                break;
            case Vehicle::Braking:
                OBJ_PlayAnimLoop(instance, prop->vehicleBrakeAnim);
                data->vehicleState = VehicleObjState_Braking;
                break;
            case Vehicle::Accelerating:
                if (mph < prop->vehicleParams->idleMPH) {
                    OBJ_PlayAnimOnce(instance, prop->vehicleAccelerateAnim);
                    data->vehicleState = VehicleObjState_Accelerating;
                }
                break;
            default:
                break;
            }
            break;

        case VehicleObjState_Reversing:
            switch (physState) {
            case Vehicle::Idle:
                OBJ_PlayAnimLoop(instance, prop->vehicleIdleAnim);
                data->vehicleState = VehicleObjState_Idle;
                break;
            case Vehicle::Coasting:
                OBJ_PlayAnimLoop(instance, prop->vehicleCoastAnim);
                data->vehicleState = VehicleObjState_Coasting;
                break;
            case Vehicle::Braking:
                OBJ_PlayAnimLoop(instance, prop->vehicleBrakeAnim);
                data->vehicleState = VehicleObjState_Braking;
                break;
            case Vehicle::Accelerating:
                if (mph < prop->vehicleParams->idleMPH) {
                    OBJ_PlayAnimOnce(instance, prop->vehicleAccelerateAnim);
                    data->vehicleState = VehicleObjState_Accelerating;
                } else {
                    OBJ_PlayAnimLoop(instance, prop->vehicleDriveAnim);
                    data->vehicleState = VehicleObjState_Driving;
                }
                break;
            default:
                break;
            }
            break;

        case VehicleObjState_Braking:
            switch (physState) {
            case Vehicle::Reversing:
                OBJ_PlayAnimLoop(instance, prop->vehicleReverseAnim);
                data->vehicleState = VehicleObjState_Reversing;
                break;
            case Vehicle::Idle:
                OBJ_PlayAnimLoop(instance, prop->vehicleIdleAnim);
                data->vehicleState = VehicleObjState_Idle;
                break;
            case Vehicle::Coasting:
                OBJ_PlayAnimLoop(instance, prop->vehicleCoastAnim);
                data->vehicleState = VehicleObjState_Coasting;
                break;
            case Vehicle::Accelerating:
                if (mph < prop->vehicleParams->idleMPH) {
                    OBJ_PlayAnimOnce(instance, prop->vehicleAccelerateAnim);
                    data->vehicleState = VehicleObjState_Accelerating;
                } else {
                    OBJ_PlayAnimLoop(instance, prop->vehicleDriveAnim);
                    data->vehicleState = VehicleObjState_Driving;
                }
                break;
            default:
                break;
            }
            break;

        default:
            break;
        }

        if (data->sound != nullptr) {
            VehicleSoundReport report;
            report.airSpeed = data->vehicle->GetMPH();
            report.groundSpeed = data->vehicle->GetRelativeMPH();
            report.engineRPM = data->vehicle->GetRPM();
            report.brake = data->vehicle->GetBrakeStrength();
            report.position = instance->position;
            report.suspension = 0.0f;
            report.material = 0;

            for (int i = 0; i < data->vehicle->GetNumWheels(); ++i) {
                const Wheel* wheel = data->vehicle->GetWheel(i);
                report.suspension += wheel->suspensionForce;
                if (report.material == 0 && wheel->face != nullptr) {
                    report.material = wheel->face->materialType;
                }
            }

            data->sound->SetInputs(report);
            data->sound->ApplyInputs();
        }

        float steerInput = 0.0f;
        if (gPlayerControl_Enabled) {
            steerInput = INPUT_instances[0]->GetAxisValue(INPUTAXIS_LANALOGUEX);
        }

        instance->body->WakeUp();
        data->vehicle->Process(dt, -steerInput, gas, brake);

        if (prop->vehicleType == ForkliftVehicleType) {
            bool forkUp = false;
            bool forkDown = false;
            if (gPlayerControl_Enabled) {
                forkUp = IsActionPressed(INPUTACTION_L1) || IsActionPressed(INPUTACTION_R1);
                forkDown = IsActionPressed(INPUTACTION_L2) || IsActionPressed(INPUTACTION_R2);
            }

            if (data->auxJoint != nullptr) {
                const float motorForce = data->auxJoint->GetMotorForce(0);
                if (motorForce < prop->forkliftMotorForce * -0.99f) {
                    data->jointPos += dt * 10.0f;
                } else if (motorForce > prop->forkliftMotorForce * 0.99f) {
                    data->jointPos -= dt * 10.0f;
                } else if (forkDown) {
                    data->jointPos -= dt * 5.0f;
                } else if (forkUp) {
                    data->jointPos += dt * 5.0f;
                }
                data->jointPos = ClampFloat(data->jointPos, 0.0f, prop->forkliftUpperLimit);
            }
        }
    } else {
        data->vehicle->Process(dt, 0.0f, false, false);
        if (data->sound != nullptr) {
            data->sound->Stop();
        }
    }

    if (prop->vehicleType == ForkliftVehicleType && data->auxJoint != nullptr) {
        data->auxJoint->SetMotorMaxForce(0, prop->forkliftMotorForce);
        const float curPos = data->auxJoint->GetPrismaticTranslation();
        data->auxJoint->SetMotor(0, (data->jointPos - curPos) * 0.1f);
    }

    VEHICLEOBJ_UpdatePose(instance);
}
