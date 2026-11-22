#include "game/Objects/animated.h"

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Generic.h"
#include "game/Multibody/src/Body.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/Stream/componentstream.h"
#include "game/Stream/relocateworld.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/camera/camera.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/pc/pclocals.h"
#include "game/state.h"
#include <cstdint>

namespace Dialogue {
struct DialogueManager {
    // 0x00426c80 (PDB: 0x00427a30 / ?addDialogue@DialogueManager@Dialogue@@QAEXPAUInstance@@PBUDialogueProp@2@@Z)
    void addDialogue(Instance* instance, const DialogueProp* prop);
    // 0x00426d10 (PDB: 0x00427ac0 / ?removeDialogue@DialogueManager@Dialogue@@QAEXPAUInstance@@@Z)
    void removeDialogue(Instance* instance);
    // 0x00426da0 (PDB: 0x00427b50 / ?Query@DialogueManager@Dialogue@@QAEIPAUInstance@@I@Z)
    unsigned int Query(Instance* instance, unsigned int query);
    // 0x004272d0 (PDB: 0x00428080 / ?HandleMessage@DialogueManager@Dialogue@@QAEXPAUInstance@@HH@Z)
    void HandleMessage(Instance* instance, int messageID, int messageData);
};

// 0x01075be0 (PDB: ?theDialogueManager@Dialogue@@3VDialogueManager@1@A)
extern DialogueManager theDialogueManager;
} // namespace Dialogue

// 0x0042ef30 / EVENT_RemoveInstanceFromBSP (instance.cpp)
extern bool EVENT_RemoveInstanceFromBSP(Instance* instance, int flag);

// 0x0052be00 (PDB: 0x0052dae0 / ?DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData@@YAXPAUInstance@@PAUDrawgroupIntroProp@@@Z)
extern void DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData(Instance* instance, DrawgroupIntroProp* prop);

// 0x0052bf00 (PDB: 0x0052dbb0 / ?DRAWGROUPCONTROLLER_ProcessDrawgroupData@@YAXPAUInstance@@PAUDrawGroupControllerProp@@@Z)
extern void DRAWGROUPCONTROLLER_ProcessDrawgroupData(Instance* instance, DrawGroupControllerProp* prop);

// 0x010fc5a0 (PDB: ?theCamera@@3UCamera@@A)
extern Camera theCamera;

// 0x010e52b0 (PDB: ?gameTrackerX@@3UGameTracker@@A)
extern GameTracker gameTrackerX;

