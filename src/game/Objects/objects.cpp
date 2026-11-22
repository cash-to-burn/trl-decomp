#include "game/Objects/objects.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/GameDifficulty.h"
#include "game/GameValue.h"
#include "game/Generic.h"
#include "game/Objects/breakable.h"
#include "game/Objects/breakableincidental.h"
#include "game/Objects/breakablestatic.h"
#include "game/Objects/chuckable.h"
#include "game/Objects/collectibles.h"
#include "game/Objects/flammable.h"
#include "game/Objects/instantpickup.h"
#include "game/Objects/projectiles.h"
#include "game/Objects/rigidbodybreakable.h"
#include "game/Objects/rigidbodyweapon.h"
#include "game/Objects/ropeobj.h"
#include "game/Objects/turret.h"
#include "game/Objects/vehicleobj.h"
#include "game/Objects/watervolume.h"
#include "game/Objects/weapons.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/Save/SaveInfo.h"
#include "game/VehicleSection/VehicleMovement.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/g2/quatg2.h"
#include "game/globalinfo.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/physicslegacy.h"
#include "game/player/player.h"
#include "game/state.h"
#include <cmath>
#include <cstring>

struct evMonsterHitData;

// Size: 0x30 (PDB: SoundEffects, TI: 0x6d6a)
struct SoundEffects {
    /* 0x00 */ int acceptSound;
    /* 0x04 */ int rejectSound;
    /* 0x08 */ int splashMed;
    /* 0x0c */ int splashBig;
    /* 0x10 */ int timeTrialTick;
    /* 0x14 */ int binocAnalyzerActivate;
    /* 0x18 */ int binocAnalyzerDeactivate;
    /* 0x1c */ int binocularsZoom;
    /* 0x20 */ int binocularsPan;
    /* 0x24 */ int analyzerProgress;
    /* 0x28 */ int analyzerComplete;
    /* 0x2c */ int analyzerRecognized;
};
static_assert(sizeof(SoundEffects) == 0x30, "SoundEffects size mismatch");

// Size: 0x18 (PDB: SoundGroupAssignments, TI: 0x6d68)
struct SoundGroupAssignments {
    /* 0x00 */ unsigned int musicSlider;
    /* 0x04 */ unsigned int sfxSlider;
    /* 0x08 */ unsigned int voSlider;
    /* 0x0c */ unsigned int music;
    /* 0x10 */ unsigned int sfx;
    /* 0x14 */ unsigned int cine;
};
static_assert(sizeof(SoundGroupAssignments) == 0x18, "SoundGroupAssignments size mismatch");

// Size: 0x20 (PDB: GlobalSoundInfo)
struct GlobalSoundInfo {
    /* 0x00 */ SoundEffects* soundEffects;
    /* 0x04 */ int soundGroupCount;
    /* 0x08 */ void* soundGroup;
    /* 0x0c */ int playerFallMuteGroupCount;
    /* 0x10 */ void* playerFallMuteGroupIndex;
    /* 0x14 */ int playerDeathMuteGroupCount;
    /* 0x18 */ void* playerDeathMuteGroupIndex;
    /* 0x1c */ SoundGroupAssignments* soundGroupAssignments;
};
static_assert(sizeof(GlobalSoundInfo) == 0x20, "GlobalSoundInfo size mismatch");

namespace {

static constexpr uint16_t kObjectMagic = 0xb00bu;

// 0x0111632c..0x01116348 in retail objects.obj
static float sRADTimers[3] = {0.0f, 0.0f, 0.0f};
static unsigned int s_radProgressSfxHandle = 0;
static unsigned int s_radCompleteSfxHandle = 0;
static unsigned int s_radRecognizedSfxHandle = 0;
static unsigned int s_radCompleteVoiceSfxHandle = 0;
static Instance* s_radLastQueriedRigidBodyInstance = nullptr;

// 0x005321c0 (PDB: 0x00533e90 / OBJ_SetThrowVelocity)
static void OBJ_SetThrowVelocity(Instance* instance, const cdc::Vector3& targetPos)
{
    instance->vel.z = 0.0f;

    if (std::fabs(instance->vel.x) > std::fabs(instance->vel.y)) {
        const float dx = targetPos.x - instance->position.x;
        if (instance->vel.x != 0.0f && dx != 0.0f) {
            instance->vel.z =
                ((targetPos.z - instance->position.z) * instance->vel.x) / dx -
                ((dx * instance->accl.z) / instance->vel.x) * 0.5f;
        }
    } else {
        const float dy = targetPos.y - instance->position.y;
        if (instance->vel.y != 0.0f && dy != 0.0f) {
            instance->vel.z =
                ((targetPos.z - instance->position.z) * instance->vel.y) / dy -
                ((dy * instance->accl.z) / instance->vel.y) * 0.5f;
        }
    }
}

static uint16_t RADBitmaskFromHeader(const ObjectDTPData::ObjectHeader* header)
{
    uint16_t bits = 0;
    std::memcpy(&bits, reinterpret_cast<const uint8_t*>(header) + 0x20, sizeof(bits));
    return static_cast<uint16_t>(bits & 0x7fu);
}

static void ClearRADState(Instance* instance, ObjState* state)
{
    instance->iflags3 &= ~0x10000u;
    instance->fadeType = 0;
    instance->fadeValue = 0.0f;
    instance->fadeEnd = 0.0f;
    state->eRADDisplayMode = ERAD_Display_Off;
}

} // namespace

// External globals
// 0x010e52b0 (PDB: ?gameTrackerX@@3UGameTracker@@A)
extern GameTracker gameTrackerX;
// 0x010c5e40 (PDB: ?INSTANCE_QueryArg@@3IA)
extern unsigned int INSTANCE_QueryArg;
// 0x010e591c (PDB: ?gRndSeed@@3IA)
extern unsigned int gRndSeed;
// 0x0115073c (PDB: ?globalSoundInfo@@3PAUGlobalSoundInfo@@A)
extern GlobalSoundInfo* globalSoundInfo;

// External helpers outside currently linked TUs
// 0x004169f0 (Sound group playing count helper)
extern int SOUND_GetGroupPlayingCount(unsigned int groupID);
// 0x0042af90 (Physics legacy / horizontal+vertical move step)
extern unsigned int PhysicsMoveWithCollision(
    Instance* instance,
    cdc::Vector3& pos,
    int collideType,
    int a4,
    int a5,
    int a6);
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x004553f0 (PDB: 0x00456a30 / ?INSTANCE_Find@@YAPAUInstance@@H@Z)
extern Instance* INSTANCE_Find(int instanceID);
// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
extern void INSTANCE_UnlinkFromParent(BaseInstance* instance);
// 0x00456a10 (PDB: 0x004580e0 / ?INSTANCE_LinkToParent@@YAXPAUInstance@@0H@Z)
extern void INSTANCE_LinkToParent(Instance* child, Instance* parent, int node);
// 0x00456cc0 (PDB: 0x00458340 / ?INSTANCE_DefaultAnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
extern int INSTANCE_DefaultAnimCallback(
    AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);
// 0x00503980 (Body::GetMass)
extern float BODY_GetMass(Body* body);
// 0x00503b40 (Body::GetLinearVelocity)
extern cdc::Vector3 BODY_GetLinearVelocity(Body* body);
// 0x00503bb0 (Body::GetAngularVelocity)
extern cdc::Vector3 BODY_GetAngularVelocity(Body* body);
// 0x005310c0 (PDB: ?OBJ_LatentEffectsInit@@YAXPAUInstance@@@Z)
extern void OBJ_LatentEffectsInit(Instance* instance);
// 0x005311c0 (PDB: 0x00532ea0 / ?OBJ_CheckLatentEffects@@YAXPAUInstance@@M@Z)
extern void OBJ_CheckLatentEffects(Instance* instance, float timeMult);
// 0x005c4740 (PDB: 0x005c6a40 / ?DYNSFX_StopSfx@@YAII@Z)
extern unsigned int DYNSFX_StopSfx(unsigned int handle);
// 0x005c4990 (PDB: 0x005c6c90 / ?DYNSFX_IsSfxPlaying@@YAHI@Z)
extern int DYNSFX_IsSfxPlaying(unsigned int handle);
// 0x005c5530 (PDB: 0x005c7430 / ?DYNSFX_StartSfx@@YAXI@Z)
extern unsigned int DYNSFX_StartSfx(unsigned int sfxID);
// 0x005310c0..0x005312xx (ModObjState::MODIFIABLE_Process in modifiable.obj)
extern void MODIFIABLE_Process(Instance* instance, GameTracker* gameTracker);

