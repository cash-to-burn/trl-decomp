#include "game/Objects/pulley.h"

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Stream/stream.h"
#include "game/collide.h"
#include "game/state.h"
#include <cstring>

namespace {

bool ResolvePulleyBodyAndAnchor(
    uint16_t instanceID,
    uint8_t modelIndex,
    uint8_t modelMarkerIndex,
    Body** outBody,
    cdc::Vector3* outAnchor)
{
    Instance* targetInst = INSTANCE_Find(static_cast<int>(instanceID));
    if (targetInst == nullptr) {
        return false;
    }

    const unsigned int subIdx = (modelIndex == 0xffu) ? 0u : static_cast<unsigned int>(modelIndex);
    const unsigned int atomCount = INSTANCE_Query(targetInst, 0x130u);
    BaseInstance** atoms = reinterpret_cast<BaseInstance**>(
        static_cast<uintptr_t>(INSTANCE_Query(targetInst, 0x131u)));
    if (subIdx >= atomCount || atoms == nullptr || atoms[subIdx] == nullptr || atoms[subIdx]->body == nullptr) {
        return false;
    }

    *outBody = atoms[subIdx]->body;
    cdc::Matrix mat;
    COLLIDE_GetHMarkerTransformFromID(targetInst, static_cast<int>(modelMarkerIndex), &mat, false);
    *outAnchor = cdc::Vector3::Make(mat.col3.x, mat.col3.y, mat.col3.z, mat.col3.w);
    return true;
}

cdc::Vector3 ResolvePulleyGroundPosition(uint16_t markerID)
{
    Intro* groundIntro = INSTANCE_FindIntroUniqueID(static_cast<int>(markerID), nullptr);
    if (groundIntro != nullptr) {
        return groundIntro->position;
    }
    return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
}

bool CreatePulleyRopeJoint(
    Instance* instance,
    Joint** outJoint,
    Body* body,
    const cdc::Vector3& ground,
    const cdc::Vector3& anchor,
    float maxLength,
    uint8_t flags,
    void (*destroyedCb)(void*, Joint*))
{
    if (maxLength <= 0.0f) {
        *outJoint = nullptr;
        return true;
    }

    Joint* joint = gMultibodySystem->CreateJoint();
    *outJoint = joint;
    if (joint == nullptr) {
        return false;
    }

    joint->SetRope(nullptr, body, ground, anchor, maxLength);
    if ((flags & 0x1u) != 0) {
        joint->SetCollideConnected(true);
    }
    joint->SetClientData(instance);
    joint->SetDestructionCallback(destroyedCb);
    return true;
}

void DestroyPulleyJointSlot(Joint** slot)
{
    if (*slot != nullptr) {
        gMultibodySystem->DestroyJoint(*slot);
        *slot = nullptr;
    }
}

} // namespace

// 0x00534810 (PDB: 0x005364c0 / ?PULLEY_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* PULLEY_MessageHandler(Instance* instance, Message* message)
{
    PulleyData* data = static_cast<PulleyData*>(instance->extraData);

    switch (static_cast<unsigned int>(message->ID)) {
    case 0x800021u:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;

    case 0x800022u:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;

    case 0x1000000u:
        SetWasHitData(message, data->wasHitData);
        return nullptr;

    default:
        return message;
    }
}

// 0x00534870 (PDB: 0x00536520 / ?PULLEY_PulleyJointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
void PULLEY_PulleyJointDestroyedCallback(void* clientData, Joint* joint)
{
    (void)joint;
    Instance* instance = static_cast<Instance*>(clientData);
    PulleyData* data = static_cast<PulleyData*>(instance->extraData);
    if (data != nullptr) {
        data->pulleyJoint = nullptr;
        data->flags |= Pulley_BrokePulleyJoint;
    }
}

// 0x00534890 (PDB: 0x00536540 / ?PULLEY_Rope1JointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
void PULLEY_Rope1JointDestroyedCallback(void* clientData, Joint* joint)
{
    (void)joint;
    Instance* instance = static_cast<Instance*>(clientData);
    PulleyData* data = static_cast<PulleyData*>(instance->extraData);
    if (data != nullptr) {
        data->ropeJoint1 = nullptr;
    }
}

// 0x005348b0 (PDB: 0x00536560 / ?PULLEY_Rope2JointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
void PULLEY_Rope2JointDestroyedCallback(void* clientData, Joint* joint)
{
    (void)joint;
    Instance* instance = static_cast<Instance*>(clientData);
    PulleyData* data = static_cast<PulleyData*>(instance->extraData);
    if (data != nullptr) {
        data->ropeJoint2 = nullptr;
    }
}

