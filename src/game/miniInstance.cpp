#include "game/miniInstance.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/camera/camera.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/g2/instncg2.h"
#include "game/g2/quatg2.h"
#include "game/main.h"
#include "game/markup.h"
#include "game/player/player.h"
#include <cstring>
#include <new>

// External globals
extern Player* gPlayer;                  // 0x0111707c
extern GameTracker gameTrackerX;         // 0x010e52b0 (PDB: 0x010e7ff0)

// External subsystem helpers
// 0x00427680 (PDB: 0x004283f0 / ?PhysicsDecoupleLinkedMove@@YAXPAUInstance@@@Z)
extern void PhysicsDecoupleLinkedMove(Instance* instance);
// 0x00436290 (PDB: 0x00437560 / ?FX_KillAttachedParticles@@YAXPAUBaseInstance@@@Z)
extern void FX_KillAttachedParticles(BaseInstance* instance);
// 0x004363b0 (PDB: 0x00437680 / ?FX_KillAttachedParticlesInstanceCleanup@@YAXXZ)
extern void FX_KillAttachedParticlesInstanceCleanup();
// 0x00438270 (PDB: 0x00439500 / ?FX_EndFXInstanceEffectsInstanceCleanup@@YAXXZ)
extern void FX_EndFXInstanceEffectsInstanceCleanup();
// 0x004382e0 (PDB: 0x00439570 / ?FX_EndFXInstanceEffects@@YAXPAUBaseInstance@@H@Z)
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int waitFrames);
// 0x004455e0 (PDB: 0x004468c0 / ?FX_StartFXInstanceEffect@@YAPAU_FXGeneralEffect@@PAUBaseInstance@@PAUObject@@PAUObjectEffectData@@0HF@Z)
extern void* FX_StartFXInstanceEffect(BaseInstance* instance, Object* object, ObjectEffectData* effectData, BaseInstance* host, int startFrame, short segment);
// 0x00454ef0 (PDB: 0x00456530 / ?INSTANCE_SetupHModelList@@YAXPAUBaseInstance@@PAUObject@@@Z)
extern void INSTANCE_SetupHModelList(BaseInstance* instance, Object* object);
// 0x00456cc0 (PDB: 0x00458340 / ?INSTANCE_DefaultAnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int INSTANCE_DefaultAnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x0045aaa0 (PDB: 0x0045b0d0 / LIGHT_KillDynamicLightInstanceFadeout)
extern void LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* instance);
// 0x005c7aa0 (PDB: 0x005ca050 / ?SFXPROG_FreeInstanceData@@YAXPAUSoundInstanceData@@@Z)
extern void SFXPROG_FreeInstanceData(SoundInstanceData* soundInstances);
// 0x005c7b70 (PDB: 0x005ca120 / ?SFXPROG_EndInstanceSounds@@YAXPAUSoundInstanceData@@@Z)
extern void SFXPROG_EndInstanceSounds(SoundInstanceData* soundInstances);
// 0x005c87a0 (PDB: 0x005cad50 / ?SFXPROG_AllocInstanceData@@YAPAUSoundInstanceData@@PAUSFXData@@@Z)
extern SoundInstanceData* SFXPROG_AllocInstanceData(SFXData* sfxData);
// 0x005c8900 (PDB: 0x005caeb0 / ?SFXPROG_ProcessInstanceSounds@@YAXPAUSoundInstanceData@@PAVVector3@cdc@@_NPAUBaseInstance@@@Z)
extern void SFXPROG_ProcessInstanceSounds(SoundInstanceData* soundInstances, cdc::Vector3* pos, bool unusedFlag, BaseInstance* instance);
// 0x005d3dd0 (PDB: 0x005d6890 / ?STREAM_GetObjectTracker@@YAPAUObjectTracker@@HH@Z)
extern ObjectTracker* STREAM_GetObjectTracker(int objectID, int parentStreamUnitID);

namespace SceneLayer {
// 0x005c1d80 (PDB: 0x005c4040 / ?RemoveInstance@SceneLayer@@SAXPAUBaseInstance@@@Z)
void RemoveInstance(BaseInstance* instance);
}