namespace {

struct ModelTargetEntry {
    /* 0x00 */ int16_t segment;
    /* 0x02 */ uint16_t flags;
    /* 0x04 */ float x;
    /* 0x08 */ float y;
    /* 0x0c */ float z;
    /* 0x10 */ uint32_t pad10[3];
    /* 0x1c */ uint32_t id;
};
static_assert(sizeof(ModelTargetEntry) == 0x20, "ModelTargetEntry size mismatch");

struct TargetQueryBlock {
    /* 0x00 */ cdc::Vector3 outPos;
    /* 0x10 */ uint32_t markerID;
};

float ClampRange(float val, float minVal, float maxVal)
{
    if (val < minVal) {
        return minVal;
    }
    if (val > maxVal) {
        return maxVal;
    }
    return val;
}

void ApplyAnimIflags3Mask(Instance* instance, int bitIndex, bool clear)
{
    if (bitIndex <= -1 || bitIndex >= 7) {
        return;
    }

    // Matches retail mask construction (`0 << bitIndex`).
    const unsigned int mask = static_cast<unsigned int>(0u << bitIndex);
    if (clear) {
        instance->iflags3 &= ~mask;
    } else {
        instance->iflags3 |= mask;
    }
}

void TriggerAnimatedSequence(Instance* instance, const AnimatedProp* prop, AnimatedData* data, uint8_t anim)
{
    if (anim != 0xffu && (instance->object->oflags & 0x80) == 0) {
        G2EmulationInstanceSwitchAnimation(instance, anim, 0, 0, 1);
        if (prop->idleAnim != 0xffu) {
            data->flags |= 0x1u;
        }
        data->state.mode &= ~0x100000u;
    }
}

void SetBodyGeometryFlags(Body* body, uint8_t geomFlags)
{
    if (body == nullptr) {
        return;
    }

    for (Geometry* geom = body->GetFirstGeometry(); geom != nullptr; geom = body->GetNextGeometry(geom)) {
        geom->SetFlags(geomFlags);
    }
}

void HandlePositionAtMessage(Instance* instance, const evPositionAtData* posAt)
{
    cdc::Vector3 pos;

    if (posAt->instance != nullptr) {
        if (posAt->segment < 0) {
            cdc::Matrix mat;
            if (!COLLIDE_GetHMarkerTransformFromID(posAt->instance, -static_cast<int>(posAt->segment), &mat, false)) {
                return;
            }
            pos = cdc::Vector3::Make(mat.col3.x, mat.col3.y, mat.col3.z, mat.col3.w);
        } else {
            const cdc::Vector& segCol = posAt->instance->matrix[posAt->segment].col3;
            pos = cdc::Vector3::Make(segCol.x, segCol.y, segCol.z, segCol.w);
        }

        if (posAt->zdepth != 0) {
            cdc::Vector3 camPos = theCamera.core.wcTransform2f * pos;
            camPos.x += static_cast<float>(posAt->xoffset);
            camPos.y -= static_cast<float>(posAt->zoffset);

            const float z = static_cast<float>(posAt->zdepth);
            const float scale = z / camPos.z;
            camPos.x = ClampRange(camPos.x * scale, -512.0f, 512.0f);
            camPos.y = ClampRange(camPos.y * scale, -384.0f, 384.0f);
            camPos.z = z;
            pos = theCamera.core.cwTransform2f * camPos;
        } else {
            pos.z += static_cast<float>(posAt->zoffset);
        }
    } else {
        cdc::Vector3 camPos = cdc::Vector3::Make(
            static_cast<float>(posAt->xoffset),
            static_cast<float>(-posAt->zoffset),
            static_cast<float>(posAt->zdepth));
        const float scale = camPos.z / theCamera.core.projDistance;
        camPos.x *= scale;
        camPos.y *= scale;
        pos = theCamera.core.cwTransform2f * camPos;
    }

    if (posAt->weight >= 0.0f && posAt->weight <= 1.0f) {
        pos = pos * posAt->weight + instance->position * (1.0f - posAt->weight);
    }

    STREAM_SetInstancePosition(instance, pos);

    if (gameTrackerX.activeCinematic != nullptr) {
        using GetStreamUnitIDFn = int(__thiscall*)(CinematicHandlerHost*);
        void** vtable = *reinterpret_cast<void***>(gameTrackerX.activeCinematic);
        const GetStreamUnitIDFn getStreamUnitID = reinterpret_cast<GetStreamUnitIDFn>(vtable[0x28 / sizeof(void*)]);
        const int streamID = getStreamUnitID(gameTrackerX.activeCinematic);
        if (streamID > 0) {
            INSTANCE_SetCurrentStreamUnitID(instance, streamID);
        }
    }

    if (instance->body != nullptr) {
        MULTIBODY_UpdateBodyFromInstance(instance->body, instance);
    }
}

} // namespace

// 0x0051f860 (PDB: 0x00521390 / ?ANIMATE_SetAnimMode@@YAXPAUBaseInstance@@H@Z)
void ANIMATE_SetAnimMode(BaseInstance* instance, int mode)
{
    switch (mode) {
    case 0:
        G2EmulationInstanceSetMode(instance, 0, 2);
        break;
    case 1:
    case 3:
        G2EmulationInstanceSetMode(instance, 0, 1);
        break;
    case 2:
        G2EmulationInstanceSetMode(instance, 0, 0);
        break;
    default:
        break;
    }
}

// 0x0051f8b0 (PDB: 0x005213e0 / ?ANIMATE_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void ANIMATE_ProcessIntroData(Instance* instance, void* voidData)
{
    AnimatedData* data = static_cast<AnimatedData*>(instance->extraData);
    GenericProcessIntroData(instance, voidData);

    AnimatedIntroData* introData = static_cast<AnimatedIntroData*>(voidData);
    if (introData != nullptr) {
        if (introData->drawgroupPointer != nullptr) {
            DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData(instance, introData->drawgroupPointer);
        }
        if (introData->analyzerSpecific > 0) {
            data->analyzerTextIndex = introData->analyzerSpecific;
        }
    }
}

