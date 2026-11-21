#include "game/Objects/instantpickup.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/main.h"
#include "game/state.h"
#include <cstdint>
#include <cstring>

// External instance helpers (instance.obj)
// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
extern void INSTANCE_UnlinkFromParent(BaseInstance* instance);
// 0x00456ad0 (PDB: 0x004581a0 / ?INSTANCE_DynamicLinkToParentMarker@@YAXPAUInstance@@0H@Z)
extern void INSTANCE_DynamicLinkToParentMarker(Instance* instance, Instance* parent, int markerIndex);

// External generic object helpers (objects.obj)
// 0x00531850 (PDB: 0x00533530 / OBJ_AnimCallback)
extern int OBJ_AnimCallback(
    AnimProcessor* ap, int sectionID, G2AnimCallbackMsg msg, int msgData1, int msgData2, void* data);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, ObjStateHandler handler, unsigned int initMode);
// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);
// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
extern void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);
// 0x00531eb0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@_N@Z)
extern void OBJ_SetRADDisplayMode(Instance* instance, bool on);
// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
extern void OBJ_InitRADData(Instance* instance);
// 0x00532a40 (PDB: 0x005346f0 / ?ObjectProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
extern void ObjectProcess(Instance* instance, GameTracker* gameTracker);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

// Applies the bounds-checked iflags3 bitmask message (0x800150/0x800151).
// Matches retail where shift base was 0 (xor edx, edx; shl edx, cl).
static void ApplyPickupIflags3Mask(Instance* pInstance, int value, bool clearBits)
{
    if (value <= -1 || value >= 7) {
        return;
    }
    const unsigned int mask = static_cast<unsigned int>(static_cast<uint16_t>(0u << value));
    if (clearBits) {
        pInstance->iflags3 &= static_cast<int>(~mask);
    } else {
        pInstance->iflags3 |= static_cast<int>(mask);
    }
}

// 0x0052eca0 (PDB: 0x00530980 / ?INSTANTPICKUP_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
static Message* INSTANTPICKUP_MessageHandler(Instance* pInstance, Message* message)
{
    const InstantPickupProp* prop = static_cast<const InstantPickupProp*>(pInstance->data);
    InstantPickupData* data = static_cast<InstantPickupData*>(pInstance->extraData);

    switch (message->ID) {
    case 0x40084:
        OBJ_SetRADDisplayMode(pInstance, message->Data != 0);
        return nullptr;

    case 0x800002:
        if (!data->bPickedUp) {
            const evObjectData* objData = reinterpret_cast<const evObjectData*>(message->Data);
            if (pInstance->LinkParent != nullptr) {
                INSTANCE_UnlinkFromParent(pInstance);
            }
            INSTANCE_DynamicLinkToParentMarker(pInstance, objData->Force, objData->LinkNode);
            data->state.mode &= ~0x100000u;
            data->bPickedUp = true;
            OBJ_PlayAnimOnce(pInstance, prop->uPickupAnim);
        }
        return nullptr;

    case 0x800150:
        ApplyPickupIflags3Mask(pInstance, message->Data, false);
        return nullptr;

    case 0x800151:
        ApplyPickupIflags3Mask(pInstance, message->Data, true);
        return nullptr;

    case 0x800152:
        pInstance->iflags3 &= static_cast<int>(0xfe03ffffu);
        return nullptr;

    case 0x8000000:
        if (data->bPickedUp) {
            INSTANCE_KillInstance(pInstance);
        }
        return nullptr;

    default:
        return nullptr;
    }
}

// 0x0052ec10 (PDB: 0x005308f0 / ?INSTANTPICKUP_Query@@YAIPAUInstance@@I@Z)
unsigned int INSTANTPICKUP_Query(Instance* pInstance, unsigned int query)
{
    const InstantPickupProp* prop = static_cast<const InstantPickupProp*>(pInstance->data);
    const InstantPickupData* data = static_cast<const InstantPickupData*>(pInstance->extraData);

    switch (query) {
    case 0x49:
        return data->bPickedUp ? 0u : 1u;
    case 0x4a:
        return prop->uValue;
    case 0x4b:
        return prop->uXferPeriod;
    case 0x55:
        return data->bPickedUp ? 1u : 0u;
    default:
        return ObjectQuery(pInstance, query);
    }
}

// 0x0052edf0 (PDB: 0x00530ad0 / ?INSTANTPICKUP_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INSTANTPICKUP_Process(Instance* pInstance, GameTracker* gameTracker)
{
    InstantPickupData* data = static_cast<InstantPickupData*>(pInstance->extraData);
    if (!(data->state.mode & 0x100000u)) {
        G2EmulationInstancePlayAnimation(pInstance);
    }
    if (data->state.mode & 0x100000u) {
        INSTANCE_Post(pInstance, 0x8000000, 0);
        data->state.mode &= ~0x100000u;
    }
    ObjectProcess(pInstance, gameTracker);
}

// 0x0052ee40 (PDB: 0x00530b20 / ?INSTANTPICKUP_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INSTANTPICKUP_Init(Instance* pInstance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (pInstance->iflags & 0x20000) {
        return;
    }

    pInstance->maxCheckeeDistance = 2048.0f;

    const InstantPickupProp* prop = static_cast<const InstantPickupProp*>(pInstance->data);
    InstantPickupData* data = static_cast<InstantPickupData*>(
        cdc::Alloc::Default()->Alloc(sizeof(InstantPickupData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(InstantPickupData));

    pInstance->extraData = data;
    data->state.mode = 0x1001;
    data->state.handler = nullptr;
    OBJ_SwitchState(pInstance, INSTANTPICKUP_MessageHandler, 0);

    data->bPickedUp = false;

    G2EmulationInstanceSetTotalSections(pInstance, 1);
    const Model* model = pInstance->object->modelList[pInstance->currentRenderModel];
    G2EmulationInstanceSetStartAndEndSegment(pInstance, 0, 0, static_cast<short>(model->numSegments - 1));
    G2EmulationInstanceInitSection(pInstance, 0, OBJ_AnimCallback, pInstance);

    OBJ_PlayAnimLoop(pInstance, prop->uIdleAnim);
    OBJ_InitRADData(pInstance);
}