// Globals
MiniInstanceList gMiniInstanceList = {};            // 0x010e5bc0 (PDB: 0x010e69c0)
short gMiniInstanceIntroUniqueIDs[160] = {};        // 0x010e5940 (PDB: 0x010e6740)
short gMiniInstanceStreamIDs[160] = {};             // 0x010e5a80 (PDB: 0x010e6880)

namespace {

constexpr int kMaxMiniInstances = 160;
constexpr int kInitialMiniInstanceID = 0x40000000;

inline BaseInstance* GetNext(const BaseInstance* inst)
{
    return inst->next;
}

inline void SetNext(BaseInstance* inst, BaseInstance* next)
{
    inst->next = static_cast<Instance*>(next);
}

inline BaseInstance* GetPrev(const BaseInstance* inst)
{
    return inst->prev;
}

inline void SetPrev(BaseInstance* inst, BaseInstance* prev)
{
    inst->prev = static_cast<Instance*>(prev);
}

inline int CalcMatrixCount(const Model* model, const AnimComponent* animComponent)
{
    if (animComponent != nullptr) {
        return model->numSegments + model->numVirtSegments + 1;
    }
    return model->numSegments;
}

inline void BuildSegMatrix(cdc::Matrix* dst, const cdc::Matrix& root, const Segment& seg)
{
    dst->Identity();
    dst->col3.x = seg.pivot.x;
    dst->col3.y = seg.pivot.y;
    dst->col3.z = seg.pivot.z;
    dst->col3.w = 1.0f;
    cdc::Mul4x4(dst, root, *dst);
}

} // namespace

// 0x004608f0 (PDB: 0x00462270 / ?MINIINSTANCE_NewInstance@@YAPAUBaseInstance@@XZ)
BaseInstance* MINIINSTANCE_NewInstance()
{
    BaseInstance* inst = gMiniInstanceList.first_free;
    if (inst == nullptr) {
        return nullptr;
    }

    gMiniInstanceList.first_free = GetNext(inst);

    BaseInstance* oldFirst = gMiniInstanceList.first;
    gMiniInstanceList.first = inst;
    SetNext(inst, oldFirst);
    if (oldFirst != nullptr) {
        SetPrev(oldFirst, inst);
    }
    SetPrev(inst, nullptr);

    inst->instanceID = gMiniInstanceList.nextInstanceID;
    gMiniInstanceList.nextInstanceID++;
    gMiniInstanceList.numInstances++;
    return inst;
}

// 0x00460950 (PDB: 0x004622d0 / ?MINIINSTANCE_SetModel@@YAXPAUBaseInstance@@H@Z)
void MINIINSTANCE_SetModel(BaseInstance* instance, int modelNum)
{
    Model* newModel = instance->object->modelList[modelNum];
    const int newCount = CalcMatrixCount(newModel, instance->animComponent);

    if (instance->matrixPool[0] == nullptr) {
        cdc::Matrix* pool = static_cast<cdc::Matrix*>(
            cdc::Alloc::Default()->Alloc(static_cast<unsigned int>(newCount) * 128u, cdc::kMemTagDefault));
        instance->matrixPool[0] = pool;
        instance->matrixPool[1] = pool + newCount;
        instance->oldMatrix = nullptr;
        instance->matrix = (instance->animComponent != nullptr) ? (pool + 1) : pool;
        instance->curMatrixPool = 0;
        instance->currentBaseModel = static_cast<signed char>(modelNum);
        instance->currentRenderModel = static_cast<signed char>(modelNum);
    } else if (modelNum == instance->currentBaseModel) {
        instance->currentRenderModel = static_cast<signed char>(modelNum);
    } else {
        Model* oldModel = instance->object->modelList[instance->currentBaseModel];
        const int oldCount = CalcMatrixCount(oldModel, instance->animComponent);
        instance->currentBaseModel = static_cast<signed char>(modelNum);
        instance->currentRenderModel = static_cast<signed char>(modelNum);

        if (oldCount != newCount) {
            cdc::Alloc::Default()->Free(instance->matrixPool[0]);
            cdc::Matrix* pool = static_cast<cdc::Matrix*>(
                cdc::Alloc::Default()->Alloc(static_cast<unsigned int>(newCount) * 128u, cdc::kMemTagDefault));
            instance->matrixPool[0] = pool;
            instance->matrixPool[1] = pool + newCount;
            instance->oldMatrix = nullptr;
            instance->matrix = (instance->animComponent != nullptr) ? (pool + 1) : pool;
            instance->curMatrixPool = 0;
            G2Instance_SetTransformsToIdentity(instance);

            if (instance->animComponent != nullptr) {
                AnimProcessor* ap = instance->animComponent->mAnimProcessor;
                AnimCallbackFn oldCallback = ap->mSection[0].mCallback;
                void* oldCallbackData = ap->mSection[0].mCallbackData;
                ap->SetModel(newModel);
                ap->SetCallback(oldCallback, oldCallbackData);
                ap->SwitchToKeylist(
                    G2Instance_GetKeylist(instance, 0),
                    0,
                    instance->object,
                    instance->object->animFXList[0]);
            }
        }
    }

    if (newModel->numSegments > 1 && (instance->object->oflags2 & 0x1000) == 0) {
        instance->rootMatrix = 1;
    } else {
        instance->rootMatrix = 0;
    }
}