// Family dispatch targets referenced by ObjectInit (some still outside objects.obj)
// 0x0051f900 / ANIMATE_Process, 0x00520420 / ANIMATE_Query, 0x00520be0 / ANIMATE_Init
extern void ANIMATE_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int ANIMATE_Query(Instance* instance, unsigned int query);
extern void ANIMATE_Init(Instance* instance, GameTracker* gameTracker);
// 0x00520eb0 / ANIMATEDSIMPLE_Process, 0x00521160 / ANIMATEDSIMPLE_Query, 0x00521390 / ANIMATEDSIMPLE_Init
extern void ANIMATEDSIMPLE_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int ANIMATEDSIMPLE_Query(Instance* instance, unsigned int query);
extern void ANIMATEDSIMPLE_Init(Instance* instance, GameTracker* gameTracker);
// 0x005246d0 / CHUCKABLE_Collide, 0x00527910 / CHUCKABLE_Query, 0x00527ac0 / CHUCKABLE_AdditionalCollide
// 0x0052a5d0 / CHUCKABLE_Init, 0x0052a9a0 / CHUCKABLE_Process (already declared in chuckable.h)
// 0x0052b5e0 / DOORPLAYER_Process, 0x0052b700 / DOORPLAYER_Query, 0x0052bd10 / DOORPLAYER_Init
extern void DOORPLAYER_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int DOORPLAYER_Query(Instance* instance, unsigned int query);
extern void DOORPLAYER_Init(Instance* instance, GameTracker* gameTracker);
// 0x0052f090 / INTERACT_Process, 0x0052f0f0 / INTERACT_Query, 0x0052f680 / INTERACT_Init
extern void INTERACT_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int INTERACT_Query(Instance* instance, unsigned int query);
extern void INTERACT_Init(Instance* instance, GameTracker* gameTracker);
// 0x00533f10 / PRESSUREPLATE_Process, 0x00533f70 / PRESSUREPLATE_Query, 0x005344a0 / PRESSUREPLATE_Collide, 0x00534390 / PRESSUREPLATE_Init
extern void PRESSUREPLATE_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int PRESSUREPLATE_Query(Instance* instance, unsigned int query);
extern void PRESSUREPLATE_Collide(Instance* instance, GameTracker* gameTracker);
extern void PRESSUREPLATE_Init(Instance* instance, GameTracker* gameTracker);
// 0x00534980 / PULLEY_Query, 0x00534e50 / PULLEY_Init, 0x00534f20 / PULLEY_Process
extern void PULLEY_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int PULLEY_Query(Instance* instance, unsigned int query);
extern void PULLEY_Init(Instance* instance, GameTracker* gameTracker);
// 0x00537ac0 / RIGIDBODYCOMPOUND_Process, 0x00537ba0 / RIGIDBODYCOMPOUND_AdditionalCollide, 0x00539d30 / RIGIDBODYCOMPOUND_Query, 0x0053abe0 / RIGIDBODYCOMPOUND_Init
extern void RIGIDBODYCOMPOUND_Process(Instance* instance, GameTracker* gameTracker);
extern void RIGIDBODYCOMPOUND_AdditionalCollide(Instance* instance, GameTracker* gameTracker);
extern unsigned int RIGIDBODYCOMPOUND_Query(Instance* instance, unsigned int query);
extern void RIGIDBODYCOMPOUND_Init(Instance* instance, GameTracker* gameTracker);
// 0x0053ac00 / RIGIDBODYSIMPLE_Process, 0x0053b090 / RIGIDBODYSIMPLE_Init, 0x0053b170 / RIGIDBODYSIMPLE_Query
extern void RIGIDBODYSIMPLE_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int RIGIDBODYSIMPLE_Query(Instance* instance, unsigned int query);
extern void RIGIDBODYSIMPLE_Init(Instance* instance, GameTracker* gameTracker);
// 0x0053e560 / SPLINEVEHICLEOBJ_Collide, 0x0053fc60 / SPLINEVEHICLEOBJ_Process, 0x00541cf0 / SPLINEVEHICLEOBJ_Init
// 0x00542210 / SPLINEVEHICLEOBJ_AdditionalCollide, 0x00542700 / SPLINEVEHICLEOBJ_Query
extern void SPLINEVEHICLEOBJ_Process(Instance* instance, GameTracker* gameTracker);
extern void SPLINEVEHICLEOBJ_Collide(Instance* instance, GameTracker* gameTracker);
extern void SPLINEVEHICLEOBJ_AdditionalCollide(Instance* instance, GameTracker* gameTracker);
extern unsigned int SPLINEVEHICLEOBJ_Query(Instance* instance, unsigned int query);
extern void SPLINEVEHICLEOBJ_Init(Instance* instance, GameTracker* gameTracker);
// 0x00542db0 / SWITCH_Query, 0x005433e0 / SWITCH_Process, 0x00543900 / SWITCH_Init
extern void SWITCH_Process(Instance* instance, GameTracker* gameTracker);
extern unsigned int SWITCH_Query(Instance* instance, unsigned int query);
extern void SWITCH_Init(Instance* instance, GameTracker* gameTracker);
// 0x0054c2e0 / RBWEAPON_Collide, 0x0054c670 / RBWEAPON_Query, 0x0054cee0 / RBWEAPON_Process (weapons/rigidbodyweapon)
// 0x005d6b60 / VehicleMovement::Query, 0x005d7340 / VehicleMovement::Init, 0x005d7470 / VehicleMovement::Process
// (already in VehicleMovement.h!)

// 0x00531720 (PDB: 0x00533400 / ?IsEnabledInGameRADGlow@GameDifficultySettings@@QBE_NXZ)
bool GameDifficultySettings::IsEnabledInGameRADGlow() const
{
    return GetGameValue(kGameDifficultyValue) == 0.0f;
}

// 0x00531750 (PDB: 0x00533430 / ?OBJ_Post@@YAXPAUInstance@@II@Z)
void OBJ_Post(Instance* instance, unsigned int message, unsigned int data)
{
    Message msg;
    msg.ID = static_cast<int>(message);
    msg.Data = static_cast<int>(data);
    ObjState* state = static_cast<ObjState*>(instance->extraData);
    state->handler(instance, &msg);
}

// 0x00531780 (PDB: 0x00533460 / OBJ_Idle)
Message* OBJ_Idle(Instance* instance, Message* message)
{
    if (message->ID == 0x100007) {
        const evControlSaveDataData* saveData =
            reinterpret_cast<const evControlSaveDataData*>(static_cast<uintptr_t>(message->Data));
        ObjState* state = static_cast<ObjState*>(instance->extraData);
        state->mode = *static_cast<const uint32_t*>(saveData->data);
        return nullptr;
    }
    return message;
}

// 0x005317b0 (PDB: 0x00533490 / ?OBJ_CheckObject@@YAHPAUInstance@@@Z)
int OBJ_CheckObject(Instance* instance)
{
    const ObjectData* objData = static_cast<const ObjectData*>(instance->data);
    if (objData != nullptr && objData->id != kObjectMagic) {
        return 0;
    }
    return 1;
}

