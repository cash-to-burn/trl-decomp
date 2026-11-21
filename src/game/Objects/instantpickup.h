#pragma once

#ifndef GAME_OBJECTS_INSTANTPICKUP_H
#define GAME_OBJECTS_INSTANTPICKUP_H

#include "common.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// 0x967a in PDB / size: 0x10 (16 bytes)
struct InstantPickupProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ uint8_t uIdleAnim;
    /* 0x09 */ uint8_t uPickupAnim;
    /* 0x0a */ uint16_t uValue;
    /* 0x0c */ uint32_t uXferPeriod;
};
static_assert(sizeof(InstantPickupProp) == 0x10, "InstantPickupProp size mismatch");
static_assert(offsetof(InstantPickupProp, uIdleAnim) == 0x08, "InstantPickupProp::uIdleAnim offset mismatch");
static_assert(offsetof(InstantPickupProp, uPickupAnim) == 0x09, "InstantPickupProp::uPickupAnim offset mismatch");
static_assert(offsetof(InstantPickupProp, uValue) == 0x0a, "InstantPickupProp::uValue offset mismatch");
static_assert(offsetof(InstantPickupProp, uXferPeriod) == 0x0c, "InstantPickupProp::uXferPeriod offset mismatch");

// 0x9678 in PDB / size: 0x58 (88 bytes)
struct InstantPickupData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ bool bPickedUp;
};
static_assert(sizeof(InstantPickupData) == 0x58, "InstantPickupData size mismatch");
static_assert(offsetof(InstantPickupData, bPickedUp) == 0x54, "InstantPickupData::bPickedUp offset mismatch");

// 0x0052ec10 (PDB: 0x005308f0 / ?INSTANTPICKUP_Query@@YAIPAUInstance@@I@Z)
unsigned int INSTANTPICKUP_Query(Instance* pInstance, unsigned int query);

// 0x0052edf0 (PDB: 0x00530ad0 / ?INSTANTPICKUP_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INSTANTPICKUP_Process(Instance* pInstance, GameTracker* gameTracker);

// 0x0052ee40 (PDB: 0x00530b20 / ?INSTANTPICKUP_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void INSTANTPICKUP_Init(Instance* pInstance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_INSTANTPICKUP_H