// 0x00460b40 (PDB: 0x00462500 / ?MINIINSTANCE_KillInstance@@YAXPAUBaseInstance@@@Z)
void MINIINSTANCE_KillInstance(BaseInstance* instance)
{
    if ((instance->iflags & 0x20) == 0) {
        FX_EndFXInstanceEffects(instance, -1);
        FX_KillAttachedParticles(instance);
        instance->iflags |= 0x20;
    }
}

// 0x00460b70 (PDB: 0x00462530 / ?MINIINSTANCE_InitInstanceList@@YAXXZ)
void MINIINSTANCE_InitInstanceList()
{
    std::memset(gMiniInstanceStreamIDs, 0, sizeof(gMiniInstanceStreamIDs));
    std::memset(gMiniInstanceIntroUniqueIDs, 0, sizeof(gMiniInstanceIntroUniqueIDs));

    for (int i = 0; i < kMaxMiniInstances; ++i) {
        BaseInstance* inst = &gMiniInstanceList.instance[i];
        SetNext(inst, (i + 1 < kMaxMiniInstances) ? &gMiniInstanceList.instance[i + 1] : nullptr);
        SetPrev(inst, (i > 0) ? &gMiniInstanceList.instance[i - 1] : nullptr);
    }

    gMiniInstanceList.first_free = &gMiniInstanceList.instance[0];
    gMiniInstanceList.numInstances = 0;
    gMiniInstanceList.nextInstanceID = kInitialMiniInstanceID;
    gMiniInstanceList.first = nullptr;
}

// 0x00460bf0 (PDB: 0x004625b0 / ?MINIINSTANCE_Find@@YAPAUBaseInstance@@H@Z)
BaseInstance* MINIINSTANCE_Find(int introUniqueID)
{
    for (int i = 0; i < kMaxMiniInstances; ++i) {
        if (gMiniInstanceIntroUniqueIDs[i] == introUniqueID) {
            return &gMiniInstanceList.instance[i];
        }
    }
    return nullptr;
}

// 0x00460c20 (PDB: 0x004625e0 / ?MINIINSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
void MINIINSTANCE_UnlinkFromParent(BaseInstance* instance)
{
    instance->LinkParent = nullptr;
    instance->ParentLinkNode = -1;
    instance->linkMarkerIndex = -1;
}

// 0x00460c40 (PDB: 0x00462600 / ?MINIINSTANCE_LinkToParentMarker@@YAXPAUBaseInstance@@PAUInstance@@H@Z)
void MINIINSTANCE_LinkToParentMarker(BaseInstance* instance, Instance* parent, int marker)
{
    instance->LinkParent = parent;
    instance->ParentLinkNode = -1;
    instance->linkMarkerIndex = static_cast<int16_t>(marker);
}