// 0x005317d0 (PDB: 0x005334b0 / ?OBJ_CheckFamily@@YAHPAUInstance@@G@Z)
int OBJ_CheckFamily(Instance* instance, uint16_t family)
{
    const ObjectData* objData = static_cast<const ObjectData*>(instance->data);
    if (objData != nullptr && objData->id == kObjectMagic && objData->family == family) {
        return 1;
    }
    return 0;
}

// 0x00531800 (PDB: 0x005334e0 / ?OBJ_CheckObjectFamily@@YAHPAUObject@@G@Z)
int OBJ_CheckObjectFamily(Object* object, uint16_t family)
{
    const ObjectData* objData = static_cast<const ObjectData*>(object->data);
    if (objData != nullptr && objData->id == kObjectMagic && objData->family == family) {
        return 1;
    }
    return 0;
}

// 0x00531830 (PDB: 0x00533510 / ?OBJ_CheckAbility@@YAHPAUInstance@@G@Z)
// Note: Retail body wrapped by SecuROM jump stub (ds:0x1bf5d5c); reconstructed from ObjectData ability mask.
int OBJ_CheckAbility(Instance* instance, uint16_t ability)
{
    if (instance == nullptr || OBJ_CheckObject(instance) == 0 || instance->data == nullptr) {
        return 0;
    }
    const ObjectData* objData = static_cast<const ObjectData*>(instance->data);
    return (objData->type & ability) != 0 ? 1 : 0;
}

// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
int OBJ_AnimCallback(
    AnimProcessor* ap,
    int segment,
    G2AnimCallbackMsg msg,
    int dataA,
    int dataB,
    void* callbackData)
{
    if (static_cast<int>(msg) == 1) {
        Instance* inst = static_cast<Instance*>(callbackData);
        ObjState* state = static_cast<ObjState*>(inst->extraData);
        state->mode |= 0x100000u;
        return dataA;
    }

    if (static_cast<int>(msg) == 6) {
        if ((dataA & 0xf) == 2) {
            const AnimFxHeader* fx = reinterpret_cast<const AnimFxHeader*>(static_cast<uintptr_t>(dataB));
            if (fx->info == 0x15u) {
                Instance* inst = static_cast<Instance*>(callbackData);
                Instance* parent = inst->LinkParent;
                if (parent != nullptr) {
                    INSTANCE_UnlinkFromParent(inst);
                    INSTANCE_LinkToParent(inst, parent, static_cast<int>(fx->keyframeID));
                }
                return dataA;
            }
            INSTANCE_DefaultAnimCallback(
                ap, segment, msg, dataA & static_cast<int>(0xffff00ffu), dataB, callbackData);
            return dataA;
        }
        INSTANCE_DefaultAnimCallback(ap, segment, msg, dataA, dataB, callbackData);
        return dataA;
    }

    return INSTANCE_DefaultAnimCallback(ap, segment, msg, dataA, dataB, callbackData);
}

// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
void OBJ_SwitchState(Instance* instance, ObjStateHandler messageHandler, unsigned int param)
{
    ObjState* state = static_cast<ObjState*>(instance->extraData);
    Message msg;

    if (state->handler != nullptr) {
        msg.ID = 0x100004;
        msg.Data = 0;
        state->handler(instance, &msg);
    }

    state->handler = messageHandler;
    msg.ID = 0x100001;
    msg.Data = static_cast<int>(param);
    state->handler(instance, &msg);
}

// 0x00531980 (PDB: 0x00533660 / ?OBJ_CollideOnlyWithSpheresAndBoxes@@YAXPAUInstance@@@Z)
// Note: Retail body wrapped by SecuROM jump stub; restricts active HPrims to sphere (type 1) and box (type 5).
void OBJ_CollideOnlyWithSpheresAndBoxes(Instance* instance)
{
    if (instance == nullptr || instance->hModelList == nullptr) {
        return;
    }
    HModel& hm = instance->hModelList[instance->currentBaseModel];
    for (int i = 0; i < hm.numHPrims; ++i) {
        HPrim& prim = hm.hPrimList[i];
        if (prim.type != 1u && prim.type != 5u && prim.type != 0u) {
            prim.hpFlags &= ~1u;
        }
    }
}

// 0x005319c0 (PDB: 0x005336a0 / ?OBJ_CollideWithAll@@YAXPAUInstance@@@Z)
// Note: Retail body wrapped by SecuROM jump stub; enables primary collision bit on all HPrims in active HModel.
void OBJ_CollideWithAll(Instance* instance)
{
    if (instance == nullptr || instance->hModelList == nullptr) {
        return;
    }
    HModel& hm = instance->hModelList[instance->currentBaseModel];
    for (int i = 0; i < hm.numHPrims; ++i) {
        hm.hPrimList[i].hpFlags |= 1u;
    }
}

// 0x00531a00 (PDB: 0x005336e0 / ?OBJ_TurnOffCollision@@YAXPAUInstance@@H@Z)
// Note: Retail body wrapped by SecuROM jump stub; clears collision filter mask across HModel prims.
void OBJ_TurnOffCollision(Instance* instance, int mask)
{
    if (instance == nullptr) {
        return;
    }
    COLLIDE_ResetCollisionFlag(instance, mask, mask);
}

// 0x00531a90 (PDB: 0x00533770 / ?OBJ_TurnOnCollision@@YAXPAUInstance@@H@Z)
// Note: Retail body wrapped by SecuROM jump stub; sets collision filter mask across active HModel prims.
void OBJ_TurnOnCollision(Instance* instance, int mask)
{
    if (instance == nullptr || instance->hModelList == nullptr) {
        return;
    }
    HModel& hm = instance->hModelList[instance->currentBaseModel];
    const uint8_t bits = static_cast<uint8_t>(mask);
    for (int i = 0; i < hm.numHPrims; ++i) {
        hm.hPrimList[i].hpFlags |= bits;
        hm.hPrimList[i].withFlags |= bits;
    }
}

// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
// Note: Retail body wrapped by SecuROM jump stub; mirrors OBJ_PlayAnimLoop with one-shot mode (1).
void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim)
{
    if (anim != 0xffu) {
        ObjState* state = static_cast<ObjState*>(instance->extraData);
        G2EmulationInstanceSetAnimation(instance, 0, static_cast<int>(anim), 0, 0);
        G2EmulationInstanceSetMode(instance, 0, 1);
        state->mode &= ~0x100000u;
    }
}

// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim)
{
    if (anim != 0xffu) {
        ObjState* state = static_cast<ObjState*>(instance->extraData);
        G2EmulationInstanceSetAnimation(instance, 0, static_cast<int>(anim), 0, 0);
        G2EmulationInstanceSetMode(instance, 0, 2);
        state->mode &= ~0x100000u;
    }
}

// 0x00531ba0 (PDB: 0x00533880 / ?OBJ_EnableOffensiveCollision@@YAXPAUInstance@@_N1@Z)
// Note: Retail body wrapped by SecuROM jump stub; toggles offensive prim collision on HModel.
void OBJ_EnableOffensiveCollision(Instance* instance, bool enable, bool bForce)
{
    if (instance == nullptr || instance->hModelList == nullptr) {
        return;
    }
    HModel& hm = instance->hModelList[instance->currentBaseModel];
    for (int i = 0; i < hm.numHPrims; ++i) {
        HPrim& prim = hm.hPrimList[i];
        if (!bForce && prim.type == 1u && prim.data.hsphere != nullptr && prim.data.hsphere->id != 3) {
            continue;
        }
        if (enable) {
            prim.hpFlags |= 1u;
        } else {
            prim.hpFlags &= ~1u;
        }
    }
}