// 0x0051f900 (PDB: 0x00521430 / ?ANIMATE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATE_Process(Instance* instance, GameTracker* gameTracker)
{
    const AnimatedProp* prop = static_cast<const AnimatedProp*>(instance->data);
    AnimatedData* data = static_cast<AnimatedData*>(instance->extraData);

    if (instance->modObjData != nullptr) {
        MODIFIABLE_Process(instance, gameTracker);
    }

    if ((instance->object->oflags & 0x80) == 0) {
        if ((data->state.mode & 0x2000u) == 0) {
            G2EmulationInstancePlayAnimation(instance);
        }

        if (prop->parentAnimSpeedScalar > 0.0f && instance->LinkParent != nullptr) {
            const float dx = instance->position.x - data->previousPos.x;
            const float dy = instance->position.y - data->previousPos.y;
            const float dz = instance->position.z - data->previousPos.z;
            const float speedSq = dx * dx + dy * dy + dz * dz;
            G2EmulationInstanceSetAnimSpeed(instance, 0, speedSq * prop->parentAnimSpeedScalar);
            data->previousPos = instance->position;
        }

        if ((data->state.mode & 0x100000u) != 0) {
            INSTANCE_Post(instance, 0x8000000, 0);
            if (prop->startAnimMode == 3) {
                instance->iflags |= 0x20;
            }

            if (instance->modObjData != nullptr) {
                const _ModObjStateProp* curState = instance->modObjData->currentState;
                const uint8_t curIdleAnim = curState->idleAnim;
                if (G2EmulationInstanceQueryAnimation(instance, 0) != static_cast<int>(curIdleAnim)) {
                    if ((curState->flags & 0x2u) != 0) {
                        OBJ_PlayAnimLoop(instance, curIdleAnim);
                    } else {
                        OBJ_PlayAnimOnce(instance, curIdleAnim);
                    }
                }
            } else if (prop->rigidBodyProp != nullptr) {
                OBJ_PlayAnimLoop(instance, prop->idleAnim);
            } else if ((data->flags & 0x1u) != 0 && prop->idleAnim != 0xffu) {
                data->flags &= ~0x1u;
                G2EmulationInstanceSwitchAnimation(instance, prop->idleAnim, 0, 0, 2);
            }

            data->state.mode &= ~0x100000u;
        }
    }

    if ((instance->iflags3 & 0x20) != 0) {
        const bool shouldRemove = (instance->modObjData != nullptr)
            ? ((instance->modObjData->currentState->flags & 0x1u) != 0)
            : (cdc::Dist3(instance->initialPos, instance->position) > 50.0f);
        if (shouldRemove) {
            EVENT_RemoveInstanceFromBSP(instance, 0);
            instance->iflags3 &= ~0x20;
        }
    }

    OBJ_DisplayRADData(instance);
}

