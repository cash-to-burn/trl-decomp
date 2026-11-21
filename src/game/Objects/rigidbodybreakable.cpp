#include "game/Objects/rigidbodybreakable.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MassProperties.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/markup.h"
#include "game/state.h"
#include <cstdint>
#include <cstring>

struct AnimProcessor;
struct evGetAtomDataData;
struct evHideAtomData;
struct evSetAtomStateData;
struct GetManualKnockbackData;

struct CSenseManager {
    // 0x0059d520 (PDB: 0x0059edb0 / ?SetTargetStatus@CSenseManager@@QAEX_NPAUBaseInstance@@H@Z)
    void SetTargetStatus(bool active, BaseInstance* inst, int senseType);
    // 0x0059d520 (PDB: 0x0059fdb0 / ?RemoveInstance@CSenseManager@@QAEXPAUInstance@@@Z)
    void RemoveInstance(Instance* inst);
};

// PDB: ModelTarget (size: 0x20, TI: 0x59d3)
struct ModelTarget {
    /* 0x00 */ uint16_t segment;
    /* 0x02 */ uint16_t flags;
    /* 0x04 */ float px;
    /* 0x08 */ float py;
    /* 0x0c */ float pz;
    /* 0x10 */ float rx;
    /* 0x14 */ float ry;
    /* 0x18 */ float rz;
    /* 0x1c */ unsigned int uniqueId;
};
static_assert(sizeof(ModelTarget) == 0x20, "ModelTarget size mismatch");

// External globals
extern GameTracker gameTrackerX;          // 0x010e52b0 (PDB: 0x010e7ff0)
extern unsigned int INSTANCE_QueryArg;    // 0x010c5e40 (PDB: 0x011b6b80 / 0x01116b80)
extern MultibodySystem* gMultibodySystem; // 0x01116f50
extern CSenseManager* gSenseManager;      // 0x01117490 (PDB: 0x01118640)

// External helpers
// 0x004383a0 (PDB: 0x00439570 / ?FX_EndFXInstanceEffects@@YAXPAUBaseInstance@@H@Z)
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int modelId);
// 0x00462270 in PDB / ?MINIINSTANCE_NewInstance@@YAPAUBaseInstance@@XZ
extern BaseInstance* MINIINSTANCE_NewInstance();
// 0x00460f90 (PDB: 0x00462830 / ?MINIINSTANCE_SetMatrices@@YAXPAUBaseInstance@@PAUModel@@@Z)
extern void MINIINSTANCE_SetMatrices(BaseInstance* instance, Model* model);
// 0x004611d0 (PDB: 0x00462500 / ?MINIINSTANCE_KillInstance@@YAXPAUBaseInstance@@@Z)
extern void MINIINSTANCE_KillInstance(BaseInstance* instance);
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler* rot);
// 0x005d3740 / STREAM_SetInstancePosition
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3* pos);
// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, Message* (*messageHandler)(Instance*, Message*), unsigned int param);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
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
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00532410 (PDB: 0x005340e0 / ?OBJ_DisplayRADData@@YAXPAUInstance@@@Z)
extern void OBJ_DisplayRADData(Instance* instance);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

// 0x00537830 (PDB: 0x00539550 / ?RIGIDBODY_HideAtoms@@YAXPAUInstance@@PBUevHideAtomData@@PAPAUBaseInstance@@H@Z)
extern void RIGIDBODY_HideAtoms(Instance* instance, const evHideAtomData* hideData, BaseInstance** atoms, int numAtoms);

// RigidBodyUtil helpers (rigidBodyUtil.obj)
// 0x0053b4c0 (PDB: 0x0053d2b0 / ?RBUTIL_CreateRigidBodies@@YAXAAVAtomGroup@@ABVVector3@cdc@@_NPBUAtomProp@@I@Z)
extern void RBUTIL_CreateRigidBodies(
    AtomGroup& atomGroup,
    const cdc::Vector3& comOffset,
    bool terrainOnly,
    const AtomProp* atomProps,
    unsigned int initialState);
// 0x0053b620 (PDB: 0x0053d410 / ?RBUTIL_DetachAll@@YAXAAVAtomGroup@@PBUAtomProp@@@Z)
extern void RBUTIL_DetachAll(AtomGroup& atomGroup, const AtomProp* atomProps);
// 0x0053b660 (PDB: 0x0053d450 / ?RBUTIL_HandleWakeup@@YAXPAUMessage@@AAVAtomGroup@@@Z)
extern void RBUTIL_HandleWakeup(Message* msg, AtomGroup& atomGroup);
// 0x0053b700 (PDB: 0x0053d4f0 / ?RBUTIL_HandleDestroyAtom@@YAXPAUMessage@@AAVAtomGroup@@@Z)
extern void RBUTIL_HandleDestroyAtom(Message* msg, AtomGroup& atomGroup);
// 0x0053d5a0 in PDB / ?RBUTIL_EvalMonsterHit@@YA_NPBUBreakCondition@@PAUevMonsterHitData@@@Z
extern bool RBUTIL_EvalMonsterHit(const BreakCondition* condition, evMonsterHitData* hitData);
// 0x0053d660 in PDB / ?RBUTIL_EvalForce@@YA_NPBUBreakCondition@@PAUevExternalForceData@@@Z
extern bool RBUTIL_EvalForce(const BreakCondition* condition, evExternalForceData* forceData);
// 0x0053bab0 (PDB: 0x0053d800 / ?RBUTIL_SetAtomState@@YAXPAUInstance@@PBUevSetAtomStateData@@PAVAtomGroup@@PBUAtomProp@@@Z)
extern void RBUTIL_SetAtomState(
    Instance* instance,
    const evSetAtomStateData* stateData,
    AtomGroup* atomGroup,
    const AtomProp* atomProps);
// 0x0053b9c0 (PDB: 0x0053d890 / ?RBUTIL_SetAtomStateDead@@YAXPAUInstance@@HPAVAtomGroup@@PBUAtomProp@@@Z)
extern void RBUTIL_SetAtomStateDead(Instance* instance, int atomId, AtomGroup* atomGroup, const AtomProp* atomProps);
// 0x0053ba50 (PDB: 0x0053d8f0 / ?RBUTIL_GetAtomData@@YAXPAUInstance@@PAUevGetAtomDataData@@PAVAtomGroup@@PBUAtomProp@@@Z)
extern void RBUTIL_GetAtomData(
    Instance* instance,
    evGetAtomDataData* outData,
    AtomGroup* atomGroup,
    const AtomProp* atomProps);
