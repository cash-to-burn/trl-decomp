#pragma once

#ifndef GAME_OBJECTS_DOORPLAYER_H
#define GAME_OBJECTS_DOORPLAYER_H

#include "game/Objects/interacts.h"
#include "game/Objects/objects.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// 0x8e38 in PDB
enum eDoorPlayerState : int32_t {
    DOORPLAYER_ClosedState = 0,
    DOORPLAYER_OpeningState = 1,
    DOORPLAYER_OpeningFailureState = 2,
};

// 0x8aa4 in PDB / size: 0x08 (8 bytes)
struct DoorPlayerAnims {
    /* 0x00 */ uint8_t doorRazielAnim;
    /* 0x01 */ uint8_t doorRazielFailureAnim;
    /* 0x02 */ uint8_t doorKainAnim;
    /* 0x03 */ uint8_t doorKainFailureAnim;
    /* 0x04 */ uint8_t razielAnim;
    /* 0x05 */ uint8_t razielFailureAnim;
    /* 0x06 */ uint8_t kainAnim;
    /* 0x07 */ uint8_t kainFailureAnim;
};
static_assert(sizeof(DoorPlayerAnims) == 0x08, "DoorPlayerAnims size mismatch");
static_assert(offsetof(DoorPlayerAnims, doorKainAnim) == 0x02, "DoorPlayerAnims::doorKainAnim offset mismatch");
static_assert(offsetof(DoorPlayerAnims, razielAnim) == 0x04, "DoorPlayerAnims::razielAnim offset mismatch");
static_assert(offsetof(DoorPlayerAnims, razielFailureAnim) == 0x05, "DoorPlayerAnims::razielFailureAnim offset mismatch");

// 0x8aa6 in PDB / size: 0x40 (64 bytes)
struct DoorPlayerProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ uint8_t doorUnlockedIdleAnim;
    /* 0x09 */ uint8_t doorLockedIdleAnim;
    /* 0x0a */ DoorPlayerAnims enterAnims;
    /* 0x12 */ DoorPlayerAnims exitAnims;
    /* 0x1a */ uint16_t pad1a;
    /* 0x1c */ unsigned int vFlags1;
    /* 0x20 */ unsigned int vFlags2;
    /* 0x24 */ EngagementProp engageProp;
};
static_assert(sizeof(DoorPlayerProp) == 0x40, "DoorPlayerProp size mismatch");
static_assert(offsetof(DoorPlayerProp, enterAnims) == 0x0a, "DoorPlayerProp::enterAnims offset mismatch");
static_assert(offsetof(DoorPlayerProp, exitAnims) == 0x12, "DoorPlayerProp::exitAnims offset mismatch");
static_assert(offsetof(DoorPlayerProp, vFlags1) == 0x1c, "DoorPlayerProp::vFlags1 offset mismatch");
static_assert(offsetof(DoorPlayerProp, engageProp) == 0x24, "DoorPlayerProp::engageProp offset mismatch");

// 0x8e3a in PDB / size: 0x6c (108 bytes)
struct DoorPlayerData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ eDoorPlayerState doorState;
    /* 0x58 */ unsigned int flags;
    /* 0x5c */ bool locked;
    /* 0x5d */ uint8_t pad5d[3];
    /* 0x60 */ _WasHitData wasHitData;
};
static_assert(sizeof(DoorPlayerData) == 0x6c, "DoorPlayerData size mismatch");
static_assert(offsetof(DoorPlayerData, doorState) == 0x54, "DoorPlayerData::doorState offset mismatch");
static_assert(offsetof(DoorPlayerData, flags) == 0x58, "DoorPlayerData::flags offset mismatch");
static_assert(offsetof(DoorPlayerData, locked) == 0x5c, "DoorPlayerData::locked offset mismatch");
static_assert(offsetof(DoorPlayerData, wasHitData) == 0x60, "DoorPlayerData::wasHitData offset mismatch");

// 0x969d in PDB / size: 0x1c (28 bytes), inherits GenericIntroData
struct DoorPlayerIntroData {
    /* 0x00 */ GenericIntroData base;
    /* 0x18 */ unsigned int locked;
};
static_assert(sizeof(DoorPlayerIntroData) == 0x1c, "DoorPlayerIntroData size mismatch");
static_assert(offsetof(DoorPlayerIntroData, locked) == 0x18, "DoorPlayerIntroData::locked offset mismatch");

// 0x969f in PDB / size: 0x04 (4 bytes)
struct DoorPlayerSaveData {
    /* 0x00 */ unsigned int locked;
};
static_assert(sizeof(DoorPlayerSaveData) == 0x04, "DoorPlayerSaveData size mismatch");

// 0xbc49 in PDB / size: 0x10 (16 bytes)
struct evObjectDoorData {
    /* 0x00 */ int splineID;
    /* 0x04 */ int cameraSID;
    /* 0x08 */ int cameraTID;
    /* 0x0c */ int rc;
};
static_assert(sizeof(evObjectDoorData) == 0x10, "evObjectDoorData size mismatch");

// 0x0052b590 (PDB: 0x0052d240 / ?DOORPLAYER_Lock@@YAXPAUInstance@@_N@Z)
void DOORPLAYER_Lock(Instance* instance, bool lock);

// 0x0052b5e0 (PDB: 0x0052d290 / ?DOORPLAYER_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void DOORPLAYER_Process(Instance* instance, GameTracker* gameTracker);

// 0x0052b640 (PDB: 0x0052d2f0 / ?DOORPLAYER_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void DOORPLAYER_ProcessIntroData(Instance* instance, void* introData);

// 0x0052b6a0 (PDB: 0x0052d350 / ?DOORPLAYER_PlayerIsOnEnterSide@@YA_NPAUInstance@@@Z)
bool DOORPLAYER_PlayerIsOnEnterSide(Instance* instance);

// 0x0052b700 (PDB: 0x0052d3b0 / ?DOORPLAYER_Query@@YAIPAUInstance@@I@Z)
unsigned int DOORPLAYER_Query(Instance* instance, unsigned int query);

// 0x0052b9a0 (PDB: 0x0052d650 / ?DOORPLAYER_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* DOORPLAYER_MessageHandler(Instance* instance, Message* message);

// 0x0052bd10 (PDB: 0x0052d9c0 / ?DOORPLAYER_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void DOORPLAYER_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_DOORPLAYER_H