// 0x0051faf0 (PDB: 0x00521620 / ?ANIMATE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* ANIMATE_MessageHandler(Instance* instance, Message* message)
{
    const AnimatedProp* prop = static_cast<const AnimatedProp*>(instance->data);
    AnimatedData* data = static_cast<AnimatedData*>(instance->extraData);

    bool forwardToFlammable = (instance->object->oflags2 & 0x400000) != 0;
    bool forwardToModifiable = (instance->modObjData != nullptr);
    const bool forwardToDialogue = (prop->dialogueProp != nullptr);
    Message* unhandledMessage = nullptr;

    switch (static_cast<unsigned int>(message->ID)) {
    case 0x40003u:
        GenericPlayHostAnimationData(reinterpret_cast<evActionPlayHostAnimationData*>(message->Data));
        break;

    case 0x40009u:
        HandlePositionAtMessage(instance, reinterpret_cast<const evPositionAtData*>(message->Data));
        break;

    case 0x4000au:
        STREAM_SetInstancePosition(instance, *reinterpret_cast<const cdc::Vector3*>(message->Data));
        break;

    case 0x4000bu:
        INSTANCE_SetRotation(instance, *reinterpret_cast<const cdc::Euler*>(message->Data));
        break;

    case 0x40018u: {
        const float angle = MATH3D_AngleFromPosToPosf(
            &instance->position, reinterpret_cast<const cdc::Vector3*>(message->Data));
        instance->rotation.x = 0.0f;
        instance->rotation.y = 0.0f;
        instance->rotation.z = angle;
        instance->rotation.w = 0.0f;
        break;
    }

    case 0x40084u:
        OBJ_SetRADScanTarget(instance, message->Data != 0);
        break;

    case 0x400a0u: {
        const evControlSaveDataData* payload = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        if (payload != nullptr) {
            if (payload->data != nullptr) {
                instance->iflags2 |= 0x20000000;
                instance->iflags |= 0x40800;
                SetBodyGeometryFlags(instance->body, 0u);
            } else {
                instance->iflags2 &= ~0x20000000;
                instance->iflags &= ~0x40800;
                SetBodyGeometryFlags(instance->body, 0xfu);
            }
        }
        break;
    }

    case 0x100007u: {
        const evControlSaveDataData* controlSave = reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const _AnimatedSaveData* saveData = static_cast<const _AnimatedSaveData*>(controlSave->data);
        data->state.mode = saveData->state.mode;

        if ((instance->object->oflags & 0x80) == 0) {
            G2EmulationInstanceSetAnimation(instance, 0, saveData->anim, saveData->frame, 0);
            G2EmulationInstanceSetMode(instance, 0, saveData->animMode);
        }

        if (forwardToFlammable) {
            evControlSaveDataData* flamCtrl = static_cast<evControlSaveDataData*>(
                CIRC_Alloc(sizeof(evControlSaveDataData) + sizeof(FlammableSaveData)));
            FlammableSaveData* flamSave = reinterpret_cast<FlammableSaveData*>(flamCtrl + 1);
            flamCtrl->length = sizeof(FlammableSaveData);
            flamCtrl->data = flamSave;
            *flamSave = saveData->flammable;

            Message subMsg;
            subMsg.ID = message->ID;
            subMsg.Data = static_cast<int>(reinterpret_cast<uintptr_t>(flamCtrl));
            FLAMMABLE_MessageHandler(instance, &subMsg);
            forwardToFlammable = false;
        }

        if (forwardToModifiable) {
            evControlSaveDataData* modCtrl = static_cast<evControlSaveDataData*>(
                CIRC_Alloc(sizeof(evControlSaveDataData) + sizeof(ModObjSaveData)));
            ModObjSaveData* modSave = reinterpret_cast<ModObjSaveData*>(modCtrl + 1);
            modCtrl->length = sizeof(ModObjSaveData);
            modCtrl->data = modSave;
            *modSave = saveData->modifiable;

            Message subMsg;
            subMsg.ID = message->ID;
            subMsg.Data = static_cast<int>(reinterpret_cast<uintptr_t>(modCtrl));
            MODIFIABLE_MessageHandler(instance, &subMsg);
            forwardToModifiable = false;
        }
        break;
    }

    case 0x800021u:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        break;

    case 0x800022u:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        break;

    case 0x80007eu:
        TriggerAnimatedSequence(instance, prop, data, prop->triggeredAnim);
        break;

    case 0x800083u:
        if (instance->body != nullptr) {
            const evExternalForceData* forceData = reinterpret_cast<const evExternalForceData*>(message->Data);
            const cdc::Vector3 pos = forceData->vImpactPos.IsZero3()
                ? instance->body->GetPosition()
                : forceData->vImpactPos;
            instance->body->WakeUp();
            if (!forceData->vImpulse.IsZero3()) {
                instance->body->AddImpulseForce(forceData->vImpulse, pos);
            }
            if (!forceData->vForce.IsZero3()) {
                instance->body->AddForce(forceData->vForce, pos);
            }
            if (!forceData->vTorque.IsZero3()) {
                instance->body->AddTorque(forceData->vTorque);
            }
        }
        break;

    case 0x800088u:
        instance->iflags3 |= 0x2;
        break;

    case 0x800089u:
        instance->iflags3 &= ~0x2;
        break;

    case 0x80008eu:
        if (message->Data >= 0 && message->Data < prop->m_numExtraAnims) {
            TriggerAnimatedSequence(instance, prop, data, prop->m_extraAnims[message->Data]);
        }
        break;

    case 0x8000b0u:
        if (instance->body != nullptr) {
            const float* vec = reinterpret_cast<const float*>(message->Data);
            cdc::Vector3 vel = cdc::Vector3::Make(vec[0], vec[1], vec[2]);
            vel *= (1.0f / 30.0f);
            instance->body->SetLinearVelocity(vel);
        }
        break;

    case 0x8000b1u:
        if (instance->body != nullptr) {
            if (message->Data != 0) {
                instance->body->WakeUp();
            } else {
                instance->body->PutToSleep();
            }
        }
        break;

    case 0x800150u:
        ApplyAnimIflags3Mask(instance, message->Data, false);
        break;

    case 0x800151u:
        ApplyAnimIflags3Mask(instance, message->Data, true);
        break;

    case 0x800152u:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        break;

    case 0x1000000u:
        SetWasHitData(message, data->wasHitData);
        break;

    case 0x8000008u:
        if ((instance->object->oflags & 0x80) == 0) {
            struct evAnimSwitchData {
                int section;
                int newAnim;
                int newFrame;
                int frames;
                int mode;
            };
            const evAnimSwitchData* animData = reinterpret_cast<const evAnimSwitchData*>(message->Data);
            G2EmulationInstanceSwitchAnimation(
                instance, animData->newAnim, animData->newFrame, animData->frames, animData->mode);
        }
        break;

    case 0x8000010u:
        if ((instance->object->oflags & 0x80) == 0) {
            G2EmulationInstanceSetMode(instance, 0, message->Data);
        }
        break;

    default:
        unhandledMessage = message;
        break;
    }

    if (forwardToFlammable) {
        FLAMMABLE_MessageHandler(instance, message);
    }
    if (forwardToModifiable) {
        instance->modObjData->MODIFIABLE_MessageHandler(instance, message);
    }
    if (forwardToDialogue && message != nullptr) {
        Dialogue::theDialogueManager.HandleMessage(instance, message->ID, message->Data);
    }

    return unhandledMessage;
}