// 0x0053bcd0 (PDB: 0x0053db10 / ?RBUTIL_CheckForFallenAtoms@@YAXPAUInstance@@AAVAtomGroup@@@Z)
extern void RBUTIL_CheckForFallenAtoms(Instance* instance, AtomGroup& atomGroup);
// 0x0053bd70 (PDB: 0x0053dbb0 / ?RBUTIL_HandleHitAtoms@@YAXPAUMessage@@AAVAtomGroup@@PBUAtomProp@@@Z)
extern void RBUTIL_HandleHitAtoms(Message* msg, AtomGroup& atomGroup, const AtomProp* atomProps);
// 0x0053c010 (PDB: 0x0053df70 / ?RBUTIL_GetManualKnockback@@YAXPAUInstance@@PAUGetManualKnockbackData@@HH@Z)
extern void RBUTIL_GetManualKnockback(Instance* instance, GetManualKnockbackData* knockbackData, int radius, int throwEnergy);
// 0x0053c110 (PDB: 0x0053e070 / ?RBUTIL_Update@@YAXPAUInstance@@AAVAtomGroup@@PBUAtomProp@@_N@Z)
extern void RBUTIL_Update(Instance* instance, AtomGroup& atomGroup, const AtomProp* atomProps, bool broken);

int whichAtomToFollow = -1; // 0x00f17154

namespace {

static constexpr float kPi = 3.1415927f;
static constexpr float kVelocityScale = 0.0333333351f; // 1 / 30 s
static constexpr float kMaxCollisionImpulseSq = 25.0f;

void CopyAtomTransformToInstance(Instance* instance, const BaseInstance* atom)
{
    instance->position = atom->position;
    instance->rotation = atom->rotation;
}

void FinishBreakFXAndClearFlag(
    Instance* instance,
    RigidBodyBreakableData* data,
    unsigned int flagBit,
    bool animFinished)
{
    if (!(data->flags & flagBit)) {
        return;
    }

    G2EmulationInstancePlayAnimation(instance);
    if (animFinished) {
        data->flags &= ~flagBit;
        FX_EndFXInstanceEffects(instance, 0);
    }
}

void ApplyVectorForceToBody(Body* body, const evExternalForceData& forceData, const cdc::Vector3& point)
{
    if (!body) {
        return;
    }

    if (!forceData.vImpulse.IsZero3()) {
        body->AddImpulseForce(forceData.vImpulse, point);
    }
    if (!forceData.vForce.IsZero3()) {
        body->AddForce(forceData.vForce, point);
    }
    if (!forceData.vTorque.IsZero3()) {
        body->AddTorque(forceData.vTorque);
    }
}

int FindModelTargetInAtoms(
    const Instance* instance,
    const RigidBodyBreakableProp* prop,
    const RigidBodyBreakableData* data,
    unsigned int targetId,
    const ModelTarget** outTarget)
{
    const Object* object = instance->object;
    if (!object || !object->modelList || !prop->atomProps) {
        return -1;
    }

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        const Model* model = object->modelList[prop->atomProps[i].modelIndex];
        if (!model || !model->targetList) {
            continue;
        }
        const ModelTarget* targets = static_cast<const ModelTarget*>(model->targetList);
        for (int t = 0; t < model->numTargets; ++t) {
            if (targets[t].uniqueId == targetId && data->atomGroup.atoms[i] != nullptr) {
                if (outTarget) {
                    *outTarget = &targets[t];
                }
                return i;
            }
        }
    }

    return -1;
}

} // namespace

// 0x00534f50 (PDB: 0x00536c00 / RIGIDBODYBREAKABLE_WeldJointDestroyed)
void RIGIDBODYBREAKABLE_WeldJointDestroyed(void* clientData, Joint* joint)
{
    Instance* instance = static_cast<Instance*>(clientData);
    if (!instance) {
        return;
    }

    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);
    if (data && data->weldJoint == joint) {
        data->weldJoint = nullptr;
    }
}

// 0x00534f80 (PDB: 0x00536c30 / ?RIGIDBODYBREAKABLE_CreateAtoms@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x00534f80 jumps to SecuROM stub (ds:0x1bf5b60);
// reconstructed from AtomGroup layout, prop->numAtomProps, MINIINSTANCE_NewInstance, and DestroyAtoms/Init callers.
void RIGIDBODYBREAKABLE_CreateAtoms(Instance* instance)
{
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);

    const int count = (prop->numAtomProps < 28) ? prop->numAtomProps : 28;
    data->atomGroup.numAtoms = count;

    for (int i = 0; i < count; ++i) {
        BaseInstance* atom = MINIINSTANCE_NewInstance();
        data->atomGroup.atoms[i] = atom;
        data->atomGroup.atomState[i].state = AtomState::Attached;
        data->atomGroup.atomState[i].timeToDie = 0u;
        data->atomGroup.atomState[i].hitPoints = prop->atomProps[i].maxHitPoints;

        if (atom) {
            atom->object = instance->object;
            atom->currentRenderModel = static_cast<signed char>(prop->atomProps[i].modelIndex);
            atom->currentBaseModel = static_cast<signed char>(prop->atomProps[i].modelIndex);
            atom->position = instance->position;
            atom->rotation = instance->rotation;
            atom->scale = instance->scale;
            atom->iflags &= ~0x2000u;
            atom->owner = instance;

            if (instance->object && instance->object->modelList) {
                MINIINSTANCE_SetMatrices(atom, instance->object->modelList[prop->atomProps[i].modelIndex]);
            }
        }
    }
}

// 0x00535050 (PDB: 0x00536d00 / ?RIGIDBODYBREAKABLE_DestroyAtoms@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x00535050 jumps to SecuROM stub (ds:0x1bf5ab0);
// matches Init cleanup tail and MINIINSTANCE_KillInstance teardown.
void RIGIDBODYBREAKABLE_DestroyAtoms(Instance* instance)
{
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);
    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        BaseInstance* atom = data->atomGroup.atoms[i];
        if (atom) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(atom);
            MINIINSTANCE_KillInstance(atom);
            data->atomGroup.atoms[i] = nullptr;
        }
        data->atomGroup.atomState[i].state = AtomState::Dead;
    }
    data->atomGroup.numAtoms = 0;
}

