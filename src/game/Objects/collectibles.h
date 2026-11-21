#pragma once

#ifndef GAME_OBJECTS_COLLECTIBLES_H
#define GAME_OBJECTS_COLLECTIBLES_H

#include "common.h"
#include "game/Objects/ropeobj.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// 0x96a1 in PDB
enum COLLECTIBLEType {
    COLLECTIBLE_HealthType = 0,
    COLLECTIBLE_ReaverType = 1,
    COLLECTIBLE_TkType = 2,
    COLLECTIBLE_Package01Type = 3,
    COLLECTIBLE_Package02Type = 4,
    COLLECTIBLE_Package03Type = 5,
    COLLECTIBLE_Package04Type = 6,
    COLLECTIBLE_Package05Type = 7,
    COLLECTIBLE_Package06Type = 8,
    COLLECTIBLE_Package07Type = 9,
    COLLECTIBLE_Package08Type = 10,
    COLLECTIBLE_RestorePoint = 11,
    COLLECTIBLE_CheckPoint = 12,
};

// 0x8a4a in PDB / size: 0x18 (24 bytes)
struct _CollectibleProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ int16_t collectClass;
    /* 0x0a */ int16_t collectValue;
    /* 0x0c */ uint32_t distance;
    /* 0x10 */ uint8_t idleAnim;
    /* 0x11 */ uint8_t collectAnim;
    /* 0x12 */ uint8_t collectedAnim;
    /* 0x13 */ uint8_t spatialNode;
    /* 0x14 */ int16_t analyzerBrief;
    /* 0x16 */ uint16_t pad;
};
static_assert(sizeof(_CollectibleProp) == 0x18, "_CollectibleProp size mismatch");
static_assert(offsetof(_CollectibleProp, collectClass) == 0x08, "_CollectibleProp::collectClass offset mismatch");
static_assert(offsetof(_CollectibleProp, idleAnim) == 0x10, "_CollectibleProp::idleAnim offset mismatch");
static_assert(offsetof(_CollectibleProp, collectAnim) == 0x11, "_CollectibleProp::collectAnim offset mismatch");
static_assert(offsetof(_CollectibleProp, collectedAnim) == 0x12, "_CollectibleProp::collectedAnim offset mismatch");
static_assert(offsetof(_CollectibleProp, spatialNode) == 0x13, "_CollectibleProp::spatialNode offset mismatch");
static_assert(offsetof(_CollectibleProp, analyzerBrief) == 0x14, "_CollectibleProp::analyzerBrief offset mismatch");

// 0x96a3 in PDB / size: 0x10 (16 bytes)
struct _CollectibleSaveData {
    /* 0x00 */ _ObjSaveData state;
    /* 0x04 */ int16_t anim;
    /* 0x06 */ int16_t frame;
    /* 0x08 */ int animMode;
    /* 0x0c */ bool collected;
    /* 0x0d */ uint8_t pad0d[3];
};
static_assert(sizeof(_CollectibleSaveData) == 0x10, "_CollectibleSaveData size mismatch");
static_assert(offsetof(_CollectibleSaveData, animMode) == 0x08, "_CollectibleSaveData::animMode offset mismatch");
static_assert(offsetof(_CollectibleSaveData, collected) == 0x0c, "_CollectibleSaveData::collected offset mismatch");

// 0x96a5 in PDB / size: 0x5c (92 bytes)
struct _CollectibleData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ int16_t radius;
    /* 0x56 */ int16_t height;
    /* 0x58 */ int16_t flags;
    /* 0x5a */ bool collected;
    /* 0x5b */ uint8_t pad5b;
};
static_assert(sizeof(_CollectibleData) == 0x5c, "_CollectibleData size mismatch");
static_assert(offsetof(_CollectibleData, radius) == 0x54, "_CollectibleData::radius offset mismatch");
static_assert(offsetof(_CollectibleData, height) == 0x56, "_CollectibleData::height offset mismatch");
static_assert(offsetof(_CollectibleData, flags) == 0x58, "_CollectibleData::flags offset mismatch");
static_assert(offsetof(_CollectibleData, collected) == 0x5a, "_CollectibleData::collected offset mismatch");

// 0x96a7 in PDB / size: 0x28 (40 bytes), inherits GenericIntroData in PDB
struct CheckPointIntroData {
    /* 0x00 */ GenericIntroData base;
    /* 0x18 */ int16_t musicName;
    /* 0x1a */ int16_t spectralMusicName;
    /* 0x1c */ int16_t weatherMidi;
    /* 0x1e */ int8_t useWeatherMidi;
    /* 0x1f */ int8_t windFlag;
    /* 0x20 */ int16_t radius;
    /* 0x22 */ int16_t height;
    /* 0x24 */ int16_t reverbType;
    /* 0x26 */ int16_t reverbVolume;
};
static_assert(sizeof(CheckPointIntroData) == 0x28, "CheckPointIntroData size mismatch");
static_assert(offsetof(CheckPointIntroData, musicName) == 0x18, "CheckPointIntroData::musicName offset mismatch");
static_assert(offsetof(CheckPointIntroData, radius) == 0x20, "CheckPointIntroData::radius offset mismatch");
static_assert(offsetof(CheckPointIntroData, height) == 0x22, "CheckPointIntroData::height offset mismatch");
static_assert(offsetof(CheckPointIntroData, reverbType) == 0x24, "CheckPointIntroData::reverbType offset mismatch");

// 0x0052aae0 (PDB: 0x0052c790 / ?COLLECTIBLE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void COLLECTIBLE_Process(Instance* instance, GameTracker* gameTracker);

// 0x0052ab40 (PDB: 0x0052c7f0 / ?COLLECTIBLE_Query@@YAIPAUInstance@@I@Z)
unsigned int COLLECTIBLE_Query(Instance* instance, unsigned int query);

// 0x0052ae60 (PDB: 0x0052cb10 / ?CHECKPOINT_HandlePlayer@@YAXPAUIntro@@0@Z)
void CHECKPOINT_HandlePlayer(Intro* checkPointIntro, Intro* playerIntro);

// 0x0052b360 (PDB: 0x0052d010 / ?COLLECTIBLE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void COLLECTIBLE_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_COLLECTIBLES_H
