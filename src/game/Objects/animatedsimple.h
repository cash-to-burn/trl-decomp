#pragma once

#ifndef GAME_OBJECTS_ANIMATEDSIMPLE_H
#define GAME_OBJECTS_ANIMATEDSIMPLE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/objects.h"
#include "game/Objects/ropeobj.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// 0x9732 in PDB / size: 0x0e (14 bytes)
struct AnimatedSimpleProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ int8_t startAnimMode;
    /* 0x09 */ uint8_t startAnim;
    /* 0x0a */ uint8_t idleAnim;
    /* 0x0b */ uint8_t triggeredAnim;
    /* 0x0c */ int16_t analyzerBrief;
};
static_assert(sizeof(AnimatedSimpleProp) == 0x0e, "AnimatedSimpleProp size mismatch");
static_assert(offsetof(AnimatedSimpleProp, startAnimMode) == 0x08, "AnimatedSimpleProp::startAnimMode offset mismatch");
static_assert(offsetof(AnimatedSimpleProp, startAnim) == 0x09, "AnimatedSimpleProp::startAnim offset mismatch");
static_assert(offsetof(AnimatedSimpleProp, idleAnim) == 0x0a, "AnimatedSimpleProp::idleAnim offset mismatch");
static_assert(offsetof(AnimatedSimpleProp, triggeredAnim) == 0x0b, "AnimatedSimpleProp::triggeredAnim offset mismatch");
static_assert(offsetof(AnimatedSimpleProp, analyzerBrief) == 0x0c, "AnimatedSimpleProp::analyzerBrief offset mismatch");

// 0x972e in PDB / size: 0x90 (144 bytes)
struct alignas(16) AnimatedSimpleData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ uint8_t restoreAnim;
    /* 0x55 */ uint8_t restoreFrame;
    /* 0x56 */ uint8_t restoreAnimMode;
    /* 0x57 */ uint8_t pad57[9];
    /* 0x60 */ cdc::Vector3 centerOfMass;
    /* 0x70 */ uint32_t flags;
    /* 0x74 */ int16_t analyzerTextIndex;
    /* 0x76 */ uint16_t pad76;
    /* 0x78 */ _WasHitData wasHitData;
};
static_assert(sizeof(AnimatedSimpleData) == 0x90, "AnimatedSimpleData size mismatch");
static_assert(offsetof(AnimatedSimpleData, restoreAnim) == 0x54, "AnimatedSimpleData::restoreAnim offset mismatch");
static_assert(offsetof(AnimatedSimpleData, centerOfMass) == 0x60, "AnimatedSimpleData::centerOfMass offset mismatch");
static_assert(offsetof(AnimatedSimpleData, flags) == 0x70, "AnimatedSimpleData::flags offset mismatch");
static_assert(offsetof(AnimatedSimpleData, analyzerTextIndex) == 0x74, "AnimatedSimpleData::analyzerTextIndex offset mismatch");
static_assert(offsetof(AnimatedSimpleData, wasHitData) == 0x78, "AnimatedSimpleData::wasHitData offset mismatch");

// 0x9730 in PDB / size: 0x0c (12 bytes)
struct _AnimatedSimpleSaveData {
    /* 0x00 */ _ObjSaveData state;
    /* 0x04 */ int16_t anim;
    /* 0x06 */ int16_t frame;
    /* 0x08 */ int animMode;
};
static_assert(sizeof(_AnimatedSimpleSaveData) == 0x0c, "_AnimatedSimpleSaveData size mismatch");
static_assert(offsetof(_AnimatedSimpleSaveData, anim) == 0x04, "_AnimatedSimpleSaveData::anim offset mismatch");
static_assert(offsetof(_AnimatedSimpleSaveData, frame) == 0x06, "_AnimatedSimpleSaveData::frame offset mismatch");
static_assert(offsetof(_AnimatedSimpleSaveData, animMode) == 0x08, "_AnimatedSimpleSaveData::animMode offset mismatch");

// 0x00520eb0 (PDB: 0x00522aa0 / ?ANIMATEDSIMPLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATEDSIMPLE_Process(Instance* instance, GameTracker* gameTracker);

// 0x00520f40 (PDB: 0x00522b30 / ?ANIMATEDSIMPLE_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* ANIMATEDSIMPLE_Idle(Instance* instance, Message* message);

// 0x00521160 (PDB: 0x00522d50 / ?ANIMATEDSIMPLE_Query@@YAIPAUInstance@@I@Z)
unsigned int ANIMATEDSIMPLE_Query(Instance* instance, unsigned int query);

// 0x00521390 (PDB: 0x00522f80 / ?ANIMATEDSIMPLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATEDSIMPLE_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_ANIMATEDSIMPLE_H