// 0x005350b0 (PDB: 0x00536d60 / RIGIDBODYBREAKABLE_BrokenExtras)
// Note: Retail body at 0x005350b0 jumps to SecuROM stub (ds:0x1bf5c8c); visible asm shadow
// at 0x005350c0..0x00535111 references DisableTargets/DisableMarkup handling via gSenseManager/gMarkUpDetector.
void RIGIDBODYBREAKABLE_BrokenExtras(
    Instance* instance,
    RigidBodyBreakableData* data,
    UnbrokenBreakResult* result)
{
    if (!result) {
        return;
    }

    if ((result->flags & DisableTargets) && gSenseManager) {
        gSenseManager->SetTargetStatus(false, instance, 0);
        data->flags |= DisabledTargets;
    }

    if ((result->flags & DisableMarkup) && gMarkUpDetector) {
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            if (data->atomGroup.atoms[i]) {
                gMarkUpDetector->RemoveInstanceMarkup(data->atomGroup.atoms[i]);
            }
        }
        data->flags |= DisabledMarkup;
    }
}

// 0x00535120 (PDB: 0x00536dd0 / RIGIDBODYBREAKABLE_Shatter)
// Note: Retail body at 0x00535120 jumps to SecuROM stub (ds:0x1bf5e2c); visible asm shadow
// at 0x00535130..0x005351df shows gSenseManager->SetTargetStatus(false, instance, 0),
// removal from rigid-body system, RBUTIL_CreateRigidBodies, and OBJ_PlayAnimOnce.
void RIGIDBODYBREAKABLE_Shatter(
    Instance* instance,
    UnbrokenBreakResult* result,
    const cdc::Vector3* breakPos)
{
    (void)breakPos;
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);

    RIGIDBODYBREAKABLE_BrokenExtras(instance, data, result);

    MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);

    data->flags = (data->flags & ~Rumble) | Broken;

    const bool terrainOnly = (result && (result->flags & AtomsCollideWithTerrainOnly) != 0);
    RBUTIL_CreateRigidBodies(
        data->atomGroup,
        data->unbrokenCenterOfMass,
        terrainOnly,
        prop->atomProps,
        AtomState::Detached);

    if (result && result->breakAnim != 0xffu) {
        OBJ_PlayAnimOnce(instance, result->breakAnim);
        data->flags |= BreakAnimPlaying;
    }
}

// 0x005351e0 (PDB: 0x00536e90 / RIGIDBODYBREAKABLE_Break)
// Note: Retail body at 0x005351e0 jumps to SecuROM stub (ds:0x1bf5fc8); visible asm shadow
// defers actual Shatter/Explode/Rumble execution by storing pendingBreakPosition and pendingBreakResult
// which Process consumes on the next frame via RIGIDBODYBREAKABLE_ReallyBreak.
void RIGIDBODYBREAKABLE_Break(
    Instance* instance,
    UnbrokenBreakResult* result,
    const cdc::Vector3* breakPos)
{
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);
    data->pendingBreakPosition = breakPos ? *breakPos : instance->position;
    data->pendingBreakResult = result;
}

// 0x005352d0 (PDB: 0x00536f80 / ?RIGIDBODYBREAKABLE_EvaluateConditions@@YA_NPAUBreakTransition@@HPAUevMonsterHitData@@PAH@Z)
// Note: Retail body at 0x005352d0 jumps to SecuROM stub (ds:0x1bf5fd8);
// evaluates BreakTransition::condition list via RBUTIL_EvalMonsterHit.
bool RIGIDBODYBREAKABLE_EvaluateConditions(
    BreakTransition* transitions,
    int numTransitions,
    evMonsterHitData* hitData,
    int* outIdx)
{
    for (int i = 0; i < numTransitions; ++i) {
        if (RBUTIL_EvalMonsterHit(&transitions[i].condition, hitData)) {
            if (outIdx) {
                *outIdx = i;
            }
            return true;
        }
    }
    return false;
}

// 0x00535310 (PDB: 0x00536fc0 / ?RIGIDBODYBREAKABLE_EvaluateConditions@@YA_NPAUBreakTransition@@HPAUevExternalForceData@@PAH@Z)
// Note: Retail body at 0x00535310 jumps to SecuROM stub (ds:0x1bf5b00);
// evaluates BreakTransition::condition list via RBUTIL_EvalForce.
bool RIGIDBODYBREAKABLE_EvaluateConditions(
    BreakTransition* transitions,
    int numTransitions,
    evExternalForceData* forceData,
    int* outIdx)
{
    for (int i = 0; i < numTransitions; ++i) {
        if (RBUTIL_EvalForce(&transitions[i].condition, forceData)) {
            if (outIdx) {
                *outIdx = i;
            }
            return true;
        }
    }
    return false;
}

// 0x00535350 (PDB: 0x00537000 / ?RIGIDBODYBREAKABLE_SaveAll@@YAXPAUInstance@@PBURigidBodyBreakableProp@@PAURigidBodyBreakableData@@PAURBBreakableSaveGuts@@@Z)
void RIGIDBODYBREAKABLE_SaveAll(
    Instance* instance,
    const RigidBodyBreakableProp* prop,
    RigidBodyBreakableData* data,
    RBBreakableSaveGuts* saveData)
{
    (void)instance;
    saveData->stateMode = data->state.mode;

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        RBAtomSaveData* atomSave = &saveData->atomData[i];
        BaseInstance* atom = data->atomGroup.atoms[i];
        if (!atom) {
            atomSave->atomSaveFlags |= 4;
            continue;
        }

        const Body* body = atom->body;
        if (!body) {
            continue;
        }

        const cdc::Vector3 pos = body->GetPosition() - data->m_fakeIntroPos;
        const cdc::Quat q = body->GetQuaternion();
        atomSave->x = pos.x;
        atomSave->y = pos.y;
        atomSave->z = pos.z;
        atomSave->qx = q.x;
        atomSave->qy = q.y;
        atomSave->qz = q.z;
        atomSave->qw = q.w;
        if (body->IsSleeping()) {
            atomSave->atomSaveFlags |= 2;
        }
    }

    saveData->cx = data->unbrokenCenterOfMass.x;
    saveData->cy = data->unbrokenCenterOfMass.y;
    saveData->cz = data->unbrokenCenterOfMass.z;
    saveData->hitPoints = data->hitPoints;
    saveData->wasHitData = data->wasHitData;
    saveData->flags = data->flags;
    saveData->rumbleTimer = data->rumbleTimer;

    saveData->breakResultIdx = -1;
    for (unsigned int i = 0; i < prop->numTransitions; ++i) {
        UnbrokenBreakResult* result = prop->transitions[i].result;
        if (result && result == data->rumbleResult) {
            saveData->breakResultIdx = static_cast<int>(i);
            break;
        }
    }

    saveData->rumbleStopTimer = data->rumbleStopTimer;
}

