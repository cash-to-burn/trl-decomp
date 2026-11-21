#include "game/Objects/flammable.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Objects/breakable.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/anim/anim.h"
#include "game/main.h"
#include "game/state.h"
#include <cstdint>
#include <cstring>

// External FX / Instance / Object helpers
// 0x00426b00 (PDB: 0x004278b0 / ?Dist3@cdc@@YAMABVVector3@1@0@Z)
namespace cdc {
float Dist3(const Vector3& a, const Vector3& b);
}
// 0x00439fb0 (PDB: 0x0043b240 / ?FX_EndMonsterFlame@@YAXPAUInstance@@@Z)
extern void FX_EndMonsterFlame(Instance* instance);
// 0x004444a0 (PDB: 0x00445770 / ?FX_StartMonsterFlame@@YAXPAUInstance@@HHH@Z)
extern void FX_StartMonsterFlame(Instance* instance, int startSeg, int endSeg, int lifeTime);
// 0x004551b0 (PDB: 0x004567f0 / ?INSTANCE_Broadcast@@YAXPAUInstance@@HHH@Z)
extern void INSTANCE_Broadcast(Instance* instance, int distance, int message, int data);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

static void PostStimulus(Instance* instance, uint16_t stimulus)
{
    INSTANCE_Post(instance, 0x800092, SetModifiableStimulusData(stimulus, 0u, -1));
}

// 0x0052bf50 (PDB: 0x0052dc00 / ?FLAMMABLE_BurnForTime@Flammable@@QAEMM@Z)
float Flammable::FLAMMABLE_BurnForTime(float time)
{
    const float burnDelta = time * burnRate;
    if (burnDelta <= fuelRemaining) {
        fuelRemaining -= burnDelta;
    } else if (fuelRemaining > 0.0f) {
        fuelRemaining = 0.0f;
    }

    if (fuelRemaining > 0.0f) {
        burnTime += time;
        spreadTime += time;
    }

    damagePending += time * heat;
    return fuelRemaining;
}

// 0x0052bfc0 (PDB: 0x0052dc70 / ?FLAMMABLE_CheckBurnBreak@Flammable@@QAE_NXZ)
bool Flammable::FLAMMABLE_CheckBurnBreak()
{
    return fuelRemaining <= burnThreshold;
}

// 0x0052bfe0 (PDB: 0x0052dc90 / ?FLAMMABLE_IsPendingBurn@@YA_NPBUInstance@@@Z)
// Note: Retail body at 0x0052bfe0 is wrapped in a SecuROM jump stub (ds:0x1bf5ea0).
bool FLAMMABLE_IsPendingBurn(const Instance* instance)
{
    if (!instance || !instance->flammableData) {
        return false;
    }
    return instance->flammableData->flammableState == FLAMMABLE_IgnitingState;
}

// 0x0052c000 (PDB: 0x0052dcb0 / ?FLAMMABLE_IsBurning@@YA_NPBUInstance@@@Z)
// Note: Retail body at 0x0052c000 is wrapped in a SecuROM jump stub (ds:0x1bf5e10).
bool FLAMMABLE_IsBurning(const Instance* instance)
{
    if (!instance || !instance->flammableData) {
        return false;
    }
    const eFlammableState st = instance->flammableData->flammableState;
    return st == FLAMMABLE_BurningState ||
           st == FLAMMABLE_BurnedBrokenState ||
           st == FLAMMABLE_BurningOutState;
}

// 0x0052c030 (PDB: 0x0052dce0 / FLAMMABLE_StartBurning)
// Note: Retail prologue at 0x0052c030 jumps through SecuROM stub (ds:0x1bf575c); tail intact.
static void FLAMMABLE_StartBurning(Instance* instance)
{
    const Flammable* flam = instance->flammableData;
    if ((flam->flags & 0x200u) == 0 && instance->object != nullptr && instance->object->modelList != nullptr) {
        const Model* model = instance->object->modelList[instance->currentRenderModel];
        FX_StartMonsterFlame(instance, 0, model->numSegments - 1, -1);
    }
    PostStimulus(instance, 7u);
}