// 0x00460c70 (PDB: 0x00462630 / ?MINIINSTANCE_LinkToParent@@YAXPAUBaseInstance@@PAUInstance@@H@Z)
void MINIINSTANCE_LinkToParent(BaseInstance* instance, Instance* parent, int node)
{
    instance->LinkParent = parent;
    instance->ParentLinkNode = static_cast<int16_t>(node);
    instance->linkMarkerIndex = -1;
}

// 0x00460ca0 (PDB: 0x00462660 / ?MINIINSTANCE_RelocateInstances@@YAXABVVector3@cdc@@H@Z)
void MINIINSTANCE_RelocateInstances(const cdc::Vector3& offset, int unitID)
{
    for (BaseInstance* inst = gMiniInstanceList.first; inst != nullptr; inst = GetNext(inst)) {
        if (inst->currentStreamUnitID == unitID) {
            inst->position += offset;
            inst->oldPos += offset;
            COLLIDE_UpdateAllTransformsf(inst, offset);
            COLLIDE_MoveAllTransformsf(inst, offset);
        }
    }
}

// 0x00460d10 (PDB: 0x004626d0 / ?MINIINSTANCE_DynamicLinkToParentMarker@@YAXPAUBaseInstance@@PAUInstance@@H@Z)
void MINIINSTANCE_DynamicLinkToParentMarker(BaseInstance* baseInstance, Instance* parent, int segment)
{
    const cdc::Matrix& parentSegMat = parent->matrix[segment];

    cdc::Matrix invMatrix;
    cdc::OrthonormalInverse3x3(&invMatrix, parentSegMat);

    const cdc::Vector3 delta = baseInstance->position - parentSegMat.col3;
    const cdc::Vector3 localPos = cdc::Mul3x3(invMatrix, delta);

    cdc::Matrix out;
    cdc::Mul3x3(&out, invMatrix, *baseInstance->matrix);

    _G2EulerAngles_Type euler;
    G2EulerAngles_FromMatrixf(&euler, &out, 0x15);

    HMarker hmarker;
    hmarker.segment = segment;
    hmarker.index = 0;
    hmarker.px = localPos.x;
    hmarker.py = localPos.y;
    hmarker.pz = localPos.z;
    hmarker.rx = euler.x;
    hmarker.ry = euler.y;
    hmarker.rz = euler.z;

    const int markerID = COLLIDE_InsertDynamicMarker(parent, &hmarker);
    baseInstance->LinkParent = parent;
    baseInstance->ParentLinkNode = -1;
    baseInstance->linkMarkerIndex = static_cast<int16_t>(markerID);
}

// 0x00460df0 (PDB: 0x004627b0 / ?MINIINSTANCE_SetupAnimation@@YAXPAUBaseInstance@@H@Z)
void MINIINSTANCE_SetupAnimation(BaseInstance* instance, int modelNum)
{
    if (instance->animComponent != nullptr) {
        return;
    }

    Object* obj = instance->object;
    if (obj == nullptr) {
        return;
    }

    void* mem = cdc::Alloc::Default()->Alloc(sizeof(AnimComponent), cdc::kMemTagDefault);
    AnimComponent* comp = (mem != nullptr) ? new (mem) AnimComponent(instance, 1) : nullptr;
    instance->animComponent = comp;
    if (comp == nullptr) {
        return;
    }

    AnimProcessor* ap = comp->mAnimProcessor;
    ap->SetModel(obj->modelList[modelNum]);
    ap->SetCallback(INSTANCE_DefaultAnimCallback, instance);
    G2Instance_SetTransformsToIdentity(instance);
}

// 0x00460e70 (PDB: 0x00462830 / ?MINIINSTANCE_SetMatrices@@YAXPAUBaseInstance@@PAUModel@@@Z)
void MINIINSTANCE_SetMatrices(BaseInstance* instance, Model* model)
{
    cdc::Matrix root;
    root.Build_XYZOrder(instance->rotation);
    root.SetTrans(instance->position);

    for (int j = 0; j < model->numSegments; ++j) {
        BuildSegMatrix(&instance->matrix[j], root, model->segmentList[j]);
        instance->oldMatrix[j] = instance->matrix[j];
    }
}