// 0x00535500 (PDB: 0x005371b0 / ?RIGIDBODYBREAKABLE_RestoreAll@@YAXPAUInstance@@PBURigidBodyBreakableProp@@PAURigidBodyBreakableData@@PAURBBreakableSaveGuts@@@Z)
void RIGIDBODYBREAKABLE_RestoreAll(
    Instance* instance,
    const RigidBodyBreakableProp* prop,
    RigidBodyBreakableData* data,
    RBBreakableSaveGuts* saveData)
{
    data->state.mode = saveData->stateMode;

    if (saveData->breakResultIdx >= 0) {
        data->rumbleResult = prop->transitions[saveData->breakResultIdx].result;
    }

    if (saveData->flags & Broken) {
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            if (data->atomGroup.atoms[i] && !(saveData->atomData[i].atomSaveFlags & 4)) {
                data->atomGroup.atoms[i]->iflags &= ~0x2000u;
            } else {
                Message destroyMsg;
                destroyMsg.ID = 0x8000b2;
                destroyMsg.Data = i;
                RBUTIL_HandleDestroyAtom(&destroyMsg, data->atomGroup);
            }
        }

        const bool terrainOnly = (data->rumbleResult && (data->rumbleResult->flags & AtomsCollideWithTerrainOnly) != 0);
        const cdc::Vector3 zeroCom = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

        RigidBodyBreakableData* instData = static_cast<RigidBodyBreakableData*>(instance->extraData);
        const RigidBodyBreakableProp* instProp = static_cast<const RigidBodyBreakableProp*>(instance->data);
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
        instData->flags |= Broken;
        RBUTIL_CreateRigidBodies(instData->atomGroup, zeroCom, terrainOnly, instProp->atomProps, AtomState::Detached);

        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            BaseInstance* atom = data->atomGroup.atoms[i];
            if (!atom || !atom->body) {
                continue;
            }

            const RBAtomSaveData& atomSave = saveData->atomData[i];
            if (atomSave.atomSaveFlags & 4) {
                continue;
            }

            Body* body = atom->body;
            const cdc::Vector3 restoredPos = cdc::Vector3::Make(atomSave.x, atomSave.y, atomSave.z, 0.0f) + data->m_fakeIntroPos;
            cdc::Quat restoredQuat;
            restoredQuat.x = atomSave.qx;
            restoredQuat.y = atomSave.qy;
            restoredQuat.z = atomSave.qz;
            restoredQuat.w = atomSave.qw;

            body->SetPosition(restoredPos);
            body->SetQuaternion(restoredQuat);
            if (atomSave.atomSaveFlags & 2) {
                body->PutToSleep();
                MULTIBODY_UpdateInstanceMatricesFromBody(atom);
                if (atom->oldMatrix) {
                    *atom->oldMatrix = *atom->matrix;
                }
            } else {
                body->WakeUp();
            }
        }
    }

    data->unbrokenCenterOfMass = cdc::Vector3::Make(saveData->cx, saveData->cy, saveData->cz, 0.0f);
    data->hitPoints = saveData->hitPoints;
    data->wasHitData = saveData->wasHitData;
    data->flags = saveData->flags;
    data->rumbleTimer = saveData->rumbleTimer;
    data->rumbleStopTimer = saveData->rumbleStopTimer;

    if ((data->flags & DisabledTargets) && gSenseManager) {
        gSenseManager->RemoveInstance(instance);
    }
    if ((data->flags & DisabledMarkup) && gMarkUpDetector) {
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            if (data->atomGroup.atoms[i]) {
                gMarkUpDetector->RemoveInstanceMarkup(data->atomGroup.atoms[i]);
            }
        }
    }
}

// 0x00535870 (PDB: 0x00537520 / ?RIGIDBODYBREAKABLE_CreateUnbrokenRigidBody@@YAXPAUInstance@@@Z)
void RIGIDBODYBREAKABLE_CreateUnbrokenRigidBody(Instance* instance)
{
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);
    RigidBodyProp* rbProp = prop->unbrokenRigidBodyProp;

    if (!rbProp || rbProp->contactRank == 11) {
        return;
    }

    Body* body = gMultibodySystem->CreateBody();
    instance->body = body;
    if (!body) {
        return;
    }

    MassProperties totalMass;
    totalMass.SetZero();

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        const uint8_t modelIdx = prop->atomProps[i].modelIndex;
        const HModel* hmodel = &instance->hModelList[modelIdx];
        if (!hmodel || hmodel->numHPrims <= 0) {
            continue;
        }

        MassProperties atomMass;
        MULTIBODY_CalcMassPropertiesFromHModel(hmodel, &atomMass);
        const cdc::Vector3 offset = data->atomGroup.atoms[i]->centerOfMass;
        atomMass.Translate(offset);
        totalMass.Add(atomMass);
    }

    if (rbProp->massOverride > 0.0f) {
        const float massScale = rbProp->massOverride / totalMass.mass;
        totalMass.mass *= massScale;
        totalMass.I *= massScale;
    }

    const int numAtoms = data->atomGroup.numAtoms;
    cdc::Vector3 avgOffset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < numAtoms; ++i) {
        avgOffset += data->atomGroup.atoms[i]->centerOfMass;
    }
    if (numAtoms > 0) {
        avgOffset *= (1.0f / static_cast<float>(numAtoms));
    }

    data->unbrokenCenterOfMass = totalMass.center;

    MULTIBODY_InitBodyPosition(body, &totalMass, instance);
    const cdc::Vector3 negCenter = totalMass.center * -1.0f;
    totalMass.Translate(negCenter);
    body->SetMassProperties(totalMass);

    MULTIBODY_InitBodyProperties(body, rbProp);
    instance->body->SetClientData(instance);
    body->SetContactRank(rbProp->contactRank);

    for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
        const uint8_t modelIdx = prop->atomProps[i].modelIndex;
        const HModel* hmodel = &instance->hModelList[modelIdx];
        if (!hmodel || hmodel->numHPrims <= 0) {
            continue;
        }

        const cdc::Vector3 negAtomCom = data->atomGroup.atoms[i]->centerOfMass * -1.0f;
        MULTIBODY_AddGeometriesToBody(body, hmodel, &negAtomCom, rbProp, data->atomGroup.atoms[i]);
    }

    if (prop->flags & RigidBodyBreakableProp::WeldToGround) {
        Joint* weld = gMultibodySystem->CreateJoint();
        data->weldJoint = weld;
        if (weld) {
            weld->SetWeld(nullptr, instance->body, instance->body->GetPosition());
            weld->SetClientData(instance);
            weld->SetDestructionCallback(RIGIDBODYBREAKABLE_WeldJointDestroyed);
        }
    }
}