// 0x0052c080 (PDB: 0x0052dd30 / ?FLAMMABLE_BurnTransition@@YAXPAUInstance@@@Z)
// Note: Retail prologue at 0x0052c080 jumps through SecuROM stub (ds:0x1bf5f94).
static void FLAMMABLE_BurnTransition(Instance* instance)
{
    FX_EndMonsterFlame(instance);
    PostStimulus(instance, 8u);
}

// 0x0052c0a0 (PDB: 0x0052dd50 / FLAMMABLE_Burnout)
static void FLAMMABLE_Burnout(Instance* instance)
{
    PostStimulus(instance, 9u);
}

// 0x0052c0d0 (PDB: 0x0052dd80 / FLAMMABLE_Snuff)
static void FLAMMABLE_Snuff(Instance* instance)
{
    FX_EndMonsterFlame(instance);
    PostStimulus(instance, 10u);
}

// 0x0052c100 (PDB: 0x0052ddb0 / FLAMMABLE_Douse)
static void FLAMMABLE_Douse(Instance* instance)
{
    FX_EndMonsterFlame(instance);
    PostStimulus(instance, 11u);
}

static void HandleFuelDepletionTransition(Instance* instance, Flammable* flam)
{
    FLAMMABLE_Burnout(instance);
    switch (flam->flammableState) {
    case FLAMMABLE_IgnitingState:
        if (flam->fuelRemaining <= 0.0f) {
            flam->fuelRemaining = 0.0f;
        }
        flam->flammableState = FLAMMABLE_BurningOutState;
        break;
    case FLAMMABLE_BurningState:
    case FLAMMABLE_BurnedBrokenState:
        flam->flammableState = FLAMMABLE_BurningOutState;
        break;
    case FLAMMABLE_BurningOutState:
        flam->flammableState = FLAMMABLE_SmolderingState;
        break;
    case FLAMMABLE_SmolderingState:
        flam->flammableState = FLAMMABLE_BurnedOutState;
        break;
    default:
        break;
    }
}

static void HandleBurnBreakTransition(Instance* instance, Flammable* flam)
{
    switch (flam->flammableState) {
    case FLAMMABLE_OffIdleState:
    case FLAMMABLE_IgnitingState:
        FLAMMABLE_StartBurning(instance);
        FLAMMABLE_BurnTransition(instance);
        if (flam->fuelRemaining <= flam->burnThreshold) {
            flam->fuelRemaining = flam->burnThreshold;
        }
        flam->flammableState = FLAMMABLE_BurnedBrokenState;
        break;
    case FLAMMABLE_BurningState:
        FLAMMABLE_BurnTransition(instance);
        flam->flammableState = FLAMMABLE_BurnedBrokenState;
        break;
    case FLAMMABLE_BurnedBrokenState:
    case FLAMMABLE_BurningOutState:
    case FLAMMABLE_SmolderingState:
        FLAMMABLE_BurnTransition(instance);
        break;
    default:
        break;
    }
}

static void ProcessBurningDamageAndSpread(Instance* instance, Flammable* flam, float dt, bool checkBreak)
{
    if (checkBreak && flam->FLAMMABLE_CheckBurnBreak()) {
        if (flam->fuelRemaining <= flam->burnThreshold) {
            HandleBurnBreakTransition(instance, flam);
        }
        if (flam->flammableState == FLAMMABLE_BurnedBrokenState) {
            flam->FLAMMABLE_BurnForTime(dt);
        } else if (flam->FLAMMABLE_BurnForTime(dt) <= 0.0f) {
            HandleFuelDepletionTransition(instance, flam);
        }
    } else {
        const float rem = flam->FLAMMABLE_BurnForTime(dt);
        if (flam->damagePending > flam->burnThreshold && flam->damagePending > 0.0f) {
            const float pending = flam->damagePending;
            flam->damagePending = 0.0f;
            BREAKABLE_ApplySplashDamage(
                instance,
                pending,
                0,
                0,
                static_cast<uint16_t>(flam->burnRadius),
                true,
                0,
                0,
                0,
                0,
                nullptr,
                0,
                nullptr,
                kDamageType_Unstoppable,
                0.0f,
                -1.0f);
        }
        if (rem <= 0.0f) {
            HandleFuelDepletionTransition(instance, flam);
        }
    }

    if (flam->spreadTime >= flam->spreadRate) {
        flam->spreadTime -= flam->spreadRate;
        if (flam->spreadRate < 0.25f) {
            flam->spreadRate = 0.25f;
        }
        const int spreadMsg = SetFlammableSpreadData(instance, &instance->position, flam->burnRadius);
        INSTANCE_Broadcast(instance, 0x40, 0x800094, spreadMsg);
    }
}