// 0x00520420 (PDB: 0x00521f50 / ?ANIMATE_Query@@YAIPAUInstance@@I@Z)
unsigned int ANIMATE_Query(Instance* instance, unsigned int query)
{
    const AnimatedProp* prop = static_cast<const AnimatedProp*>(instance->data);
    const AnimatedData* data = static_cast<const AnimatedData*>(instance->extraData);
    const bool hasFlammable = (instance->object->oflags2 & 0x400000) != 0 || instance->flammableData != nullptr;
    const bool hasModifiable = (instance->modObjData != nullptr);

    unsigned int result = 0u;

    switch (query) {
    case 0x01u:
        result = 0x20u;
        break;

    case 0x0bu:
        if (prop->lookatSegment == 0) {
            result = ObjectQuery(instance, query);
        } else if (prop->lookatSegment > 0) {
            result = static_cast<unsigned int>(
                reinterpret_cast<uintptr_t>(&instance->matrix[prop->lookatSegment]));
        }
        break;

    case 0x17u: {
        FlammableSaveData flammableSave{};
        if ((instance->object->oflags2 & 0x400000) != 0 || instance->flammableData != nullptr) {
            const evControlSaveDataData* flamCtrl = reinterpret_cast<const evControlSaveDataData*>(
                static_cast<uintptr_t>(FLAMMABLE_Query(instance, query)));
            flammableSave = *static_cast<const FlammableSaveData*>(flamCtrl->data);
        }

        ModObjSaveData modSave{};
        if (instance->modObjData != nullptr) {
            const evControlSaveDataData* modCtrl = reinterpret_cast<const evControlSaveDataData*>(
                static_cast<uintptr_t>(MODIFIABLE_Query(instance, query)));
            modSave = *static_cast<const ModObjSaveData*>(modCtrl->data);
        }

        evControlSaveDataData* controlSave = gSaveDataWorkSpace.GetStorage(sizeof(_AnimatedSaveData));
        _AnimatedSaveData* saveData = static_cast<_AnimatedSaveData*>(controlSave->data);
        saveData->state.mode = data->state.mode & ~0x400u;

        if ((instance->object->oflags & 0x80) == 0) {
            saveData->anim = static_cast<int16_t>(G2EmulationInstanceQueryAnimation(instance, 0));
            saveData->frame = static_cast<int16_t>(G2EmulationInstanceQueryFrame(instance, 0));

            const uint16_t flags = instance->animComponent->mAnimProcessor->mSection[0].mFlags;
            if ((flags & 0x1u) != 0) {
                saveData->animMode = 0;
            } else {
                saveData->animMode = ((flags & 0x2u) != 0) ? 2 : 1;
            }
        }

        saveData->flammable = flammableSave;
        saveData->modifiable = modSave;
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(controlSave));
    }

    case 0x1du:
        result = ((instance->iflags2 & 0x2) != 0) ? 0u : 100u;
        break;

    case 0x2du:
        result = static_cast<unsigned int>(static_cast<int>(data->FXMode));
        break;

    case 0x52u:
        result = 1u;
        break;

    case 0x55u:
        result = 0u;
        break;

    case 0xccu:
        result = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(prop->rigidBodyProp));
        break;

    case 0xcfu: {
        cdc::Vector3 relPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        if (instance->hModelList != nullptr) {
            const HModel& hmodel = instance->hModelList[instance->currentBaseModel];
            for (int i = 0; i < hmodel.numHPrims; ++i) {
                const HPrim& prim = hmodel.hPrimList[i];
                if (prim.type == 1) {
                    const struct HSphereLocal {
                        uint8_t pad00[2];
                        uint8_t type;
                        uint8_t pad03[3];
                        int16_t x;
                        int16_t y;
                        int16_t z;
                    }* sphere = reinterpret_cast<const HSphereLocal*>(prim.data.hsphere);
                    if (sphere->type == 2) {
                        const cdc::Vector3 local = cdc::Vector3::Make(
                            static_cast<float>(sphere->x),
                            static_cast<float>(sphere->y),
                            static_cast<float>(sphere->z));
                        const cdc::Vector3 world = instance->matrix[0] * local;
                        relPos = world - instance->position;
                    }
                }
            }
        }
        return static_cast<unsigned int>(SetVectorData(relPos));
    }

    case 0xd1u: {
        TargetQueryBlock* arg =
            reinterpret_cast<TargetQueryBlock*>(static_cast<uintptr_t>(INSTANCE_QueryArg));
        const Object* obj = instance->object;
        for (int m = 0; m < static_cast<int>(obj->numModels); ++m) {
            const Model* model = obj->modelList[m];
            const ModelTargetEntry* targets = static_cast<const ModelTargetEntry*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if (targets[t].id == arg->markerID) {
                    const cdc::Vector3 local = cdc::Vector3::Make(targets[t].x, targets[t].y, targets[t].z);
                    arg->outPos = instance->matrix[targets[t].segment] * local;
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0xd2u: {
        const unsigned int mask = 1u << INSTANCE_QueryArg;
        const Object* obj = instance->object;
        for (int m = 0; m < static_cast<int>(obj->numModels); ++m) {
            const Model* model = obj->modelList[m];
            const ModelTargetEntry* targets = static_cast<const ModelTargetEntry*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if ((targets[t].flags & mask) != 0) {
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0xdeu:
        if (prop->modObjStateProp != nullptr) {
            result = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(*prop->modObjStateProp));
            if (result != 0u) {
                return result;
            }
        }
        break;

    case 0xebu:
        result = QueryWasHit(data->wasHitData) ? 1u : 0u;
        break;

    case 0xecu:
        result = static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));
        break;

    case 0xedu:
        result = static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));
        break;

    case 0xeeu:
        result = static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));
        break;

    case 0xf0u:
        if (instance->body != nullptr && instance->body->IsSleeping()) {
            return 1u;
        }
        return 0u;

    case 0x11cu:
        result = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(prop->dialogueProp));
        break;

    case 0x11du:
    case 0x11eu:
    case 0x11fu:
        if (prop->dialogueProp != nullptr) {
            result = Dialogue::theDialogueManager.Query(instance, query);
        }
        break;

    case 0x12cu:
        if (data->analyzerTextIndex != 0) {
            return static_cast<unsigned int>(
                reinterpret_cast<uintptr_t>(PCLOCALS_GetFixedIDLocal(data->analyzerTextIndex)));
        }
        break;

    case 0x14cu: {
        cdc::Vector3* outPos =
            reinterpret_cast<cdc::Vector3*>(static_cast<uintptr_t>(INSTANCE_QueryArg));
        if (outPos == nullptr) {
            return 0u;
        }
        const Object* obj = instance->object;
        for (int m = 0; m < static_cast<int>(obj->numModels); ++m) {
            const Model* model = obj->modelList[m];
            const ModelTargetEntry* targets = static_cast<const ModelTargetEntry*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if ((targets[t].flags & 0x100u) != 0) {
                    const cdc::Vector3 local = cdc::Vector3::Make(targets[t].x, targets[t].y, targets[t].z);
                    *outPos = instance->matrix[targets[t].segment] * local;
                    return 1u;
                }
            }
        }
        return 0u;
    }

    default:
        result = ObjectQuery(instance, query);
        break;
    }

    if (hasFlammable) {
        result |= FLAMMABLE_Query(instance, query);
    }
    if (hasModifiable) {
        result |= MODIFIABLE_Query(instance, query);
    }
    return result;
}