// 0x00460f90 (PDB: 0x00462950 / ?MINIINSTANCE_UpdateMatrices@@YAXPAUBaseInstance@@PAUModel@@@Z)
void MINIINSTANCE_UpdateMatrices(BaseInstance* instance, Model* model)
{
    const signed char nextPool = static_cast<signed char>(instance->curMatrixPool ^ 1);
    instance->oldMatrix = instance->matrix;
    instance->curMatrixPool = nextPool;
    instance->matrix = instance->matrixPool[nextPool];

    cdc::Matrix root;
    root.Build_XYZOrder(instance->rotation);
    root.SetTrans(instance->position);

    for (int j = 0; j < model->numSegments; ++j) {
        BuildSegMatrix(&instance->matrix[j], root, model->segmentList[j]);
    }
}

// 0x004610c0 (PDB: 0x00462a80 / ?MINIINSTANCE_UpdateMatricesLinked@@YAXPAUBaseInstance@@PAUModel@@PAVMatrix@cdc@@@Z)
void MINIINSTANCE_UpdateMatricesLinked(BaseInstance* instance, Model* model, cdc::Matrix* root)
{
    const signed char nextPool = static_cast<signed char>(instance->curMatrixPool ^ 1);
    instance->oldMatrix = instance->matrix;
    instance->curMatrixPool = nextPool;
    instance->matrix = instance->matrixPool[nextPool];

    for (int j = 0; j < model->numSegments; ++j) {
        BuildSegMatrix(&instance->matrix[j], *root, model->segmentList[j]);
    }
}

// 0x004611d0 (PDB: 0x00462b90 / ?MINIINSTANCE_RemoveInstance@@YAXPAUBaseInstance@@@Z)
void MINIINSTANCE_RemoveInstance(BaseInstance* instance)
{
    SceneLayer::RemoveInstance(instance);

    if (gPlayer != nullptr && gPlayer->standingUpon == instance) {
        PhysicsDecoupleLinkedMove(static_cast<Instance*>(gameTrackerX.playerInstance));
    }
    if (gPlayer != nullptr && gPlayer->lastStandingUpon == instance) {
        gPlayer->lastStandingUpon = nullptr;
    }

    Model* baseModel = instance->object->modelList[instance->currentBaseModel];
    if (baseModel->markUpList != nullptr) {
        gMarkUpDetector->RemoveInstanceMarkup(instance);
    }

    if ((instance->iflags & 0x20) == 0) {
        FX_EndFXInstanceEffects(instance, -1);
        FX_KillAttachedParticles(instance);
    }

    LIGHT_KillDynamicLightInstanceFadeout(instance);

    if (instance->soundInstances != nullptr) {
        SFXPROG_EndInstanceSounds(instance->soundInstances);
        SFXPROG_FreeInstanceData(instance->soundInstances);
    }

    const ptrdiff_t poolIndex = instance - &gMiniInstanceList.instance[0];
    gMiniInstanceIntroUniqueIDs[poolIndex] = 0;
    gMiniInstanceStreamIDs[poolIndex] = 0;

    if (instance->hModelList != nullptr) {
        cdc::Alloc::Default()->Free(instance->hModelList);
    }

    if (instance->animComponent != nullptr) {
        AnimComponent* comp = instance->animComponent;
        comp->~AnimComponent();
        cdc::Alloc::Default()->Free(comp);
        instance->animComponent = nullptr;
    }

    if (instance->matrixPool[0] != nullptr) {
        cdc::Alloc::Default()->Free(instance->matrixPool[0]);
        instance->matrixPool[0] = nullptr;
        instance->matrixPool[1] = nullptr;
        instance->matrix = nullptr;
        instance->oldMatrix = nullptr;
    }

    BaseInstance* prev = GetPrev(instance);
    BaseInstance* next = GetNext(instance);
    if (prev != nullptr) {
        SetNext(prev, next);
    } else {
        gMiniInstanceList.first = next;
    }
    if (next != nullptr) {
        SetPrev(next, prev);
    }

    instance->instanceID = 0;
    gMiniInstanceList.numInstances--;

    BaseInstance* oldFree = gMiniInstanceList.first_free;
    gMiniInstanceList.first_free = instance;
    SetNext(instance, oldFree);
    SetPrev(instance, nullptr);
    if (oldFree != nullptr) {
        SetPrev(oldFree, instance);
    }
}