// 0x00535b10 (PDB: 0x005377c0 / RIGIDBODYBREAKABLE_Explode)
void RIGIDBODYBREAKABLE_Explode(
    Instance* instance,
    UnbrokenBreakResult* result,
    const cdc::Vector3* breakPos)
{
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);

    cdc::Vector3 explosionOrigin = instance->position;
    if ((result->flags & ExplodeAtPointOfImpact) && breakPos) {
        explosionOrigin = *breakPos;
    } else if (result->explosionMarkerId > 0) {
        cdc::Matrix markerMat;
        if (COLLIDE_GetHMarkerTransformFromID(instance, result->explosionMarkerId, &markerMat, false)) {
            explosionOrigin = cdc::Vector3::Make(markerMat.col3.x, markerMat.col3.y, markerMat.col3.z, markerMat.col3.w);
        }
    }

    MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);

    data->flags = (data->flags & ~Rumble) | Broken;

    const bool terrainOnly = (result->flags & AtomsCollideWithTerrainOnly) != 0;
    RBUTIL_CreateRigidBodies(
        data->atomGroup,
        data->unbrokenCenterOfMass,
        terrainOnly,
        prop->atomProps,
        AtomState::Detached);

    unsigned int explosionFlags = 0u;
    if (result->flags & ExplosionAppliesForceToOthers) {
        explosionFlags |= 1u;
    }
    if (result->flags & ExplosionAppliesDamageToOthers) {
        explosionFlags |= 2u;
    }
    MULTIBODY_Explosion(
        instance,
        &explosionOrigin,
        result->explosionRadius,
        result->explosionMagnitude,
        result->explosionDamage,
        1u,
        explosionFlags);

    RIGIDBODYBREAKABLE_BrokenExtras(instance, data, result);
    RBUTIL_DetachAll(data->atomGroup, prop->atomProps);

    if (result->breakAnim != 0xffu) {
        OBJ_PlayAnimOnce(instance, result->breakAnim);
        data->flags |= BreakAnimPlaying;
    }
}

// 0x00535c70 (PDB: 0x00537920 / RIGIDBODYBREAKABLE_ReallyBreak)
void RIGIDBODYBREAKABLE_ReallyBreak(
    Instance* instance,
    UnbrokenBreakResult* result,
    const cdc::Vector3* breakPos,
    bool checkStopRumbling)
{
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);

    if ((data->flags & Rumble) && checkStopRumbling) {
        if (result->breakType == RumbleThenExplode) {
            RIGIDBODYBREAKABLE_Explode(instance, result, breakPos);
        } else if (result->breakType == RumbleThenShatter) {
            RIGIDBODYBREAKABLE_Shatter(instance, result, breakPos);
        }
        return;
    }

    if (data->flags & (Broken | Rumble)) {
        return;
    }

    switch (result->breakType) {
    case Shatter:
        RIGIDBODYBREAKABLE_Shatter(instance, result, breakPos);
        break;
    case Explode:
        RIGIDBODYBREAKABLE_Explode(instance, result, breakPos);
        break;
    case RumbleThenShatter:
    case RumbleThenExplode:
        data->flags |= Rumble;
        data->rumbleTimer = gameTrackerX.currentTime - static_cast<unsigned int>(static_cast<float>(result->rumbleTime) * -33.3333321f);
        data->rumbleResult = result;
        if (result->rumbleAnim != 0xffu) {
            OBJ_PlayAnimLoop(instance, result->rumbleAnim);
        }
        break;
    default:
        break;
    }
}