// 0x00534980 (PDB: 0x00536630 / ?PULLEY_Query@@YAIPAUInstance@@I@Z)
unsigned int PULLEY_Query(Instance* instance, unsigned int query)
{
    const PulleyData* data = static_cast<const PulleyData*>(instance->extraData);

    switch (query) {
    case 0x01u:
        return 0x20u;

    case 0x52u:
        return 0u;

    case 0xebu:
        return QueryWasHit(data->wasHitData) ? 1u : 0u;

    case 0xecu:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));

    case 0xedu:
        return static_cast<unsigned int>(QueryLastHitAtom(data->wasHitData));

    case 0xeeu:
        return static_cast<unsigned int>(QueryLastHitHPrim(data->wasHitData));

    default:
        return ObjectQuery(instance, query);
    }
}

// 0x00534b10 (PDB: 0x005367c0 / ?PULLEY_Create@@YAXPAUInstance@@@Z)
void PULLEY_Create(Instance* instance)
{
    PulleyData* data = static_cast<PulleyData*>(instance->extraData);
    Intro* intro = instance->intro;
    if (intro == nullptr || intro->data == nullptr) {
        data->pulleyJoint = nullptr;
        data->ropeJoint1 = nullptr;
        data->ropeJoint2 = nullptr;
        return;
    }

    const PulleyIntroData* introData = reinterpret_cast<const PulleyIntroData*>(intro->data->AsGeneric());

    Body* body1 = nullptr;
    cdc::Vector3 anchor1;
    if (!ResolvePulleyBodyAndAnchor(
            introData->instance1, introData->modelIndex1, introData->modelMarkerIndex1, &body1, &anchor1)) {
        INSTANCE_KillInstance(instance);
        return;
    }

    const cdc::Vector3 ground1 = ResolvePulleyGroundPosition(introData->groundMarker1);

    Body* body2 = nullptr;
    cdc::Vector3 anchor2;
    if (!ResolvePulleyBodyAndAnchor(
            introData->instance2, introData->modelIndex2, introData->modelMarkerIndex2, &body2, &anchor2)) {
        INSTANCE_KillInstance(instance);
        return;
    }

    const cdc::Vector3 ground2 = ResolvePulleyGroundPosition(introData->groundMarker2);

    Joint* pulleyJoint = gMultibodySystem->CreateJoint();
    data->pulleyJoint = pulleyJoint;
    if (pulleyJoint == nullptr) {
        return;
    }

    pulleyJoint->SetPulley(body1, body2, anchor1, anchor2, ground1, ground2, introData->ratio);
    if ((introData->flags & 0x1u) != 0) {
        pulleyJoint->SetCollideConnected(true);
    }
    pulleyJoint->SetClientData(instance);
    pulleyJoint->SetDestructionCallback(PULLEY_PulleyJointDestroyedCallback);

    CreatePulleyRopeJoint(
        instance,
        &data->ropeJoint1,
        body1,
        ground1,
        anchor1,
        introData->maxLength1,
        introData->flags,
        PULLEY_Rope1JointDestroyedCallback);

    CreatePulleyRopeJoint(
        instance,
        &data->ropeJoint2,
        body2,
        ground2,
        anchor2,
        introData->maxLength2,
        introData->flags,
        PULLEY_Rope2JointDestroyedCallback);
}

// 0x00534e50 (PDB: 0x00536b00 / ?PULLEY_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PULLEY_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((instance->iflags & 0x20000) != 0) {
        PulleyData* data = static_cast<PulleyData*>(instance->extraData);
        DestroyPulleyJointSlot(&data->pulleyJoint);
        DestroyPulleyJointSlot(&data->ropeJoint1);
        DestroyPulleyJointSlot(&data->ropeJoint2);
        return;
    }

    instance->maxCheckeeDistance = -1.0f;

    PulleyData* data = static_cast<PulleyData*>(
        cdc::Alloc::Default()->Alloc(sizeof(PulleyData), static_cast<cdc::MemTag>(0)));
    std::memset(data, 0, sizeof(PulleyData));
    data->pulleyJoint = nullptr;
    data->ropeJoint1 = nullptr;
    data->ropeJoint2 = nullptr;
    data->wasHitData.iLastHitAtom = static_cast<uint16_t>(-1);
    data->wasHitData.iLastHitHPrim = static_cast<uint16_t>(-1);

    instance->extraData = data;
    data->state.mode = 0x1001u;
    data->state.handler = nullptr;
    data->flags = 0;

    OBJ_SwitchState(instance, PULLEY_MessageHandler, 0u);
    PULLEY_Create(instance);
}

// 0x00534f20 (PDB: 0x00536bd0 / ?PULLEY_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PULLEY_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    PulleyData* data = static_cast<PulleyData*>(instance->extraData);
    if (data != nullptr && data->pulleyJoint == nullptr && (data->flags & Pulley_BrokePulleyJoint) == 0) {
        PULLEY_Create(instance);
    }
}