// 0x00520be0 (PDB: 0x00522710 / ?ANIMATE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATE_Init(Instance* instance, GameTracker* gameTracker)
{
    const AnimatedProp* prop = static_cast<const AnimatedProp*>(instance->data);

    if ((instance->iflags & 0x20000) != 0) {
        if (prop->dialogueProp != nullptr) {
            Dialogue::theDialogueManager.removeDialogue(instance);
        }
        COLLIDE_DeleteDynamicMarkerList(instance);
        if (prop->modObjInitialState != nullptr && instance->modObjData != nullptr) {
            cdc::Alloc::Default()->Free(instance->modObjData);
        }
        return;
    }

    instance->maxCheckeeDistance = -1.0f;

    AnimatedData* data = static_cast<AnimatedData*>(
        cdc::Alloc::Default()->Alloc(sizeof(AnimatedData), static_cast<cdc::MemTag>(0)));
    instance->extraData = data;

    if ((instance->object->oflags & 0x80) == 0) {
        G2EmulationInstanceSetTotalSections(instance, 1);
        const int numSegs = instance->object->modelList[instance->currentRenderModel]->numSegments;
        G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(numSegs - 1));
        G2EmulationInstanceSetAnimation(instance, 0, 0, 0, 0);
        instance->animComponent->mAnimProcessor->SetInterpInfo();
        ANIMATE_SetAnimMode(instance, prop->startAnimMode);
        if (prop->startAnim != 0xffu) {
            G2EmulationInstanceSetAnimation(instance, 0, prop->startAnim, 0, 0);
        }
    }

    data->state.mode = 0x1001u;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, ANIMATE_MessageHandler, 0u);

    data->previousPos = instance->position;
    data->waterState = 0;
    data->flags = 0u;
    data->FXMode = 0;
    data->analyzerTextIndex = prop->analyzerBrief;
    data->wasHitData.lastHitTime = 0u;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = static_cast<uint16_t>(-1);
    data->wasHitData.iLastHitHPrim = static_cast<uint16_t>(-1);

    if ((instance->object->oflags & 0x80) == 0) {
        G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);
    }

    if (prop->rigidBodyProp != nullptr && (instance->object->oflags2 & 0x200000) != 0) {
        if (instance->body != nullptr || instance->animatedGeoms != nullptr) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        }
        MULTIBODY_CreateBodyFromModel(instance, 0, prop->rigidBodyProp, nullptr);
    }

    if (prop->flammableData != nullptr || (instance->object->oflags2 & 0x400000) != 0) {
        if (instance->flammableData == nullptr) {
            FLAMMABLE_Init(instance, gameTracker);
        }
        if (prop->flammableData != nullptr) {
            FLAMMABLE_ProcessIntroData(instance, prop->flammableData);
        }
    }

    if (prop->dialogueProp != nullptr) {
        Dialogue::theDialogueManager.addDialogue(instance, prop->dialogueProp);
    }

    if (prop->drawgroupControllerProp != nullptr) {
        DRAWGROUPCONTROLLER_ProcessDrawgroupData(instance, prop->drawgroupControllerProp);
    }

    if (prop->modObjInitialState != nullptr) {
        if (instance->modObjData == nullptr) {
            MODIFIABLE_Init(instance, gameTracker);
        }
        MODIFIABLE_ProcessIntroData(instance, prop->modObjInitialState);
    }

    if (instance->object->maxCheckeeDistance > 0.0f) {
        instance->maxCheckeeDistance = instance->object->maxCheckeeDistance;
    } else if (instance->maxCheckDistance > 0.0f) {
        instance->maxCheckeeDistance = instance->maxCheckDistance;
    } else {
        instance->maxCheckeeDistance = 2048.0f;
    }

    OBJ_InitRADData(instance);
}