// 0x0052c130 (PDB: 0x0052dde0 / ?FLAMMABLE_StateTransition@@YAXPAUInstance@@W4eFlammableEvent@@@Z)
void FLAMMABLE_StateTransition(Instance* instance, eFlammableEvent event)
{
    Flammable* flam = instance->flammableData;
    switch (flam->flammableState) {
    case FLAMMABLE_OffIdleState:
        if (event == FLAMMABLE_IgniteEvent) {
            flam->flammableState = FLAMMABLE_IgnitingState;
        } else if (event == FLAMMABLE_BeginBurnEvent) {
            FLAMMABLE_StartBurning(instance);
        } else if (event == FLAMMABLE_DouseEvent) {
            PostStimulus(instance, 11u);
        }
        break;

    case FLAMMABLE_IgnitingState:
        switch (event) {
        case FLAMMABLE_BeginBurnEvent:
        case FLAMMABLE_SpreadBurnEvent:
            FLAMMABLE_StartBurning(instance);
            flam->flammableState = FLAMMABLE_BurningState;
            break;
        case FLAMMABLE_BurnBreakEvent:
            HandleBurnBreakTransition(instance, flam);
            break;
        case FLAMMABLE_FuelDepletionEvent:
            HandleFuelDepletionTransition(instance, flam);
            break;
        case FLAMMABLE_DouseEvent:
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_DousingState;
            break;
        case FLAMMABLE_SnuffEvent:
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_OffIdleState;
            break;
        default:
            break;
        }
        break;

    case FLAMMABLE_BurningState:
    case FLAMMABLE_BurnedBrokenState:
        switch (event) {
        case FLAMMABLE_BurnBreakEvent:
            HandleBurnBreakTransition(instance, flam);
            break;
        case FLAMMABLE_FuelDepletionEvent:
            FLAMMABLE_Burnout(instance);
            flam->flammableState = FLAMMABLE_BurningOutState;
            break;
        case FLAMMABLE_DouseEvent:
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_DousingState;
            break;
        case FLAMMABLE_SnuffEvent:
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_OffIdleState;
            break;
        default:
            break;
        }
        break;

    case FLAMMABLE_BurningOutState:
        switch (event) {
        case FLAMMABLE_IgniteEvent:
        case FLAMMABLE_BeginBurnEvent:
            FLAMMABLE_StartBurning(instance);
            flam->flammableState = FLAMMABLE_BurningState;
            break;
        case FLAMMABLE_BurnBreakEvent:
            FLAMMABLE_BurnTransition(instance);
            break;
        case FLAMMABLE_FuelDepletionEvent:
            FLAMMABLE_Burnout(instance);
            flam->flammableState = FLAMMABLE_SmolderingState;
            break;
        case FLAMMABLE_SmolderDoneEvent:
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_BurnedOutState;
            break;
        case FLAMMABLE_DouseEvent:
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_SmolderingState;
            break;
        case FLAMMABLE_DouseDoneEvent:
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_BurnedOutState;
            break;
        case FLAMMABLE_SnuffEvent:
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_SmolderingState;
            break;
        default:
            break;
        }
        break;

    case FLAMMABLE_SmolderingState:
        switch (event) {
        case FLAMMABLE_IgniteEvent:
            flam->flammableState = FLAMMABLE_IgnitingState;
            break;
        case FLAMMABLE_FuelDepletionEvent:
            FLAMMABLE_Burnout(instance);
            flam->flammableState = FLAMMABLE_BurnedOutState;
            break;
        case FLAMMABLE_SmolderDoneEvent:
        case FLAMMABLE_SnuffEvent:
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_BurnedOutState;
            break;
        case FLAMMABLE_DouseEvent:
        case FLAMMABLE_DouseDoneEvent:
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_DousedState;
            break;
        default:
            break;
        }
        break;

    case FLAMMABLE_BurnedOutState:
        if (event == FLAMMABLE_IgniteEvent) {
            flam->flammableState = FLAMMABLE_IgnitingState;
        } else if (event == FLAMMABLE_DouseEvent || event == FLAMMABLE_DouseDoneEvent) {
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_DousedState;
        }
        break;

    case FLAMMABLE_DousingState:
        if (event == FLAMMABLE_DouseDoneEvent) {
            flam->flammableState = FLAMMABLE_DousedState;
        } else if (event == FLAMMABLE_SnuffEvent) {
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_DousedState;
        }
        break;

    default:
        break;
    }
}