// 0x00535d20 (PDB: 0x005379d0 / ?RIGIDBODYBREAKABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYBREAKABLE_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);

    if (data->pendingBreakResult) {
        RIGIDBODYBREAKABLE_ReallyBreak(instance, data->pendingBreakResult, &data->pendingBreakPosition, false);
        data->pendingBreakResult = nullptr;
    }

    if (!(data->flags & Broken)) {
        RBUTIL_Update(instance, data->atomGroup, prop->atomProps, false);

        if (data->flags & Rumble) {
            UnbrokenBreakResult* result = data->rumbleResult;
            if ((result->flags & StopRumblingIfConditionFalse) && !(data->flags & RumbleAllowed)) {
                data->rumbleStopTimer += gameTrackerX.timeMult;
            } else {
                data->rumbleStopTimer = 0.0f;
            }

            if ((result->flags & StopRumblingIfConditionFalse) &&
                data->rumbleStopTimer >= static_cast<float>(result->stopRumblingDelay)) {
                data->flags &= ~Rumble;
            } else if (gameTrackerX.currentTime < data->rumbleTimer) {
                if (!(data->flags & Rumble)) {
                    if (!(data->flags & Broken)) {
                        if (result->breakType == Shatter) {
                            RIGIDBODYBREAKABLE_Shatter(instance, result, &instance->position);
                        } else if (result->breakType == Explode) {
                            RIGIDBODYBREAKABLE_Explode(instance, result, &instance->position);
                        } else if (result->breakType == RumbleThenShatter || result->breakType == RumbleThenExplode) {
                            data->flags |= Rumble;
                            data->rumbleTimer = gameTrackerX.currentTime -
                                                static_cast<unsigned int>(static_cast<float>(result->rumbleTime) * -33.3333321f);
                            data->rumbleResult = result;
                            if (result->rumbleAnim != 0xffu) {
                                OBJ_PlayAnimLoop(instance, result->rumbleAnim);
                            }
                        }
                    }
                } else {
                    if (result->breakType == RumbleThenExplode) {
                        RIGIDBODYBREAKABLE_Explode(instance, result, &instance->position);
                    } else if (result->breakType == RumbleThenShatter) {
                        RIGIDBODYBREAKABLE_Shatter(instance, result, &instance->position);
                    }
                }
            } else {
                const float remainingSec = static_cast<float>(data->rumbleTimer - gameTrackerX.currentTime) * 0.030000001f;
                const cdc::Vector3 shake = cdc::Vector3::Make(
                    std::sin(result->rumbleFrequencyX * 2.0f * kPi * remainingSec) * result->rumbleAmplitudeX,
                    std::sin(result->rumbleFrequencyY * 2.0f * kPi * remainingSec) * result->rumbleAmplitudeY,
                    std::sin(result->rumbleFrequencyZ * 2.0f * kPi * remainingSec) * result->rumbleAmplitudeZ,
                    0.0f);

                for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
                    BaseInstance* atom = data->atomGroup.atoms[i];
                    if (atom) {
                        atom->position += shake;
                        MINIINSTANCE_SetMatrices(atom, atom->object->modelList[atom->currentRenderModel]);
                    }
                }
            }
        }
    } else {
        RBUTIL_Update(instance, data->atomGroup, prop->atomProps, true);

        if (whichAtomToFollow >= 0) {
            CopyAtomTransformToInstance(instance, data->atomGroup.atoms[whichAtomToFollow]);
        } else {
            for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
                if (data->atomGroup.atoms[i]) {
                    CopyAtomTransformToInstance(instance, data->atomGroup.atoms[i]);
                    break;
                }
            }
        }
    }

    RBUTIL_CheckForFallenAtoms(instance, data->atomGroup);
    data->flags &= ~RumbleAllowed;

    const bool animFinished = (data->state.mode & 0x100000u) != 0;
    FinishBreakFXAndClearFlag(instance, data, BreakAnimPlaying, animFinished);
    FinishBreakFXAndClearFlag(instance, data, Rumble, animFinished);

    OBJ_DisplayRADData(instance);

    if (instance->iflags3 & 0x1fc0000) {
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            BaseInstance* atom = data->atomGroup.atoms[i];
            if (atom) {
                atom->fadeType = instance->fadeType;
                atom->fadeValue = instance->fadeValue;
                atom->instanceRed = instance->instanceRed;
                atom->instanceGreen = instance->instanceGreen;
                atom->instanceBlue = instance->instanceBlue;
            }
        }
    }
}

// 0x00536130 (PDB: 0x00537de0 / ?RIGIDBODYBREAKABLE_CheckForCollisionBreak@@YAXPAUInstance@@PBUContact@@HPBUBreakTransition@@@Z)
void RIGIDBODYBREAKABLE_CheckForCollisionBreak(
    Instance* instance,
    const Contact* contacts,
    int numContacts,
    const BreakTransition* transition)
{
    for (int i = 0; i < numContacts; ++i) {
        const char* contactBytes = reinterpret_cast<const char*>(contacts) + i * 0x80;
        const cdc::Vector3& vec = *reinterpret_cast<const cdc::Vector3*>(contactBytes + 0x30);
        const float lenSq = vec.Len3Squared();
        if (lenSq >= kMaxCollisionImpulseSq) {
            continue;
        }

        float impulse = MULTIBODY_ComputeImpulse(reinterpret_cast<const Contact*>(contactBytes));
        if (impulse < 0.0f) {
            impulse = -impulse;
        }
        if (impulse > transition->condition.impulseThreshold) {
            const cdc::Vector3* impactPos = reinterpret_cast<const cdc::Vector3*>(contactBytes);
            RIGIDBODYBREAKABLE_Break(instance, transition->result, impactPos);
            return;
        }
    }
}