// 0x00531c10 (PDB: 0x005338f0 / ?OBJ_EnableDefensiveCollision@@YAXPAUInstance@@_N1@Z)
// Note: Retail body wrapped by SecuROM jump stub; toggles defensive prim collision on HModel.
void OBJ_EnableDefensiveCollision(Instance* instance, bool enable, bool bForce)
{
    if (instance == nullptr || instance->hModelList == nullptr) {
        return;
    }
    HModel& hm = instance->hModelList[instance->currentBaseModel];
    for (int i = 0; i < hm.numHPrims; ++i) {
        HPrim& prim = hm.hPrimList[i];
        if (!bForce && prim.type == 1u && prim.data.hsphere != nullptr && prim.data.hsphere->id != 2) {
            continue;
        }
        if (enable) {
            prim.hpFlags |= 1u;
        } else {
            prim.hpFlags &= ~1u;
        }
    }
}

// 0x00531c90 (PDB: 0x00533970 / ?OBJ_InitRADTimers@@YAXXZ)
// Note: Retail body wrapped by SecuROM jump stub; zeroes shared pulse timers.
void OBJ_InitRADTimers()
{
    for (int i = 0; i < 3; ++i) {
        sRADTimers[i] = 0.0f;
    }
}

// 0x00531cc0 (PDB: 0x005339a0 / ?OBJ_ProcessRADTimers@@YAXXZ)
void OBJ_ProcessRADTimers()
{
    RADInfo* radInfo = globalInfo->pRADInfo;
    for (int i = 0; i < 3; ++i) {
        if (sRADTimers[i] > 0.0f) {
            sRADTimers[i] -= gameTrackerX.timeMult;
            if (sRADTimers[i] < 0.0f) {
                sRADTimers[i] = 0.0f;
            }
        } else {
            sRADTimers[i] = static_cast<float>(radInfo->uRADPulsePeriod[i]);
        }
    }
}

// 0x00531dd0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@W4ERAD_Display@@@Z)
// Note: Retail body wrapped by SecuROM jump stub; updates ObjState RAD display mode & instance glow color/fade.
void OBJ_SetRADDisplayMode(Instance* instance, ERAD_Display mode)
{
    if (instance == nullptr) {
        return;
    }
    ObjState* state = static_cast<ObjState*>(instance->extraData);
    if (state == nullptr) {
        return;
    }
    state->eRADDisplayMode = static_cast<int>(mode);
    if (mode == ERAD_Display_Off) {
        instance->fadeType = 0;
        instance->fadeValue = 0.0f;
        instance->fadeEnd = 0.0f;
    }
}

// 0x00531eb0 (PDB: 0x00533b80 / ?OBJ_SetRADScanTarget@@YAXPAUInstance@@_N@Z)
// Note: Retail body wrapped by SecuROM jump stub; toggles iflags3 RAD scan target bit (0x10000).
void OBJ_SetRADScanTarget(Instance* instance, bool enabled)
{
    if (instance == nullptr) {
        return;
    }
    if (enabled) {
        instance->iflags3 |= 0x10000u;
    } else {
        instance->iflags3 &= ~0x10000u;
    }
}

// 0x004702f0 in retail ICF (PDB: OBJ_ReportInvalidObject)
void OBJ_ReportInvalidObject(Instance* instance)
{
    (void)instance;
}

// 0x00531f60 (PDB: 0x00533c30 / ?SetWasHitData@@YAXPBUevMonsterHitData@@AAU_WasHitData@@@Z)
void SetWasHitData(const evMonsterHitData* hitData, _WasHitData& wasHitData)
{
    wasHitData.lastHitTime = gameTrackerX.currentTime;
    wasHitData.lastHitType = hitData->attackType;
    wasHitData.iLastHitHPrim = static_cast<int16_t>(hitData->iHPrimID);
}

// 0x00531f80 (PDB: 0x00533c50 / ?SetWasHitData@@YAXPBUMessage@@AAU_WasHitData@@@Z)
void SetWasHitData(const Message* message, _WasHitData& wasHitData)
{
    const evMonsterHitData* hitData =
        reinterpret_cast<const evMonsterHitData*>(static_cast<uintptr_t>(message->Data));
    if (hitData != nullptr) {
        wasHitData.lastHitTime = gameTrackerX.currentTime;
        wasHitData.lastHitType = hitData->attackType;
        wasHitData.iLastHitHPrim = static_cast<int16_t>(hitData->iHPrimID);
    }
}

// 0x00531fb0 (PDB: 0x00533c80 / ?QueryWasHit@@YA_NABU_WasHitData@@@Z)
// Note: Retail body wrapped by SecuROM jump stub; reports true if recorded within the current game time step.
bool QueryWasHit(const _WasHitData& hitData)
{
    return hitData.lastHitTime != 0 && hitData.lastHitTime == gameTrackerX.currentTime;
}

// 0x00531fd0 (PDB: 0x00533ca0 / ?QueryLastDamageType@@YAHABU_WasHitData@@@Z)
int QueryLastDamageType(const _WasHitData& hitData)
{
    return hitData.lastHitType;
}

// 0x00531fe0 (PDB: 0x00533cb0 / ?QueryLastHitAtom@@YAFABU_WasHitData@@@Z)
short QueryLastHitAtom(const _WasHitData& hitData)
{
    return hitData.iLastHitAtom;
}

// 0x00531ff0 (PDB: 0x00533cc0 / ?QueryLastHitHPrim@@YAFABU_WasHitData@@@Z)
short QueryLastHitHPrim(const _WasHitData& hitData)
{
    return hitData.iLastHitHPrim;
}

// 0x00532000 (PDB: 0x00533cd0 / ?ObjectCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectCollide(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    CollideInfo* ci = instance->collideInfo;
    if (ci->type0 == 1) {
        instance->position += ci->offsetf;
        COLLIDE_UpdateAllTransformsf(instance, ci->offsetf);
    }
}

// 0x00532040 (PDB: 0x00533d10 / ?ObjectAdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectAdditionalCollide(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    ObjState* state = static_cast<ObjState*>(instance->extraData);
    if ((state->mode & 0x1000u) != 0) {
        return;
    }
    if (instance->matrix == nullptr || instance->LinkParent != nullptr || (instance->collisionFlags & 0x8) == 0) {
        return;
    }

    float bottom = instance->oldPos.z - instance->position.z;
    if (bottom > 160.0f) {
        bottom = 160.0f;
    }

    Instance* velInst = instance;
    if (instance->attachedID != 0) {
        Instance* found = INSTANCE_Find(instance->attachedID);
        if (found != nullptr) {
            velInst = found;
        }
    }

    float top = 64.0f - ((velInst->accl.z * gameTrackerX.timeMult + velInst->vel.z) * gameTrackerX.timeMult);
    if (top > 160.0f) {
        top = 160.0f;
    }

    const float minOff = (top < bottom) ? top : bottom;
    const float maxOff = (top < bottom) ? bottom : top;
    SetPhysicsGravityData(minOff, maxOff, 0.0f, 0.0f, 0.0f, 0.0f, 0.70703125f);

    cdc::Vector3 pos = instance->position;
    const unsigned int flags = PhysicsMoveWithCollision(instance, pos, 7, 0, 0, 0);
    if ((flags & 0x10000u) == 0 &&
        (pos.x != instance->position.x || pos.y != instance->position.y || pos.z != instance->position.z)) {
        const cdc::Vector3 delta = instance->position - pos;
        COLLIDE_UpdateAllTransformsf(instance, delta);
    }
}

// 0x005322e0 (PDB: 0x00533fb0 / OBJ_CheckRotation)
int OBJ_CheckRotation(Instance* instance, const cdc::Quat& rot, const cdc::Vector3& upVec, float step)
{
    PCollideInfo pCollide{};
    pCollide.startPoint = instance->position;
    pCollide.endPoint = instance->position + rot.Rotate(upVec * step);
    MULTIBODY_LegacyLineProbe(0x442c11e3u, &pCollide, instance);
    return (pCollide.type != 3 && pCollide.type != 5) ? 1 : 0;
}

// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
void OBJ_InitRADData(Instance* instance)
{
    if ((instance->iflags3 & 0x1fc0000u) == 0) {
        return;
    }

    ObjState* state = static_cast<ObjState*>(instance->extraData);
    state->fRADAnalyzeTimer = static_cast<float>(globalInfo->pRADInfo->uRADScanPeriod);
    if (state->eRADDisplayMode != ERAD_Display_Off) {
        ClearRADState(instance, state);
    }
}

// 0x00532410 (PDB: 0x005340e0 / ?OBJ_DisplayRADData@@YAXPAUInstance@@@Z)
void OBJ_DisplayRADData(Instance* instance)
{
    if ((instance->iflags3 & 0x1fc0000u) == 0) {
        return;
    }

    ObjState* state = static_cast<ObjState*>(instance->extraData);
    if (instance->LinkParent == gameTrackerX.playerInstance) {
        if (state->eRADDisplayMode != ERAD_Display_Off) {
            ClearRADState(instance, state);
        }
        return;
    }

    const ObjectDTPData* dtpData = static_cast<const ObjectDTPData*>(instance->object->objectDTPData);
    const ObjectDTPData::ObjectHeader* header = &dtpData->Header;

    ERAD_Display mode = ERAD_Display_Off;
    float rangeFade = 1.0f;

    if (INSTANCE_Query(instance, 0xbfu) == 0) {
        if (static_cast<int>(gameTrackerX.gameFlags) < 0) {
            mode = (state->fRADAnalyzeTimer > 0.0f) ? ERAD_Display_Unscanned : ERAD_Display_Scanned;
        } else {
            if (globalInfo->gameDifficulty->IsEnabledInGameRADGlow()) {
                const Instance* playerInst = static_cast<const Instance*>(gameTrackerX.playerInstance);
                const cdc::Vector3 delta = playerInst->position - instance->position;
                const float range = header->fRADRange;
                if (delta.Len3Squared() <= range * range) {
                    mode = ERAD_Display_Unscanned;
                    rangeFade = 1.0f - (delta.Len3() / range);
                }
            }
            if ((instance->iflags3 & 0x10000u) != 0) {
                instance->iflags3 &= ~0x10000u;
            }
        }
    }

    if (s_radCompleteSfxHandle != 0) {
        if (DYNSFX_IsSfxPlaying(s_radCompleteSfxHandle) == 0 ||
            SOUND_GetGroupPlayingCount(globalSoundInfo->soundGroupAssignments->voSlider) > 1) {
            if (DYNSFX_IsSfxPlaying(s_radCompleteSfxHandle) != 0) {
                DYNSFX_StopSfx(s_radCompleteSfxHandle);
            }
            s_radCompleteSfxHandle = 0;
        }
    }

    if ((instance->iflags3 & 0x10000u) != 0) {
        SetGameValue(static_cast<GameValueType>(0x51), 0.0f, true);
        SetGameValue(static_cast<GameValueType>(0x52), 0.0f, true);
        SetGameValue(static_cast<GameValueType>(0x54), 0.0f, true);
        SetGameValue(static_cast<GameValueType>(0x56), 0.0f, true);
        SetGameValue(static_cast<GameValueType>(0x58), 0.0f, true);
        SetGameValue(static_cast<GameValueType>(0x5a), 0.0f, true);
        SetGameValue(static_cast<GameValueType>(0x59), 0.0f, true);

        bool runScannedComplete = false;
        if (state->fRADAnalyzeTimer > 0.0f) {
            state->fRADAnalyzeTimer -= gameTrackerX.timeMult;
            if (state->fRADAnalyzeTimer <= 0.0f) {
                state->fRADAnalyzeTimer = 0.0f;
                mode = ERAD_Display_Scanned;
                runScannedComplete = true;
            }
        } else if (mode != ERAD_Display_Unscanned) {
            runScannedComplete = true;
        }

        if (runScannedComplete) {
            SetGameValue(static_cast<GameValueType>(0x50), 100.0f, true);
            if (s_radProgressSfxHandle != 0) {
                DYNSFX_StopSfx(s_radProgressSfxHandle);
                s_radProgressSfxHandle = 0;
            }
            if (s_radCompleteVoiceSfxHandle == 0) {
                s_radCompleteVoiceSfxHandle =
                    DYNSFX_StartSfx(static_cast<unsigned int>(globalSoundInfo->soundEffects->analyzerComplete));
            }

            const RADType* matchedRadType = nullptr;
            uint32_t matchedHistoryBit = 0;

            if ((instance->iflags3 & 0x40000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x51), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->Movable;
                matchedHistoryBit = 0x40000u;
            }
            if ((instance->iflags3 & 0x80000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x52), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->Pickup;
                matchedHistoryBit = 0x80000u;
            }
            if ((instance->iflags3 & 0x100000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x54), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->Info;
                matchedHistoryBit = 0x100000u;
            }
            if ((instance->iflags3 & 0x200000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x56), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->Technical;
                matchedHistoryBit = 0x200000u;
            }
            if ((instance->iflags3 & 0x400000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x58), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->PhysUnstable;
                matchedHistoryBit = 0x400000u;
            }
            if ((instance->iflags3 & 0x800000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x5a), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->Grapple;
                matchedHistoryBit = 0x800000u;
            }
            if ((instance->iflags3 & 0x1000000u) != 0) {
                SetGameValue(static_cast<GameValueType>(0x59), 1.0f, true);
                matchedRadType = &globalInfo->pRADInfo->ChemUnstable;
                matchedHistoryBit = 0x1000000u;
            }

            if ((instance->iflags3 & 0x20000u) == 0) {
                instance->iflags3 |= 0x20000u;
                gPlayer->playerEventHistory |= 0x200000u;

                if (s_radRecognizedSfxHandle == 0 && matchedRadType != nullptr) {
                    s_radRecognizedSfxHandle =
                        DYNSFX_StartSfx(static_cast<unsigned int>(globalSoundInfo->soundEffects->analyzerRecognized));
                    if (SOUND_GetGroupPlayingCount(globalSoundInfo->soundGroupAssignments->voSlider) == 0) {
                        if ((GlobalSave->playerSaveData.RADHistory & matchedHistoryBit) == 0) {
                            GlobalSave->playerSaveData.RADHistory |= matchedHistoryBit;
                            s_radCompleteSfxHandle = DYNSFX_StartSfx(matchedRadType->firstPlay);
                        } else {
                            gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
                            const int roll = static_cast<int>((gRndSeed >> 16) & 0x7fffu) % 100;
                            if (static_cast<float>(roll) <= matchedRadType->chanceOfSubsequentChoice) {
                                s_radCompleteSfxHandle = DYNSFX_StartSfx(matchedRadType->subsequentChoices);
                            }
                        }
                    }
                }
            }
        } else if (mode == ERAD_Display_Unscanned) {
            instance->iflags3 &= ~0x20000u;
            const float scanPeriod = static_cast<float>(globalInfo->pRADInfo->uRADScanPeriod);
            SetGameValue(
                static_cast<GameValueType>(0x50),
                100.0f - (state->fRADAnalyzeTimer / scanPeriod) * 100.0f,
                true);
            if (s_radProgressSfxHandle == 0) {
                s_radProgressSfxHandle =
                    DYNSFX_StartSfx(static_cast<unsigned int>(globalSoundInfo->soundEffects->analyzerProgress));
            }
            s_radRecognizedSfxHandle = 0;
            s_radCompleteVoiceSfxHandle = 0;
        }
    }

    if (static_cast<int>(mode) != state->eRADDisplayMode) {
        OBJ_SetRADDisplayMode(instance, mode);
    }

    if (mode > ERAD_Display_Off) {
        RADInfo* radInfo = globalInfo->pRADInfo;
        const uint8_t pulseIdx = header->uRADPulsePeriodIndex;
        const float halfPeriod = static_cast<float>(radInfo->uRADPulsePeriod[pulseIdx]) * 0.5f;
        const float pulse = 1.0f - (std::fabs(halfPeriod - sRADTimers[pulseIdx]) / halfPeriod);
        const bool colorOverride = (RADBitmaskFromHeader(header) == 0 && (reinterpret_cast<const uint8_t*>(header)[0x20] & 0x80u) != 0)
            || ((reinterpret_cast<const uint8_t*>(header)[0x20] & 0x80u) != 0);

        if (mode == ERAD_Display_Scanned) {
            const float fade = colorOverride ? header->fRADScannedFadeValue : radInfo->fRADScannedFadeValue;
            instance->fadeValue = pulse * fade * rangeFade;
        } else {
            const float fade = colorOverride ? header->fRADUnscannedFadeValue : radInfo->fRADUnscannedFadeValue;
            instance->fadeValue = pulse * fade * rangeFade;
        }
    }
}

