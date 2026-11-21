#pragma once

#ifndef GAME_OBJECTS_FLAMMABLE_H
#define GAME_OBJECTS_FLAMMABLE_H

#include "common.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// 0x7675 in PDB
enum eFlammableState {
    FLAMMABLE_OffIdleState = 0,
    FLAMMABLE_IgnitingState = 1,
    FLAMMABLE_BurningState = 2,
    FLAMMABLE_BurnedBrokenState = 3,
    FLAMMABLE_BurningOutState = 4,
    FLAMMABLE_SmolderingState = 5,
    FLAMMABLE_BurnedOutState = 6,
    FLAMMABLE_DousingState = 7,
    FLAMMABLE_DousedState = 8,
    FLAMMABLE_MAX_State = 9,
};

// 0x965e in PDB
enum eFlammableEvent {
    FLAMMABLE_IgniteEvent = 0,
    FLAMMABLE_BeginBurnEvent = 1,
    FLAMMABLE_SpreadBurnEvent = 2,
    FLAMMABLE_BurnBreakEvent = 3,
    FLAMMABLE_IgniteNeighborEvent = 4,
    FLAMMABLE_FuelDepletionEvent = 5,
    FLAMMABLE_SmolderDoneEvent = 6,
    FLAMMABLE_DouseEvent = 7,
    FLAMMABLE_DouseDoneEvent = 8,
    FLAMMABLE_SnuffEvent = 9,
    FLAMMABLE_MAX_Event = 10,
};

// 0x968e in PDB
enum FlammableSaveState {
    FLAMMABLE_UnburnedSaveState = 0,
    FLAMMABLE_BurningSaveState = 1,
    FLAMMABLE_BurntSaveState = 2,
    FLAMMABLE_DousedSaveState = 3,
};

// 0x9690 in PDB / size: 0x08 (8 bytes)
struct FlammableSaveData {
    /* 0x00 */ FlammableSaveState flammableSaveState;
    /* 0x04 */ float fuelRemaining;
};
static_assert(sizeof(FlammableSaveData) == 0x08, "FlammableSaveData size mismatch");

// 0x9692 in PDB / size: 0x1c (28 bytes)
struct FlammableIntroData {
    /* 0x00 */ uint16_t flammableFlags;
    /* 0x02 */ uint16_t pad02;
    /* 0x04 */ float fuel;
    /* 0x08 */ float burnRate;
    /* 0x0c */ float spreadRate;
    /* 0x10 */ float burnThreshold;
    /* 0x14 */ float heat;
    /* 0x18 */ float burnRadius;
};
static_assert(sizeof(FlammableIntroData) == 0x1c, "FlammableIntroData size mismatch");
static_assert(offsetof(FlammableIntroData, fuel) == 0x04, "FlammableIntroData::fuel offset mismatch");
static_assert(offsetof(FlammableIntroData, burnRadius) == 0x18, "FlammableIntroData::burnRadius offset mismatch");

// 0x7684 in PDB / size: 0x84 (132 bytes)
struct Flammable {
    /* 0x00 */ ObjState state;
    /* 0x54 */ eFlammableState flammableState;
    /* 0x58 */ uint16_t flags;
    /* 0x5a */ uint16_t pad5a;
    /* 0x5c */ float fuel;
    /* 0x60 */ float burnRate;
    /* 0x64 */ float spreadRate;
    /* 0x68 */ float burnThreshold;
    /* 0x6c */ float heat;
    /* 0x70 */ float burnRadius;
    /* 0x74 */ float burnTime;
    /* 0x78 */ float spreadTime;
    /* 0x7c */ float fuelRemaining;
    /* 0x80 */ float damagePending;

    // 0x0052bf50 (PDB: 0x0052dc00 / ?FLAMMABLE_BurnForTime@Flammable@@QAEMM@Z)
    float FLAMMABLE_BurnForTime(float time);

    // 0x0052bfc0 (PDB: 0x0052dc70 / ?FLAMMABLE_CheckBurnBreak@Flammable@@QAE_NXZ)
    bool FLAMMABLE_CheckBurnBreak();
};
static_assert(sizeof(Flammable) == 0x84, "Flammable size mismatch");
static_assert(offsetof(Flammable, flammableState) == 0x54, "Flammable::flammableState offset mismatch");
static_assert(offsetof(Flammable, fuel) == 0x5c, "Flammable::fuel offset mismatch");
static_assert(offsetof(Flammable, burnThreshold) == 0x68, "Flammable::burnThreshold offset mismatch");
static_assert(offsetof(Flammable, burnRadius) == 0x70, "Flammable::burnRadius offset mismatch");
static_assert(offsetof(Flammable, fuelRemaining) == 0x7c, "Flammable::fuelRemaining offset mismatch");
static_assert(offsetof(Flammable, damagePending) == 0x80, "Flammable::damagePending offset mismatch");

// 0x0052bfe0 (PDB: 0x0052dc90 / ?FLAMMABLE_IsPendingBurn@@YA_NPBUInstance@@@Z)
bool FLAMMABLE_IsPendingBurn(const Instance* instance);

// 0x0052c000 (PDB: 0x0052dcb0 / ?FLAMMABLE_IsBurning@@YA_NPBUInstance@@@Z)
bool FLAMMABLE_IsBurning(const Instance* instance);

// 0x0052c130 (PDB: 0x0052dde0 / ?FLAMMABLE_StateTransition@@YAXPAUInstance@@W4eFlammableEvent@@@Z)
void FLAMMABLE_StateTransition(Instance* instance, eFlammableEvent event);

// 0x0052c410 (PDB: 0x0052e0c0 / ?FLAMMABLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void FLAMMABLE_Process(Instance* instance, GameTracker* gameTracker);

// 0x0052c870 (PDB: 0x0052e520 / ?FLAMMABLE_Query@@YAIPAUInstance@@I@Z)
unsigned int FLAMMABLE_Query(Instance* thisInstance, unsigned int query);

// 0x0052ca40 (PDB: 0x0052e6f0 / ?FLAMMABLE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* FLAMMABLE_MessageHandler(Instance* thisInstance, Message* message);

// 0x0052cd60 (PDB: 0x0052ea10 / ?FLAMMABLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void FLAMMABLE_Init(Instance* thisInstance, GameTracker* gameTracker);

// 0x0052cdd0 (PDB: 0x0052ea80 / ?FLAMMABLE_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void FLAMMABLE_ProcessIntroData(Instance* thisInstance, void* voidData);

#endif // GAME_OBJECTS_FLAMMABLE_H
