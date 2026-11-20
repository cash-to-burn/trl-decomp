#include "game/Objects/zipline.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/markup.h"
#include "game/state.h"
#include <cstring>

// External generic object helpers (object.obj / fxdraw.obj)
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
// PDB: 0x0044b1f0 / ?FXDRAW_Rope@@YAXPAURopeRenderParameters@@0PAUObject@@PAVParticleString@@PAVVector3@cdc@@3@Z
extern void FXDRAW_Rope(
    RopeRenderParameters* introRenderParams,
    RopeRenderParameters* objectRenderParams,
    Object* object,
    ParticleString* particleString,
    cdc::Vector3* p1,
    cdc::Vector3* p2);

// 0x0054e990 (PDB: 0x00550990 / ?ZIPLINE_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
static Message* ZIPLINE_Idle(Instance* instance, Message* message)
{
    ZipLineData* data = static_cast<ZipLineData*>(instance->extraData);
    switch (message->ID) {
    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;
    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;
    case 0x1000000:
        SetWasHitData(message, data->wasHitData);
        return nullptr;
    default:
        return message;
    }
}

// 0x0054e9f0 (PDB: 0x005509f0 / ?ZIPLINE_Create@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x0054e9f0 is wrapped in a SecuROM jump stub; reconstructed from
// MarkupManager::AssociateInstance + ZIPLINE_Process/ZIPLINE_Draw data flow.
static void ZIPLINE_Create(Instance* instance)
{
    ZipLineData* data = static_cast<ZipLineData*>(instance->extraData);
    if (!data || !gMarkUpDetector) {
        return;
    }
    gMarkUpDetector->AssociateInstance(instance, &data->markup);
}

// 0x0054ea70 (PDB: 0x00550a70 / ?ZIPLINE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ZIPLINE_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (instance->iflags & 0x20000) {
        return;
    }

    instance->maxCheckeeDistance = -1.0f;

    ZipLineData* data = static_cast<ZipLineData*>(
        cdc::Alloc::Default()->Alloc(sizeof(ZipLineData), cdc::kMemTagDefault));
    std::memset(data, 0, sizeof(ZipLineData));

    data->wasHitData.lastHitTime = 0;
    data->wasHitData.lastHitType = 0;
    data->wasHitData.iLastHitAtom = -1;
    data->wasHitData.iLastHitHPrim = -1;
    data->markup = nullptr;
    data->deflected = false;
    data->deflection = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

    instance->extraData = data;
    data->state.mode = 0x1001;
    data->state.handler = nullptr;
    data->flags = 0;

    OBJ_SwitchState(instance, ZIPLINE_Idle, 0);
    ZIPLINE_Create(instance);
}

// 0x0054eb10 (PDB: 0x00550b10 / ?ZIPLINE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ZIPLINE_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    ZipLineData* data = static_cast<ZipLineData*>(instance->extraData);
    if (data && data->markup == nullptr) {
        ZIPLINE_Create(instance);
    }
}

// 0x0054eb30 (PDB: 0x00550b30 / ?ZIPLINE_Draw@@YAXPAUInstance@@@Z)
// Note: Retail body at 0x0054eb30 is wrapped in a SecuROM jump stub; reconstructed from
// PDB locals (groundAnchor1, groundAnchor2), ZipLineProp/ZipLineIntroData, and FXDRAW_Rope.
void ZIPLINE_Draw(Instance* instance)
{
    ZipLineData* data = static_cast<ZipLineData*>(instance->extraData);
    if (!data || !data->markup) {
        return;
    }

    MarkUpBox* box = static_cast<MarkUpBox*>(data->markup);
    cdc::Vector3 groundAnchor1;
    cdc::Vector3 groundAnchor2;
    if (!box->GetSegmentExtents(0, groundAnchor1, groundAnchor2)) {
        return;
    }

    RopeRenderParameters* introRenderParams = nullptr;
    if (instance->introData) {
        ZipLineIntroData* introData = reinterpret_cast<ZipLineIntroData*>(instance->introData + 1);
        introRenderParams = &introData->renderParams;
    }

    RopeRenderParameters* objRenderParams = nullptr;
    if (instance->data) {
        ZipLineProp* prop = static_cast<ZipLineProp*>(instance->data);
        objRenderParams = &prop->renderParams;
    }

    FXDRAW_Rope(introRenderParams, objRenderParams, instance->object, nullptr, &groundAnchor1, &groundAnchor2);
}

// 0x0054ebb0 (PDB: 0x00550bb0 / ?ZIPLINE_Query@@YAIPAUInstance@@I@Z)
unsigned int ZIPLINE_Query(Instance* instance, unsigned int query)
{
    ZipLineData* data = static_cast<ZipLineData*>(instance->extraData);
    switch (query) {
    case 0x01:
        return 0x20u;
    case 0x52:
        return 0u;
    case 0xeb:
        return static_cast<unsigned int>(QueryWasHit(data->wasHitData));
    case 0xec:
        return static_cast<unsigned int>(QueryLastDamageType(data->wasHitData));
    case 0xed:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitAtom(data->wasHitData)));
    case 0xee:
        return static_cast<unsigned int>(static_cast<int>(QueryLastHitHPrim(data->wasHitData)));
    default:
        return ObjectQuery(instance, query);
    }
}

// PDB: 0x0053f500 / ?ZIPLINE_ProcessIntroData@@YAXPAUInstance@@PAX@Z
void ZIPLINE_ProcessIntroData(Instance* instance, void* introData)
{
    (void)instance;
    (void)introData;
}