// 0x0052c410 (PDB: 0x0052e0c0 / ?FLAMMABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void FLAMMABLE_Process(Instance* instance, GameTracker* gameTracker)
{
    const float dt = static_cast<float>(gameTracker->timeSinceLastGameFrame) * 0.001f;
    Flammable* flam = instance->flammableData;

    switch (flam->flammableState) {
    case FLAMMABLE_IgnitingState: {
        const float rem = flam->FLAMMABLE_BurnForTime(dt * 0.5f);
        if (rem <= 0.0f) {
            HandleFuelDepletionTransition(instance, flam);
        } else if (flam->FLAMMABLE_CheckBurnBreak()) {
            HandleBurnBreakTransition(instance, flam);
        } else {
            if (flam->flammableState == FLAMMABLE_OffIdleState) {
                FLAMMABLE_StartBurning(instance);
            } else if (flam->flammableState == FLAMMABLE_IgnitingState ||
                       flam->flammableState == FLAMMABLE_BurningOutState) {
                FLAMMABLE_StartBurning(instance);
                flam->flammableState = FLAMMABLE_BurningState;
            }
        }
        break;
    }

    case FLAMMABLE_BurningState:
    case FLAMMABLE_BurningOutState:
        ProcessBurningDamageAndSpread(instance, flam, dt, true);
        break;

    case FLAMMABLE_BurnedBrokenState:
        ProcessBurningDamageAndSpread(instance, flam, dt, false);
        break;

    case FLAMMABLE_SmolderingState:
        if (flam->flammableState == FLAMMABLE_SmolderingState ||
            flam->flammableState == FLAMMABLE_BurnedOutState) {
            FLAMMABLE_Snuff(instance);
            flam->flammableState = FLAMMABLE_BurnedOutState;
        }
        break;

    case FLAMMABLE_DousingState:
        if (flam->flammableState == FLAMMABLE_BurningOutState ||
            flam->flammableState == FLAMMABLE_SmolderingState ||
            flam->flammableState == FLAMMABLE_BurnedOutState ||
            flam->flammableState == FLAMMABLE_DousingState) {
            FLAMMABLE_Douse(instance);
            flam->flammableState = FLAMMABLE_DousedState;
        }
        break;

    default:
        break;
    }
}

// 0x0052c870 (PDB: 0x0052e520 / ?FLAMMABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int FLAMMABLE_Query(Instance* thisInstance, unsigned int query)
{
    const Flammable* flam = thisInstance->flammableData;
    if (!flam) {
        return 0u;
    }

    switch (query) {
    case 0x01:
        return ObjectQuery(thisInstance, query) | 0x40u;

    case 0x17: {
        evControlSaveDataData* storage =
            gSaveDataWorkSpace.GetStorage(static_cast<int>(sizeof(FlammableSaveData)));
        FlammableSaveData* saveData = static_cast<FlammableSaveData*>(storage->data);
        switch (flam->flammableState) {
        case FLAMMABLE_BurningState:
        case FLAMMABLE_BurnedBrokenState:
            saveData->flammableSaveState = FLAMMABLE_BurningSaveState;
            break;
        case FLAMMABLE_BurningOutState:
        case FLAMMABLE_SmolderingState:
        case FLAMMABLE_BurnedOutState:
            saveData->flammableSaveState = FLAMMABLE_BurntSaveState;
            break;
        case FLAMMABLE_DousingState:
        case FLAMMABLE_DousedState:
            saveData->flammableSaveState = FLAMMABLE_DousedSaveState;
            break;
        default:
            saveData->flammableSaveState = FLAMMABLE_UnburnedSaveState;
            break;
        }
        saveData->fuelRemaining = flam->fuelRemaining;
        return reinterpret_cast<uintptr_t>(storage);
    }

    case 0x2b:
        return (flam->flammableState == FLAMMABLE_IgnitingState ||
                flam->flammableState == FLAMMABLE_DousingState) ? 1u : 0u;

    case 0x52:
        return 1u;

    case 0x55:
        return 0u;

    case 0x97:
        return FLAMMABLE_IsBurning(thisInstance) ? 0u : 1u;

    case 0xa2:
        return static_cast<unsigned int>(thisInstance->object->oflags2 & 0x400000);

    case 0xa3:
        return FLAMMABLE_IsBurning(thisInstance) ? 1u : 0u;

    default:
        return 0u;
    }
}