// 0x005361e0 (PDB: 0x00537e90 / RIGIDBODYBREAKABLE_Idle)
Message* RIGIDBODYBREAKABLE_Idle(Instance* instance, Message* message)
{
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(instance->extraData);
    const int msgId = message->ID;

    switch (msgId) {
    case 0x4000a:
        STREAM_SetInstancePosition(instance, reinterpret_cast<const cdc::Vector3*>(message->Data));
        return nullptr;

    case 0x4000b:
        INSTANCE_SetRotation(instance, reinterpret_cast<const cdc::Euler*>(message->Data));
        return nullptr;

    case 0x40013:
    case 0x400a0:
        if (message->Data) {
            RIGIDBODY_HideAtoms(
                instance,
                reinterpret_cast<const evHideAtomData*>(message->Data),
                data->atomGroup.atoms,
                prop->numAtomProps);
        }
        return nullptr;

    case 0x40084:
        OBJ_SetRADDisplayMode(instance, message->Data != 0);
        return nullptr;

    case 0x400a2:
        if (message->Data) {
            RBUTIL_SetAtomStateDead(instance, message->Data, &data->atomGroup, prop->atomProps);
        }
        return nullptr;

    case 0x400a3:
        RBUTIL_GetAtomData(
            instance,
            reinterpret_cast<evGetAtomDataData*>(message->Data),
            &data->atomGroup,
            prop->atomProps);
        return nullptr;

    case 0x100007: {
        RBBreakableSaveGuts* saveData = reinterpret_cast<RBBreakableSaveGuts*>(message->Data);
        saveData->atomData = reinterpret_cast<RBAtomSaveData*>(saveData + 1);
        RIGIDBODYBREAKABLE_RestoreAll(instance, prop, data, saveData);
        return nullptr;
    }

    case 0x100008:
        data->m_fakeIntroPos = *reinterpret_cast<const cdc::Vector3*>(message->Data);
        return nullptr;

    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~2u;
        return nullptr;

    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 2u;
        return nullptr;

    case 0x80004f: {
        if (data->flags & Broken) {
            return nullptr;
        }
        UnbrokenBreakResult* result = nullptr;
        for (unsigned int i = 0; i < prop->numTransitions; ++i) {
            UnbrokenBreakResult* candidate = prop->transitions[i].result;
            if (candidate && static_cast<unsigned int>(candidate->id) == static_cast<unsigned int>(message->Data)) {
                result = candidate;
                break;
            }
        }
        RIGIDBODYBREAKABLE_Break(instance, result, &instance->position);
        return nullptr;
    }

    case 0x800080:
        if (!(data->flags & Broken)) {
            return nullptr;
        }
        data->flags = 0u;
        for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
            MULTIBODY_RemoveInstanceFromRigidBodySystem(data->atomGroup.atoms[i]);
        }
        RIGIDBODYBREAKABLE_CreateUnbrokenRigidBody(instance);
        return nullptr;

    case 0x800083: {
        if (data->flags & (Broken | Rumble)) {
            if ((data->flags & Rumble) && data->rumbleResult &&
                (data->rumbleResult->flags & StopRumblingIfConditionFalse)) {
                evExternalForceData* forceData = reinterpret_cast<evExternalForceData*>(message->Data);
                int matchIdx = 0;
                if (RIGIDBODYBREAKABLE_EvaluateConditions(
                        prop->transitions,
                        static_cast<int>(prop->numTransitions),
                        forceData,
                        &matchIdx)) {
                    data->flags |= RumbleAllowed;
                }
            }
            return nullptr;
        }

        evExternalForceData* forceData = reinterpret_cast<evExternalForceData*>(message->Data);
        int matchIdx = 0;
        if (RIGIDBODYBREAKABLE_EvaluateConditions(
                prop->transitions,
                static_cast<int>(prop->numTransitions),
                forceData,
                &matchIdx)) {
            data->flags |= RumbleAllowed;
            if (!(data->flags & Rumble)) {
                RIGIDBODYBREAKABLE_Break(instance, prop->transitions[matchIdx].result, &forceData->vImpactPos);
            }
        }

        if (forceData->forceType != 10) {
            Body* targetBody = instance->body;
            if (forceData->pAtom) {
                targetBody = forceData->pAtom->body;
            }
            ApplyVectorForceToBody(targetBody, *forceData, forceData->vImpactPos);
        }
        return nullptr;
    }

    case 0x800088:
        instance->iflags3 |= 2;
        return nullptr;

    case 0x800089:
        instance->iflags3 &= ~2;
        return nullptr;

    case 0x8000b0:
        if (instance->body) {
            const cdc::Vector3& vel = *reinterpret_cast<const cdc::Vector3*>(message->Data);
            instance->body->SetLinearVelocity(vel * kVelocityScale);
        }
        return nullptr;

    case 0x8000b1:
        RBUTIL_HandleWakeup(message, data->atomGroup);
        return nullptr;

    case 0x8000b2:
        if (data->flags & Broken) {
            RBUTIL_HandleDestroyAtom(message, data->atomGroup);
        }
        return nullptr;

    case 0x800150: {
        const int bit = message->Data;
        if (bit > -1 && bit < 7) {
            // Retail binary computes `(0 << bit) & 0xffff` at 0x0053665b (zero op / reserved slot).
            (void)bit;
        }
        return nullptr;
    }

    case 0x800151: {
        const int bit = message->Data;
        if (bit > -1 && bit < 7) {
            // Retail binary computes `(0 << bit) & 0xffff` at 0x00536688.
            (void)bit;
        }
        return nullptr;
    }

    case 0x800152:
        instance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x800160:
        if (message->Data) {
            data->flags |= BreakableInvincible;
        } else {
            data->flags &= ~BreakableInvincible;
        }
        return nullptr;

    case 0x800170:
        RBUTIL_SetAtomState(
            instance,
            reinterpret_cast<const evSetAtomStateData*>(message->Data),
            &data->atomGroup,
            prop->atomProps);
        return nullptr;

    case 0x800300: {
        if (data->flags & Broken) {
            return nullptr;
        }
        const evContactNotifyData* contactData = reinterpret_cast<const evContactNotifyData*>(message->Data);
        for (unsigned int i = 0; i < prop->numTransitions; ++i) {
            if (prop->transitions[i].condition.flags & CollisionForce) {
                RIGIDBODYBREAKABLE_CheckForCollisionBreak(
                    instance,
                    contactData->contact,
                    contactData->numContacts,
                    &prop->transitions[i]);
            }
        }
        return nullptr;
    }

    case 0x800301:
        RBUTIL_GetManualKnockback(
            instance,
            reinterpret_cast<GetManualKnockbackData*>(message->Data),
            prop->manualKnockback.detectorRadius,
            prop->manualKnockback.throwEnergy);
        return nullptr;

    case 0x1000000: {
        if (data->flags & (Broken | Rumble)) {
            if (data->flags & Broken) {
                if (instance->body) {
                    instance->body->WakeUp();
                }
                RBUTIL_HandleHitAtoms(message, data->atomGroup, prop->atomProps);
            }
            return nullptr;
        }
        if (data->flags & BreakableInvincible) {
            return nullptr;
        }

        if (instance->body) {
            instance->body->WakeUp();
        }

        evMonsterHitData* hitData = reinterpret_cast<evMonsterHitData*>(message->Data);
        int matchIdx = 0;
        if (!RIGIDBODYBREAKABLE_EvaluateConditions(
                prop->transitions,
                static_cast<int>(prop->numTransitions),
                hitData,
                &matchIdx)) {
            return nullptr;
        }

        --data->hitPoints;
        SetWasHitData(hitData, data->wasHitData);
        data->wasHitData.iLastHitAtom = -1;

        if (hitData->atom) {
            for (int i = 0; i < data->atomGroup.numAtoms; ++i) {
                if (data->atomGroup.atoms[i] == hitData->atom) {
                    data->wasHitData.iLastHitAtom = static_cast<int16_t>(i);
                    break;
                }
            }
        }

        if (data->hitPoints <= 0) {
            const cdc::Vector3* breakPos = hitData->bHasHitLoc ? &hitData->hitloc : &instance->position;
            RIGIDBODYBREAKABLE_Break(instance, prop->transitions[matchIdx].result, breakPos);
        }
        return nullptr;
    }

    default:
        return message;
    }
}