// 0x00461390 (PDB: 0x00462d50 / ?MINIINSTANCE_SetPosition@@YAXPAUBaseInstance@@PAVVector3@cdc@@@Z)
void MINIINSTANCE_SetPosition(BaseInstance* instance, cdc::Vector3* pos)
{
    instance->oldPos = instance->position;
    instance->position = *pos;
    MINIINSTANCE_UpdateMatrices(instance, instance->object->modelList[instance->currentRenderModel]);
}

// 0x004613f0 (PDB: 0x00462db0 / ?MINIINSTANCE_SetPositionAndRotation@@YAXPAUBaseInstance@@PAVMatrix@cdc@@@Z)
void MINIINSTANCE_SetPositionAndRotation(BaseInstance* instance, cdc::Matrix* matrix)
{
    instance->oldPos = instance->position;
    instance->position = cdc::Vector3::Make(matrix->col3.x, matrix->col3.y, matrix->col3.z, matrix->col3.w);
    MINIINSTANCE_UpdateMatricesLinked(instance, instance->object->modelList[instance->currentRenderModel], matrix);
}

// 0x00461450 (PDB: 0x00462e10 / ?MINIINSTANCE_ProcessInstanceList@@YAXXZ)
void MINIINSTANCE_ProcessInstanceList()
{
    for (BaseInstance* inst = gMiniInstanceList.first; inst != nullptr;) {
        BaseInstance* next = GetNext(inst);

        if ((inst->iflags & 0x20) != 0) {
            MINIINSTANCE_RemoveInstance(inst);
        } else {
            if (inst->LinkParent != nullptr) {
                cdc::Matrix linkMat;
                if (inst->linkMarkerIndex != -1) {
                    COLLIDE_GetHMarkerTransformFromID(inst->LinkParent, inst->linkMarkerIndex, &linkMat, false);
                } else {
                    linkMat = inst->LinkParent->matrix[inst->ParentLinkNode];
                }
                MINIINSTANCE_SetPositionAndRotation(inst, &linkMat);
            }

            const cdc::Vector3 delta = inst->position - theCamera.core.position;
            const float distSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
            inst->distance_to_camera_sq = distSq;

            const float removeDist = static_cast<float>((inst->iflags & 0x200) ? inst->vvRemoveDist : inst->removeDist);
            if (distSq > removeDist * removeDist) {
                inst->iflags2 |= 1;
            } else {
                inst->iflags2 &= ~1;
            }

            if (inst->soundInstances != nullptr) {
                SFXPROG_ProcessInstanceSounds(inst->soundInstances, &inst->position, false, inst);
            }

            if (inst->animComponent != nullptr) {
                for (int i = 0; i < inst->animComponent->mAnimProcessorCount; ++i) {
                    inst->animComponent->mAnimProcessor[i].Process();
                    G2EmulationInstancePlayAnimation(inst);
                }
            }
        }

        inst = next;
    }
}

// 0x004615e0 (PDB: 0x00462fa0 / ?MINIINSTANCE_RemoveInstancesWithIDInInstanceList@@YAXPAUStreamUnit@@@Z)
void MINIINSTANCE_RemoveInstancesWithIDInInstanceList(StreamUnit* streamUnit)
{
    const int unitID = streamUnit->StreamUnitID;
    bool removedAny = false;

    for (BaseInstance* inst = gMiniInstanceList.first; inst != nullptr; inst = GetNext(inst)) {
        if (inst->currentStreamUnitID == unitID) {
            inst->iflags |= 0x20;
            removedAny = true;
        }
    }

    if (!removedAny) {
        return;
    }

    FX_EndFXInstanceEffectsInstanceCleanup();
    FX_KillAttachedParticlesInstanceCleanup();

    for (BaseInstance* inst = gMiniInstanceList.first; inst != nullptr;) {
        BaseInstance* next = GetNext(inst);
        if (inst->currentStreamUnitID == unitID) {
            MINIINSTANCE_RemoveInstance(inst);
        }
        inst = next;
    }
}