// 0x0052ca40 (PDB: 0x0052e6f0 / ?FLAMMABLE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* FLAMMABLE_MessageHandler(Instance* thisInstance, Message* message)
{
    Flammable* flam = thisInstance->flammableData;
    if (!flam) {
        return message;
    }

    switch (message->ID) {
    case 0x100007: {
        const evControlSaveDataData* saveWrap =
            reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const FlammableSaveData* saveData =
            static_cast<const FlammableSaveData*>(saveWrap->data);

        if (saveData->flammableSaveState == FLAMMABLE_BurningSaveState) {
            if (flam->flammableState == FLAMMABLE_OffIdleState) {
                FLAMMABLE_StartBurning(thisInstance);
            } else if (flam->flammableState == FLAMMABLE_IgnitingState ||
                       flam->flammableState == FLAMMABLE_BurningOutState) {
                FLAMMABLE_StartBurning(thisInstance);
                flam->flammableState = FLAMMABLE_BurningState;
            }
        } else if (saveData->flammableSaveState == FLAMMABLE_BurntSaveState) {
            flam->flammableState = FLAMMABLE_BurnedOutState;
        } else {
            flam->flammableState = (saveData->flammableSaveState == FLAMMABLE_DousedSaveState)
                ? FLAMMABLE_DousedState
                : FLAMMABLE_OffIdleState;
        }
        flam->fuelRemaining = saveData->fuelRemaining;
        return reinterpret_cast<Message*>(const_cast<evControlSaveDataData*>(saveWrap));
    }

    case 0x800029: {
        const int amount = message->Data;
        if (amount > 0) {
            if (flam->flammableState == FLAMMABLE_OffIdleState ||
                flam->flammableState == FLAMMABLE_SmolderingState ||
                flam->flammableState == FLAMMABLE_BurnedOutState) {
                flam->flammableState = FLAMMABLE_IgnitingState;
            } else if (flam->flammableState == FLAMMABLE_BurningOutState) {
                FLAMMABLE_StartBurning(thisInstance);
                flam->flammableState = FLAMMABLE_BurningState;
            }
            if (amount > 1) {
                FLAMMABLE_StateTransition(thisInstance, static_cast<eFlammableEvent>(amount));
            }
            return nullptr;
        }

        if (amount == 0) {
            switch (flam->flammableState) {
            case FLAMMABLE_IgnitingState:
            case FLAMMABLE_BurningState:
            case FLAMMABLE_BurnedBrokenState:
                FLAMMABLE_Snuff(thisInstance);
                flam->flammableState = FLAMMABLE_OffIdleState;
                break;
            case FLAMMABLE_BurningOutState:
                FLAMMABLE_Snuff(thisInstance);
                flam->flammableState = FLAMMABLE_SmolderingState;
                break;
            case FLAMMABLE_SmolderingState:
                FLAMMABLE_Snuff(thisInstance);
                flam->flammableState = FLAMMABLE_BurnedOutState;
                break;
            case FLAMMABLE_DousingState:
                FLAMMABLE_Snuff(thisInstance);
                flam->flammableState = FLAMMABLE_DousedState;
                break;
            default:
                break;
            }
            return nullptr;
        }

        switch (flam->flammableState) {
        case FLAMMABLE_OffIdleState:
            PostStimulus(thisInstance, 11u);
            break;
        case FLAMMABLE_IgnitingState:
        case FLAMMABLE_BurningState:
        case FLAMMABLE_BurnedBrokenState:
            FLAMMABLE_Douse(thisInstance);
            flam->flammableState = FLAMMABLE_DousingState;
            break;
        case FLAMMABLE_BurningOutState:
            FLAMMABLE_Douse(thisInstance);
            flam->flammableState = FLAMMABLE_SmolderingState;
            break;
        case FLAMMABLE_SmolderingState:
        case FLAMMABLE_BurnedOutState:
            FLAMMABLE_Douse(thisInstance);
            flam->flammableState = FLAMMABLE_DousedState;
            break;
        default:
            break;
        }
        return nullptr;
    }

    case 0x800094:
        if (flam->flammableState == FLAMMABLE_OffIdleState ||
            flam->flammableState == FLAMMABLE_IgnitingState) {
            const evFlammableSpreadData* spread =
                reinterpret_cast<const evFlammableSpreadData*>(message->Data);
            if (spread != nullptr && spread->sender != nullptr &&
                spread->sender->flammableData != nullptr) {
                const float dist = cdc::Dist3(thisInstance->position, spread->position);
                if (dist <= flam->burnRadius + spread->radius) {
                    const uint16_t senderFlags = spread->sender->flammableData->flags;
                    if ((flam->flags & 0x4000u) ||
                        ((flam->flags & 0x2000u) && (senderFlags & 0x6000u))) {
                        if (flam->flammableState == FLAMMABLE_OffIdleState) {
                            flam->flammableState = FLAMMABLE_IgnitingState;
                            return nullptr;
                        }
                        if (flam->flammableState == FLAMMABLE_IgnitingState) {
                            FLAMMABLE_StartBurning(thisInstance);
                            flam->flammableState = FLAMMABLE_BurningState;
                            return nullptr;
                        }
                    }
                }
            }
        }
        return nullptr;

    default:
        return reinterpret_cast<Message*>(message->Data);
    }
}