// 0x00536a70 (PDB: 0x00538790 / ?RIGIDBODYBREAKABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYBREAKABLE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);

    if (instance->iflags & 0x20000u) {
        RigidBodyBreakableData* existing = static_cast<RigidBodyBreakableData*>(instance->extraData);
        if (!(existing->flags & Broken)) {
            for (int i = 0; i < existing->atomGroup.numAtoms; ++i) {
                existing->atomGroup.atoms[i]->body = nullptr;
            }
        }
        RIGIDBODYBREAKABLE_DestroyAtoms(instance);
        return;
    }

    instance->maxCheckeeDistance = 4096.0f;

    RigidBodyBreakableData* data = static_cast<RigidBodyBreakableData*>(
        cdc::Alloc::Default()->Alloc(sizeof(RigidBodyBreakableData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(RigidBodyBreakableData));
    instance->extraData = data;

    data->state.mode = 0x101001u;
    data->state.handler = nullptr;
    OBJ_SwitchState(instance, RIGIDBODYBREAKABLE_Idle, 0u);

    data->hitPoints = prop->maxHitPoints;
    data->wasHitData.lastHitTime = 0u;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;

    if (instance->intro) {
        data->m_fakeIntroPos = instance->intro->position;
    }

    if (instance->object) {
        instance->object->oflags |= 0x40000000;
    }

    if (instance->body || instance->animatedGeoms) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }

    G2EmulationInstanceSetTotalSections(instance, 1);
    const Model* model = instance->object->modelList[instance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(instance, 0, 0, static_cast<short>(model->numSegments - 1));
    G2EmulationInstanceInitSection(instance, 0, OBJ_AnimCallback, instance);

    RIGIDBODYBREAKABLE_CreateAtoms(instance);
    RIGIDBODYBREAKABLE_CreateUnbrokenRigidBody(instance);
    OBJ_InitRADData(instance);
}

// 0x00536c10 (PDB: 0x00538930 / ?RIGIDBODYBREAKABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int RIGIDBODYBREAKABLE_Query(Instance* instance, unsigned int query)
{
    const RigidBodyBreakableProp* prop = static_cast<const RigidBodyBreakableProp*>(instance->data);
    const RigidBodyBreakableData* data = static_cast<const RigidBodyBreakableData*>(instance->extraData);

    switch (query) {
    case 0x01u:
        return 0x20u;

    case 0x17u: {
        const unsigned int allocSize =
            static_cast<unsigned int>(sizeof(RBBreakableSaveGuts)) +
            static_cast<unsigned int>(data->atomGroup.numAtoms) * static_cast<unsigned int>(sizeof(RBAtomSaveData));
        evControlSaveDataData* saveMsg = gSaveDataWorkSpace.GetStorage(static_cast<int>(allocSize));
        RBBreakableSaveGuts* saveData = static_cast<RBBreakableSaveGuts*>(saveMsg->data);
        std::memset(saveData, 0, allocSize);
        saveData->atomData = reinterpret_cast<RBAtomSaveData*>(saveData + 1);
        RIGIDBODYBREAKABLE_SaveAll(instance, prop, const_cast<RigidBodyBreakableData*>(data), saveData);
        return reinterpret_cast<unsigned int>(saveMsg);
    }

    case 0x1du:
        return 1u;

    case 0x52u:
        return 0u;

    case 0xbfu:
        return (data->flags >> 4) & 1u;

    case 0xccu:
        return reinterpret_cast<unsigned int>(prop->unbrokenRigidBodyProp);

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
        return SetVectorData(relPos);
    }

    case 0xd1u: {
        struct TargetQueryPos {
            cdc::Vector3 pos;
            unsigned int targetId;
        };
        TargetQueryPos* targetQuery = reinterpret_cast<TargetQueryPos*>(static_cast<uintptr_t>(INSTANCE_QueryArg));
        const ModelTarget* foundTarget = nullptr;
        const int atomIdx = FindModelTargetInAtoms(instance, prop, data, targetQuery->targetId, &foundTarget);
        if (atomIdx < 0 || !foundTarget) {
            return 0u;
        }
        const BaseInstance* atom = data->atomGroup.atoms[atomIdx];
        const cdc::Vector3 localPos = cdc::Vector3::Make(foundTarget->px, foundTarget->py, foundTarget->pz, 1.0f);
        targetQuery->pos = cdc::Mul3x4(atom->matrix[foundTarget->segment], localPos);
        return 1u;
    }

    case 0xd2u: {
        const Object* object = instance->object;
        const unsigned int flagMask = 1u << (INSTANCE_QueryArg & 31u);
        for (int i = 0; i < object->numModels; ++i) {
            const Model* model = object->modelList[i];
            const ModelTarget* targets = static_cast<const ModelTarget*>(model->targetList);
            for (int t = 0; t < model->numTargets; ++t) {
                if ((static_cast<unsigned int>(targets[t].flags) & flagMask) != 0u) {
                    return 1u;
                }
            }
        }
        return 0u;
    }

    case 0xebu:
        return QueryWasHit(data->wasHitData) ? 1u : 0u;

    case 0xecu:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));

    case 0xedu:
        return static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));

    case 0xeeu:
        return static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));

    case 0x130u:
        return static_cast<unsigned int>(data->atomGroup.numAtoms);

    case 0x131u:
        return reinterpret_cast<unsigned int>(data->atomGroup.atoms);

    case 0x13eu: {
        const int atomIdx = FindModelTargetInAtoms(instance, prop, data, INSTANCE_QueryArg, nullptr);
        if (atomIdx < 0) {
            return 0u;
        }
        return reinterpret_cast<unsigned int>(data->atomGroup.atoms[atomIdx]);
    }

    case 0x145u:
        return (data->flags >> 8) & 1u;

    default:
        return ObjectQuery(instance, query);
    }
}