// 0x00461660 (PDB: 0x00463020 / ?MINIINSTANCE_PlayAnimOnce@@YAXPAUBaseInstance@@E@Z)
void MINIINSTANCE_PlayAnimOnce(BaseInstance* instance, uint8_t anim)
{
    if (instance->animComponent == nullptr) {
        MINIINSTANCE_SetupAnimation(instance, instance->currentBaseModel);
    }

    if (instance->animComponent != nullptr && anim != 0xff) {
        G2EmulationInstanceSetAnimation(instance, 0, anim, 0, 0);
        G2EmulationInstanceSetMode(instance, 0, 1);
    }
}

// 0x004616c0 (PDB: 0x00463080 / ?MINIINSTANCE_PlayAnimLoop@@YAXPAUBaseInstance@@E@Z)
void MINIINSTANCE_PlayAnimLoop(BaseInstance* instance, uint8_t anim)
{
    if (instance->animComponent == nullptr) {
        MINIINSTANCE_SetupAnimation(instance, instance->currentBaseModel);
    }

    if (instance->animComponent != nullptr && anim != 0xff) {
        G2EmulationInstanceSetAnimation(instance, 0, anim, 0, 0);
        G2EmulationInstanceSetMode(instance, 0, 2);
    }
}

// 0x00461720 (PDB: 0x004630e0 / ?MINIINSTANCE_IntroduceInstance@@YAPAUBaseInstance@@PAUIntro@@F@Z)
BaseInstance* MINIINSTANCE_IntroduceInstance(Intro* intro, short streamUnitID)
{
    if (STREAM_GetStreamUnitWithID(streamUnitID) == nullptr) {
        return nullptr;
    }

    ObjectTracker* tracker = STREAM_GetObjectTracker(intro->objectID, -1);
    if (tracker == nullptr || tracker->objectStatus != 2) {
        return nullptr;
    }

    Object* obj = tracker->object;
    BaseInstance* inst = MINIINSTANCE_NewInstance();
    if (inst == nullptr) {
        return nullptr;
    }

    const int savedID = inst->instanceID;
    std::memset(reinterpret_cast<uint8_t*>(inst) + 0x10, 0, sizeof(BaseInstance) - 0x10);
    inst->instanceID = savedID;

    Model* model = obj->modelList[0];
    intro->introFlags |= 0x80000000u;
    inst->intro = intro;

    const ptrdiff_t poolIndex = inst - &gMiniInstanceList.instance[0];
    gMiniInstanceIntroUniqueIDs[poolIndex] = static_cast<short>(intro->UniqueID);
    gMiniInstanceStreamIDs[poolIndex] = streamUnitID;

    inst->introNum = intro->intronum;
    inst->position = intro->position;
    inst->oldPos = intro->position;
    inst->rotation = intro->rotation;
    inst->oldRotation = intro->rotation;

    if ((intro->introFlags & 0x100000u) != 0) {
        inst->scale.x = intro->scale.x;
        inst->scale.y = intro->scale.x;
        inst->scale.z = intro->scale.x;
    } else {
        inst->scale.x = 1.0f;
        inst->scale.y = 1.0f;
        inst->scale.z = 1.0f;
    }

    inst->object = obj;

    const int numSegs = model->numSegments;
    cdc::Matrix* pool = static_cast<cdc::Matrix*>(
        cdc::Alloc::Default()->Alloc(static_cast<unsigned int>(numSegs) * 128u, cdc::kMemTagDefault));
    inst->matrixPool[0] = pool;
    inst->matrix = pool;
    inst->matrixPool[1] = pool + numSegs;
    inst->oldMatrix = pool + numSegs;
    inst->curMatrixPool = 0;
    inst->currentRenderModel = 0;
    inst->currentBaseModel = 0;
    inst->currentStreamUnitID = streamUnitID;
    inst->distance_to_camera_sq = 0.0f;
    inst->removeDist = obj->removeDist;
    inst->vvRemoveDist = obj->vvRemoveDist;
    inst->fxMaterialMode = -1;

    MINIINSTANCE_SetMatrices(inst, model);

    inst->iflags |= 0x400000;
    INSTANCE_SetupHModelList(inst, inst->object);

    if (obj->numberOfEffects != 0) {
        for (int i = 0; i < obj->numberOfEffects; ++i) {
            FX_StartFXInstanceEffect(inst, obj, &obj->effectList[i].effectData, nullptr, 1, 0xff);
        }
    }

    if (obj->soundData != nullptr) {
        inst->soundInstances = SFXPROG_AllocInstanceData(obj->soundData);
    } else {
        inst->soundInstances = nullptr;
    }

    if ((obj->oflags & 0x20000) != 0) {
        MINIINSTANCE_PlayAnimLoop(inst, 0);
    }

    return inst;
}