// 0x00532a40 (PDB: 0x005346f0 / ?ObjectProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
// Note: Retail body wrapped by SecuROM jump stub (ds:0x1bf5e30); dispatches GenericProcess,
// OBJ_CheckLatentEffects, MODIFIABLE_Process, and OBJ_DisplayRADData.
void ObjectProcess(Instance* instance, GameTracker* gameTracker)
{
    GenericProcess(instance, gameTracker);
    if (instance == nullptr) {
        return;
    }
    OBJ_CheckLatentEffects(instance, gameTracker ? gameTracker->timeMult : gameTrackerX.timeMult);
    if (instance->modObjData != nullptr) {
        MODIFIABLE_Process(instance, gameTracker);
    }
    OBJ_DisplayRADData(instance);
}

// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
unsigned int ObjectQuery(Instance* instance, unsigned int query)
{
    ObjState* state = static_cast<ObjState*>(instance->extraData);

    switch (query) {
    case 1: // queryWhatAmI
        return OBJ_CheckObject(instance) != 0 ? 0x20u : 0u;

    case 2: // queryPhysicalAbility
        return static_cast<unsigned int>(static_cast<const ObjectData*>(instance->data)->type);

    case 3: // queryPhysicalMode
        return state->mode;

    case 5: // queryPhysicalStatus
        return 0;

    case 6: // queryPosition
        return static_cast<unsigned int>(
            SetPositionData(instance->position.x, instance->position.y, instance->position.z));

    case 7: // queryOrientation
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&instance->rotation));

    case 11: { // queryLookatMatrix
        Model* model = instance->object->modelList[static_cast<int>(instance->currentBaseModel)];
        if (model->version < 2) {
            return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(instance->matrix));
        }
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(instance->matrix + 1));
    }

    case 12: // querySpatialMatrix
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(instance->matrix));

    case 17: // queryG2CurrentAnimation
        return static_cast<unsigned int>(G2EmulationInstanceQueryAnimation(instance, 0));

    case 23: { // querySaveData
        evControlSaveDataData* saveData = gSaveDataWorkSpace.GetStorage(4);
        *static_cast<uint32_t*>(saveData->data) = state->mode;
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(saveData));
    }

    case 24: // queryPhysicalEnable
        return (~(state->mode >> 13)) & 1u;

    case 25: // queryPhysicalDisable
        return (state->mode >> 13) & 1u;

    case 29: // queryHealth
        return 1;

    case 82: // queryObjectShouldSave
        if ((instance->iflags2 & 8u) != 0) {
            return 1;
        }
        return OBJ_CheckFamily(instance, 4u) != 0 ? 1u : 0u;

    case 92: { // queryEngagement
        const int engOffset = SetObjectEngagementData(instance, 0);
        const evObjectEngagementData* eng =
            reinterpret_cast<const evObjectEngagementData*>(static_cast<uintptr_t>(engOffset));
        INSTANCE_Post(static_cast<Instance*>(gameTrackerX.playerInstance), 0x80004d, engOffset);
        return eng->mask;
    }

    case 100: // queryColliderType
        return 0;

    case 103: // queryWeight
        return 100;

    case 209: { // queryTarget
        struct TargetQueryBlock {
            cdc::Vector3 outPos; // +0x00
            uint32_t markerID;   // +0x10
        };
        TargetQueryBlock* arg =
            reinterpret_cast<TargetQueryBlock*>(static_cast<uintptr_t>(INSTANCE_QueryArg));
        if (arg == nullptr) {
            return 0;
        }
        struct TargetEntry {
            int16_t segment;  // +0x00
            int16_t pad02;    // +0x02
            float x;          // +0x04
            float y;          // +0x08
            float z;          // +0x0c
            uint32_t pad10[3];// +0x10..0x18
            uint32_t id;      // +0x1c
        };
        const int numModels = static_cast<int>(instance->object->numModels);
        for (int m = 0; m < numModels; ++m) {
            const Model* model = instance->object->modelList[m];
            const int numTargets = model->numTargets;
            const TargetEntry* targets = static_cast<const TargetEntry*>(model->targetList);
            for (int t = 0; t < numTargets; ++t) {
                if (targets[t].id == arg->markerID) {
                    const cdc::Vector3 local =
                        cdc::Vector3::Make(targets[t].x, targets[t].y, targets[t].z);
                    arg->outPos = instance->matrix[targets[t].segment] * local;
                    return 1;
                }
            }
        }
        return 0;
    }

    case 272: { // queryRigidBodyLinearVelocity
        if (instance->body == nullptr) {
            return 0;
        }
        const cdc::Vector3 v = BODY_GetLinearVelocity(instance->body);
        const float* comps = &v.x;
        const float comp = comps[INSTANCE_QueryArg];
        uint32_t bits = 0;
        std::memcpy(&bits, &comp, sizeof(bits));
        return bits;
    }

    case 273: { // queryRigidBodyLinearVelocityMagnitude
        if (instance->body == nullptr) {
            return 0;
        }
        const cdc::Vector3 v = BODY_GetLinearVelocity(instance->body);
        const float mag = v.Len3();
        uint32_t bits = 0;
        std::memcpy(&bits, &mag, sizeof(bits));
        return bits;
    }

    case 274: { // queryRigidBodyAngularVelocity
        if (instance->body == nullptr) {
            return 0;
        }
        const cdc::Vector3 v = BODY_GetAngularVelocity(instance->body);
        const float* comps = &v.x;
        const float comp = comps[INSTANCE_QueryArg];
        uint32_t bits = 0;
        std::memcpy(&bits, &comp, sizeof(bits));
        return bits;
    }

    case 275: { // queryRigidBodyAngularVelocityMagnitude
        if (instance->body == nullptr) {
            return 0;
        }
        const cdc::Vector3 v = BODY_GetAngularVelocity(instance->body);
        const float mag = v.Len3();
        uint32_t bits = 0;
        std::memcpy(&bits, &mag, sizeof(bits));
        return bits;
    }

    case 276: { // queryRigidBodyMass
        if (instance->body == nullptr) {
            return 0;
        }
        const float mass = BODY_GetMass(instance->body);
        uint32_t bits = 0;
        std::memcpy(&bits, &mass, sizeof(bits));
        return bits;
    }

    case 301: // queryDIDScanObject
        return static_cast<unsigned int>(instance->iflags3) & 0x1fc0000u;

    case 302: { // queryDIDScanTimeRemaining
        uint32_t bits = 0;
        std::memcpy(&bits, &state->fRADAnalyzeTimer, sizeof(bits));
        return bits;
    }

    case 303: // queryDIDIcons
        return (static_cast<unsigned int>(instance->iflags3) & 0x1fc0000u) >> 18;

    case 304: // queryRigidBodyNumAtoms
        return instance->body != nullptr ? 1u : 0u;

    case 305: // queryRigidBodyAtomArray
        s_radLastQueriedRigidBodyInstance = instance;
        return instance->body != nullptr
            ? static_cast<unsigned int>(reinterpret_cast<uintptr_t>(&s_radLastQueriedRigidBodyInstance))
            : 0u;

    default:
        return GenericQuery(instance, query);
    }
}