// 0x0052cd60 (PDB: 0x0052ea10 / ?FLAMMABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void FLAMMABLE_Init(Instance* thisInstance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if ((thisInstance->iflags & 0x20000) || thisInstance->flammableData != nullptr) {
        return;
    }

    thisInstance->object->oflags2 |= 0x400000;
    Flammable* flam = static_cast<Flammable*>(
        cdc::Alloc::Default()->Alloc(sizeof(Flammable), cdc::kMemTagDefault));
    std::memset(flam, 0, sizeof(Flammable));
    thisInstance->flammableData = flam;

    flam->flammableState = FLAMMABLE_OffIdleState;
    flam->burnTime = 0.0f;
    flam->spreadTime = 0.0f;
    flam->fuelRemaining = flam->fuel;
    flam->damagePending = 0.0f;
}

// 0x0052cdd0 (PDB: 0x0052ea80 / ?FLAMMABLE_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void FLAMMABLE_ProcessIntroData(Instance* thisInstance, void* voidData)
{
    const FlammableIntroData* introData = static_cast<const FlammableIntroData*>(voidData);
    Flammable* flam = thisInstance->flammableData;

    flam->flammableState = FLAMMABLE_OffIdleState;
    flam->flags = introData->flammableFlags;
    flam->fuel = introData->fuel;
    flam->burnRate = introData->burnRate;
    flam->spreadRate = introData->spreadRate;
    flam->burnThreshold = introData->burnThreshold;
    flam->heat = introData->heat;
    flam->burnRadius = introData->burnRadius;

    flam->burnTime = 0.0f;
    flam->spreadTime = 0.0f;
    flam->fuelRemaining = flam->fuel;
    flam->damagePending = 0.0f;

    if (flam->flags & 0x8000u) {
        if (flam->flammableState == FLAMMABLE_BurningOutState) {
            FLAMMABLE_StartBurning(thisInstance);
            flam->flammableState = FLAMMABLE_BurningState;
        } else if (flam->flammableState == FLAMMABLE_OffIdleState ||
                   flam->flammableState == FLAMMABLE_SmolderingState ||
                   flam->flammableState == FLAMMABLE_BurnedOutState) {
            flam->flammableState = FLAMMABLE_IgnitingState;
        }
    }
}