// 0x004619b0 (PDB: 0x00463370 / ?MINIINSTANCE_BirthObjectNoParent@@YAPAUBaseInstance@@IPAVVector3@cdc@@PAVEuler@3@PAUObject@@HHHH@Z)
BaseInstance* MINIINSTANCE_BirthObjectNoParent(
    unsigned int streamUnitID,
    cdc::Vector3* pos,
    cdc::Euler* rot,
    Object* obj,
    int modelNum,
    int initEffects,
    int unusedParam,
    int skipMarkup)
{
    (void)unusedParam;

    BaseInstance* inst = MINIINSTANCE_NewInstance();
    if (inst == nullptr) {
        return nullptr;
    }

    const int savedID = inst->instanceID;
    std::memset(reinterpret_cast<uint8_t*>(inst) + 0x10, 0, sizeof(BaseInstance) - 0x10);
    inst->instanceID = savedID;

    Model* model = obj->modelList[modelNum];
    inst->intro = nullptr;

    const ptrdiff_t poolIndex = inst - &gMiniInstanceList.instance[0];
    gMiniInstanceIntroUniqueIDs[poolIndex] = 0;
    gMiniInstanceStreamIDs[poolIndex] = static_cast<short>(streamUnitID);

    inst->introNum = 0;
    inst->position = *pos;
    inst->oldPos = *pos;
    inst->rotation = *rot;
    inst->oldRotation = *rot;
    inst->scale.x = 1.0f;
    inst->scale.y = 1.0f;
    inst->scale.z = 1.0f;
    inst->object = obj;

    const int numSegs = model->numSegments;
    cdc::Matrix* pool = static_cast<cdc::Matrix*>(
        cdc::Alloc::Default()->Alloc(static_cast<unsigned int>(numSegs) * 128u, cdc::kMemTagDefault));
    inst->matrixPool[0] = pool;
    inst->matrix = pool;
    inst->matrixPool[1] = pool + numSegs;
    inst->oldMatrix = pool + numSegs;
    inst->currentRenderModel = static_cast<signed char>(modelNum);
    inst->currentBaseModel = static_cast<signed char>(modelNum);
    inst->curMatrixPool = 0;
    inst->currentStreamUnitID = static_cast<int16_t>(streamUnitID);
    inst->distance_to_camera_sq = 0.0f;
    inst->removeDist = obj->removeDist;
    inst->vvRemoveDist = obj->vvRemoveDist;
    inst->fxMaterialMode = -1;

    MINIINSTANCE_SetMatrices(inst, model);

    inst->iflags |= 0x400000;
    INSTANCE_SetupHModelList(inst, obj);

    if (initEffects != 0 && obj->numberOfEffects != 0) {
        for (int i = 0; i < obj->numberOfEffects; ++i) {
            FX_StartFXInstanceEffect(inst, obj, &obj->effectList[i].effectData, nullptr, 1, 0xff);
        }
    }

    if (obj->soundData != nullptr) {
        inst->soundInstances = SFXPROG_AllocInstanceData(obj->soundData);
    } else {
        inst->soundInstances = nullptr;
    }

    if ((obj->oflags & 0x20000) != 0) {
        MINIINSTANCE_PlayAnimLoop(inst, 0);
    }

    if (skipMarkup == 0 && obj->modelList[inst->currentBaseModel]->markUpList != nullptr) {
        gMarkUpDetector->AddInstanceMarkup(inst, static_cast<unsigned int>(-1));
    }

    return inst;
}