// 0x00533020 (PDB: 0x00534cd0 / ?OBJ_SetTrackingThrowDirection@@YAXPAUInstance@@0M@Z)
void OBJ_SetTrackingThrowDirection(Instance* instance, Instance* target, float rate)
{
    const float angle = MATH3D_AngleFromPosToPosf(&instance->position, &target->position);
    PHYSICS_SetVelFromZRot(instance, angle, rate);

    const cdc::Vector3 targetPos =
        *reinterpret_cast<const cdc::Vector3*>(INSTANCE_Query(target, 0xbu));
    OBJ_SetThrowVelocity(instance, targetPos);
    instance->rotation.z = angle;
}

// 0x00533080 (PDB: 0x00534d30 / ?OBJ_SetThrowDirection@@YAXPAUInstance@@PBUevObjectThrowData@@PAPAU1@@Z)
void OBJ_SetThrowDirection(Instance* instance, const evObjectThrowData* throwData, Instance** outTarget)
{
    const int throwType = static_cast<int>(static_cast<int8_t>(throwData->type));
    switch (throwType) {
    case 0:
        if (instance->LinkParent != nullptr) {
            PHYSICS_SetVelFromZRot(instance, instance->LinkParent->rotation.z, throwData->speed);
        } else {
            PHYSICS_SetVelFromZRot(instance, instance->rotation.z, throwData->speed);
        }
        instance->vel.z = throwData->zVel;
        break;

    case 1:
        *outTarget = throwData->data.target;
        OBJ_SetTrackingThrowDirection(instance, throwData->data.target, throwData->speed);
        break;

    case 2: {
        const float angle = MATH3D_AngleFromPosToPosf(&instance->position, &throwData->data.position);
        PHYSICS_SetVelFromZRot(instance, angle, throwData->speed);
        OBJ_SetThrowVelocity(instance, throwData->data.position);
        break;
    }

    case 3:
        PHYSICS_SetVelFromRot(
            instance,
            const_cast<cdc::Euler*>(&throwData->data.direction),
            throwData->speed);
        instance->vel.z = throwData->zVel;
        break;

    case 4:
        instance->vel = throwData->data.throwVector;
        instance->accl.z = throwData->gravity;
        break;

    default:
        break;
    }
}

// 0x00533170 (PDB: 0x00534e20 / ?OBJ_Realign@@YAMPAUInstance@@@Z)
float OBJ_Realign(Instance* instance)
{
    ObjState* state = static_cast<ObjState*>(instance->extraData);
    _RealignData* realign = reinterpret_cast<_RealignData*>(INSTANCE_Query(instance, 0x3fu));
    if (realign == nullptr) {
        return 0.0f;
    }

    if (realign->steps <= 0.0f) {
        state->mode &= ~0x1000u;
        OBJ_TurnOffCollision(instance, 7);
        return realign->steps;
    }

    if (realign->step == 0.0f) {
        cdc::Vector3 localAxis;
        if (realign->upAxis < 3) {
            localAxis = reinterpret_cast<const cdc::Vector3*>(instance->matrix)[realign->upAxis];
        } else {
            const cdc::Vector3& col =
                reinterpret_cast<const cdc::Vector3*>(instance->matrix)[realign->upAxis - 3];
            localAxis = cdc::Vector3::Make(-col.x, -col.y, -col.z, 0.0f);
        }

        G2Quat_FromMatrixf(&realign->startQuat, instance->matrix);
        realign->norm = instance->wNormal;

        cdc::Quat alignQuat;
        alignQuat.Build(localAxis, realign->norm);
        realign->destQuat = cdc::QuatMul(alignQuat, realign->startQuat);
    }

    realign->step += gameTrackerX.timeMult;
    if (realign->step >= realign->steps) {
        realign->step = realign->steps;
        state->mode &= ~0x200000u;
    }

    cdc::Quat slerpQuat;
    G2Quat_Slerp(realign->step / realign->steps, &realign->startQuat, &realign->destQuat, &slerpQuat, 0);

    cdc::Matrix rotMat;
    rotMat.Build(slerpQuat);

    if (realign->length == 0.0f ||
        OBJ_CheckRotation(instance, slerpQuat, cdc::Vector3::Make(0.0f, 0.0f, 1.0f), realign->length) != 0) {
        G2EulerAngles_FromMatrixf(
            reinterpret_cast<_G2EulerAngles_Type*>(&instance->rotation), &rotMat, 0x15);
        return realign->steps;
    }

    realign->step = realign->steps;
    state->mode &= ~0x200000u;
    return realign->steps;
}

