#pragma once

#ifndef GAME_OBJECTS_RIGIDBODYSIMPLE_H
#define GAME_OBJECTS_RIGIDBODYSIMPLE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/objects.h"
#include <cstddef>
#include <cstdint>

struct Flammable;
struct GameTracker;
struct Instance;
struct Message;
struct RigidBodyProp;

// PDB: RigidBodySimpleProp (size: 0x10, TI: 0x783d)
struct RigidBodySimpleProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ RigidBodyProp* rigidBodyProp;
    /* 0x0c */ Flammable* flammableProp;
};
static_assert(sizeof(RigidBodySimpleProp) == 0x10, "RigidBodySimpleProp size mismatch");
static_assert(offsetof(RigidBodySimpleProp, rigidBodyProp) == 0x08, "RigidBodySimpleProp::rigidBodyProp offset mismatch");
static_assert(offsetof(RigidBodySimpleProp, flammableProp) == 0x0c, "RigidBodySimpleProp::flammableProp offset mismatch");

// PDB: RigidBodySimpleData (size: 0x80, TI: 0x762b)
struct alignas(16) RigidBodySimpleData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ uint8_t pad54[12];
    /* 0x60 */ cdc::Vector3 centerOfMass;
    /* 0x70 */ _WasHitData wasHitData;
    /* 0x7c */ uint8_t pad7c[4];
};
static_assert(sizeof(RigidBodySimpleData) == 0x80, "RigidBodySimpleData size mismatch");
static_assert(offsetof(RigidBodySimpleData, centerOfMass) == 0x60, "RigidBodySimpleData::centerOfMass offset mismatch");
static_assert(offsetof(RigidBodySimpleData, wasHitData) == 0x70, "RigidBodySimpleData::wasHitData offset mismatch");

// 0x0053ac00 (PDB: 0x0053c970 / ?RIGIDBODYSIMPLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYSIMPLE_Process(Instance* instance, GameTracker* gameTracker);

// 0x0053ae80 / 0x0053b090 (PDB: 0x0053ce80 / ?RIGIDBODYSIMPLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RIGIDBODYSIMPLE_Init(Instance* instance, GameTracker* gameTracker);

// 0x0053b170 (PDB: 0x0053cf60 / ?RIGIDBODYSIMPLE_Query@@YAIPAUInstance@@I@Z)
unsigned int RIGIDBODYSIMPLE_Query(Instance* instance, unsigned int query);

#endif // GAME_OBJECTS_RIGIDBODYSIMPLE_H