// 0x005333a0 (PDB: 0x00535050 / ?ObjectInit@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectInit(Instance* instance, GameTracker* gameTracker)
{
    if ((instance->iflags & 0x20000u) == 0) {
        instance->maxVel.x = 640.0f;
        instance->maxVel.y = 640.0f;
        instance->maxVel.z = 640.0f;
    }

    const ObjectData* objData = static_cast<const ObjectData*>(instance->data);
    if (objData != nullptr && objData->id == kObjectMagic && objData->family == 3u) {
        instance->processFunc = INTERACT_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = INTERACT_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        INTERACT_Init(instance, gameTracker);
    } else if (objData != nullptr && objData->id == kObjectMagic && objData->family == 2u) {
        instance->processFunc = SWITCH_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = SWITCH_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        SWITCH_Init(instance, gameTracker);
    } else if (objData != nullptr && objData->id == kObjectMagic && objData->family == 7u) {
        instance->processFunc = PRESSUREPLATE_Process;
        instance->collideFunc = PRESSUREPLATE_Collide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = PRESSUREPLATE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        PRESSUREPLATE_Init(instance, gameTracker);
    } else if (objData != nullptr && objData->id == kObjectMagic && objData->family == 6u) {
        instance->processFunc = ANIMATE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = ANIMATE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        ANIMATE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x25u) != 0) {
        instance->processFunc = ANIMATEDSIMPLE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = ANIMATEDSIMPLE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        ANIMATEDSIMPLE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 5u) != 0) {
        instance->processFunc = COLLECTIBLE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = COLLECTIBLE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        COLLECTIBLE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0xbu) != 0) {
        instance->processFunc = BREAKABLEINCIDENTAL_Process;
        instance->collideFunc = BREAKABLEINCIDENTAL_Collide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = BREAKABLEINCIDENTAL_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        BREAKABLEINCIDENTAL_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0u) != 0) {
        instance->processFunc = WEAPON_Process;
        instance->collideFunc = WEAPON_Collide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = WEAPON_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        WEAPON_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x27u) != 0) {
        instance->processFunc = WEAPON_Process;
        instance->collideFunc = WEAPON_Collide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = WEAPON_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        RBWEAPON_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 4u) != 0) {
        instance->processFunc = ObjectProcess;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = ObjectQuery;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        if ((instance->iflags & 0x20000u) == 0) {
            ObjState* state = static_cast<ObjState*>(cdc::Alloc::Default()->Alloc(sizeof(ObjState), cdc::kMemTagDefault));
            instance->extraData = state;
            state->handler = nullptr;
            state->mode = 1u;
            state->fadeTimer = 0.0f;
            OBJ_SwitchState(instance, OBJ_Idle, 0u);
        }
    } else if (OBJ_CheckFamily(instance, 0xfu) != 0) {
        instance->processFunc = BREAKABLESTATIC_Process;
        instance->collideFunc = BREAKABLESTATIC_Collide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = BREAKABLESTATIC_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        BREAKABLESTATIC_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x11u) != 0) {
        instance->processFunc = DOORPLAYER_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = DOORPLAYER_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        DOORPLAYER_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x15u) != 0) {
        instance->processFunc = CHUCKABLE_Process;
        instance->collideFunc = CHUCKABLE_Collide;
        instance->additionalCollideFunc = CHUCKABLE_AdditionalCollide;
        instance->queryFunc = CHUCKABLE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        CHUCKABLE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x1cu) != 0) {
        instance->processFunc = TURRET_Process;
        instance->collideFunc = GenericCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = TURRET_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        TURRET_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x1du) != 0) {
        instance->processFunc = VEHICLEOBJ_Process;
        instance->collideFunc = nullptr;
        instance->additionalCollideFunc = VEHICLEOBJ_AdditionalCollide;
        instance->queryFunc = VEHICLEOBJ_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        VEHICLEOBJ_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x1eu) != 0) {
        instance->processFunc = RIGIDBODYBREAKABLE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = RIGIDBODYBREAKABLE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        RIGIDBODYBREAKABLE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x1fu) != 0) {
        instance->processFunc = ROPEOBJ_Process;
        instance->collideFunc = nullptr;
        instance->additionalCollideFunc = nullptr;
        instance->queryFunc = ROPEOBJ_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        ROPEOBJ_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x21u) != 0) {
        instance->processFunc = WATERVOLUME_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = WATERVOLUME_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        WATERVOLUME_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x20u) != 0) {
        instance->processFunc = RIGIDBODYSIMPLE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = RIGIDBODYSIMPLE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        RIGIDBODYSIMPLE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x22u) != 0) {
        instance->processFunc = RIGIDBODYCOMPOUND_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = RIGIDBODYCOMPOUND_AdditionalCollide;
        instance->queryFunc = RIGIDBODYCOMPOUND_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        RIGIDBODYCOMPOUND_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x23u) != 0) {
        instance->processFunc = FLAMMABLE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = FLAMMABLE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        FLAMMABLE_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x24u) != 0) {
        instance->processFunc = PULLEY_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = PULLEY_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        PULLEY_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x26u) != 0) {
        instance->processFunc = INSTANTPICKUP_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = INSTANTPICKUP_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        INSTANTPICKUP_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x28u) != 0) {
        instance->processFunc = SPLINEVEHICLEOBJ_Process;
        instance->collideFunc = SPLINEVEHICLEOBJ_Collide;
        instance->additionalCollideFunc = SPLINEVEHICLEOBJ_AdditionalCollide;
        instance->queryFunc = SPLINEVEHICLEOBJ_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        SPLINEVEHICLEOBJ_Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x29u) != 0) {
        instance->processFunc = VehicleMovement::Process;
        instance->collideFunc = nullptr;
        instance->additionalCollideFunc = nullptr;
        instance->queryFunc = VehicleMovement::Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        VehicleMovement::Init(instance, gameTracker);
    } else if (OBJ_CheckFamily(instance, 0x2au) != 0) {
        instance->processFunc = ZIPLINE_Process;
        instance->collideFunc = ObjectCollide;
        instance->additionalCollideFunc = ObjectAdditionalCollide;
        instance->queryFunc = ZIPLINE_Query;
        instance->messageFunc = reinterpret_cast<InstanceMessageFunc>(OBJ_Post);
        ZIPLINE_Init(instance, gameTracker);
    }

    if ((instance->iflags & 0x20000u) != 0) {
        if (instance->animComponent != nullptr && instance->animComponent->mAnimProcessorCount > 0) {
            for (int i = 0; i < instance->animComponent->mAnimProcessorCount; ++i) {
                AnimProcessor& ap = instance->animComponent->mAnimProcessor[i];
                if (ap.mSectionCount != 0) {
                    ap.SetInterpInfo();
                }
            }
        }
        if (instance->extraData != nullptr) {
            cdc::Alloc::Default()->Free(instance->extraData);
        }
    }

    if ((instance->iflags & 0x20000u) == 0 &&
        (instance->object->oflags2 & 0x400000u) != 0 &&
        instance->flammableData == nullptr) {
        FLAMMABLE_Init(instance, gameTracker);
    } else if ((instance->iflags & 0x20000u) != 0 && instance->flammableData != nullptr) {
        cdc::Alloc::Default()->Free(instance->flammableData);
        instance->flammableData = nullptr;
        instance->object->oflags2 &= ~0x400000u;
    }

    if ((instance->iflags & 0x20000u) == 0) {
        OBJ_LatentEffectsInit(instance);
    }

    instance->iflags |= 0x10000u;
}

// 0x00533cf0 (PDB: 0x005359a0 / ?OBJ_Throw@@YAXPAUInstance@@PAUevObjectThrowData@@@Z)
void OBJ_Throw(Instance* instance, evObjectThrowData* throwData)
{
    ObjState* state = static_cast<ObjState*>(instance->extraData);
    _ThrowData* td = reinterpret_cast<_ThrowData*>(INSTANCE_Query(instance, 0x31u));
    if (td == nullptr) {
        return;
    }

    Instance* parent = instance->LinkParent;
    if (parent == nullptr) {
        return;
    }

    instance->iflags |= 0x4000000u;
    const cdc::Vector3 parentRootPos = cdc::Vector3::Make(
        parent->matrix[1].col3.x,
        parent->matrix[1].col3.y,
        parent->matrix[1].col3.z);
    instance->collideStartOverride = parentRootPos;

    td->force = nullptr;
    td->trackingTimer = (static_cast<int16_t>(throwData->type) == 1 && throwData->trackingTime > 0)
        ? static_cast<float>(throwData->trackingTime)
        : 0.0f;
    td->physObTimer = 150.0f;
    td->vel = throwData->speed;

    const cdc::Vector3 posDelta = instance->position - parentRootPos;
    INSTANCE_UnlinkFromParent(instance);
    OBJ_CollideWithAll(instance);

    Instance* trackTarget = nullptr;
    OBJ_SetThrowDirection(instance, throwData, &trackTarget);
    instance->accl.z = throwData->gravity;

    const int spinType = static_cast<int>(static_cast<int8_t>(throwData->spinType));
    if (spinType == 0) {
        td->xRotVel = 0.0f;
        td->yRotVel = 0.0f;
        td->zRotVel = 0.0f;
        td->throwFlags &= ~1u;
    } else if (spinType == 1) {
        td->throwFlags |= 1u;
    } else if (spinType == 2) {
        td->xRotVel = throwData->angularVel.x;
        td->yRotVel = throwData->angularVel.y;
        td->zRotVel = throwData->angularVel.z;
        td->throwFlags &= ~1u;
    }

    if (throwData->altLand != 0) {
        td->throwFlags |= 2u;
    } else {
        td->throwFlags &= ~2u;
    }

    state->mode = (state->mode & ~0x82u) | 0x1010u;
    td->initialXRot = throwData->initialXRot;
    td->throwingInstance = parent;
    td->damageMult = throwData->damageMult;
    td->flyAnimIdx = throwData->flyAnimIdx;

    const uint32_t animInfo = INSTANCE_Query(instance, 0x3bu);
    if (animInfo != 0) {
        const int8_t animIdx = *reinterpret_cast<const int8_t*>(static_cast<uintptr_t>(animInfo) + 2);
        if (static_cast<uint8_t>(animIdx) != 0xffu) {
            G2EmulationInstanceSetAnimation(instance, 0, static_cast<int>(animIdx), 0, 0);
            G2EmulationInstanceSetMode(instance, 0, 2);
        }
    }

    instance->iflags2 |= 0x80u;
    instance->position += posDelta;
    COLLIDE_MoveAllTransformsf(instance, posDelta);

    state->mode |= 0x20u;

    if (INSTANCE_Query(instance, 0x30u) == 0) {
        const unsigned int seg = INSTANCE_Query(instance, 0x35u);
        if (seg != 0xffffffffu) {
            COLLIDE_SegmentCollisionOn(instance, static_cast<int>(seg));
        }
    }
}
